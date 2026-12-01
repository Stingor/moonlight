#!/usr/bin/env python3
"""Lot 8 de docs/plan-storage-etendu.md : les cinq coffres annexes entrent dans `storage`.

🔴 IRRÉVERSIBLE EN PRODUCTION. Serveurs char et map ARRÊTÉS : un joueur
connecté réécrirait ses coffres par-dessus la fusion à sa prochaine sauvegarde.

Ce que fait `--appliquer`, dans l'ordre :
  1. Sauvegarde : chaque table de coffre est copiée en `<table>_ancien`, une
     fois (une copie déjà là n'est pas refaite : l'outil est rejouable).
  2. Colonne `partition_id` sur `storage` (0 = coffre principal). Chaque ligne
     déplacée y garde le numéro de son ancien coffre (`stor_id` de
     conf/import/inter_server.yml) : deux piles venues de coffres différents ne
     fusionnent pas, et le lot 5 bis en fera des partitions.
  3. Compte par compte, dans UNE transaction : les lignes des coffres annexes
     sont copiées dans `storage`, puis effacées de leur table. Un compte dont le
     total dépasserait la capacité du coffre (`Max` de l'ID 0) n'est pas
     touché : il est listé, et ses coffres annexes restent en place.
  4. Preuve : toutes les lignes des six coffres, avant et après, sans `id`,
     triées ; une ligne de `storage` d'après se lit sous le nom de la table
     d'où vient sa `partition_id`. Les deux listes doivent être identiques.

Sans `--appliquer`, rien n'est écrit : l'outil dit ce qu'il ferait.

Connexion : celle de tools/storage_bench.py (DB_* ou conf/import/inter_conf.txt).
La base visée doit être confirmée par son nom (`--base`).

Exemples :
  python tools/storage_merge.py --base rathena-test
  python tools/storage_merge.py --base rathena-test --appliquer
"""

import argparse
import sys
import time
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import storage_bench as bench  # noqa: E402  (connexion, MAX_STORAGE)

REPO = bench.REPO

# Les coffres annexes de la production au moment de la fusion
# (conf/import/inter_server.yml, IDs 1 à 5). Figés ici : la fusion retire ces
# entrées de la conf, et l'outil doit pouvoir être rejoué après.
ANNEX_TABLES = {1: "storagealt1", 2: "storagealt2", 3: "storagealt3", 4: "storagealt4", 5: "storagecard"}
MAIN_TABLE = "storage"
PARTITION_COLUMN = "partition_id"


def storage_capacity():
    """`Max` du coffre principal (ID 0) dans conf/import/inter_server.yml, borné par MAX_STORAGE."""
    cap = bench.max_storage()
    path = REPO / "conf" / "import" / "inter_server.yml"
    with open(path, encoding="latin-1") as f:
        doc = yaml.safe_load(f) or {}
    for entry in doc.get("Body") or []:
        if int(entry.get("ID", -1)) == 0 and "Max" in entry:
            return min(int(entry["Max"]), cap)
    return cap


def table_exists(cur, name):
    cur.execute("SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME=%s",
                (name,))
    return cur.fetchone()[0] > 0


def item_columns(cur):
    """Les colonnes d'un objet de coffre, communes aux six tables : tout sauf `id`."""
    cols = [c for c in bench.columns_of(cur, MAIN_TABLE) if c not in ("id", PARTITION_COLUMN)]
    for table in ANNEX_TABLES.values():
        other = [c for c in bench.columns_of(cur, table) if c != "id"]
        if other != cols:
            sys.exit("Colonnes différentes entre %s et %s : fusion impossible sans les aligner." % (MAIN_TABLE, table))
    return cols


REQUIRED_PRIVILEGES = {"SELECT", "INSERT", "DELETE", "CREATE", "ALTER"}


def missing_privileges(cur, database):
    """Les droits que la fusion demande et que SHOW GRANTS ne montre pas sur cette base.

    Lecture au mieux : un droit venu d'un rôle n'y paraît pas toujours. Un
    manque n'arrête donc pas l'essai à blanc, il le dit.
    """
    cur.execute("SHOW GRANTS FOR CURRENT_USER()")
    granted = set()
    for (line,) in cur.fetchall():
        text = line.upper()
        on = text.split(" ON ", 1)[1].split(" TO ", 1)[0].replace("`", "").strip() if " ON " in text else ""
        if on not in ("*.*", database.upper() + ".*"):
            continue
        privs = text.split(" ON ", 1)[0].replace("GRANT ", "", 1)
        if "ALL PRIVILEGES" in privs:
            return set()
        granted.update(p.strip() for p in privs.split(","))
    return REQUIRED_PRIVILEGES - granted


def counts_by_account(cur, table):
    cur.execute("SELECT `account_id`, COUNT(*) FROM `%s` GROUP BY `account_id`" % table)
    return {int(aid): int(n) for aid, n in cur.fetchall()}


def snapshot(cur, cols, path):
    """Toutes les lignes des six coffres, sans `id`, triées, une par ligne de texte.

    Une ligne de `storage` qui porte une `partition_id` se lit sous le nom de la
    table annexe d'où elle vient : avant et après se comparent alors ligne à
    ligne.
    """
    lines = []
    has_partition = PARTITION_COLUMN in bench.columns_of(cur, MAIN_TABLE)
    select = ", ".join("`%s`" % c for c in cols)
    if has_partition:
        cur.execute("SELECT `%s`, %s FROM `%s`" % (PARTITION_COLUMN, select, MAIN_TABLE))
        for row in cur.fetchall():
            table = MAIN_TABLE if not row[0] else ANNEX_TABLES.get(int(row[0]), "partition%d" % row[0])
            lines.append(table + "\t" + "\t".join(str(v) for v in row[1:]))
    else:
        cur.execute("SELECT %s FROM `%s`" % (select, MAIN_TABLE))
        lines.extend(MAIN_TABLE + "\t" + "\t".join(str(v) for v in row) for row in cur.fetchall())
    for table in ANNEX_TABLES.values():
        cur.execute("SELECT %s FROM `%s`" % (select, table))
        lines.extend(table + "\t" + "\t".join(str(v) for v in row) for row in cur.fetchall())
    lines.sort()
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for line in lines:
            f.write(line + "\n")
    return lines


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--base", required=True, help="nom de la base visée, à recopier : garde-fou contre une erreur de base")
    parser.add_argument("--appliquer", action="store_true", help="faire la fusion (sinon : seulement dire ce qui serait fait)")
    parser.add_argument("--preuves", default=".", help="dossier où écrire fusion_avant.txt et fusion_apres.txt")
    args = parser.parse_args()

    target = bench.db_settings()["database"]
    if args.base != target:
        sys.exit("La connexion vise la base « %s », pas « %s ». Rien n'est fait." % (target, args.base))

    capacity = storage_capacity()
    conn = bench.connect()
    conn.autocommit(False)
    try:
        with conn.cursor() as cur:
            for table in [MAIN_TABLE] + list(ANNEX_TABLES.values()):
                if not table_exists(cur, table):
                    sys.exit("Table absente : %s" % table)
            cols = item_columns(cur)

            main_counts = counts_by_account(cur, MAIN_TABLE)
            annex_counts = {s: counts_by_account(cur, t) for s, t in ANNEX_TABLES.items()}
            accounts = sorted({aid for counts in annex_counts.values() for aid in counts})
            refused, planned = [], []
            for aid in accounts:
                total = main_counts.get(aid, 0) + sum(c.get(aid, 0) for c in annex_counts.values())
                (refused if total > capacity else planned).append((aid, total))

            moved_rows = sum(sum(c.values()) for c in annex_counts.values())
            print("Base %s, capacité du coffre : %d cases." % (target, capacity))
            print("%d compte(s) ont des coffres annexes ; %d ligne(s) à déplacer." % (len(accounts), moved_rows))
            if planned:
                biggest = max(planned, key=lambda p: p[1])
                print("Plus gros coffre après fusion : compte %d, %d cases." % biggest)
            if refused:
                print("%d compte(s) REFUSÉS (dépasseraient %d cases), laissés intacts :" % (len(refused), capacity))
                for aid, total in refused:
                    print("  compte %d : %d cases" % (aid, total))

            missing = missing_privileges(cur, target)
            if missing:
                print("⚠ Droits absents pour l'utilisateur %s sur %s : %s. Lancer avec un compte "
                      "d'administration (DB_USER / DB_PASSWORD)." % (bench.db_settings()["user"], target,
                                                                     ", ".join(sorted(missing))))

            if not args.appliquer:
                print("Essai à blanc : rien n'a été écrit. --appliquer pour fusionner, serveurs arrêtés.")
                return 0
            if missing:
                sys.exit("Rien n'est fait : droits insuffisants.")

            out = Path(args.preuves)
            out.mkdir(parents=True, exist_ok=True)

            # 1. Sauvegarde, une fois.
            for table in [MAIN_TABLE] + list(ANNEX_TABLES.values()):
                backup = table + "_ancien"
                if table_exists(cur, backup):
                    print("Sauvegarde déjà là : %s (gardée telle quelle)." % backup)
                    continue
                cur.execute("CREATE TABLE `%s` LIKE `%s`" % (backup, table))
                cur.execute("INSERT INTO `%s` SELECT * FROM `%s`" % (backup, table))
                conn.commit()
                print("Sauvegarde : %s." % backup)

            # 2. La colonne. Un ALTER TABLE valide de lui-même : il se fait avant
            # la preuve, qui doit lire la table telle qu'elle sera.
            if PARTITION_COLUMN not in bench.columns_of(cur, MAIN_TABLE):
                cur.execute("ALTER TABLE `%s` ADD COLUMN `%s` tinyint(3) unsigned NOT NULL DEFAULT 0"
                            % (MAIN_TABLE, PARTITION_COLUMN))
                conn.commit()
                print("Colonne %s ajoutée à %s." % (PARTITION_COLUMN, MAIN_TABLE))

            before = snapshot(cur, cols, out / "fusion_avant.txt")
            conn.commit()

            # 3. Compte par compte.
            select = ", ".join("`%s`" % c for c in cols)
            started = time.time()
            for rank, (aid, _total) in enumerate(planned, 1):
                for stor_id, table in ANNEX_TABLES.items():
                    if not annex_counts[stor_id].get(aid):
                        continue
                    cur.execute("INSERT INTO `%s` (%s, `%s`) SELECT %s, %%s FROM `%s` WHERE `account_id`=%%s"
                                % (MAIN_TABLE, select, PARTITION_COLUMN, select, table), (stor_id, aid))
                    cur.execute("DELETE FROM `%s` WHERE `account_id`=%%s" % table, (aid,))
                conn.commit()
                if rank % 100 == 0:
                    print("  %d / %d comptes (%.0f s)" % (rank, len(planned), time.time() - started))
            print("%d compte(s) fusionné(s)." % len(planned))

            # 4. Preuve.
            after = snapshot(cur, cols, out / "fusion_apres.txt")
            conn.commit()
    except Exception:
        conn.rollback()
        raise
    finally:
        conn.close()

    if before == after:
        print("PREUVE : identiques (%d lignes). Écrites dans %s." % (len(after), out))
        return 0
    print("ÉCART entre fusion_avant.txt et fusion_apres.txt : comparer avec "
          "`python tools/storage_bench.py compare`. Les sauvegardes *_ancien sont intactes.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
