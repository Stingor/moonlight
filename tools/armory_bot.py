#!/usr/bin/env python3
"""Robot d'essai de l'armurerie (lots 1 et 2 de docs/armurerie/plan.md, dépôt moonclient).

Il se connecte au serveur d'ESSAI local comme un client (connexion, choix du
personnage, entrée en carte, poignée de main), tape la commande du staff
`@armory` dans le chat ou émet les paquets de l'armurerie (CZ 0x0F7A), et lit
ce que le serveur répond. Aucune fenêtre, aucun client de jeu : c'est ce qui
éprouve un lot sans le joueur.

  prepare   crée dans la base d'essai trois comptes de jeu et leurs
            personnages : deux du même compte Moonlight, un d'un autre. Leur
            sac reçoit les pièces du scénario.
  lot1      joue le scénario du lot 1 et vérifie chaque verdict, le sac et
            la table. Code de sortie 1 au moindre écart.
  lot2      joue le scénario du protocole : une liste de 3 000 pièces en
            morceaux, les différences, les verdicts, les cibles forgées, la
            cadence. Code de sortie 1 au moindre écart.

Chaque scénario part d'un `prepare` neuf : il laisse les sacs et la table dans
l'état où il finit.
  clean     retire comptes, personnages, sacs et lignes d'armurerie d'essai.

🔴 GARDE-FOU : le robot ÉCRIT dans la base. Il refuse toute base dont le nom ne
porte pas « test », et ne parle qu'à un serveur de jeu sur 127.0.0.1.

Le mot de passe des comptes d'essai est tiré au hasard à chaque `prepare`,
écrit en base sous sa forme hachée et gardé dans un fichier ignoré de git
(tools/.armory_bot_secret) pour `lot1`. Il ne sert à rien d'autre.

La table des longueurs de paquets est celle que moonclient génère depuis ce
serveur (libs/proto/generated/ro/proto/packet_lengths.cpp) : ARMORY_BOT_LENGTHS
donne un autre chemin. Les paquets de l'armurerie n'en dépendent pas : leurs
longueurs sont ici (ARMORY_LENGTHS), pour que le robot marche avant que le
client ait régénéré sa table.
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
import zlib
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
JOB_NOVICE, JOB_MERCHANT = 0, 5
ACCOUNTS = [
    # userid, compte Moonlight, personnage, force (elle fixe le poids porté), métier
    ("armtest1", USER_SHARED, "ArmTestA", 1, JOB_NOVICE),
    # Marchand : c'est lui qui ouvre une boutique et passe en autotrade.
    ("armtest2", USER_SHARED, "ArmTestB", 99, JOB_MERCHANT),
    ("armtest3", USER_OTHER, "ArmTestC", 99, JOB_NOVICE),
]
SKILL_VENDING = 41
STAFF_GROUP = 99
START = ("prontera", 156, 180)
# Le marchand part d'une carte qui porte le drapeau `autotrade`.
MERCHANT_START = ("gonryun", 160, 120)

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
        for table in ("inventory", "cart_inventory", "char_reg_num", "char_reg_str", "skill", "hotkey", "quest", "memo", "sc_data"):
            cur.execute("DELETE FROM `%s` WHERE `char_id` = %%s" % table, (char_id,))
        cur.execute("DELETE FROM `vending_items` WHERE `vending_id` IN (SELECT `id` FROM `vendings` WHERE `char_id` = %s)", (char_id,))
        cur.execute("DELETE FROM `vendings` WHERE `char_id` = %s", (char_id,))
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
    char_ids = []
    for userid, user_id, name, strength, job in ACCOUNTS:
        cur.execute(
            "INSERT INTO `login` (`userid`, `user_pass`, `sex`, `email`, `group_id`, `user_id`) VALUES (%s, %s, 'M', 'a@a.com', %s, %s)",
            (userid, hashlib.md5(password.encode()).hexdigest(), STAFF_GROUP, user_id))
        account_id = cur.lastrowid
        cur.execute(
            "INSERT INTO `char` (`account_id`, `char_num`, `name`, `class`, `base_level`, `job_level`, `str`, `agi`, `vit`, `int`, `dex`, `luk`,"
            " `max_hp`, `hp`, `max_sp`, `sp`, `last_map`, `last_x`, `last_y`, `save_map`, `save_x`, `save_y`, `sex`)"
            " VALUES (%s, 0, %s, %s, 99, %s, %s, 1, 1, 1, 1, 1, 500, 500, 50, 50, %s, %s, %s, %s, %s, %s, 'M')",
            (account_id, name, job, 50 if job == JOB_MERCHANT else 10, strength) + 2 * (MERCHANT_START if job == JOB_MERCHANT else START))
        first_char = first_char or cur.lastrowid
        char_ids.append(cur.lastrowid)
        print("%s : compte %d, personnage %d (%s), compte Moonlight %d" % (userid, account_id, cur.lastrowid, name, user_id))
    for _label, columns in BAG:
        row = dict(char_id=first_char, amount=1)
        row.update(columns)
        cur.execute("INSERT INTO `inventory` (%s) VALUES (%s)" % (
            ", ".join("`%s`" % c for c in row), ", ".join(["%s"] * len(row))), list(row.values()))
    print("Sac d'%s : %d objets." % (ACCOUNTS[0][2], len(BAG)))
    # Ce que le marchand mettra en vente.
    cur.execute("INSERT INTO `cart_inventory` (`char_id`, `nameid`, `amount`, `identify`) VALUES (%s, 501, 5, 1)", (char_ids[1],))


# ── Fil ─────────────────────────────────────────────────────────────────────

# Les paquets de l'armurerie (packets_struct.hpp du serveur). Tous portent leur
# longueur : ils sont variables pour qui découpe le flux.
CZ_ARMORY_CMD = 0x0F7A
ZC_ARMORY_LIST_START, ZC_ARMORY_LIST, ZC_ARMORY_LIST_END = 0x0F7B, 0x0F7C, 0x0F7D
ZC_ARMORY_PIECE, ZC_ARMORY_PIECE_GONE, ZC_ARMORY_VERDICT = 0x0F7E, 0x0F7F, 0x0F80
ARMORY_LENGTHS = {opcode: -1 for opcode in range(CZ_ARMORY_CMD, ZC_ARMORY_VERDICT + 1)}
ZC_SERVER_RULES = 0x0F38
RULE_ARMORY = 38

CMD_OPEN, CMD_CLOSE, CMD_DEPOSIT, CMD_DEPOSIT_PIECE, CMD_WITHDRAW, CMD_DEPOSIT_UNWORN = range(6)
WHERE_STORED, WHERE_ON_ME, WHERE_AWAY = range(3)
ENTRY_WEARABLE = 0x01
UNWORN_BATCH = 24
MAX_FRAME = 32767

# e_armory_result, dans l'ordre du fil.
RESULTS = ["OK", "FAIL", "NO_ACCOUNT", "IN_USE", "NOT_OPEN", "BUSY", "NO_PERMISSION", "NOT_EQUIPMENT", "RENTAL", "BOUND",
           "EQUIP_SWITCH", "NOT_STORABLE", "FULL", "DUPLICATE", "NO_PIECE", "PIECE_AWAY", "INVENTORY_FULL", "OVERWEIGHT",
           "ITEM_GONE", "UNAVAILABLE", "TOO_FAST", "NOT_IN_BAG", "ALREADY_STORED"]

# L'entrée d'une pièce : piece_no, where, holder, flags, puis l'objet à la forme
# des listes d'équipement (EQUIPITEM_INFO, 68 octets à ce PACKETVER).
ENTRY = struct.Struct("<IBBB" "hIBII4IiHHB25sBBB")
ENTRY_SIZE = 75
assert ENTRY.size == ENTRY_SIZE


def parse_entry(data, offset=0):
    (piece_no, where, holder, flags, index, nameid, _type, location, wear, c0, c1, c2, c3, _expire, _bind, _sprite,
     _option_count, options, refine, grade, item_flags) = ENTRY.unpack_from(data, offset)
    return dict(piece_no=piece_no, where=where, holder=holder, flags=flags, index=index, nameid=nameid, location=location,
                wear=wear, cards=(c0, c1, c2, c3), refine=refine, grade=grade, identified=item_flags & 1,
                options=[struct.unpack_from("<hhb", options, 5 * i) for i in range(5)])

def load_lengths():
    text = LENGTHS_FILE.read_text(encoding="utf-8")
    lengths = {int(op, 16): int(n) for op, n in re.findall(r"Entry\{0x([0-9a-fA-F]{4}),\s*(-?\d+)\}", text)}
    if len(lengths) < 500:
        sys.exit("Table des longueurs illisible : %s" % LENGTHS_FILE)
    lengths.update(ARMORY_LENGTHS)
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

    def __init__(self, userid, name, password, lengths, handshake=True):
        self.userid, self.name = userid, name
        self.lines = []
        self.status = {}  # type de statut -> dernière valeur reçue
        self.rules = {}  # règles du serveur (ZC 0x0F38)
        self.trace = None  # les paquets reçus pendant une commande de l'armurerie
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
        if not handshake:
            return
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
        if self.trace is not None:
            self.trace.append(got)
        if opcode == ZC_SERVER_RULES:
            for offset in range(4, len(data) - 5, 6):
                key, value = struct.unpack_from("<Hi", data, offset)
                self.rules[key] = value
        if opcode == 0x008E:
            self.lines.append(data[4:].split(b"\0")[0].decode("latin-1"))
            return True
        if opcode == 0x00B0:
            kind, value = struct.unpack_from("<Hi", data, 2)
            self.status[kind] = value
        return False

    def drain(self, quiet_s):
        """Lit jusqu'à `quiet_s` secondes de silence, ou cinq fois ce temps sur une carte qui ne se tait pas."""
        deadline = time.monotonic() + 5 * quiet_s
        while time.monotonic() < deadline:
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
            # Sans ligne attendue, une carte qui ne se tait jamais n'est pas une panne.
            if until is not None:
                raise TimeoutError("%s : pas de réponse à %r (%r)" % (self.name, text, self.lines))
        return list(self.lines)

    def autotrade(self):
        """`@autotrade` : le serveur coupe la connexion et garde le personnage."""
        message = ("%s : @autotrade" % self.name).encode("latin-1") + b"\0"
        self.send(0x00F3, struct.pack("<H", 4 + len(message)) + message)
        try:
            self.drain(2.0)
        except (ConnectionError, OSError):
            pass
        self.wire.close()

    def armory(self, action):
        """`@armory <action>` : la ligne de verdict, et celles d'avant."""
        lines = self.command("@armory " + action, until="armory %s :" % action.split()[0])
        return lines[-1], lines[:-1]

    def cut(self):
        """Coupe la connexion sans prévenir, comme un client qui plante."""
        self.wire.close()

    def send_armory(self, cmd, arg=0, length=None):
        """Émet un CZ 0x0F7A sans attendre. `length` ment sur la longueur, pour une trame tronquée."""
        body = struct.pack("<BI", cmd, arg & MASK32)
        if length is not None:
            body = body[:length - 4]
        self.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)

    def read_armory(self, cmd, timeout=20):
        """Lit jusqu'au verdict de `cmd`. Rend (verdict, paquets de l'armurerie d'avant, opcodes reçus dans l'ordre)."""
        self.trace = []
        deadline = time.monotonic() + timeout
        try:
            while time.monotonic() < deadline:
                got = self.wire.packet(0.5)
                if got is None:
                    continue
                self.note(got)
                if got[0] == ZC_ARMORY_VERDICT:
                    v_cmd, result, arg, piece_no, count, remaining = struct.unpack_from("<BBIIHH", got[1], 4)
                    if v_cmd != cmd:
                        continue
                    packets = [p for p in self.trace[:-1] if ZC_ARMORY_LIST_START <= p[0] <= ZC_ARMORY_PIECE_GONE]
                    verdict = dict(result=RESULTS[result] if result < len(RESULTS) else "?%d" % result, arg=arg,
                                   piece_no=piece_no, count=count, remaining=remaining, size=len(got[1]))
                    return verdict, packets, [p[0] for p in self.trace]
            raise TimeoutError("%s : pas de verdict pour la commande %d" % (self.name, cmd))
        finally:
            self.trace = None

    def armory_cmd(self, cmd, arg=0):
        self.send_armory(cmd, arg)
        return self.read_armory(cmd)

    def open_armory(self):
        """Ouvre par paquet. Rend (verdict, début, entrées, fin, trames de liste)."""
        verdict, packets, _ = self.armory_cmd(CMD_OPEN)
        start, entries, end, frames = None, [], None, []
        for opcode, data in packets:
            if opcode == ZC_ARMORY_LIST_START:
                total, max_pieces, holder_count = struct.unpack_from("<HHB", data, 4)
                names = [data[9 + 24 * i:33 + 24 * i].split(b"\0")[0].decode("latin-1") for i in range(holder_count)]
                start = dict(total=total, max_pieces=max_pieces, holders=names, size=len(data))
            elif opcode == ZC_ARMORY_LIST:
                count = struct.unpack_from("<H", data, 4)[0]
                frames.append(data)
                entries += [parse_entry(data, 6 + ENTRY_SIZE * i) for i in range(count)]
            elif opcode == ZC_ARMORY_LIST_END:
                end = struct.unpack_from("<H", data, 4)[0]
        return verdict, start, entries, end, frames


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
    # Sans numéro, la commande ne doit pas lire 0 : c'est une place du sac.
    line, _ = a.armory("put")
    check(verdict(line) == "FAIL" and "numero attendu" in line, "déposer sans numéro : refusé, la place 0 n'est pas rangée", line)
    line, _ = a.armory("take")
    check(verdict(line) == "FAIL" and "numero attendu" in line, "retirer sans numéro : refusé", line)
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
    check([piece_fields(l)[2] for l in listed] == [expected[k] for k in ("sword", "shirt", "knife")],
          "relue en base, chaque ligne porte la pièce champ pour champ", listed)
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
    # `#armory` agirait dans la session d'un autre, qui garderait le verrou.
    lines = b.command("#armory %s open" % a.name, until="armory")
    check(lines and "REFUSED" in lines[-1], "#armory sur un autre joueur : refusé", lines)
    line, _ = b.armory("open")
    check(verdict(line) == "OK", "après la fermeture du premier, et malgré le #armory : OK", line)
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

    print("\n— Autotrade : le vendeur ne garde pas le verrou —")
    a.armory("close")
    b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
    line, _ = b.armory("open")
    check(verdict(line) == "OK", "le marchand ouvre l'armurerie : OK", line)
    check(open_shop(b), "il ouvre une boutique, armurerie ouverte", b.lines)
    line, _ = a.armory("open")
    check(verdict(line) == "IN_USE", "tant qu'il est là, le verrou est à lui : IN_USE", line)
    b.autotrade()
    time.sleep(2.0)
    cur.execute("SELECT `autotrade` FROM `vendings` WHERE `char_id` = %s", (b.char_id,))
    shops = list(cur.fetchall())
    check(shops == [(1,)], "il est passé en autotrade, sa boutique tourne", shops)
    line, _ = a.armory("open")
    check(verdict(line) == "OK", "le verrou est rendu : un autre compte de jeu ouvre", line)
    a.command("@kick %s" % b.name)
    time.sleep(2.0)
    a.cut()
    c.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def open_shop(player):
    """Le marchand prend un chariot et met en vente la première pile de son chariot."""
    player.command("@allskill")
    player.command("@cart 1")
    player.command("@useskill %d 10 self" % SKILL_VENDING)
    # <longueur>.W <enseigne>.80B <ouvrir>.B puis <place du chariot>.W <quantité>.L <prix>.L
    body = b"armory-bot".ljust(80, b"\0") + struct.pack("<B", 1) + struct.pack("<HiI", 2, 1, 100)
    player.send(0x01B2, struct.pack("<H", 4 + len(body)) + body)
    player.drain(1.5)
    line, _ = player.armory("take 999999")
    # Boutique ouverte, tout geste est refusé comme pendant un échange.
    return verdict(line) == "BUSY"


# ── Lot 2 : le protocole ────────────────────────────────────────────────────

SEED_COUNT = 3000
SEED_UID = UID_BASE + 100000
# Des objets que la base d'objets connaît. Le Javelin (1401) n'est pas pour un
# novice : il éprouve le drapeau « portable par ce personnage ».
SEED_ITEMS = [1101, 1201, 2301, 2101, 2201, 2401, 2501, 1401]
GONE_ITEM = 59999999  # un objet qui n'existe pas dans la base d'objets
GHOST_CHAR = 1999999999  # un personnage qui n'existe pas
# Les lignes « sorties » du jeu d'essai.
PIECE_HOOD, PIECE_SHIRT, PIECE_AWAY, PIECE_GHOST, PIECE_KNIFE, PIECE_GONE = 10, 11, 12, 13, 14, 15
PIECE_TAKEN, PIECE_KEPT = 20, 30  # deux lignes rangées : l'une sera retirée, l'autre ne doit jamais bouger
PACE_S = 0.35  # au-dessus de l'intervalle de la cadence des gestes (300 ms)


def seed_row(n):
    """La ligne rangée de numéro `n` du jeu d'essai."""
    return dict(nameid=SEED_ITEMS[n % len(SEED_ITEMS)], refine=n % 11, card0=4001 if n % 7 == 0 else 0,
                option=(1 + n % 3, n % 50, n % 2), grade=n % 5, unique_id=SEED_UID + n)


def seed_armory(cur, account_a, char_a, account_b, char_b):
    """Remplit l'armurerie partagée : 3 000 lignes, dont six qui éprouvent chacune un cas."""
    out = {
        # numéro : (objet, unique_id, compte et personnage qui la tiennent)
        PIECE_HOOD: (2501, UID_BASE + 8, account_a, char_a),     # dans le sac d'A
        PIECE_SHIRT: (2301, UID_BASE + 2, account_b, char_b),    # prise par B, mais dans le sac d'A
        PIECE_AWAY: (1101, UID_BASE + 900, account_b, char_b),   # prise par B, dans aucun sac d'essai
        PIECE_GHOST: (1101, UID_BASE + 901, account_b, GHOST_CHAR),
        PIECE_KNIFE: (1201, UID_BASE + 3, account_a, char_a),    # portée par A
    }
    rows = []
    for n in range(1, SEED_COUNT + 1):
        if n in out:
            nameid, unique_id, holder_account, holder_char = out[n]
            rows.append((USER_SHARED, n, 1, nameid, 0, 0, 0, 0, 0, 0, unique_id, account_a, char_a, holder_account, holder_char))
            continue
        row = seed_row(n)
        nameid = GONE_ITEM if n == PIECE_GONE else row["nameid"]
        rows.append((USER_SHARED, n, 0, nameid, row["refine"], row["card0"], row["option"][0], row["option"][1], row["option"][2],
                     row["grade"], row["unique_id"], account_a, char_a, 0, 0))
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s", (USER_SHARED,))
    cur.executemany(
        "INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `refine`, `card0`, `option_id0`, `option_val0`, `option_parm0`,"
        " `enchantgrade`, `unique_id`, `stored_by_account`, `stored_by_char`, `holder_account`, `holder_char`, `identify`)"
        " VALUES (%s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, 1)", rows)
    cur.execute("REPLACE INTO `armory_account` (`user_id`, `last_piece_no`) VALUES (%s, %s)", (USER_SHARED, SEED_COUNT))


def bag_state(player):
    """Le sac d'équipement : {place: (champs, emplacement porté, verdict d'entrée)}."""
    _, lines = player.armory("bag")
    state = {}
    for line in lines:
        m = re.match(r"^\[(\d+)\] (.*) e(\d+) : (\w+)$", line)
        if m:
            state[int(m.group(1))] = (m.group(2), int(m.group(3)), m.group(4))
    return state


def unworn_places(state):
    return [place for place, (_fields, equip, entry) in state.items() if equip == 0 and entry == "OK"]


def row_of(cur, piece_no):
    cur.execute("SELECT `state`, `nameid`, `refine`, `unique_id`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s",
                (USER_SHARED, piece_no))
    return cur.fetchone()


def count_rows(cur):
    cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` = %s", (USER_SHARED,))
    return cur.fetchone()[0]


def quiet(player, seconds):
    """Les paquets de l'armurerie reçus pendant `seconds` secondes, sans rien demander."""
    player.trace = []
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        got = player.wire.packet(0.3)
        if got is not None:
            player.note(got)
    seen = [opcode for opcode, _ in player.trace if opcode in ARMORY_LENGTHS]
    player.trace = None
    return seen


def cmd_lot2(_args=None):
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    char_ids = list(chars.values())
    account_a, account_b = accounts[ACCOUNTS[0][0]], accounts[ACCOUNTS[1][0]]
    seed_armory(cur, account_a, chars[account_a], account_b, chars[account_b])
    check = Check()

    def paced(player, cmd, arg=0):
        time.sleep(PACE_S)
        return player.armory_cmd(cmd, arg)

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    # Les règles du serveur partent à l'annonce des capacités de l'interface (CZ 0x0F24).
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    check(a.rules.get(RULE_ARMORY) == 1, "le serveur annonce l'armurerie : règle 38, protocole 1", a.rules)
    bag = bag_state(a)
    fields = {place: state[0] for place, state in bag.items()}
    sword, shirt, knife, hood = find(fields, "1101 +7"), find(fields, "2301 +4"), find(fields, "1201 +3"), find(fields, "2501 +1")
    rental = find(fields, "2101 ")
    not_equipment = [place for place in range(0, 12) if place not in fields][0]

    print("\n— Avant d'ouvrir —")
    v, packets, _ = paced(a, CMD_WITHDRAW, PIECE_KEPT)
    check(v["result"] == "NOT_OPEN" and packets == [], "retirer sans ouvrir : NOT_OPEN, sans différence", v)
    v, packets, _ = paced(a, CMD_DEPOSIT, sword + 2)
    check(v["result"] == "NOT_OPEN" and packets == [], "déposer sans ouvrir : NOT_OPEN", v)
    check(v["size"] == 18 and v["arg"] == sword + 2, "le verdict fait 18 octets et rend l'argument", v)
    a.send_armory(CMD_OPEN, length=8)
    check(quiet(a, 1.5) == [], "une trame tronquée (8 octets) n'obtient rien", "")
    a.send_armory(99)
    v, packets, _ = a.read_armory(99)
    check(v["result"] == "FAIL" and packets == [], "une commande inconnue : FAIL", v)

    print("\n— La liste de %d pièces, en morceaux —" % SEED_COUNT)
    started = time.monotonic()
    v, start, entries, end, frames = a.open_armory()
    elapsed = time.monotonic() - started
    check(v["result"] == "OK" and v["count"] == SEED_COUNT, "ouvrir : OK, %d pièces annoncées par le verdict" % SEED_COUNT, v)
    check(start is not None and start["total"] == SEED_COUNT and start["max_pieces"] == 3000, "le début annonce le compte et le plafond", start)
    check(end == SEED_COUNT and len(entries) == SEED_COUNT, "la fin confirme le compte, et toutes les entrées sont là", (end, len(entries)))
    check([e["piece_no"] for e in entries] == list(range(1, SEED_COUNT + 1)), "par numéro croissant, sans trou ni doublon", "")
    per_frame = (MAX_FRAME - 6) // ENTRY_SIZE
    check(len(frames) == -(-SEED_COUNT // per_frame) and all(len(f) <= MAX_FRAME for f in frames) and
          all(len(f) == 6 + ENTRY_SIZE * per_frame for f in frames[:-1]),
          "%d trames de %d entrées au plus, aucune au-delà de %d octets" % (len(frames), per_frame, MAX_FRAME), [len(f) for f in frames])
    by_no = {e["piece_no"]: e for e in entries}
    wrong = []
    for n in range(1, SEED_COUNT + 1):
        if PIECE_HOOD <= n <= PIECE_GONE:
            continue
        row, e = seed_row(n), by_no[n]
        if (e["nameid"], e["refine"], e["cards"][0], e["options"][0], e["grade"], e["where"], e["index"], e["wear"], e["holder"], e["identified"]) != \
                (row["nameid"], row["refine"], row["card0"], row["option"], row["grade"], WHERE_STORED, 0, 0, 0, 1):
            wrong.append((n, e))
    check(wrong == [], "chaque pièce rangée porte son objet entier, sans place ni porteur", wrong[:3])
    e = by_no[PIECE_HOOD]
    check(e["where"] == WHERE_ON_ME and e["index"] == hood + 2 and e["wear"] == 0 and e["refine"] == 1,
          "sortie et dans mon sac : « sur moi », à sa place du sac, avec l'objet du sac", e)
    e = by_no[PIECE_SHIRT]
    check(e["where"] == WHERE_ON_ME and e["index"] == shirt + 2 and e["holder"] == 0,
          "prise par un autre mais dans mon sac : « sur moi », le sac fait foi", e)
    e = by_no[PIECE_KNIFE]
    check(e["where"] == WHERE_ON_ME and e["index"] == knife + 2 and e["wear"] == EQP_HAND_R, "portée : « sur moi », et où elle est portée", e)
    e = by_no[PIECE_AWAY]
    check(e["where"] == WHERE_AWAY and e["index"] == 0 and start["holders"] == [ACCOUNTS[1][2]] and e["holder"] == 1,
          "sortie ailleurs : le NOM de qui la tient, par son rang dans la table du début", (e, start["holders"]))
    e = by_no[PIECE_GHOST]
    check(e["where"] == WHERE_AWAY and e["holder"] == 0, "tenue par un personnage disparu : ailleurs, sans nom", e)
    e = by_no[PIECE_GONE]
    check(e["nameid"] == GONE_ITEM and e["where"] == WHERE_STORED, "objet absent de la base d'objets : listée sous son seul identifiant", e)
    javelin = [e for e in entries if e["nameid"] == 1401]
    shirts = [e for e in entries if e["nameid"] == 2301 and e["where"] == WHERE_STORED]
    check(javelin and not any(e["flags"] & ENTRY_WEARABLE for e in javelin) and all(e["flags"] & ENTRY_WEARABLE for e in shirts),
          "le drapeau « portable » suit le métier : la chemise oui, le javelot non", "")
    blob = b"".join(frames)
    uids = [SEED_UID + n for n in range(1, SEED_COUNT + 1)] + [UID_BASE + k for k in (2, 3, 8, 900, 901)]
    check(not any(struct.pack("<Q", uid) in blob for uid in uids), "aucun unique_id dans les trames", "")
    wire_bytes = start["size"] + len(blob) + 6
    packed = len(zlib.compress(blob, 6))
    print("     mesure : %d octets sur le fil (%d par pièce), reçus en %.0f ms ; zlib les ramènerait à %d (%.0f %%)"
          % (wire_bytes, ENTRY_SIZE, elapsed * 1000, packed, 100.0 * packed / len(blob)))

    print("\n— Au plafond, et les cibles forgées —")
    v, packets, _ = paced(a, CMD_DEPOSIT, sword + 2)
    check(v["result"] == "FULL" and packets == [] and v["piece_no"] == 0, "déposer au plafond : FULL, sans différence", v)
    forged = [(0, "FAIL"), (1, "FAIL"), (65536 + sword + 2, "FAIL"), (0xFFFFFFFF, "FAIL"), (2 + 5000, "FAIL"),
              (rental + 2, "RENTAL"), (not_equipment + 2, None)]
    for arg, want in forged:
        v, packets, _ = paced(a, CMD_DEPOSIT, arg)
        ok = v["result"] == want if want else v["result"] in ("NOT_EQUIPMENT", "FAIL")
        check(ok and packets == [], "déposer la place %d : %s" % (arg, want or "refus"), v)
    for arg, want in ((0, "NO_PIECE"), (999999, "NO_PIECE"), (0xFFFFFFFF, "NO_PIECE"), (PIECE_AWAY, "PIECE_AWAY"), (PIECE_HOOD, "PIECE_AWAY")):
        v, packets, _ = paced(a, CMD_WITHDRAW, arg)
        check(v["result"] == want and packets == [], "retirer le numéro %d : %s" % (arg, want), v)
    for arg, want in ((0, "NO_PIECE"), (999999, "NO_PIECE"), (PIECE_KEPT, "ALREADY_STORED"), (PIECE_AWAY, "NOT_IN_BAG"), (PIECE_GHOST, "NOT_IN_BAG")):
        v, packets, _ = paced(a, CMD_DEPOSIT_PIECE, arg)
        check(v["result"] == want and packets == [], "ranger par numéro %d : %s" % (arg, want), v)
    # Un refus au plafond a pu poser l'unique_id qui manquait à l'épée : ce n'est
    # pas un mouvement, et la comparaison l'écarte.
    def without_uid(state):
        return {place: s.rsplit(" u", 1)[0] for place, s in state.items()}
    now = {place: s[0] for place, s in bag_state(a).items()}
    check(without_uid(now) == without_uid(fields), "le sac n'a pas bougé après les refus", (now, fields))
    check(count_rows(cur) == SEED_COUNT and row_of(cur, PIECE_KEPT)[0] == 0, "la table n'a pas bougé après les refus", "")

    print("\n— Un retrait, un dépôt : une différence et un verdict —")
    v, packets, trace = paced(a, CMD_WITHDRAW, PIECE_TAKEN)
    gone = [struct.unpack_from("<I", data, 4)[0] for opcode, data in packets if opcode == ZC_ARMORY_PIECE_GONE]
    check(v["result"] == "OK" and v["piece_no"] == PIECE_TAKEN and v["count"] == 1, "retirer : OK, le verdict nomme la pièce", v)
    check(gone == [PIECE_TAKEN] and len(packets) == 1, "une différence : la pièce a quitté la liste", packets)
    check(trace[-1] == ZC_ARMORY_VERDICT and 0 < trace.index(ZC_ARMORY_PIECE_GONE) == len(trace) - 2,
          "les trames du sac d'abord, puis la différence, puis le verdict", ["%04x" % o for o in trace])
    check(row_of(cur, PIECE_TAKEN) is None, "hors set, sa ligne a disparu", row_of(cur, PIECE_TAKEN))
    now = bag_state(a)
    taken_fields = [s[0] for s in now.values() if s[0].endswith(" u%d" % (SEED_UID + PIECE_TAKEN))]
    check(len(taken_fields) == 1, "la pièce est dans le sac", taken_fields)

    v, packets, trace = paced(a, CMD_DEPOSIT, sword + 2)
    check(v["result"] == "OK" and v["piece_no"] == SEED_COUNT + 1 and v["count"] == 1, "déposer l'épée : OK, numéro neuf %d" % (SEED_COUNT + 1), v)
    ok = len(packets) == 1 and packets[0][0] == ZC_ARMORY_PIECE and len(packets[0][1]) == 4 + ENTRY_SIZE
    check(ok, "une différence de 79 octets : la pièce ajoutée", [(hex(o), len(d)) for o, d in packets])
    if ok:
        e = parse_entry(packets[0][1], 4)
        check((e["piece_no"], e["where"], e["nameid"], e["refine"], e["cards"], e["options"][0], e["options"][1], e["grade"], e["index"]) ==
              (SEED_COUNT + 1, WHERE_STORED, 1101, 7, (4001, 4002, 0, 0), (1, 5, 0), (2, 10, 1), 2, 0),
              "elle porte l'objet entier : raffinement, cartes, options, grade", e)
    check(trace[-1] == ZC_ARMORY_VERDICT and 0 < trace.index(ZC_ARMORY_PIECE) == len(trace) - 2, "dans le même ordre", ["%04x" % o for o in trace])
    sword_row = row_of(cur, SEED_COUNT + 1)
    check(sword_row is not None and sword_row[0] == 0 and sword_row[3] != 0, "la ligne est en base, rangée, avec un unique_id", sword_row)

    print("\n— Ranger une pièce « sur moi » par son numéro —")
    v, packets, _ = paced(a, CMD_DEPOSIT_PIECE, PIECE_HOOD)
    e = parse_entry(packets[0][1], 4) if packets else None
    check(v["result"] == "OK" and v["piece_no"] == PIECE_HOOD and e and (e["piece_no"], e["where"], e["refine"]) == (PIECE_HOOD, WHERE_STORED, 1),
          "la capuche retrouve sa ligne, qui reprend l'objet tel qu'il revient", (v, e))
    check(row_of(cur, PIECE_HOOD)[:3] == (0, 2501, 1), "en base : rangée, raffinée +1", row_of(cur, PIECE_HOOD))
    v, packets, _ = paced(a, CMD_DEPOSIT_PIECE, PIECE_KNIFE)
    check(v["result"] == "OK" and v["piece_no"] == PIECE_KNIFE and row_of(cur, PIECE_KNIFE)[0] == 0,
          "une pièce portée se range aussi : elle est retirée du personnage", v)
    v, packets, _ = paced(a, CMD_DEPOSIT_PIECE, PIECE_HOOD)
    check(v["result"] == "ALREADY_STORED" and packets == [], "la ranger deux fois : ALREADY_STORED", v)

    print("\n— Les autres sessions —")
    b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    v, start_b, entries_b, _end, _frames = b.open_armory()
    check(v["result"] == "IN_USE" and start_b is None and entries_b == [], "second compte de jeu : IN_USE, et aucune liste", v)
    v, packets, _ = paced(b, CMD_WITHDRAW, PIECE_KEPT)
    check(v["result"] == "NOT_OPEN", "ses gestes sont refusés : NOT_OPEN", v)
    v, start_c, entries_c, end_c, _frames = c.open_armory()
    check(v["result"] == "OK" and start_c["total"] == 0 and entries_c == [] and end_c == 0, "un autre compte Moonlight ouvre la sienne, vide", v)
    v, packets, _ = paced(c, CMD_WITHDRAW, PIECE_KEPT)
    check(v["result"] == "NO_PIECE" and packets == [], "il ne retire pas une pièce du premier par son numéro : NO_PIECE", v)
    v, packets, _ = paced(c, CMD_DEPOSIT_PIECE, PIECE_SHIRT)
    check(v["result"] == "NO_PIECE" and packets == [], "ni ne range par un numéro qui n'est pas le sien : NO_PIECE", v)
    check(row_of(cur, PIECE_KEPT)[0] == 0 and row_of(cur, PIECE_SHIRT)[0] == 1, "les deux lignes visées n'ont pas bougé", "")
    c.cut()
    time.sleep(2.0)
    unverified = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths, handshake=False)
    unverified.send_armory(CMD_OPEN)
    check(quiet(unverified, 2.0) == [], "une session sans poignée de main n'obtient rien", "")
    unverified.cut()

    print("\n— La cadence —")
    time.sleep(3.0)
    burst = 20
    for _ in range(burst):
        a.send_armory(CMD_WITHDRAW, 999999)
    results = [a.read_armory(CMD_WITHDRAW)[0]["result"] for _ in range(burst)]
    served = results.count("NO_PIECE")
    check(results.count("TOO_FAST") + served == burst and 6 <= served <= 8,
          "%d retraits d'affilée : %d servis, %d TOO_FAST" % (burst, served, results.count("TOO_FAST")), results)
    time.sleep(6.0)
    for _ in range(4):
        a.send_armory(CMD_OPEN)
    opened = []
    lists = 0
    for _ in range(4):
        v, packets, _ = a.read_armory(CMD_OPEN)
        opened.append(v["result"])
        lists += sum(1 for opcode, _ in packets if opcode == ZC_ARMORY_LIST_END)
    check(opened.count("OK") == 2 and opened.count("TOO_FAST") == 2 and lists == 2,
          "4 ouvertures d'affilée : 2 listes servies, 2 TOO_FAST sans liste", (opened, lists))

    print("\n— Ranger l'équipement non porté, par lots —")
    a.command("@setbattleflag armory_max_pieces 3100")
    a.command("@item 2301 30", timeout=20)
    time.sleep(2.0)
    state = bag_state(a)
    eligible = len(unworn_places(state))
    rows_before = count_rows(cur)
    check(eligible >= 30, "le sac porte %d pièces à ranger" % eligible, state)
    stored_total, batches, returned_shirt = 0, 0, False
    remaining = eligible
    while remaining > 0 and batches < 10:
        time.sleep(1.1)
        started = time.monotonic()
        v, packets, _ = a.armory_cmd(CMD_DEPOSIT_UNWORN)
        elapsed = time.monotonic() - started
        batches += 1
        diffs = [parse_entry(data, 4) for opcode, data in packets if opcode == ZC_ARMORY_PIECE]
        want = min(UNWORN_BATCH, remaining)
        check(v["result"] == "OK" and v["count"] == want == len(diffs) and v["remaining"] == remaining - want and
              all(e["where"] == WHERE_STORED for e in diffs),
              "lot %d : %d pièces rangées, %d restent, une différence par pièce (%.0f ms)" % (batches, want, remaining - want, elapsed * 1000), v)
        returned_shirt = returned_shirt or any(e["piece_no"] == PIECE_SHIRT for e in diffs)
        stored_total += v["count"]
        remaining = v["remaining"]
        if v["count"] == 0:
            break
    check(stored_total == eligible and batches == -(-eligible // UNWORN_BATCH), "tout est rangé en %d lots" % batches, (stored_total, eligible))
    check(returned_shirt and row_of(cur, PIECE_SHIRT)[0] == 0, "la chemise sortie par un autre retrouve sa ligne au passage", row_of(cur, PIECE_SHIRT))
    check(count_rows(cur) == rows_before + eligible - 1, "la table a gagné une ligne par pièce neuve", (rows_before, count_rows(cur)))
    after = bag_state(a)
    check(unworn_places(after) == [] and len(after) == len(state) - eligible, "le sac ne garde que ce que l'armurerie refuse", after)
    time.sleep(1.1)
    v, packets, _ = a.armory_cmd(CMD_DEPOSIT_UNWORN)
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 0 and packets == [], "rien à ranger : OK, zéro pièce", v)
    a.command("@setbattleflag armory_max_pieces %d" % count_rows(cur))
    a.command("@item 2301 3")
    time.sleep(1.1)
    v, packets, _ = a.armory_cmd(CMD_DEPOSIT_UNWORN)
    check(v["result"] == "FULL" and v["count"] == 0 and v["remaining"] == 3 and packets == [], "au plafond : FULL, les trois pièces restent au sac", v)
    a.command("@setbattleflag armory_max_pieces 3000")

    print("\n— Fermer —")
    a.send_armory(CMD_CLOSE)
    check(quiet(a, 1.0) == [], "la fermeture n'a pas de réponse", "")
    v, packets, _ = paced(a, CMD_WITHDRAW, PIECE_KEPT)
    check(v["result"] == "NOT_OPEN", "après la fermeture : NOT_OPEN", v)
    time.sleep(5.0)
    v, start_b, entries_b, end_b, _frames = b.open_armory()
    check(v["result"] == "OK" and end_b == count_rows(cur) == len(entries_b), "le second compte de jeu ouvre, et reçoit toute la liste", (v, end_b))
    away = [e for e in entries_b if e["piece_no"] == PIECE_AWAY]
    check(away and away[0]["where"] == WHERE_AWAY and start_b["holders"] == [ACCOUNTS[1][2]],
          "une pièce qu'il a sortie et n'a plus au sac : ailleurs, sous son propre nom", (away, start_b["holders"]))
    b.send_armory(CMD_CLOSE)

    print("\n— Un exemplaire, un seul endroit —")
    time.sleep(2.5)
    for label, unique_id in (("épée", sword_row[3] if sword_row else 0), ("capuche", UID_BASE + 8), ("dague", UID_BASE + 3),
                             ("chemise", UID_BASE + 2), ("pièce retirée puis rangée", SEED_UID + PIECE_TAKEN)):
        where = places_of(cur, unique_id, char_ids)
        check(len(where) == 1 and where[0].startswith("armurerie"), "%s : un seul exemplaire en base, à l'armurerie" % label, where)
    a.cut()
    b.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("prepare").set_defaults(func=cmd_prepare)
    sub.add_parser("lot1").set_defaults(func=cmd_lot1)
    sub.add_parser("lot2").set_defaults(func=cmd_lot2)
    sub.add_parser("clean").set_defaults(func=cmd_clean)
    args = parser.parse_args()
    sys.exit(args.func(args) or 0)


if __name__ == "__main__":
    main()
