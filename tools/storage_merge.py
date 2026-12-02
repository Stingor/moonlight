#!/usr/bin/env python3
"""Lot 8 de docs/plan-storage-etendu.md : les cinq coffres annexes entrent dans `storage`.

🔴 IRRÉVERSIBLE EN PRODUCTION (hors restauration des tables *_ancien).

Prérequis, à tenir AVANT et APRÈS la fusion :
  - char, map et le site web ARRÊTÉS (l'outil refuse s'il voit une autre
    connexion à la base) ;
  - au redémarrage, un char-server bâti avec MAX_STORAGE >= 3 600 (lot 4 ou
    suivant) et `Max` >= le plus gros coffre fusionné dans la conf de prod.
    Un binaire plus ancien lirait 600 lignes au plus et EFFACERAIT le reste à
    la première sauvegarde : après la fusion, plus de retour en arrière du code.

Ce que fait `--appliquer`, dans l'ordre :
  1. Contrôles : moteur InnoDB pour les six tables, aucune autre connexion,
     droits, base et hôte confirmés, capacité confirmée, aucun compte refusé.
  2. Sauvegarde : chaque table copiée en `<table>_ancien`. Une sauvegarde déjà
     là n'est acceptée que si elle est IDENTIQUE au contenu actuel (voir 5) ;
     sinon l'outil s'arrête (copie partielle, ou table d'une autre opération).
  3. Colonne `partition_id` sur `storage` (0 = coffre principal). Chaque ligne
     déplacée y garde le numéro de son ancien coffre : deux piles venues de
     coffres différents ne fusionnent pas, et le lot 5 bis en fera des partitions.
  4. Compte par compte, dans UNE transaction : copie des lignes annexes dans
     `storage`, effacement de leur table, et contrôle que les nombres concordent.
  5. Preuve : la « photo » des six coffres (toutes les lignes, sans `id`, triées,
     une ligne de `storage` lue sous le nom de la table de sa `partition_id`) ne
     change pas avec la fusion. Elle est comparée à celle des sauvegardes
     *_ancien avant de commencer et après avoir fini : identiques, rien n'a été
     perdu ni créé depuis la sauvegarde, même après une interruption et une
     relance.

Sans `--appliquer`, rien n'est écrit : l'outil dit ce qu'il ferait.

Connexion : celle de tools/storage_bench.py (DB_* ou conf/import/inter_conf.txt).

Exemples :
  python tools/storage_merge.py --base rathena-test --hote moonlight-destiny.fr
  python tools/storage_merge.py --base rathena-test --hote moonlight-destiny.fr --capacite 3600 --appliquer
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
ALL_TABLES = [MAIN_TABLE] + list(ANNEX_TABLES.values())
PARTITION_COLUMN = "partition_id"
BACKUP_SUFFIX = "_ancien"
REQUIRED_PRIVILEGES = {"SELECT", "INSERT", "DELETE", "CREATE", "ALTER"}


def local_capacity():
    """`Max` du coffre principal (ID 0) dans la conf LOCALE, borné par le MAX_STORAGE local."""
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


def engines(cur):
    cur.execute("SELECT TABLE_NAME, ENGINE FROM information_schema.TABLES WHERE TABLE_SCHEMA=DATABASE()")
    return {name: engine for name, engine in cur.fetchall()}


def other_connections(cur, database):
    """Les autres sessions ouvertes sur cette base (serveurs, site, client SQL)."""
    cur.execute("SELECT ID, USER, HOST, COMMAND FROM information_schema.PROCESSLIST "
                "WHERE DB=%s AND ID <> CONNECTION_ID()", (database,))
    return cur.fetchall()


def sees_all_connections(cur):
    """Vrai si l'utilisateur voit les connexions des autres (droit global PROCESS).

    Sans lui, information_schema.PROCESSLIST ne montre que les siennes, et
    « aucune autre connexion » ne prouve rien.
    """
    cur.execute("SHOW GRANTS FOR CURRENT_USER()")
    for (line,) in cur.fetchall():
        text = line.upper().replace("`", "")
        if " ON *.* " not in text:
            continue
        privs = text.split(" ON ", 1)[0]
        if "ALL PRIVILEGES" in privs or "PROCESS" in privs:
            return True
    return False


def missing_privileges(cur, database):
    """Les droits que la fusion demande et que SHOW GRANTS ne montre pas sur cette base.

    Lecture au mieux : un droit venu d'un rôle ou accordé table par table n'y
    paraît pas. Un manque annoncé à tort fait seulement refuser : jamais l'inverse.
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


def item_columns(cur):
    """Les colonnes d'un objet de coffre, communes aux six tables : tout sauf `id`."""
    # `favorite` (lot 5, F1) n'existe que dans `storage` : une ligne déplacée y
    # prend 0, sa valeur par défaut.
    cols = [c for c in bench.columns_of(cur, MAIN_TABLE) if c not in ("id", PARTITION_COLUMN, "favorite")]
    for table in ANNEX_TABLES.values():
        other = [c for c in bench.columns_of(cur, table) if c != "id"]
        if other != cols:
            sys.exit("Colonnes différentes entre %s et %s : fusion impossible sans les aligner." % (MAIN_TABLE, table))
    return cols


def counts_by_account(cur, table):
    cur.execute("SELECT `account_id`, COUNT(*) FROM `%s` GROUP BY `account_id`" % table)
    return {int(aid): int(n) for aid, n in cur.fetchall()}


def photo(cur, cols, suffix=""):
    """La photo des six coffres (tables vivantes, ou sauvegardes avec suffix="_ancien").

    Toutes les lignes, sans `id`, triées. Une ligne de `storage` qui porte une
    `partition_id` se lit sous le nom de la table annexe d'où elle vient : la
    photo ne change donc pas quand une ligne passe d'une annexe à `storage`.
    """
    lines = []
    main = MAIN_TABLE + suffix
    # R5 : `favorite` est photographiée aussi. Une ligne d'annexe, qui n'a pas la
    # colonne, se lit avec 0 : la valeur qu'elle prend en rejoignant `storage`.
    main_cols = bench.columns_of(cur, main)
    with_favorite = "favorite" in main_cols
    select = ", ".join("`%s`" % c for c in cols + (["favorite"] if with_favorite else []))
    annex_select = ", ".join("`%s`" % c for c in cols) + (", 0" if with_favorite else "")
    if PARTITION_COLUMN in main_cols:
        cur.execute("SELECT `%s`, %s FROM `%s`" % (PARTITION_COLUMN, select, main))
        for row in cur.fetchall():
            table = MAIN_TABLE if not row[0] else ANNEX_TABLES.get(int(row[0]), "partition%d" % row[0])
            lines.append(table + "\t" + "\t".join(str(v) for v in row[1:]))
    else:
        cur.execute("SELECT %s FROM `%s`" % (select, main))
        lines.extend(MAIN_TABLE + "\t" + "\t".join(str(v) for v in row) for row in cur.fetchall())
    for table in ANNEX_TABLES.values():
        cur.execute("SELECT %s FROM `%s`" % (annex_select, table + suffix))
        lines.extend(table + "\t" + "\t".join(str(v) for v in row) for row in cur.fetchall())
    lines.sort()
    return lines


def write_lines(path, lines):
    if path.exists():
        sys.exit("%s existe déjà : une preuve ne s'écrase pas. Choisir un autre --preuves." % path)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for line in lines:
            f.write(line + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--base", required=True, help="nom de la base visée, à recopier")
    parser.add_argument("--hote", required=True, help="hôte du serveur MariaDB visé, à recopier")
    parser.add_argument("--capacite", type=int,
                        help="Max du coffre principal EN PRODUCTION (obligatoire avec --appliquer)")
    parser.add_argument("--appliquer", action="store_true", help="faire la fusion (sinon : seulement dire ce qui serait fait)")
    parser.add_argument("--serveurs-arretes", action="store_true",
                        help="confirme que char, map et site web sont arrêtés, quand l'outil ne peut pas le voir")
    parser.add_argument("--preuves", default=None, help="dossier des preuves (défaut : preuves_fusion_<date>)")
    args = parser.parse_args()

    settings = bench.db_settings()
    target = settings["database"]
    print("Connexion : %s@%s:%d, base %s." % (settings["user"], settings["host"], settings["port"], target))
    if args.base != target or args.hote != settings["host"]:
        sys.exit("La connexion vise %s sur %s, pas %s sur %s. Rien n'est fait."
                 % (target, settings["host"], args.base, args.hote))

    capacity = local_capacity()
    if args.appliquer:
        if args.capacite is None:
            sys.exit("--capacite est obligatoire avec --appliquer : le Max du coffre principal en production.")
        if args.capacite != capacity:
            sys.exit("--capacite %d ne correspond pas à la conf locale (%d, conf/import/inter_server.yml et "
                     "MAX_STORAGE). Lancer l'outil depuis la branche qui sera déployée." % (args.capacite, capacity))

    conn = bench.connect()
    conn.autocommit(False)
    try:
        with conn.cursor() as cur:
            # ── Contrôles ────────────────────────────────────────────────────
            problems = []
            for table in ALL_TABLES:
                if not table_exists(cur, table):
                    sys.exit("Table absente : %s" % table)
            cols = item_columns(cur)
            found = engines(cur)
            for table in ALL_TABLES:
                if str(found.get(table, "")).lower() != "innodb":
                    problems.append("%s est en %s, pas en InnoDB : pas de transaction, une coupure dupliquerait "
                                    "des objets." % (table, found.get(table)))
            missing = missing_privileges(cur, target)
            if missing:
                problems.append("droits absents pour %s : %s (lancer avec un compte d'administration, "
                                "DB_USER / DB_PASSWORD)." % (settings["user"], ", ".join(sorted(missing))))
            others = other_connections(cur, target)
            if others:
                problems.append("%d autre(s) connexion(s) à la base (serveurs, site web ?) : %s"
                                % (len(others), "; ".join("%s@%s" % (u, h) for _, u, h, _ in others[:5])))
            elif not sees_all_connections(cur) and not args.serveurs_arretes:
                problems.append("%s n'a pas le droit PROCESS : les connexions des serveurs sont invisibles. "
                                "Lancer avec un compte d'administration, ou confirmer --serveurs-arretes "
                                "(char, map et site web arrêtés)." % settings["user"])
            backups = [t + BACKUP_SUFFIX for t in ALL_TABLES if table_exists(cur, t + BACKUP_SUFFIX)]
            if backups:
                print("Sauvegardes déjà présentes (elles seront vérifiées) : %s." % ", ".join(backups))

            main_counts = counts_by_account(cur, MAIN_TABLE)
            annex_counts = {s: counts_by_account(cur, t) for s, t in ANNEX_TABLES.items()}
            accounts = sorted({aid for counts in annex_counts.values() for aid in counts})
            refused, planned = [], []
            for aid in accounts:
                total = main_counts.get(aid, 0) + sum(c.get(aid, 0) for c in annex_counts.values())
                (refused if total > capacity else planned).append((aid, total))
            empty_rows = 0
            for table in ALL_TABLES:
                cur.execute("SELECT COUNT(*) FROM `%s` WHERE `nameid`=0" % table)
                empty_rows += cur.fetchone()[0]

            moved_rows = sum(sum(c.values()) for c in annex_counts.values())
            print("Capacité du coffre (conf locale) : %d cases." % capacity)
            print("%d compte(s) ont des coffres annexes ; %d ligne(s) à déplacer." % (len(accounts), moved_rows))
            if planned:
                print("Plus gros coffre après fusion : compte %d, %d cases. La prod doit redémarrer avec Max >= %d."
                      % (max(planned, key=lambda p: p[1]) + (max(p[1] for p in planned),)))
            if empty_rows:
                print("Note : %d ligne(s) vides (nameid = 0) ; le serveur les efface à la première sauvegarde." % empty_rows)
            if refused:
                problems.append("%d compte(s) dépasseraient %d cases : leurs coffres annexes ne seraient plus "
                                "lus en jeu. Monter Max, ou les traiter à part, avant de fusionner." % (len(refused), capacity))
                for aid, total in refused:
                    print("  compte %d : %d cases" % (aid, total))
            for problem in problems:
                print("⚠ " + problem)

            if not args.appliquer:
                print("Essai à blanc : rien n'a été écrit.")
                return 0
            if problems:
                sys.exit("Rien n'est fait.")

            out = Path(args.preuves or "preuves_fusion_%s" % time.strftime("%Y%m%d_%H%M%S"))
            out.mkdir(parents=True, exist_ok=True)

            # ── Sauvegarde ───────────────────────────────────────────────────
            for table in ALL_TABLES:
                backup = table + BACKUP_SUFFIX
                if table_exists(cur, backup):
                    continue
                cur.execute("CREATE TABLE `%s` LIKE `%s`" % (backup, table))
                cur.execute("INSERT INTO `%s` SELECT * FROM `%s`" % (backup, table))
                conn.commit()
                print("Sauvegarde : %s." % backup)

            # La photo des sauvegardes est celle de référence : la base vivante
            # doit lui être identique AVANT de commencer (sinon une sauvegarde est
            # partielle, ou d'une autre opération, ou la base a bougé depuis).
            reference = photo(cur, cols, BACKUP_SUFFIX)
            write_lines(out / "fusion_reference_ancien.txt", reference)
            live = photo(cur, cols)
            conn.commit()
            if live != reference:
                write_lines(out / "fusion_avant_ecart.txt", live)
                sys.exit("La base ne correspond pas aux sauvegardes *_ancien (voir %s). Rien n'est fusionné : "
                         "supprimer ou renommer les *_ancien incomplets, puis relancer." % out)
            print("Sauvegardes vérifiées : identiques à la base (%d lignes)." % len(reference))

            # ── Colonne (un ALTER TABLE valide de lui-même) ─────────────────
            if PARTITION_COLUMN not in bench.columns_of(cur, MAIN_TABLE):
                cur.execute("ALTER TABLE `%s` ADD COLUMN `%s` tinyint(3) unsigned NOT NULL DEFAULT 0"
                            % (MAIN_TABLE, PARTITION_COLUMN))
                conn.commit()
                print("Colonne %s ajoutée à %s." % (PARTITION_COLUMN, MAIN_TABLE))
            # La table des définitions (lot 5 ter) : le map-server ne démarre pas
            # sans elle, et y fait naître à la connexion la définition de chaque
            # ancien coffre (taille = son contenu).
            defs_sql = (REPO / "sql-files" / "upgrade_storage_partition_defs.sql").read_text(encoding="utf-8")
            create = defs_sql[defs_sql.index("CREATE TABLE"):].strip().rstrip(";")
            cur.execute(create)
            conn.commit()

            # ── Compte par compte ────────────────────────────────────────────
            select = ", ".join("`%s`" % c for c in cols)
            started = time.time()
            for rank, (aid, _total) in enumerate(planned, 1):
                for stor_id, table in ANNEX_TABLES.items():
                    expected = annex_counts[stor_id].get(aid, 0)
                    if not expected:
                        continue
                    inserted = cur.execute("INSERT INTO `%s` (%s, `%s`) SELECT %s, %%s FROM `%s` WHERE `account_id`=%%s"
                                           % (MAIN_TABLE, select, PARTITION_COLUMN, select, table), (stor_id, aid))
                    deleted = cur.execute("DELETE FROM `%s` WHERE `account_id`=%%s" % table, (aid,))
                    if inserted != deleted or inserted != expected:
                        conn.rollback()
                        sys.exit("Compte %d, %s : %d copiée(s), %d effacée(s), %d attendue(s). Compte annulé, "
                                 "fusion arrêtée (les comptes précédents sont faits et se reprennent à la relance)."
                                 % (aid, table, inserted, deleted, expected))
                conn.commit()
                if rank % 100 == 0:
                    print("  %d / %d comptes (%.0f s)" % (rank, len(planned), time.time() - started))
            print("%d compte(s) fusionné(s)." % len(planned))

            # ── Preuve ───────────────────────────────────────────────────────
            after = photo(cur, cols)
            conn.commit()
            write_lines(out / "fusion_apres.txt", after)
    except Exception:
        conn.rollback()
        raise
    finally:
        conn.close()

    if after == reference:
        print("PREUVE : la base fusionnée est identique aux sauvegardes *_ancien (%d lignes). Fichiers dans %s."
              % (len(after), out))
        print("Avant de redémarrer : char-server avec MAX_STORAGE >= 3600 et Max >= le plus gros coffre ci-dessus.")
        return 0
    print("ÉCART entre fusion_reference_ancien.txt et fusion_apres.txt (dans %s) : comparer avec "
          "`python tools/storage_bench.py compare`. Restaurer depuis les *_ancien si besoin." % out)
    return 1


if __name__ == "__main__":
    sys.exit(main())
