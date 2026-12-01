#!/usr/bin/env python3
"""Banc du coffre de compte (lot 7 de docs/plan-storage-etendu.md).

Trois commandes, pour la BASE DE TEST seulement :

  fill     remplit un coffre de N objets mélangés : piles (quantités jusqu'à
           99 999), équipements avec cartes, options et raffinement, doublons
           de même clé (même nameid et mêmes cartes), objets liés, objets à
           date d'expiration, unique_id.
  export   écrit TOUTES les lignes des coffres d'un compte, toutes colonnes
           sauf `id`, triées : un fichier texte par état à comparer.
  compare  compare deux exports ligne à ligne et liste ce qui manque ou
           ce qui est en trop. Code de sortie 1 au moindre écart.

Le serveur réécrit une ligne modifiée en UPDATE (même id) et un objet neuf en
INSERT (id neuf) : l'`id` n'est pas une propriété de l'objet et n'entre pas
dans la comparaison. Deux piles identiques sont deux lignes identiques ;
l'export est une liste triée, pas un ensemble, et un doublon perdu ou ajouté
se voit.

Connexion par variables d'environnement, comme les autres outils :
  DB_HOST, DB_PORT, DB_USER, DB_PASSWORD, DB_NAME ; à défaut, la base du
  char-server lue dans conf/import/inter_conf.txt (char_server_*).

🔴 GARDE-FOU : `fill` ÉCRIT. Il refuse la base de production (`rathena`, et toute base
sans « test » dans son nom sur le serveur de prod) et exige
--base-de-test. `export` et `compare` ne font que lire.

Exemples :
  python tools/storage_bench.py fill --account 2000001 --count 3600 --base-de-test
  python tools/storage_bench.py export --account 2000001 --out avant.txt
  ... scénario en jeu ...
  python tools/storage_bench.py export --account 2000001 --out apres.txt
  python tools/storage_bench.py compare avant.txt apres.txt
"""

import argparse
import os
import random
import re
import sys
import time
from pathlib import Path

import pymysql

REPO = Path(__file__).resolve().parent.parent

# Le serveur de production : jamais d'écriture par ce banc.
PRODUCTION_HOSTS = {"192.168.1.13", "pc-serv", "moonlight-destiny.fr"}
PRODUCTION_DATABASES = {"rathena"}

# Les six coffres de compte (conf/inter_server.yml + conf/import/inter_server.yml).
STORAGE_TABLES = ["storage", "storagealt1", "storagealt2", "storagealt3", "storagealt4", "storagecard"]

# Objets pré-renewal (db/pre-re/), vérifiés présents au lancement : un objet
# inconnu serait retiré du coffre par le map-server au chargement, et le banc
# mesurerait ce nettoyage au lieu du coffre.
STACKABLE_IDS = [501, 502, 503, 504, 505, 506, 601, 602, 607, 608, 909, 910, 911, 912, 914, 7005]
EQUIP_IDS = [1101, 1201, 1501, 2101, 2201, 2301, 2302, 2401, 2501]
CARD_IDS = [4001, 4002, 4003, 4004, 4005]

MAX_AMOUNT = 99999  # MAX_AMOUNT du serveur : une pile du coffre ne le dépasse pas (avant le lot 7 bis)
BOUND_ACCOUNT = 1  # BOUND_ACCOUNT de e_bound_type
EXPIRE_IN_S = 30 * 24 * 3600  # un objet loué qui n'expire pas pendant le banc
MAX_REFINE = 10  # serveur pré-renewal


def inter_conf():
    """La base du char-server lue dans conf/import/inter_conf.txt (latin-1)."""
    conf = {}
    path = REPO / "conf" / "import" / "inter_conf.txt"
    if path.exists():
        for line in path.read_text(encoding="latin-1").splitlines():
            m = re.match(r"^\s*char_server_(ip|port|id|pw|db)\s*:\s*(.*?)\s*$", line)
            if m:
                conf[m.group(1)] = m.group(2)
    return conf


def db_settings():
    """Variables d'environnement, sinon la conf du char-server, sinon les défauts."""
    conf = inter_conf()
    return {
        "host": os.environ.get("DB_HOST", conf.get("ip", "localhost")),
        "port": int(os.environ.get("DB_PORT", conf.get("port", "3306"))),
        "user": os.environ.get("DB_USER", conf.get("id", "ragnarok")),
        "password": os.environ.get("DB_PASSWORD", conf.get("pw", "")),
        "database": os.environ.get("DB_NAME", conf.get("db", "ragnarok")),
    }


def connect():
    return pymysql.connect(charset="latin1", **db_settings())


def resolve_account(cur, account):
    """Un numéro de compte, ou un identifiant de connexion (table login)."""
    if account.isdigit():
        return int(account)
    cur.execute("SELECT account_id FROM login WHERE userid=%s", (account,))
    row = cur.fetchone()
    if row is None:
        sys.exit("Compte inconnu : %s" % account)
    return int(row[0])


def known_item_ids():
    """Ids déclarés dans db/pre-re/ et db/import/ (lecture du seul champ Id).

    La ligne d'un id peut porter un commentaire (`- Id: 4700 # Verified`) :
    l'expression ne s'ancre donc pas sur la fin de ligne.
    """
    ids = set()
    pattern = re.compile(r"^\s*-\s*Id:\s*(\d+)\b")
    for folder in ("db/pre-re", "db/import"):
        for path in sorted((REPO / folder).glob("item_db*.yml")):
            with open(path, encoding="utf-8", errors="replace") as f:
                for line in f:
                    m = pattern.match(line)
                    if m:
                        ids.add(int(m.group(1)))
    return ids


def max_storage():
    """MAX_STORAGE lu dans src/common/mmo.hpp (le binaire en dépend)."""
    text = (REPO / "src" / "common" / "mmo.hpp").read_text(encoding="utf-8", errors="replace")
    m = re.search(r"^#define\s+MAX_STORAGE\s+(\d+)", text, re.M)
    if m is None:
        sys.exit("MAX_STORAGE introuvable dans src/common/mmo.hpp.")
    return int(m.group(1))


def columns_of(cur, table):
    cur.execute("SHOW COLUMNS FROM `%s`" % table)
    return [row[0] for row in cur.fetchall()]


def refuse_production():
    # La base de test vit sur le même MariaDB que la prod : c'est le NOM de la
    # base qui tranche, pas l'hôte.
    s = db_settings()
    if s["database"].lower() in PRODUCTION_DATABASES:
        sys.exit("Refusé : la base %s est celle de la production." % s["database"])
    if s["host"] in PRODUCTION_HOSTS and "test" not in s["database"].lower():
        sys.exit("Refusé : %s sur %s n'est pas une base de test." % (s["database"], s["host"]))


def make_rows(count, seed):
    """Les objets du coffre, dans un ordre de cases quelconque."""
    rng = random.Random(seed)
    rows = []
    now = int(time.time())
    for rank in range(count):
        roll = rng.random()
        row = {
            "nameid": 0, "amount": 1, "equip": 0, "identify": 1, "refine": 0, "attribute": 0,
            "card0": 0, "card1": 0, "card2": 0, "card3": 0,
            "expire_time": 0, "bound": 0, "unique_id": 0, "enchantgrade": 0,
            "option_id0": 0, "option_val0": 0, "option_parm0": 0,
        }
        if roll < 0.55:
            # Pile : quantités jusqu'au plafond, dont des piles pleines.
            row["nameid"] = rng.choice(STACKABLE_IDS)
            row["amount"] = MAX_AMOUNT if rng.random() < 0.05 else rng.randint(1, MAX_AMOUNT)
        elif roll < 0.85:
            # Équipement : cartes, raffinement, option aléatoire.
            row["nameid"] = rng.choice(EQUIP_IDS)
            row["refine"] = rng.randint(0, MAX_REFINE)
            for slot in range(rng.randint(0, 3)):
                row["card%d" % slot] = rng.choice(CARD_IDS)
            if rng.random() < 0.3:
                row["option_id0"] = rng.randint(1, 20)
                row["option_val0"] = rng.randint(1, 10)
        elif roll < 0.95:
            # Doublons de même clé : même équipement, mêmes cartes, rien d'autre.
            # C'est le cas que l'appariement SQL (lot 3) doit tenir.
            row["nameid"] = EQUIP_IDS[0]
            row["card0"] = CARD_IDS[0]
        elif roll < 0.975:
            row["nameid"] = rng.choice(EQUIP_IDS)
            row["bound"] = BOUND_ACCOUNT
        else:
            row["nameid"] = rng.choice(EQUIP_IDS)
            row["expire_time"] = now + EXPIRE_IN_S
        if rng.random() < 0.02:
            row["unique_id"] = (seed << 32) | (rank + 1)
        rows.append(row)
    return rows


def cmd_fill(args):
    refuse_production()
    if not args.base_de_test:
        sys.exit("Refusé : `fill` écrit dans la base. Confirmer avec --base-de-test.")
    if args.table not in STORAGE_TABLES:
        sys.exit("Table inconnue : %s (attendu : %s)" % (args.table, ", ".join(STORAGE_TABLES)))
    # Au-delà de MAX_STORAGE lignes, le char-server ignore le surplus au
    # chargement et l'efface à la sauvegarde suivante (rAthena d'origine).
    capacity = max_storage()
    if not 0 < args.count <= capacity:
        sys.exit("--count doit être entre 1 et MAX_STORAGE (%d)." % capacity)

    known = known_item_ids()
    missing = [i for i in STACKABLE_IDS + EQUIP_IDS + CARD_IDS if i not in known]
    if missing:
        sys.exit("Objets absents de db/pre-re/ et db/import/ : %s" % missing)

    rows = make_rows(args.count, args.seed)
    conn = connect()
    try:
        with conn.cursor() as cur:
            args.account = resolve_account(cur, args.account)
            present = set(columns_of(cur, args.table))
            cur.execute("SELECT COUNT(*) FROM `%s` WHERE `account_id`=%%s" % args.table, (args.account,))
            already = cur.fetchone()[0]
            if already and not args.replace:
                sys.exit("Le coffre %s du compte %d a déjà %d lignes. --replace pour le vider d'abord."
                         % (args.table, args.account, already))
            if already:
                cur.execute("DELETE FROM `%s` WHERE `account_id`=%%s" % args.table, (args.account,))
            names = ["account_id"] + [c for c in rows[0] if c in present]
            sql = "INSERT INTO `%s` (%s) VALUES (%s)" % (
                args.table, ", ".join("`%s`" % n for n in names), ", ".join(["%s"] * len(names)))
            cur.executemany(sql, [[args.account] + [r[n] for n in names[1:]] for r in rows])
        conn.commit()
    finally:
        conn.close()
    print("%d objets écrits dans %s.%s pour le compte %d (graine %d)."
          % (len(rows), db_settings()["database"], args.table, args.account, args.seed))


def cmd_export(args):
    conn = connect()
    lines = []
    try:
        with conn.cursor() as cur:
            args.account = resolve_account(cur, args.account)
            for table in args.tables.split(","):
                cols = [c for c in columns_of(cur, table) if c != "id"]
                cur.execute("SELECT %s FROM `%s` WHERE `account_id`=%%s" % (", ".join("`%s`" % c for c in cols), table),
                            (args.account,))
                for row in cur.fetchall():
                    lines.append(table + "\t" + "\t".join("%s=%s" % (c, v) for c, v in zip(cols, row)))
    finally:
        conn.close()
    lines.sort()
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        for line in lines:
            f.write(line + "\n")
    print("%d lignes exportées dans %s." % (len(lines), args.out))


def cmd_compare(args):
    def load(path):
        with open(path, encoding="utf-8") as f:
            return [line.rstrip("\n") for line in f if line.strip()]

    before, after = load(args.before), load(args.after)
    # Fusion de deux listes triées : chaque ligne doit apparaître autant de fois
    # des deux côtés.
    i = j = 0
    missing, extra = [], []
    while i < len(before) or j < len(after):
        if j >= len(after) or (i < len(before) and before[i] < after[j]):
            missing.append(before[i])
            i += 1
        elif i >= len(before) or after[j] < before[i]:
            extra.append(after[j])
            j += 1
        else:
            i += 1
            j += 1
    print("avant : %d lignes, après : %d lignes" % (len(before), len(after)))
    for line in missing[: args.show]:
        print("  - " + line)
    for line in extra[: args.show]:
        print("  + " + line)
    if missing or extra:
        print("ÉCART : %d ligne(s) disparue(s), %d ligne(s) apparue(s)." % (len(missing), len(extra)))
        return 1
    print("IDENTIQUES.")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("fill", help="remplir un coffre (base de test)")
    p.add_argument("--account", required=True, help="numéro de compte ou identifiant de connexion")
    p.add_argument("--table", default="storage")
    p.add_argument("--count", type=int, default=600)
    p.add_argument("--seed", type=int, default=20261201)
    p.add_argument("--replace", action="store_true", help="vider d'abord ce coffre de ce compte")
    p.add_argument("--base-de-test", action="store_true", help="confirme que la base visée est une base de test")

    p = sub.add_parser("export", help="exporter toutes les lignes des coffres d'un compte")
    p.add_argument("--account", required=True, help="numéro de compte ou identifiant de connexion")
    p.add_argument("--tables", default=",".join(STORAGE_TABLES))
    p.add_argument("--out", required=True)

    p = sub.add_parser("compare", help="comparer deux exports ligne à ligne")
    p.add_argument("before")
    p.add_argument("after")
    p.add_argument("--show", type=int, default=20, help="nombre de lignes d'écart affichées de chaque côté")

    args = parser.parse_args()
    if args.cmd == "fill":
        cmd_fill(args)
        return 0
    if args.cmd == "export":
        cmd_export(args)
        return 0
    return cmd_compare(args)


if __name__ == "__main__":
    sys.exit(main())
