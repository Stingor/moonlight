#!/usr/bin/env python3
"""Banc de l'armurerie (lot 4 de docs/armurerie/plan.md, dépôt moonclient).

Contre le serveur d'ESSAI local et la base d'essai, à l'image de
tools/storage_bench.py pour le coffre :

  run    remplit une armurerie de N pièces rangées, puis un personnage d'essai
         joue par paquets : la liste, « ranger l'équipement non porté » par
         lots, un set plein (composer, prendre, ranger, prendre et porter,
         ranger), des retraits et des dépôts un à un, renommer, ôter,
         supprimer. Il mesure le temps de chaque geste jusqu'à son verdict :
         le map-server n'a qu'un fil, ce temps est celui pendant lequel il ne
         sert personne.

         Puis il vérifie, en base :
           - qu'aucun `unique_id` du banc n'existe à deux endroits (sac, cart,
             storage, storage de guilde, courrier, enchères, armurerie) ;
           - que le compte des pièces est celui attendu, et qu'aucune n'a
             disparu ;
           - que chaque mouvement joué a sa ligne dans `armory_log`, avec le
             compte Moonlight, le compte de jeu et le personnage.
         Code de sortie 1 au moindre écart.

  clean  retire les comptes d'essai et tout ce que le banc a écrit.

Le banc s'appuie sur tools/armory_bot.py : ses comptes d'essai, sa liaison au
serveur, ses garde-fous (base dont le nom porte « test », serveur de jeu sur
127.0.0.1). `--sans-journal` saute la vérification du journal : pour mesurer un
serveur qui n'a pas encore la table.

Un geste est fait d'écritures synchrones, et leur prix est celui de la base, qui
varie du simple au sextuple d'un moment à l'autre : une passe seule ne compare
rien. `--passes N` joue N passes sur des comptes neufs et rend la médiane et
l'étendue de chaque geste, à côté du prix d'une écriture simple.

Exemples :
  python tools/armory_bench.py run
  python tools/armory_bench.py run --pieces 2900 --singles 10
  python tools/armory_bench.py run --passes 5    médiane et étendue de chaque geste
  python tools/armory_bench.py clean
"""

import argparse
import collections
import statistics
import struct
import sys
import time

import armory_bot as bot

USER = bot.USER_SHARED
PLAYER = bot.ACCOUNTS[1]  # ArmTestB : un marchand qui porte lourd et peut tout enfiler
BENCH_UID = bot.UID_BASE + 500000  # les exemplaires du banc : une plage à eux
UID_SPAN = 100000

# Le set plein : (place du set, objet). 13 des 14 places ; aucun costume de cape
# n'est portable sans condition dans la base d'objets.
SET_PIECES = [
    (0, 2218), (1, 1201), (2, 2501), (3, 2601), (4, 2301), (5, 2101), (6, 2401), (7, 2601), (8, 2220), (9, 2203),
    (bot.COSTUME + 0, 19505), (bot.COSTUME + 8, 19506), (bot.COSTUME + 9, 19504),
]
FILLER_ID = 1202  # ce que « ranger l'équipement non porté » ramasse en plus
FILLER_COUNT = 2 * bot.UNWORN_BATCH - len(SET_PIECES) + 5  # trois lots : 24, 24, 5
STORED_ITEMS = [1101, 1201, 2301, 2101, 2201, 2401, 2501]

# Où un exemplaire peut exister : (table, condition de plus).
PLACES = [("inventory", ""), ("cart_inventory", ""), ("storage", ""), ("storagealt1", ""), ("storagealt2", ""), ("storagealt3", ""),
          ("storagealt4", ""), ("storagecard", ""), ("guild_storage", ""), ("mail_attachments", ""), ("auction", ""),
          ("armory_piece", " AND `state` = 0")]


FORGED_NO = 4000000000  # le numéro d'une ligne remise à la main, hors de tout compteur


def seed(cur, count, account_id, char_id, costumes=0):
    """`count` pièces rangées, puis `costumes` costumes rangés (famille costume), et le sac du personnage : le set
    plein et de quoi faire trois lots."""
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s", (USER,))
    rows = []
    for n in range(1, count + costumes + 1):
        costume = n > count
        nameid = bot.LOOK_BATCH[n % len(bot.LOOK_BATCH)] if costume else STORED_ITEMS[n % len(STORED_ITEMS)]
        rows.append((USER, n, nameid, int(costume), n % 11, 4001 if n % 7 == 0 else 0, 1 + n % 3, n % 50, n % 2, n % 5,
                     BENCH_UID + n, account_id, char_id))
    cur.executemany(
        "INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `costume`, `refine`, `card0`, `option_id0`, `option_val0`,"
        " `option_parm0`, `enchantgrade`, `unique_id`, `stored_by_account`, `stored_by_char`, `identify`)"
        " VALUES (%s, %s, 0, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, 1)", rows)
    cur.execute("REPLACE INTO `armory_account` (`user_id`, `last_piece_no`) VALUES (%s, %s)", (USER, count + costumes))
    bag = {}
    uid = BENCH_UID + count + costumes
    for rank, nameid in enumerate([item for _slot, item in SET_PIECES] + [FILLER_ID] * FILLER_COUNT):
        uid += 1
        refine = rank % 8
        cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `refine`, `card0`, `unique_id`) VALUES (%s, %s, 1, 1, %s, %s, %s)",
                    (char_id, nameid, refine, 4002 if rank % 5 == 0 else 0, uid))
        bag[uid] = (nameid, refine)
    return bag


def where_is(cur, lo, hi):
    """{unique_id: [endroits]} pour la plage du banc, sur toutes les tables qui existent."""
    found = collections.defaultdict(list)
    for table, extra in PLACES:
        cur.execute("SHOW TABLES LIKE %s", (table,))
        if cur.fetchone() is None:
            continue
        cur.execute("SELECT `unique_id` FROM `%s` WHERE `unique_id` BETWEEN %%s AND %%s%s" % (table, extra), (lo, hi))
        for (unique_id,) in cur.fetchall():
            found[unique_id].append(table)
    return found


def cmd_clean(_args=None):
    cur = bot.db_connect().cursor()
    cur.execute("SHOW TABLES LIKE 'armory_log'")
    if cur.fetchone() is not None:
        cur.execute("DELETE FROM `armory_log` WHERE `user_id` IN (%s, %s)", (bot.USER_SHARED, bot.USER_OTHER))
    bot.cmd_clean()
    return 0


def run_pass(args):
    """Une passe : rend ses contrôles, ses mesures (geste, pièces, millisecondes) et le temps d'une requête simple."""
    bot.cmd_prepare()
    password = bot.SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = bot.load_lengths()
    cur = bot.db_connect().cursor()
    accounts, chars = bot.test_ids(cur)
    account_id = accounts[PLAYER[0]]
    char_id = chars[account_id]
    bag = seed(cur, args.pieces, account_id, char_id)
    total = args.pieces + len(bag)
    log_start = 0 if args.sans_journal else bot.log_last_id(cur)
    check = bot.Check()
    timings = []   # (geste, pièces, millisecondes)
    expected = []  # (action, piece_no ou 0, set_no ou 0) : une entrée par ligne de journal attendue

    started = time.monotonic()
    for _ in range(50):
        cur.execute("SELECT 1")
        cur.fetchall()
    sql_ms = (time.monotonic() - started) * 1000 / 50

    def write_ms():
        """Le temps médian d'une écriture simple, sur la ligne d'un compte d'essai : un geste est fait d'écritures, et c'est la base qui en fixe le prix."""
        cur.execute("REPLACE INTO `armory_account` (`user_id`, `last_piece_no`, `last_set_no`) VALUES (%s, 0, 0)", (bot.USER_OTHER,))
        times = []
        for _ in range(20):
            t0 = time.monotonic()
            cur.execute("UPDATE `armory_account` SET `last_set_no` = `last_set_no` + 1 WHERE `user_id` = %s", (bot.USER_OTHER,))
            times.append((time.monotonic() - t0) * 1000)
        cur.execute("DELETE FROM `armory_account` WHERE `user_id` = %s", (bot.USER_OTHER,))
        return statistics.median(times)

    writes = [write_ms()]

    p = bot.Player(PLAYER[0], PLAYER[2], password, lengths)
    p.send(0x0F24, struct.pack("<HI", 8, 0))
    p.drain(1.0)
    p.command("@setbattleflag armory_max_pieces %d" % (total + 10))

    def timed(label, pieces, pace, cmd, arg=0, tail=b""):
        time.sleep(pace)
        t0 = time.monotonic()
        v = p.set_cmd(cmd, arg, tail)
        ms = (time.monotonic() - t0) * 1000
        timings.append((label, pieces, ms))
        return v

    print("\n— La liste —")
    t0 = time.monotonic()
    v, start, entries, end, _frames = p.open_armory()
    timings.append(("ouvrir, %d pièces" % args.pieces, args.pieces, (time.monotonic() - t0) * 1000))
    check(v["result"] == "OK" and len(entries) == args.pieces == end, "ouvrir : %d pièces listées" % args.pieces, (v["result"], len(entries), end))

    print("\n— Ranger l'équipement non porté, par lots de %d —" % bot.UNWORN_BATCH)
    no_of = {}      # unique_id absent du fil : la pièce se reconnaît par (objet, raffinement, card), puis par son numéro
    by_item = collections.defaultdict(list)  # (nameid, refine) -> [piece_no]
    remaining, batch = len(bag), 0
    while remaining > 0 and batch < 10:
        batch += 1
        want = min(bot.UNWORN_BATCH, remaining)
        v = timed("lot de %d dépôts" % want, want, 1.1, bot.CMD_DEPOSIT_UNWORN)
        check(v["result"] == "OK" and v["count"] == want and len(v["pieces"]) == want and v["remaining"] == remaining - want,
              "lot %d : %d pièces rangées, %d restent" % (batch, want, remaining - want), (v["result"], v["count"], v["remaining"]))
        for e in v["pieces"]:
            by_item[(e["nameid"], e["refine"])].append(e["piece_no"])
            expected.append(("DEPOSIT", e["piece_no"], 0))
        expected.append(("DEPOSIT_UNWORN", 0, 0))
        remaining = v["remaining"]
        if v["count"] == 0:
            break
    check(remaining == 0 and batch == 3, "tout le sac est rangé en 3 lots", (remaining, batch))

    print("\n— Un set plein : %d places —" % len(SET_PIECES))
    v = timed("créer un set", 0, bot.SET_PACE_S, bot.CMD_SET_CREATE, bot.KIND_GENERAL, bot.set_name("Banc"))
    set_no = v["piece_no"]
    check(v["result"] == "OK" and set_no != 0, "créer le set", v["result"])
    expected.append(("SET_CREATE", 0, set_no))
    members = []
    for rank, (slot, nameid) in enumerate(SET_PIECES):
        piece_no = by_item[(nameid, rank % 8)].pop(0)
        members.append(piece_no)
        v = timed("poser une pièce", 1, bot.PACE_S, bot.CMD_SET_PLACE, set_no | slot << 16, struct.pack("<I", piece_no))
        check(v["result"] == "OK", "poser l'objet %d à la place %d" % (nameid, slot), v["result"])
        expected.append(("SET_PLACE", piece_no, set_no))
    count = len(members)

    def played(label, cmd, arg, per_piece, header, want_moved=count):
        v = timed(label, count, bot.SET_PACE_S, cmd, arg)
        check(v["result"] == "OK" and v["count"] == want_moved and v["remaining"] == 0, "%s : %d pièces" % (label, want_moved),
              (v["result"], v["count"], v["remaining"]))
        expected.extend((per_piece, piece_no, set_no) for piece_no in members)
        expected.append((header, 0, set_no))

    played("prendre le set", bot.CMD_SET_TAKE, set_no, "WITHDRAW", "SET_TAKE")
    played("ranger le set (pièces au sac)", bot.CMD_SET_STORE, set_no, "DEPOSIT", "SET_STORE")
    played("prendre et porter le set", bot.CMD_SET_WEAR, set_no | bot.SET_WEAR_STORE_REPLACED, "WITHDRAW", "SET_WEAR")
    worn = sum(1 for _place, state in bot.bag_state(p).items() if state[1] != 0)
    check(worn == count, "le personnage porte les %d pièces" % count, worn)
    played("ranger le set (pièces portées)", bot.CMD_SET_STORE, set_no, "DEPOSIT", "SET_STORE")

    print("\n— %d retraits et dépôts un à un —" % args.singles)
    singles = by_item[(FILLER_ID, len(SET_PIECES) % 8)][:1]
    for key in sorted(by_item):
        singles += [n for n in by_item[key] if n not in singles]
    singles = singles[:args.singles]
    for piece_no in singles:
        v = timed("retirer une pièce", 1, bot.PACE_S, bot.CMD_WITHDRAW, piece_no)
        check(v["result"] == "OK" and v["gone"] == [piece_no], "retirer la pièce %d : sa ligne part" % piece_no, (v["result"], v["gone"]))
        expected.append(("WITHDRAW", piece_no, 0))
    places = bot.unworn_places(bot.bag_state(p))
    check(len(places) == len(singles), "le sac porte les %d pièces retirées" % len(singles), places)
    for place in places:
        v = timed("déposer une pièce", 1, bot.PACE_S, bot.CMD_DEPOSIT, place + 2)
        check(v["result"] == "OK" and len(v["pieces"]) == 1, "déposer la place %d : numéro neuf %d" % (place, v["piece_no"]), v["result"])
        expected.append(("DEPOSIT", v["piece_no"], 0))

    print("\n— Renommer, ôter, supprimer —")
    v = timed("renommer le set", 0, bot.PACE_S, bot.CMD_SET_RENAME, set_no, bot.set_name("Banc bis"))
    check(v["result"] == "OK", "renommer", v["result"])
    expected.append(("SET_RENAME", 0, set_no))
    v = timed("ôter une pièce", 1, bot.PACE_S, bot.CMD_SET_CLEAR, set_no | SET_PIECES[0][0] << 16)
    check(v["result"] == "OK", "ôter la première place", v["result"])
    expected.append(("SET_CLEAR", members[0], set_no))
    v = timed("supprimer le set", 0, bot.SET_PACE_S, bot.CMD_SET_DELETE, set_no)
    check(v["result"] == "OK" and v["sets_gone"] == [set_no], "supprimer le set", v["result"])
    expected.append(("SET_DELETE", 0, set_no))

    print("\n— Le filet de l'ouverture : une ligne rangée dont le sac tient la pièce —")
    # Ce que laisse un arrêt du map-server entre l'écriture d'un dépôt et la
    # sauvegarde du sac. La pièce sort, puis sa ligne « rangée » est remise à
    # la main : l'ouverture doit la retirer, et la pièce rester unique.
    held_no = members[1]
    cur.execute("SELECT `unique_id`, `nameid`, `refine` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER, held_no))
    held_uid, held_nameid, held_refine = cur.fetchone()
    v = timed("retirer une pièce", 1, bot.PACE_S, bot.CMD_WITHDRAW, held_no)
    check(v["result"] == "OK" and v["gone"] == [held_no], "retirer la pièce %d" % held_no, (v["result"], v["gone"]))
    expected.append(("WITHDRAW", held_no, 0))
    p.send_armory(bot.CMD_CLOSE)
    p.drain(0.5)
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`) VALUES (%s, %s, 0, %s, 1, %s, %s)",
                (USER, FORGED_NO, held_nameid, held_refine, held_uid))
    time.sleep(5.2)
    v, _start, entries, _end, _frames = p.open_armory()
    cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` = %s AND `unique_id` = %s", (USER, held_uid))
    check(v["result"] == "OK" and len(entries) == total - 1 and FORGED_NO not in [e["piece_no"] for e in entries] and cur.fetchone()[0] == 0,
          "rouvrir : la ligne remise à la main est partie, la liste ne la montre pas", (v["result"], len(entries)))
    expected.append(("STORED_AND_HELD", FORGED_NO, 0))
    expected.append(("ROW_DROPPED", FORGED_NO, 0))
    places = bot.unworn_places(bot.bag_state(p))
    check(len(places) == 1, "le sac tient toujours la pièce", places)
    v = timed("déposer une pièce", 1, bot.PACE_S, bot.CMD_DEPOSIT, places[0] + 2)
    check(v["result"] == "OK", "elle se range de nouveau", v["result"])
    expected.append(("DEPOSIT", v["piece_no"], 0))
    p.send_armory(bot.CMD_CLOSE)
    p.command("@setbattleflag armory_max_pieces %d" % bot.DEFAULT_MAX_PIECES)
    p.drain(0.5)
    p.cut()
    time.sleep(3.0)  # le char-server écrit le sac à la déconnexion

    print("\n— Un exemplaire, un seul endroit ; le compte des pièces —")
    lo, hi = BENCH_UID, BENCH_UID + UID_SPAN
    found = where_is(cur, lo, hi)
    twice = {uid: places for uid, places in found.items() if len(places) != 1}
    check(twice == {}, "aucun unique_id du banc à deux endroits", dict(list(twice.items())[:5]))
    missing = [uid for uid in list(range(BENCH_UID + 1, BENCH_UID + args.pieces + 1)) + list(bag) if uid not in found]
    check(missing == [], "aucune pièce n'a disparu : %d exemplaires retrouvés" % len(found), missing[:5])
    cur.execute("SELECT COUNT(*), COALESCE(SUM(`state` = 0), 0) FROM `armory_piece` WHERE `user_id` = %s", (USER,))
    rows, stored = cur.fetchone()
    check(rows == stored == total, "l'armurerie tient %d pièces, toutes rangées (attendu %d)" % (rows, total), (rows, stored))
    cur.execute("SELECT COUNT(*) FROM `inventory` WHERE `char_id` = %s AND `unique_id` BETWEEN %s AND %s", (char_id, lo, hi))
    check(cur.fetchone()[0] == 0, "le sac ne garde aucune pièce du banc", "")
    cur.execute("SELECT COUNT(*) FROM `armory_set` WHERE `user_id` = %s", (USER,))
    sets_left = cur.fetchone()[0]
    cur.execute("SELECT COUNT(*) FROM `armory_set_slot` WHERE `user_id` = %s", (USER,))
    check(sets_left == 0 and cur.fetchone()[0] == 0, "aucun set, aucune place sans set", sets_left)

    if not args.sans_journal:
        print("\n— Le journal : une ligne par mouvement joué —")
        lines = bot.log_rows(cur, log_start, USER)
        got = collections.Counter((line["name"], line["piece_no"], line["set_no"]) for line in lines)
        want = collections.Counter(expected)
        lacking = list((want - got).elements())
        extra = list((got - want).elements())
        check(lacking == [], "chaque mouvement joué a sa ligne (%d attendues)" % len(expected), lacking[:8])
        check(extra == [], "aucune ligne que le banc n'a pas jouée (%d lues)" % len(lines), extra[:8])
        who = [line["id"] for line in lines if (line["user_id"], line["account_id"], line["char_id"], line["char_name"]) != (USER, account_id, char_id, PLAYER[2])]
        check(who == [], "chaque ligne porte le compte Moonlight, le compte de jeu, le personnage et son nom", who[:5])
        item_of = {}
        cur.execute("SELECT `piece_no`, `unique_id`, `nameid`, `refine` FROM `armory_piece` WHERE `user_id` = %s", (USER,))
        for piece_no, unique_id, nameid, refine in cur.fetchall():
            item_of[piece_no] = (unique_id, nameid, refine)
        wrong = [line["id"] for line in lines if line["name"] in ("DEPOSIT", "WITHDRAW", "SET_PLACE") and line["piece_no"] in item_of and
                 (line["unique_id"], line["nameid"], line["refine"]) != item_of[line["piece_no"]]]
        check(wrong == [], "chaque ligne de pièce porte son exemplaire : unique_id, objet, raffinement", wrong[:5])
        named = [line["id"] for line in lines if line["set_no"] == set_no and bytes(line["set_name"]) not in (b"Banc", b"Banc bis")]
        check(named == [], "chaque ligne de set porte le nom du set", named[:5])
        causes = [line["id"] for line in lines if line["name"] in ("DEPOSIT", "WITHDRAW") and line["set_no"] and line["cause"] not in
                  (bot.LOG["SET_TAKE"], bot.LOG["SET_WEAR"], bot.LOG["SET_STORE"])]
        check(causes == [], "une pièce déplacée par un set dit quel geste l'a déplacée", causes[:5])
        cur.execute("SELECT `data_length`, `index_length`, `table_rows` FROM `information_schema`.`tables` WHERE `table_schema` = DATABASE() AND `table_name` = 'armory_log'")
        data_length, index_length, table_rows = cur.fetchone()
        if table_rows:
            print("     mesure : %d lignes au journal pour ce banc ; la table pèse %d octets par ligne, index compris (%d lignes)"
                  % (len(lines), (data_length + index_length) // table_rows, table_rows))

    writes.append(write_ms())
    print("\n     mesure : une écriture simple coûte %.1f ms avant la passe, %.1f ms après ; une lecture, %.2f ms" % (writes[0], writes[1], sql_ms))
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return check, timings, sql_ms, writes


def cmd_run(args):
    """Joue `--passes` passes, chacune sur des comptes neufs, et rend la médiane et l'étendue de chaque geste."""
    groups = collections.OrderedDict()  # geste -> (pièces, [la moyenne du geste dans chaque passe])
    sql, writes, count, failed = [], [], 0, 0
    for rank in range(args.passes):
        if args.passes > 1:
            print("\n══ Passe %d sur %d ══" % (rank + 1, args.passes))
        check, timings, sql_ms, write_times = run_pass(args)
        count += check.count
        failed += check.failed
        sql.append(sql_ms)
        writes += write_times
        in_pass = collections.OrderedDict()
        for label, pieces, ms in timings:
            in_pass.setdefault(label, (pieces, []))[1].append(ms)
        for label, (pieces, times) in in_pass.items():
            groups.setdefault(label, (pieces, []))[1].append(sum(times) / len(times))
        # La passe en une ligne : une passe lente l'est pour tous ses gestes,
        # et sa lecture simple le dit.
        print("     passe %d, en ms : %s" % (rank + 1, " · ".join("%s %.0f" % (label, sum(times) / len(times)) for label, (_pieces, times) in in_pass.items())))

    # Un geste est fait d'écritures : leur prix, que la base fixe et qui varie
    # d'un moment à l'autre, se lit à côté des mesures.
    print("\n— Mesures : %d passe(s) ; depuis ce poste, une lecture simple %.2f ms en médiane, une écriture simple %.1f ms (de %.1f à %.1f) —"
          % (args.passes, statistics.median(sql), statistics.median(writes), min(writes), max(writes)))
    for label, (pieces, times) in groups.items():
        median = statistics.median(times)
        per = " (%.1f ms par pièce)" % (median / pieces) if pieces > 1 else ""
        if len(times) == 1:
            print("  %-34s %7.0f ms%s" % (label, median, per))
        else:
            print("  %-34s médiane %5.0f ms, de %.0f à %.0f (étendue %.0f)%s" % (label, median, min(times), max(times), max(times) - min(times), per))

    if args.passes > 1:
        print("\n%d contrôle(s) sur %d passes, %d échec(s)." % (count, args.passes, failed))
    return 1 if failed else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("run", help="remplir, jouer, vérifier, mesurer")
    run.add_argument("--pieces", type=int, default=2900, help="les pièces rangées avant de jouer")
    run.add_argument("--singles", type=int, default=10, help="les retraits et dépôts un à un")
    run.add_argument("--sans-journal", action="store_true", help="ne pas vérifier `armory_log` (serveur sans la table)")
    run.add_argument("--passes", type=int, default=1, help="le nombre de passes : au-delà d'une, chaque geste rend sa médiane et son étendue")
    run.set_defaults(func=cmd_run)
    sub.add_parser("clean").set_defaults(func=cmd_clean)
    args = parser.parse_args()
    sys.exit(args.func(args) or 0)


if __name__ == "__main__":
    main()
