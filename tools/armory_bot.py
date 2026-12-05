#!/usr/bin/env python3
"""Robot d'essai de l'armurerie (lot 1 de docs/armurerie/plan.md, dépôt moonclient).

Il se connecte au serveur d'ESSAI local comme un client (connexion, choix du
personnage, entrée en carte, poignée de main), tape la commande du staff
`@armory` dans le chat et lit ce que le serveur répond. Aucune fenêtre, aucun
client de jeu : c'est ce qui éprouve le lot sans le joueur.

  prepare   crée dans la base d'essai trois comptes de jeu et leurs
            personnages : deux du même compte Moonlight, un d'un autre. Leur
            sac reçoit les pièces du scénario.
  lot1      joue le scénario du lot 1 et vérifie chaque verdict, le sac et
            la table. Code de sortie 1 au moindre écart.
  clean     retire comptes, personnages, sacs et lignes d'armurerie d'essai.

🔴 GARDE-FOU : le robot ÉCRIT dans la base. Il refuse toute base dont le nom ne
porte pas « test », et ne parle qu'à un serveur de jeu sur 127.0.0.1.

Le mot de passe des comptes d'essai est tiré au hasard à chaque `prepare`,
écrit en base sous sa forme hachée et gardé dans un fichier ignoré de git
(tools/.armory_bot_secret) pour `lot1`. Il ne sert à rien d'autre.

La table des longueurs de paquets est celle que moonclient génère depuis ce
serveur (libs/proto/generated/ro/proto/packet_lengths.cpp) : ARMORY_BOT_LENGTHS
donne un autre chemin.
"""

import argparse
import hashlib
import os
import re
import secrets
import socket
import struct
import sys
import time
from pathlib import Path

import pymysql

REPO = Path(__file__).resolve().parent.parent
SECRET_FILE = Path(__file__).resolve().parent / ".armory_bot_secret"
LENGTHS_FILE = Path(os.environ.get(
    "ARMORY_BOT_LENGTHS", REPO.parent / "moonclient/libs/proto/generated/ro/proto/packet_lengths.cpp"))

GAME_HOST = "127.0.0.1"
LOGIN_PORT = 6900
CHAR_PORT = 6121

# clif_obfuscation.hpp : aucune clé après 2018-03-07, les opcodes passent en clair.
CRYPT_KEYS = (0, 0, 0)
MASK32 = 0xFFFFFFFF

# Deux comptes Moonlight hors de toute plage réelle.
USER_SHARED = 1999999001
USER_OTHER = 1999999002
ACCOUNTS = [
    # userid, compte Moonlight, personnage, force (elle fixe le poids porté)
    ("armtest1", USER_SHARED, "ArmTestA", 1),
    ("armtest2", USER_SHARED, "ArmTestB", 99),
    ("armtest3", USER_OTHER, "ArmTestC", 99),
]
STAFF_GROUP = 99
START_MAP = "prontera"
START_X, START_Y = 156, 180

FILLER_ID, FILLER_COUNT = 1202, 400  # des Cutter, un par case, plus que le sac n'en tient

BOUND_ACCOUNT, BOUND_GUILD, BOUND_PARTY, BOUND_CHAR = 1, 2, 3, 4
EQP_HAND_R = 2
UID_BASE = 0x7A7A000000000000  # identifiants d'essai, hors de la plage char_id << 32

# Le sac d'ArmTestA. Chaque ligne : (étiquette, colonnes de `inventory`).
BAG = [
    ("sword", dict(nameid=1101, refine=7, card0=4001, card1=4002, option_id0=1, option_val0=5, option_parm0=0,
                   option_id1=2, option_val1=10, option_parm1=1, enchantgrade=2, favorite=1, identify=1, unique_id=0)),
    ("shirt", dict(nameid=2301, refine=4, identify=0, attribute=1, bound=BOUND_ACCOUNT, unique_id=UID_BASE + 2)),
    ("knife", dict(nameid=1201, refine=3, identify=1, equip=EQP_HAND_R, unique_id=UID_BASE + 3)),
    ("rental", dict(nameid=2101, identify=1, expire_time=int(time.time()) + 30 * 24 * 3600, unique_id=UID_BASE + 4)),
    ("guild", dict(nameid=2201, identify=1, bound=BOUND_GUILD, unique_id=UID_BASE + 5)),
    ("party", dict(nameid=2401, identify=1, bound=BOUND_PARTY, unique_id=UID_BASE + 6)),
    ("char", dict(nameid=2501, identify=1, bound=BOUND_CHAR, unique_id=UID_BASE + 7)),
    ("hood", dict(nameid=2501, identify=1, refine=1, unique_id=UID_BASE + 8)),
    ("potion", dict(nameid=501, amount=10, identify=1)),
    ("card", dict(nameid=4001, amount=1, identify=1)),
]


# ── Base ────────────────────────────────────────────────────────────────────

def db_settings():
    conf = {}
    for line in (REPO / "conf/import/inter_conf.txt").read_text(encoding="latin-1").splitlines():
        m = re.match(r"^\s*char_server_(ip|port|id|pw|db)\s*:\s*(.*?)\s*$", line)
        if m:
            conf[m.group(1)] = m.group(2)
    database = os.environ.get("DB_NAME", conf.get("db", ""))
    if "test" not in database.lower():
        sys.exit("Refusé : %r n'est pas une base d'essai." % database)
    return {
        "host": os.environ.get("DB_HOST", conf.get("ip", "localhost")),
        "port": int(os.environ.get("DB_PORT", conf.get("port", "3306"))),
        "user": os.environ.get("DB_USER", conf.get("id", "")),
        "password": os.environ.get("DB_PASSWORD", conf.get("pw", "")),
        "database": database,
    }


def db_connect():
    return pymysql.connect(charset="latin1", autocommit=True, **db_settings())


def test_ids(cur):
    """account_id et char_id des comptes d'essai, par userid."""
    cur.execute("SELECT `userid`, `account_id` FROM `login` WHERE `userid` IN %s", ([a[0] for a in ACCOUNTS],))
    accounts = dict(cur.fetchall())
    chars = {}
    if accounts:
        cur.execute("SELECT `account_id`, `char_id` FROM `char` WHERE `account_id` IN %s", (list(accounts.values()),))
        chars = dict(cur.fetchall())
    return accounts, chars


def cmd_clean(_args=None, quiet=False):
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    for char_id in chars.values():
        for table in ("inventory", "cart_inventory", "char_reg_num", "char_reg_str", "skill", "hotkey", "quest", "memo"):
            cur.execute("DELETE FROM `%s` WHERE `char_id` = %%s" % table, (char_id,))
        cur.execute("DELETE FROM `char` WHERE `char_id` = %s", (char_id,))
    for account_id in accounts.values():
        cur.execute("DELETE FROM `storage` WHERE `account_id` = %s", (account_id,))
        cur.execute("DELETE FROM `login` WHERE `account_id` = %s", (account_id,))
    for user_id in (USER_SHARED, USER_OTHER):
        cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s", (user_id,))
        cur.execute("DELETE FROM `armory_account` WHERE `user_id` = %s", (user_id,))
    if not quiet:
        print("Retiré : %d compte(s), %d personnage(s)." % (len(accounts), len(chars)))


def cmd_prepare(_args=None):
    cmd_clean(quiet=True)
    password = secrets.token_hex(8)
    SECRET_FILE.write_text(password, encoding="ascii")
    conn = db_connect()
    cur = conn.cursor()
    first_char = None
    for userid, user_id, name, strength in ACCOUNTS:
        cur.execute(
            "INSERT INTO `login` (`userid`, `user_pass`, `sex`, `email`, `group_id`, `user_id`) VALUES (%s, %s, 'M', 'a@a.com', %s, %s)",
            (userid, hashlib.md5(password.encode()).hexdigest(), STAFF_GROUP, user_id))
        account_id = cur.lastrowid
        cur.execute(
            "INSERT INTO `char` (`account_id`, `char_num`, `name`, `class`, `base_level`, `job_level`, `str`, `agi`, `vit`, `int`, `dex`, `luk`,"
            " `max_hp`, `hp`, `max_sp`, `sp`, `last_map`, `last_x`, `last_y`, `save_map`, `save_x`, `save_y`, `sex`)"
            " VALUES (%s, 0, %s, 0, 99, 10, %s, 1, 1, 1, 1, 1, 500, 500, 50, 50, %s, %s, %s, %s, %s, %s, 'M')",
            (account_id, name, strength, START_MAP, START_X, START_Y, START_MAP, START_X, START_Y))
        first_char = first_char or cur.lastrowid
        print("%s : compte %d, personnage %d (%s), compte Moonlight %d" % (userid, account_id, cur.lastrowid, name, user_id))
    for _label, columns in BAG:
        row = dict(char_id=first_char, amount=1)
        row.update(columns)
        cur.execute("INSERT INTO `inventory` (%s) VALUES (%s)" % (
            ", ".join("`%s`" % c for c in row), ", ".join(["%s"] * len(row))), list(row.values()))
    print("Sac d'%s : %d objets." % (ACCOUNTS[0][2], len(BAG)))


# ── Fil ─────────────────────────────────────────────────────────────────────

def load_lengths():
    text = LENGTHS_FILE.read_text(encoding="utf-8")
    lengths = {int(op, 16): int(n) for op, n in re.findall(r"Entry\{0x([0-9a-fA-F]{4}),\s*(-?\d+)\}", text)}
    if len(lengths) < 500:
        sys.exit("Table des longueurs illisible : %s" % LENGTHS_FILE)
    return lengths


class Wire:
    """Une connexion et son découpage en paquets."""

    def __init__(self, port, lengths):
        self.sock = socket.create_connection((GAME_HOST, port), timeout=10)
        self.lengths = lengths
        self.buf = b""

    def send(self, data):
        self.sock.sendall(data)

    def fill(self, timeout):
        self.sock.settimeout(timeout)
        try:
            chunk = self.sock.recv(65536)
        except socket.timeout:
            return False
        if not chunk:
            raise ConnectionError("le serveur a fermé la connexion")
        self.buf += chunk
        return True

    def raw(self, count, timeout=10):
        while len(self.buf) < count:
            if not self.fill(timeout):
                raise TimeoutError("octets attendus : %d" % count)
        data, self.buf = self.buf[:count], self.buf[count:]
        return data

    def packet(self, timeout):
        """Le prochain paquet (opcode, octets), ou None si rien n'arrive à temps."""
        deadline = time.monotonic() + timeout
        while True:
            if len(self.buf) >= 2:
                opcode = struct.unpack_from("<H", self.buf)[0]
                if opcode not in self.lengths:
                    raise ValueError("opcode inconnu 0x%04x : la table des longueurs ne suit plus le serveur" % opcode)
                length = self.lengths[opcode]
                if length == -1:
                    length = struct.unpack_from("<H", self.buf, 2)[0] if len(self.buf) >= 4 else None
                if length is not None and len(self.buf) >= length:
                    data, self.buf = self.buf[:length], self.buf[length:]
                    return opcode, data
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not self.fill(remaining):
                return None

    def close(self):
        try:
            self.sock.close()
        except OSError:
            pass


class Player:
    """Un personnage en jeu, qui tape des commandes et lit le chat."""

    def __init__(self, userid, name, password, lengths):
        self.userid, self.name = userid, name
        self.lines = []
        self.status = {}  # type de statut -> dernière valeur reçue
        # Connexion.
        wire = Wire(LOGIN_PORT, lengths)
        wire.send(struct.pack("<HI24s24sB", 0x0064, 20250716, userid.encode(), password.encode(), 0))
        opcode, data = wire.packet(10) or (None, b"")
        if opcode != 0x0AC4:
            raise ConnectionError("%s : connexion refusée (0x%04x)" % (userid, opcode or 0))
        login_id1, self.account_id, login_id2 = struct.unpack_from("<III", data, 4)
        sex = data[46]
        wire.close()
        # Choix du personnage.
        wire = Wire(CHAR_PORT, lengths)
        wire.send(struct.pack("<HIIIHB", 0x0065, self.account_id, login_id1, login_id2, 0, sex))
        wire.raw(4)
        while wire.packet(1.0) is not None:
            pass
        wire.send(struct.pack("<HB", 0x0066, 0))
        while True:
            got = wire.packet(10)
            if got is None:
                raise TimeoutError("%s : le char-server ne donne pas de carte" % userid)
            if got[0] == 0x0AC5:
                self.char_id = struct.unpack_from("<I", got[1], 2)[0]
                map_port = struct.unpack_from("<H", got[1], 26)[0]
                break
        wire.close()
        # Entrée en carte.
        k0, k1, k2 = CRYPT_KEYS
        self.wire = Wire(map_port, lengths)
        first = ((k0 * k1 + k2) & MASK32)
        self.key = ((first * k1 + k2) & MASK32)
        enter = struct.pack("<HIIII4sB", 0x0436 ^ ((first >> 16) & 0x7FFF), self.account_id, self.char_id, login_id1,
                            int(time.monotonic() * 1000) & MASK32, b"\0" * 4, sex)
        self.wire.send(enter)
        entered = False
        deadline = time.monotonic() + 20
        while not entered and time.monotonic() < deadline:
            got = self.wire.packet(1.0)
            if got is None:
                continue
            if got[0] == 0x0081:
                raise ConnectionError("%s : refusé par le map-server (%d)" % (userid, got[1][2]))
            self.note(got)
            entered = got[0] in (0x02EB, 0x0A18, 0x0073)
        if not entered:
            raise TimeoutError("%s : pas d'entrée en carte" % userid)
        self.send(0x007D)
        # La poignée de main, sans laquelle le serveur coupe au bout de 15 s. Le
        # serveur ignore tout paquet d'un personnage qu'il n'a pas encore posé
        # sur la carte : elle part après, et se vérifie.
        self.drain(1.0)
        body = struct.pack("<36si16sB", ("armory-bot-" + userid).encode().ljust(36, b"0"), -1, b"armory-bot", 0)
        self.send(0x0F39, struct.pack("<H", 4 + len(body)) + body)
        self.drain(1.0)
        if any("sans poignee de main" in line for line in self.command("@client " + name)):
            raise ConnectionError("%s : poignée de main refusée" % userid)

    def send(self, opcode, payload=b""):
        k0, k1, k2 = CRYPT_KEYS
        self.wire.send(struct.pack("<H", opcode ^ ((self.key >> 16) & 0x7FFF)) + payload)
        self.key = (self.key * k1 + k2) & MASK32

    def note(self, got):
        """Retient ce qu'un paquet apprend : une ligne de chat, un statut."""
        opcode, data = got
        if opcode == 0x008E:
            self.lines.append(data[4:].split(b"\0")[0].decode("latin-1"))
            return True
        if opcode == 0x00B0:
            kind, value = struct.unpack_from("<Hi", data, 2)
            self.status[kind] = value
        return False

    def drain(self, quiet_s):
        """Lit jusqu'à `quiet_s` secondes de silence."""
        while True:
            got = self.wire.packet(quiet_s)
            if got is None:
                return
            self.note(got)

    def command(self, text, until=None, timeout=10):
        """Tape `text` et rend les lignes reçues. `until` : le début de la ligne qui clôt la réponse."""
        self.lines = []
        message = ("%s : %s" % (self.name, text)).encode("latin-1") + b"\0"
        self.send(0x00F3, struct.pack("<H", 4 + len(message)) + message)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            got = self.wire.packet(0.5)
            if got is None:
                if until is None:
                    break
                continue
            if self.note(got) and until is not None and self.lines[-1].startswith(until):
                break
        else:
            raise TimeoutError("%s : pas de réponse à %r (%r)" % (self.name, text, self.lines))
        return list(self.lines)

    def armory(self, action):
        """`@armory <action>` : la ligne de verdict, et celles d'avant."""
        lines = self.command("@armory " + action, until="armory %s :" % action.split()[0])
        return lines[-1], lines[:-1]

    def cut(self):
        """Coupe la connexion sans prévenir, comme un client qui plante."""
        self.wire.close()


# ── Scénario ────────────────────────────────────────────────────────────────

class Check:
    def __init__(self):
        self.failed = 0
        self.count = 0

    def __call__(self, ok, label, detail=""):
        self.count += 1
        if not ok:
            self.failed += 1
        print("%s %s%s" % ("ok  " if ok else "ÉCHEC", label, (" — " + str(detail)) if detail and not ok else ""))
        return ok


def verdict(line):
    """« armory put : BOUND (place 4) » → BOUND."""
    return line.split(" : ", 1)[1].split()[0] if " : " in line else line


def bag_lines(player):
    """Le sac d'équipement : {place: champs}, et {place: verdict d'entrée}."""
    _, lines = player.armory("bag")
    fields, verdicts = {}, {}
    for line in lines:
        m = re.match(r"^\[(\d+)\] (.*) e(\d+) : (\w+)$", line)
        if m:
            fields[int(m.group(1))] = m.group(2)
            verdicts[int(m.group(1))] = m.group(4)
    return fields, verdicts


def find(fields, prefix):
    """La place du sac dont les champs commencent par `prefix`."""
    places = [i for i, f in fields.items() if f.startswith(prefix)]
    if len(places) != 1:
        raise AssertionError("%r : %d place(s) dans %r" % (prefix, len(places), fields))
    return places[0]


def piece_fields(line):
    """« ... #3 rangee <champs> par a/c chez a/c » → (numéro, état, champs, par, chez)."""
    m = re.search(r"#(\d+) (rangee|sortie) (.*) par (\d+/\d+) chez (\d+/\d+)$", line)
    if not m:
        raise AssertionError("ligne de pièce illisible : %r" % line)
    return int(m.group(1)), m.group(2), m.group(3), m.group(4), m.group(5)


def rows(cur, user_id):
    cur.execute("SELECT `piece_no`, `state`, `nameid`, `unique_id`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s ORDER BY `piece_no`", (user_id,))
    return list(cur.fetchall())


def places_of(cur, unique_id, char_ids):
    """Où cet exemplaire existe : sacs des personnages d'essai et armurerie rangée."""
    found = []
    cur.execute("SELECT `char_id` FROM `inventory` WHERE `unique_id` = %s AND `char_id` IN %s", (unique_id, char_ids))
    found += ["sac %d" % r[0] for r in cur.fetchall()]
    cur.execute("SELECT `user_id`, `piece_no` FROM `armory_piece` WHERE `unique_id` = %s AND `state` = 0", (unique_id,))
    found += ["armurerie %d #%d" % r for r in cur.fetchall()]
    return found


def cmd_lot1(_args=None):
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    char_ids = list(chars.values())
    check = Check()

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    before, verdicts = bag_lines(a)
    sword, shirt, knife = find(before, "1101 +7"), find(before, "2301 +4"), find(before, "1201 +3")
    hood = find(before, "2501 +1")
    check(len(before) == 8, "le sac porte ses 8 équipements", before)
    # item_check n'est pas actif ici : la connexion ne pose pas l'identifiant
    # manquant, et c'est donc le dépôt qui doit le faire (D4).
    check(before[sword].endswith(" u0"), "l'épée n'a pas d'unique_id avant son dépôt", before[sword])

    print("\n— Sans le verrou —")
    line, _ = a.armory("put %d" % sword)
    check(verdict(line) == "NOT_OPEN", "déposer sans ouvrir : NOT_OPEN", line)
    line, _ = a.armory("take 1")
    check(verdict(line) == "NOT_OPEN", "retirer sans ouvrir : NOT_OPEN", line)

    print("\n— Les refus de D5, et ce qui n'est pas un équipement —")
    line, _ = a.armory("open")
    check(verdict(line) == "OK", "ouvrir : OK", line)
    for prefix, want in (("2101 ", "RENTAL"), ("2201 ", "BOUND"), ("2401 ", "BOUND"), ("2501 +0", "BOUND")):
        place = find(before, prefix)
        line, _ = a.armory("put %d" % place)
        check(verdict(line) == want, "objet %s : %s" % (prefix.strip(), want), line)
    a.command("@item 501 1")
    for place in range(0, 12):
        if place not in before:
            line, _ = a.armory("put %d" % place)
            check(verdict(line) in ("NOT_EQUIPMENT", "FAIL"), "place %d (ni arme ni armure, ou vide) : refus" % place, line)
    line, _ = a.armory("put 9999")
    check(verdict(line) == "FAIL", "place hors du sac : FAIL", line)
    after, _ = bag_lines(a)
    check(after == before, "le sac n'a pas bougé après les refus", (before, after))
    check(rows(cur, USER_SHARED) == [], "la table n'a pas bougé après les refus", rows(cur, USER_SHARED))

    print("\n— Dépôt —")
    stored = {}
    expected = {}  # les champs de chaque pièce, tels que l'armurerie les a reçus
    for label, place in (("sword", sword), ("shirt", shirt), ("knife", knife)):
        line, _ = a.armory("put %d" % place)
        ok = check(verdict(line) == "OK", "déposer %s : OK" % label, line)
        if ok:
            number, state, fields, by, holder = piece_fields(line)
            stored[label] = number
            expected[label] = fields
            same = fields == before[place]
            if before[place].endswith(" u0"):
                same = fields.rsplit(" u", 1)[0] == before[place].rsplit(" u", 1)[0]
                check(not fields.endswith(" u0"), "%s : un unique_id lui a été posé au dépôt" % label, line)
            check(state == "rangee" and same and holder == "0/0" and by == "%d/%d" % (a.account_id, a.char_id),
                  "%s : la ligne porte la pièce champ pour champ, et qui l'a rangée" % label, (line, before[place]))
    check(sorted(stored.values()) == [1, 2, 3], "numéros locaux 1, 2, 3", stored)
    after, _ = bag_lines(a)
    check(sorted(after) == sorted(p for p in before if p not in (sword, shirt, knife)), "les trois pièces ont quitté le sac", after)
    line, listed = a.armory("list")
    check(len(listed) == 3 and "3 piece(s)" in line, "la liste rend 3 pièces", line)
    time.sleep(2.0)  # le sac part en base par le char-server
    uid = {label: int(piece_fields(l)[2].rsplit(" u", 1)[1]) for label, l in zip(("sword", "shirt", "knife"), listed)}
    for label, unique_id in uid.items():
        where = places_of(cur, unique_id, char_ids)
        check(len(where) == 1 and where[0].startswith("armurerie"), "%s : un seul exemplaire en base, à l'armurerie" % label, where)

    print("\n— Doublon (D4) —")
    hood_uid = int(before[hood].rsplit(" u", 1)[1])
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `nameid`, `unique_id`) VALUES (%s, 900, 2501, %s)", (USER_SHARED, hood_uid))
    line, _ = a.armory("put %d" % hood)
    check(verdict(line) == "DUPLICATE", "second dépôt du même unique_id : DUPLICATE", line)
    after2, _ = bag_lines(a)
    check(after2 == after, "le sac garde la pièce refusée", after2)
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = 900", (USER_SHARED,))

    print("\n— Plafond (D8) —")
    a.command("@setbattleflag armory_max_pieces 3")
    line, _ = a.armory("put %d" % hood)
    check(verdict(line) == "FULL", "au plafond : FULL", line)
    check(len(rows(cur, USER_SHARED)) == 3, "la table tient toujours 3 lignes", rows(cur, USER_SHARED))
    a.command("@setbattleflag armory_max_pieces 3000")

    print("\n— Retrait : la pièce revient identique —")
    line, _ = a.armory("take 999")
    check(verdict(line) == "NO_PIECE", "numéro inconnu : NO_PIECE", line)
    line, _ = a.armory("take %d" % stored["sword"])
    check(verdict(line) == "OK", "retirer l'épée : OK", line)
    now, _ = bag_lines(a)
    back = [f for p, f in now.items() if f.startswith("1101 +7")]
    check(back == [expected["sword"]], "l'épée est revenue identique, champ pour champ", (back, expected["sword"]))
    check([r[0] for r in rows(cur, USER_SHARED)] == [2, 3], "hors set : sa ligne a disparu", rows(cur, USER_SHARED))

    print("\n— Retrait d'une pièce d'un set : la ligne reste, la pièce la retrouve —")
    line, _ = a.armory("take %d keep" % stored["shirt"])
    check(verdict(line) == "OK", "retirer la chemise en gardant sa ligne : OK", line)
    kept = [r for r in rows(cur, USER_SHARED) if r[0] == stored["shirt"]]
    check(len(kept) == 1 and kept[0][1] == 1 and kept[0][4] == a.char_id, "la ligne est « sortie », tenue par ce personnage", kept)
    line, _ = a.armory("take %d" % stored["shirt"])
    check(verdict(line) == "PIECE_AWAY", "retirer une pièce sortie : PIECE_AWAY", line)
    now, _ = bag_lines(a)
    check([f for f in now.values() if f.startswith("2301 +4")] == [expected["shirt"]], "la chemise est au sac, identique", now)
    # Une réforme change l'objet d'une pièce sans changer son identité : la
    # ligne, qui garde l'ancien objet, doit quand même la reconnaître.
    cur.execute("UPDATE `armory_piece` SET `nameid` = 2302 WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, stored["shirt"]))
    line, _ = a.armory("put %d" % find(now, "2301 +4"))
    ok = check(verdict(line) == "OK", "la redéposer : OK", line)
    if ok:
        number, state, fields, _by, holder = piece_fields(line)
        check(number == stored["shirt"] and state == "rangee" and fields == expected["shirt"] and holder == "0/0",
              "elle retrouve son numéro, et la ligne reprend l'objet tel qu'il revient", line)
    check(len(rows(cur, USER_SHARED)) == 2, "aucune ligne en double", rows(cur, USER_SHARED))

    print("\n— Storage ouvert —")
    a.command("@storage")
    line, _ = a.armory("take %d" % stored["knife"])
    check(verdict(line) == "BUSY", "storage ouvert : BUSY", line)
    a.command("@storage")

    print("\n— Le verrou : deux comptes de jeu du même compte Moonlight —")
    b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    line, _ = b.armory("open")
    check(verdict(line) == "IN_USE", "second compte de jeu : IN_USE", line)
    line, _ = b.armory("take %d" % stored["knife"])
    check(verdict(line) == "NOT_OPEN", "et ses gestes sont refusés : NOT_OPEN", line)
    line, _ = c.armory("open")
    check(verdict(line) == "OK", "un autre compte Moonlight ouvre la sienne : OK", line)
    line, listed = c.armory("list")
    check(listed == [], "et n'y voit aucune pièce du premier", listed)
    line, _ = c.armory("take %d" % stored["knife"])
    check(verdict(line) == "NO_PIECE", "ni ne peut en retirer une par son numéro : NO_PIECE", line)
    a.armory("close")
    line, _ = b.armory("open")
    check(verdict(line) == "OK", "après la fermeture du premier : OK", line)
    line, _ = a.armory("open")
    check(verdict(line) == "IN_USE", "le premier est refusé à son tour : IN_USE", line)

    print("\n— D6 : la pièce circule entre comptes de jeu —")
    line, _ = b.armory("take %d" % stored["knife"])
    check(verdict(line) == "OK", "le second compte retire la dague du premier : OK", line)
    line, _ = b.armory("take %d" % stored["shirt"])
    check(verdict(line) == "OK", "et la chemise liée au compte : OK", line)
    b_bag, _ = bag_lines(b)
    check(sorted(b_bag.values()) == sorted([expected["knife"], expected["shirt"]]), "les deux pièces sont dans son sac, identiques", b_bag)
    check(rows(cur, USER_SHARED) == [], "l'armurerie est vide", rows(cur, USER_SHARED))

    print("\n— Déconnexion brutale du porteur —")
    line, _ = b.armory("put %d" % find(b_bag, "1201 +3"))
    check(verdict(line) == "OK", "le second redépose la dague : OK", line)
    knife_no = piece_fields(line)[0]
    check(knife_no == 4, "hors set, elle reçoit un numéro neuf : aucun ne resert", line)
    time.sleep(2.0)
    b.cut()
    time.sleep(3.0)
    line, _ = a.armory("open")
    check(verdict(line) == "OK", "le verrou est rendu : le premier rouvre", line)

    print("\n— Sac plein : le refus ne touche à rien —")
    # Le poids porté n'est pas atteignable sur ce serveur (plafond de 4 millions) :
    # c'est le manque de place qui éprouve le refus après lecture de la ligne.
    a.command("@item %d %d" % (FILLER_ID, FILLER_COUNT), timeout=20)
    full, _ = bag_lines(a)
    line, _ = a.armory("take %d" % knife_no)
    check(verdict(line) == "INVENTORY_FULL", "sac plein : INVENTORY_FULL", line)
    check(bag_lines(a)[0] == full, "le sac n'a pas bougé", "")
    check([(r[0], r[1]) for r in rows(cur, USER_SHARED)] == [(knife_no, 0)], "la ligne est toujours « rangée »", rows(cur, USER_SHARED))

    print("\n— Un exemplaire, un seul endroit —")
    time.sleep(2.0)
    for label, unique_id in uid.items():
        where = places_of(cur, unique_id, char_ids)
        check(len(where) == 1, "%s : un seul exemplaire en base (%s)" % (label, ", ".join(where)), where)
    a.cut()
    c.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("prepare").set_defaults(func=cmd_prepare)
    sub.add_parser("lot1").set_defaults(func=cmd_lot1)
    sub.add_parser("clean").set_defaults(func=cmd_clean)
    args = parser.parse_args()
    sys.exit(args.func(args) or 0)


if __name__ == "__main__":
    main()
