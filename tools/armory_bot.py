#!/usr/bin/env python3
"""Robot d'essai de l'armurerie (lots 1 à 4 quater de docs/armurerie/plan.md, dépôt moonclient).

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
            morceaux, au-dessus du plafond de la conf (2 000), qui part
            entière et refuse les dépôts, les différences, les verdicts, les
            cibles forgées, la cadence. Code de sortie 1 au moindre écart.
  lot3      joue le scénario des sets : composer, photographier, prendre,
            porter, ranger, d'un compte de jeu à l'autre. Code de sortie 1 au
            moindre écart.
  lot4      joue le journal, les noms de set, le filet de l'ouverture et
            l'inspection par le staff.
  lot4b     joue le budget commun des cadences, les lots de la photo et des
            pièces remplacées, et les états que seule une préparation pose :
            un statut qui interdit d'équiper, un courrier en cours, un
            exemplaire au chariot ou au coffre, un numéro déjà pris.
  lot4t     joue les favoris laissés au sac par « ranger l'équipement non
            porté », le transit tenu jusqu'à l'accusé du char-server — que le
            robot SUSPEND le temps de le voir —, et la résolution des transits
            restés en plan, posés à la main, au chargement de leur personnage.
  lot4t2    le complément du lot 4 ter : le transit ne se lève qu'à la
            sauvegarde de SON personnage (deux personnages d'un compte), le sac
            refusé déconnecte, la pièce partie par une autre voie se voit, et
            le staff tranche à la main. Tient des verrous de ligne dans la base
            d'essai pour faire échouer des écritures : quatre minutes.
  lot4q     le lot 4 quater : une pièce citée par un set sort, passe par les
            gestes des PNJ qui détruisent une pièce puis la rendent (le script
            d'essai moon/tests/armory_bot.npc, chargé par @reloadnpcfile, les rejoue
            mot pour mot), et revient sous le même identifiant, à sa ligne et
            dans son set ; la même chose mécanisme éteint ; l'objet qui change ;
            le script interrompu, le « next », la déconnexion, le don refusé.
  lot4c     les corrections de la relecture finale : une ligne que le
            chargement ne peut pas résoudre est écrite « à trancher » et n'est
            plus jamais rejugée, chaque ligne se juge pour elle-même, le staff
            ne tranche pas contre le sac, et un sac refusé rend le personnage
            tel qu'il était (points, position, statuts, sac). Trois minutes.
  lot12     la collection de looks (lot 12 a, lot 27-0) : RANGER N'OUVRE
            AUCUN LOOK, ni le dépôt d'une pièce ou d'une pièce sortie, ni un
            lot, ni DEPOSIT_MANY, ni le rangement d'un set ni le remplacement
            par un set, ni `@armory put` ; le rattrapage du staff refuse et
            ne pose rien ; les looks acquis avant la règle le restent, après
            le retrait, par sprite, de tout le compte Moonlight et de lui
            seul ; un client qui ne demande pas la collection ne reçoit
            rien ; un look posé en base s'apprend à l'ouverture, par le
            0x0F85 joint au verdict, et aussitôt par l'autre session du
            compte ; une collection illisible à la connexion et à
            l'ouverture, qui ne fait pas annoncer un look déjà acquis ; les
            paliers de succès. Deux minutes. Rend `armory_look` illisible un
            instant, en renommant une colonne qu'il rétablit.
  lot4s     la relecture du chemin de connexion : le staff ne dit pas « rangée »
            d'un identifiant qui existe encore, l'autre objet d'une ligne à
            trancher n'est pas une alerte, un sac refusé n'efface ni délais de
            compétence ni bonus de script. Deux minutes.
  lot14     les deux plafonds (lot 14 a) : sous des plafonds bas, chaque
            étagère se remplit et refuse sous son verdict (FULL pour les
            pièces, COSTUMES_FULL pour les costumes), un « ranger l'équipement
            non porté » range une famille quand l'autre est pleine, la
            photographie d'un set reste d'un bloc, une pièce qui revient entre
            son étagère pleine, porter un set dit les pièces remplacées restées
            au sac et pourquoi (étagère pleine, FULL avant COSTUMES_FULL, ou
            pièce liée), la base rejuge le plafond d'une ligne née entre
            la lecture et l'écriture (le robot en pose une sans la valider), la
            liste dit les deux plafonds et la famille de chaque entrée, et une
            armurerie pleine des deux (10 000 lignes, posées par le banc) part
            entière. Remet les plafonds de la conf.
  lot14-boot  `break` retire la colonne `costume` : le map-server doit
            REFUSER de démarrer ; `restore` la rend par le fichier de mise à
            jour et pose des lignes à la famille fausse ; `check`, le
            map-server démarré, vérifie qu'il les a reclassées.
  lot15     l'album de la boutique de votes (lot 15 a, D33) : le catalogue que
            le serveur envoie est celui que le robot relit de la base d'objets
            et de `item_cash.yml` ; la ligne d'un costume hors boutique au
            sprite vendu compte sous son représentant vendu, une ligne sortie
            du catalogue ne compte pas ; ranger un costume vendu, sa jumelle
            ou une cape au sprite non vendu n'ouvre rien ;
            `@reloadcashdb` laisse le catalogue tel quel, et le rattrapage du
            staff refuse et ne pose rien. Avec `--log`, la ligne de
            démarrage du map-server, ses comptes, et qu'elle reste unique. Se
            rejoue sans `prepare`.
  lot28     un costume n'a aucun bonus (D37), et c'est la base qui le tient :
            check_costume_bonus.py admet la base du dépôt ; ArmTestA porte
            tour à tour des costumes jadis à bonus de script, un raffinage
            resté sur un costume, la défense d'une cape de costume, un
            ensemble qui comptait deux costumes ; aucune caractéristique ne
            bouge, ni portés ni ôtés, et l'effet de coiffe d'un costume
            s'annonce toujours. Se rejoue sans `prepare`.
  lot27     la garde-robe (lot 27) : la règle 41, l'annonce par LOOKS 0x01 et
            ses bits ; porter un look débloqué aux trois étages et en cape,
            sans bonus, au-dessus d'un vrai costume, vu d'un autre joueur et
            enregistré dans `char` ; masqué par le réglage et la carte sans
            costume ; repris à la connexion ; retenu par le job ; le styliste,
            dans les deux ordres ; un effet de chapeau et un statut d'affichage
            qui suivent le look ; chaque refus, la cadence ; débloquer en liant
            la pièce au compte, chaque refus, puis la pièce liée qui ne
            s'échange ni ne se vend, et que l'autre compte de jeu reprend.
            Change le job d'ArmTestA : à jouer en dernier, après `prepare`.
  lot27-boot  `install` joue sql-files/armory_wardrobe.sql dans la base
            d'essai ; `break` renomme une colonne d'`armory_look_worn` : le map-server
            démarre la garde-robe fermée, `check` le vérifie ; `break-gestures`
            renomme une colonne d'`armory_log` : les gestes de l'armurerie se
            ferment, `check-gestures` lit UNAVAILABLE partout ; `restore`.
  lot19     l'étoile et la copie d'un set (lot 19 a) : un favori rangé à la
            main garde son étoile, le retrait la rend au sac, FAVORITE change
            la ligne d'une pièce rangée et l'objet du sac d'une pièce sortie
            (0x0908 puis 0x0F7E, et `inventory` à la déconnexion), refuse une
            pièce sortie ailleurs et une ligne changée sous la commande
            (CHANGED_UNDER), et rend la pièce dans tout verdict, TOO_FAST
            compris ; « ranger le non porté » laisse le favori, porter
            un set le sort étoilé ; SET_COPY recopie places, genre et job sans
            créer de ligne, une place sortie ailleurs comprise, et refuse
            NO_SET, BAD_NAME, SETS_FULL, y compris pour un set né sous la
            copie. Remet le plafond des sets de la conf.
  lot21     l'organisation de l'armurerie (lot 21 a) : DEPOSIT_MANY et
            WITHDRAW_MANY traitent chaque pièce comme le geste unitaire, passent
            un refus propre à la pièce, s'arrêtent au sac plein, et rendent un
            verdict (rang du premier refus, faites, non faites) ; une pièce
            portée se range dans le lot ; SET_STYLE pose la marque et le
            verrou, qu'un set verrouillé oppose à SET_PLACE, SET_CLEAR,
            SET_RENAME et SET_DELETE, pas à SET_TAKE, SET_STORE ni SET_COPY,
            dont la copie naît déverrouillée ; SET_MOVE renumérote les rangs ;
            le 0x0F86 suit chaque 0x0F81 et 0x0F82 d'un client qui l'annonce,
            et d'aucun autre ; LOG lit le journal du compte par pages, sans les
            lectures du staff, les anomalies ni un autre compte.
  lot21-boot  `break` retire `armory_set`.`color` et `locked` : le
            map-server doit REFUSER de démarrer ; `restore` les rend par le
            fichier de mise à jour, joué deux fois ; `check` lit le schéma.
  lot4c-boot  `break` rend la table illisible, `restore` la rétablit : entre
            les deux, le map-server doit REFUSER de démarrer.
  lot4t-boot  la même résolution après un vrai démarrage : `pose` serveurs
            arrêtés, `check` une fois le map-server relancé.
  capture   joue un scénario court (ouvrir, ranger, retirer, jouer un set) et
            écrit dans le fichier donné chaque paquet émis et reçu sur la
            liaison de carte, dans l'ordre : le client le rejoue. Avec
            `--scenario lot19`, l'étoile (FAVORITE, sur une pièce rangée et
            au sac) et la copie d'un set (SET_COPY), refus compris. Avec
            `--scenario lot21`, les gestes groupés, la marque, le verrou et
            l'ordre des sets, et une page du journal.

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
import ctypes
import hashlib
import os
import re
import secrets
import socket
import struct
import subprocess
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
ZC_COUPLESTATUS = 0x0141  # une caractéristique : type, base, bonus
ZC_EQUIPMENT_EFFECT = 0x0A3B  # effets de coiffe : longueur, aid, allumé, effets
SKILL_VENDING = 41
STAFF_GROUP = 99
START = ("prontera", 156, 180)
# Le marchand part d'une carte qui porte le drapeau `autotrade`.
MERCHANT_START = ("gonryun", 160, 120)

FILLER_ID, FILLER_COUNT = 1202, 400  # des Cutter, un par case, plus que le sac n'en tient

BOUND_ACCOUNT, BOUND_GUILD, BOUND_PARTY, BOUND_CHAR = 1, 2, 3, 4
EQP_HAND_R = 2
UID_BASE = 0x7A7A000000000000  # identifiants d'essai, hors de la plage char_id << 32
# Les plafonds de la conf (conf/import/battle_conf.txt), que chaque scénario remet en partant.
DEFAULT_MAX_PIECES, DEFAULT_MAX_COSTUMES = 2000, 3500

# Le sac d'ArmTestA. Chaque ligne : (étiquette, colonnes de `inventory`).
BAG = [
    ("sword", dict(nameid=1101, refine=7, card0=4001, card1=4002, option_id0=1, option_val0=5, option_parm0=0,
                   option_id1=2, option_val1=10, option_parm1=1, enchantgrade=2, favorite=1, identify=1, unique_id=UID_BASE + 1)),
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

# La seule base que le robot ouvre. La production est dans la même instance MariaDB : un nom qui ne fait que
# ressembler (« rathena_latest », « test2 ») est refusé, et la base réellement ouverte est relue après connexion.
TEST_DATABASE = "rathena-test"


def db_settings():
    conf = {}
    for line in (REPO / "conf/import/inter_conf.txt").read_text(encoding="latin-1").splitlines():
        m = re.match(r"^\s*char_server_(ip|port|id|pw|db)\s*:\s*(.*?)\s*$", line)
        if m:
            conf[m.group(1)] = m.group(2)
    database = os.environ.get("DB_NAME", conf.get("db", ""))
    if database != TEST_DATABASE:
        sys.exit("Refusé : %r n'est pas la base d'essai %r." % (database, TEST_DATABASE))
    return {
        "host": os.environ.get("DB_HOST", conf.get("ip", "localhost")),
        "port": int(os.environ.get("DB_PORT", conf.get("port", "3306"))),
        "user": os.environ.get("DB_USER", conf.get("id", "")),
        "password": os.environ.get("DB_PASSWORD", conf.get("pw", "")),
        "database": database,
    }


def db_open(autocommit=True):
    """Une connexion à la base d'essai, et à elle seule : la base ouverte est relue avant toute autre requête."""
    conn = pymysql.connect(charset="latin1", autocommit=autocommit, **db_settings())
    cur = conn.cursor()
    cur.execute("SELECT DATABASE()")
    opened = cur.fetchone()[0]
    cur.close()
    if opened != TEST_DATABASE:
        conn.close()
        sys.exit("Refusé : la connexion a ouvert %r et non la base d'essai %r." % (opened, TEST_DATABASE))
    return conn


def db_connect():
    return db_open()


def test_ids(cur):
    """account_id et char_id des comptes d'essai, par userid."""
    cur.execute("SELECT `userid`, `account_id` FROM `login` WHERE `userid` IN %s", ([a[0] for a in ACCOUNTS],))
    accounts = dict(cur.fetchall())
    chars = {}
    if accounts:
        cur.execute("SELECT `account_id`, `char_id` FROM `char` WHERE `account_id` IN %s AND `char_num` = 0", (list(accounts.values()),))
        chars = dict(cur.fetchall())
    return accounts, chars


CLEAN_OFFLINE_WAIT_S = 10.0  # un personnage qui vient de quitter le jeu : sa sauvegarde de sortie, au pire d'un char-server chargé


def cmd_clean(_args=None, quiet=False):
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    # Un personnage de la suite d'avant peut être encore en jeu : sa dernière
    # sauvegarde réécrirait son sac APRÈS l'effacement, sous un personnage qui
    # n'existe plus, et une suite suivante compterait deux exemplaires. Le
    # char-server le dit hors ligne une fois son sac écrit.
    deadline = time.monotonic() + CLEAN_OFFLINE_WAIT_S
    while accounts and time.monotonic() < deadline:
        cur.execute("SELECT COUNT(*) FROM `char` WHERE `account_id` IN %s AND `online` <> 0", (list(accounts.values()),))
        if cur.fetchone()[0] == 0:
            break
        time.sleep(0.2)
    # Tous les personnages des comptes d'essai : un scénario peut en ajouter.
    char_ids = []
    if accounts:
        cur.execute("SELECT `char_id` FROM `char` WHERE `account_id` IN %s", (list(accounts.values()),))
        char_ids = [r[0] for r in cur.fetchall()]
    for char_id in char_ids:
        for table in ("inventory", "cart_inventory", "char_reg_num", "char_reg_str", "skill", "hotkey", "quest", "memo", "sc_data"):
            cur.execute("DELETE FROM `%s` WHERE `char_id` = %%s" % table, (char_id,))
        cur.execute("DELETE FROM `vending_items` WHERE `vending_id` IN (SELECT `id` FROM `vendings` WHERE `char_id` = %s)", (char_id,))
        cur.execute("DELETE FROM `vendings` WHERE `char_id` = %s", (char_id,))
        cur.execute("DELETE FROM `char` WHERE `char_id` = %s", (char_id,))
    for account_id in accounts.values():
        cur.execute("DELETE FROM `storage` WHERE `account_id` = %s", (account_id,))
        cur.execute("DELETE FROM `login` WHERE `account_id` = %s", (account_id,))
    for user_id in (USER_SHARED, USER_OTHER):
        for table in ("armory_piece", "armory_account", "armory_set", "armory_set_slot", "armory_log"):
            cur.execute("DELETE FROM `%s` WHERE `user_id` = %%s" % table, (user_id,))
    clean_looks(cur, char_ids)
    clean_wardrobe(cur, char_ids)
    if not quiet:
        print("Retiré : %d compte(s), %d personnage(s)." % (len(accounts), len(char_ids)))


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
ZC_CHANGE_MAP = 0x0091  # le personnage quitte la carte : il n'y revient qu'à la fin de chargement du client (0x007D)
ZC_ARMORY_SET_LIST, ZC_ARMORY_SET, ZC_ARMORY_SET_GONE = 0x0F81, 0x0F82, 0x0F83
ARMORY_LENGTHS = {opcode: -1 for opcode in range(CZ_ARMORY_CMD, ZC_ARMORY_SET_GONE + 1)}
ZC_SERVER_RULES = 0x0F38
RULE_ARMORY = 38

CMD_OPEN, CMD_CLOSE, CMD_DEPOSIT, CMD_DEPOSIT_PIECE, CMD_WITHDRAW, CMD_DEPOSIT_UNWORN = range(6)
(CMD_SET_CREATE, CMD_SET_RENAME, CMD_SET_DELETE, CMD_SET_PLACE, CMD_SET_CLEAR,
 CMD_SET_TAKE, CMD_SET_WEAR, CMD_SET_STORE) = range(6, 14)
SET_CREATE_FROM_WORN, SET_WEAR_STORE_REPLACED = 0x100, 0x10000
KIND_GENERAL, KIND_COSTUME = 0, 1
NO_JOB = 0xFFFF
SET_NAME_BYTES, SET_SLOTS = 24, 20
WHERE_STORED, WHERE_ON_ME, WHERE_AWAY = range(3)
ENTRY_WEARABLE = 0x01
ENTRY_COSTUME = 0x02
UNWORN_BATCH = 24
LIST_START_HEAD = 11  # [type:2][len:2][total:2][max_pieces:2][max_costumes:2][holder_count:1], puis les noms
MAX_FRAME = 32767

# e_armory_result, dans l'ordre du fil.
RESULTS = ["OK", "FAIL", "NO_ACCOUNT", "IN_USE", "NOT_OPEN", "BUSY", "NO_PERMISSION", "NOT_EQUIPMENT", "RENTAL", "BOUND",
           "EQUIP_SWITCH", "NOT_STORABLE", "FULL", "DUPLICATE", "NO_PIECE", "PIECE_AWAY", "INVENTORY_FULL", "OVERWEIGHT",
           "ITEM_GONE", "UNAVAILABLE", "TOO_FAST", "NOT_IN_BAG", "ALREADY_STORED",
           "EQUIP_LOCKED", "NO_SET", "SETS_FULL", "BAD_NAME", "BAD_PLACE", "COSTUMES_FULL"]

# e_armory_log_action (src/map/armory.hpp) : ce qu'une ligne de `armory_log` dit.
LOG = dict(DEPOSIT=1, WITHDRAW=2, RETURN_WAS=3, ROW_DROPPED=4, REGISTERED=5, DEPOSIT_UNWORN=6,
           SET_CREATE=10, SET_RENAME=11, SET_DELETE=12, SET_PLACE=13, SET_CLEAR=14, SET_TAKE=15, SET_WEAR=16, SET_STORE=17,
           STAFF_LIST=20, STAFF_LOG=21, STAFF_RESTORE=22, STAFF_RESTORED=23, STAFF_TRANSITS=24, STAFF_SETTLE=25,
           DUPLICATE_DEPOSIT=30, STORED_AND_HELD=31, UNKNOWN_STATE=32, OUT_NOWHERE=33, BOTH_PLACES=34, CHANGED_UNDER=35, HELD_TWIN=36,
           TRANSIT_TO_BAG=40, TRANSIT_TO_ARMORY=41, TRANSIT_EARLY=42, TRANSIT_STUCK=43)
LOG_NAMES = {value: name for name, value in LOG.items()}


def log_last_id(cur):
    cur.execute("SELECT COALESCE(MAX(`id`), 0) FROM `armory_log`")
    return cur.fetchone()[0]


def log_rows(cur, after_id, user_id=None):
    """Les lignes du journal écrites après `after_id`, dans l'ordre, en dictionnaires."""
    cur.execute("SHOW COLUMNS FROM `armory_log`")
    names = [r[0] for r in cur.fetchall()]
    cur.execute("SELECT * FROM `armory_log` WHERE `id` > %%s%s ORDER BY `id`" % (" AND `user_id` = %s" if user_id else ""),
                (after_id, user_id) if user_id else (after_id,))
    found = []
    for row in cur.fetchall():
        line = dict(zip(names, row))
        line["name"] = LOG_NAMES.get(line["action"], "?%d" % line["action"])
        found.append(line)
    return found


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
                favorite=(item_flags >> 2) & 1,  # Flag.PlaceETCTab, après IsIdentified et IsDamaged : l'étoile
                options=[struct.unpack_from("<hhb", options, 5 * i) for i in range(5)])

# Un set : set_no, kind, order, job, name, puis le piece_no de chaque place.
SET = struct.Struct("<HBHH24s20I")
SET_SIZE = 111
assert SET.size == SET_SIZE


def parse_set(data, offset=0):
    fields = SET.unpack_from(data, offset)
    return dict(set_no=fields[0], kind=fields[1], order=fields[2], job=fields[3], raw_name=fields[4],
                name=fields[4].rstrip(b"\0"), pieces=list(fields[5:]))


def load_lengths():
    text = LENGTHS_FILE.read_text(encoding="utf-8")
    lengths = {int(op, 16): int(n) for op, n in re.findall(r"Entry\{0x([0-9a-fA-F]{4}),\s*(-?\d+)\}", text)}
    if len(lengths) < 500:
        sys.exit("Table des longueurs illisible : %s" % LENGTHS_FILE)
    lengths.update(ARMORY_LENGTHS)
    return lengths


class Wire:
    """Une connexion et son découpage en paquets."""

    def __init__(self, port, lengths, capture=None):
        self.sock = socket.create_connection((GAME_HOST, port), timeout=10)
        self.lengths = lengths
        self.buf = b""
        self.capture = capture  # la liste où noter chaque paquet, dans l'ordre

    def send(self, data):
        if self.capture is not None:
            self.capture.append(("C", data))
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
                    if self.capture is not None:
                        self.capture.append(("S", data))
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

    def __init__(self, userid, name, password, lengths, handshake=True, capture=None, slot=0, enter_timeout=20):
        self.userid, self.name = userid, name
        self.lines = []
        self.status = {}  # type de statut -> dernière valeur reçue
        self.rules = {}  # règles du serveur (ZC 0x0F38)
        self.trace = None  # les paquets reçus pendant une commande de l'armurerie
        self.hat_effects = []  # (aid, allumé, effet) de chaque trame d'effet de coiffe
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
        wire.send(struct.pack("<HB", 0x0066, slot))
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
        self.wire = Wire(map_port, lengths, capture)
        first = ((k0 * k1 + k2) & MASK32)
        self.key = ((first * k1 + k2) & MASK32)
        enter = struct.pack("<HIIII4sB", 0x0436 ^ ((first >> 16) & 0x7FFF), self.account_id, self.char_id, login_id1,
                            int(time.monotonic() * 1000) & MASK32, b"\0" * 4, sex)
        self.wire.send(enter)
        entered = False
        deadline = time.monotonic() + enter_timeout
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
        if opcode == ZC_COUPLESTATUS:
            kind, base, plus = struct.unpack_from("<iii", data, 2)
            self.status[(ZC_COUPLESTATUS, kind)] = (base, plus)
        if opcode == ZC_EQUIPMENT_EFFECT:
            aid, lit = struct.unpack_from("<IB", data, 4)
            for offset in range(9, len(data) - 1, 2):
                self.hat_effects.append((aid, lit, struct.unpack_from("<H", data, offset)[0]))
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
                    before = self.trace[:-1]
                    # Ce que la commande a changé, tel que le client l'apprend.
                    verdict["pieces"] = [parse_entry(d, 4) for o, d in before if o == ZC_ARMORY_PIECE]
                    verdict["gone"] = [struct.unpack_from("<I", d, 4)[0] for o, d in before if o == ZC_ARMORY_PIECE_GONE]
                    verdict["sets"] = [parse_set(d, 4) for o, d in before if o == ZC_ARMORY_SET]
                    verdict["set_sizes"] = [len(d) for o, d in before if o == ZC_ARMORY_SET]
                    verdict["sets_gone"] = [struct.unpack_from("<H", d, 4)[0] for o, d in before if o == ZC_ARMORY_SET_GONE]
                    verdict["set_lists"] = [d for o, d in before if o == ZC_ARMORY_SET_LIST]
                    verdict["trace"] = [p[0] for p in self.trace]
                    verdict["frames"] = before
                    return verdict, packets, [p[0] for p in self.trace]
            raise TimeoutError("%s : pas de verdict pour la commande %d" % (self.name, cmd))
        finally:
            self.trace = None

    def armory_cmd(self, cmd, arg=0):
        self.send_armory(cmd, arg)
        return self.read_armory(cmd)

    def set_cmd(self, cmd, arg=0, tail=b""):
        """Émet une commande de set, avec ce qui suit `arg`, et lit jusqu'à son verdict."""
        body = struct.pack("<BI", cmd, arg & MASK32) + tail
        self.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)
        return self.read_armory(cmd)[0]

    def wear(self, place, position):
        """Enfile à la main la pièce de cette place du sac."""
        self.send(0x0998, struct.pack("<HI", place + 2, position))
        self.drain(0.5)

    def take_off(self, place):
        self.send(0x00AB, struct.pack("<H", place + 2))
        self.drain(0.5)

    def open_armory(self):
        """Ouvre par paquet. Rend (verdict, début, entrées, fin, trames de liste)."""
        verdict, packets, _ = self.armory_cmd(CMD_OPEN)
        start, entries, end, frames = None, [], None, []
        for opcode, data in packets:
            if opcode == ZC_ARMORY_LIST_START:
                total, max_pieces, max_costumes, holder_count = struct.unpack_from("<HHHB", data, 4)
                names = [data[LIST_START_HEAD + 24 * i:LIST_START_HEAD + 24 * (i + 1)].split(b"\0")[0].decode("latin-1")
                         for i in range(holder_count)]
                start = dict(total=total, max_pieces=max_pieces, max_costumes=max_costumes, holders=names, size=len(data))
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


# Une ligne est écrite EN TRANSIT et ne devient rangée ou sortie qu'à l'accusé
# de la sauvegarde du sac, quelques dizaines de millisecondes après le verdict.
# Qui lit la table pour juger d'un geste attend donc cet accusé : il juge l'état
# où le geste aboutit, le même qu'avant. `lot4t`, qui pose des transits que
# rien ne lève, l'éteint et lit la table telle quelle.
SETTLE = True


def settle(cur, timeout=10.0):
    """Attend qu'aucune ligne d'essai ne soit plus en transit. Au bout du délai, rend la main : le contrôle qui suit dira l'écart."""
    if not SETTLE:
        return
    deadline = time.monotonic() + timeout
    while True:
        cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` IN (%s, %s) AND `state` IN (2, 3)", (USER_SHARED, USER_OTHER))
        if cur.fetchone()[0] == 0 or time.monotonic() >= deadline:
            return
        time.sleep(0.02)


def rows(cur, user_id):
    settle(cur)
    cur.execute("SELECT `piece_no`, `state`, `nameid`, `unique_id`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s ORDER BY `piece_no`", (user_id,))
    return list(cur.fetchall())


def places_of(cur, unique_id, char_ids):
    """Où cet exemplaire existe : sacs des personnages d'essai et armurerie rangée."""
    found = []
    settle(cur)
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
    a.command("@setbattleflag armory_max_pieces %d" % DEFAULT_MAX_PIECES)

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
    # Le sort de la ligne se tire des sets : un set cite la chemise.
    cur.execute("INSERT INTO `armory_set` (`user_id`, `set_no`, `name`) VALUES (%s, 900, 'lot1')", (USER_SHARED,))
    cur.execute("INSERT INTO `armory_set_slot` (`user_id`, `set_no`, `slot`, `piece_no`) VALUES (%s, 900, 4, %s)", (USER_SHARED, stored["shirt"]))
    line, _ = a.armory("take %d" % stored["shirt"])
    check(verdict(line) == "OK", "retirer la chemise, qu'un set cite : OK", line)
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
    for table in ("armory_set_slot", "armory_set"):
        cur.execute("DELETE FROM `%s` WHERE `user_id` = %%s" % table, (USER_SHARED,))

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
    settle(cur)
    cur.execute("SELECT `state`, `nameid`, `refine`, `unique_id`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s",
                (USER_SHARED, piece_no))
    return cur.fetchone()


def count_rows(cur):
    settle(cur)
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


def verdicts_within(player, cmd, seconds):
    """Les verdicts de `cmd` reçus pendant `seconds` secondes."""
    results = []
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        got = player.wire.packet(0.3)
        if got is None:
            continue
        player.note(got)
        if got[0] == ZC_ARMORY_VERDICT and got[1][4] == cmd:
            results.append(RESULTS[got[1][5]] if got[1][5] < len(RESULTS) else "?")
    return results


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

    # Le jeu d'essai dépasse le plafond des pièces de la conf : c'est l'armurerie d'un compte qui tenait plus
    # que le plafond quand il a baissé. Rien ne s'y perd, la liste part entière, les retraits passent.
    print("\n— La liste de %d pièces, en morceaux, au-dessus du plafond de %d —" % (SEED_COUNT, DEFAULT_MAX_PIECES))
    check(SEED_COUNT > DEFAULT_MAX_PIECES, "le jeu d'essai dépasse le plafond des pièces de la conf", (SEED_COUNT, DEFAULT_MAX_PIECES))
    started = time.monotonic()
    v, start, entries, end, frames = a.open_armory()
    elapsed = time.monotonic() - started
    check(v["result"] == "OK" and v["count"] == SEED_COUNT, "ouvrir : OK, %d pièces annoncées par le verdict" % SEED_COUNT, v)
    check(start is not None and start["total"] == SEED_COUNT and start["max_pieces"] == DEFAULT_MAX_PIECES and start["max_costumes"] == DEFAULT_MAX_COSTUMES and
          start["size"] == LIST_START_HEAD + 24 * len(start["holders"]),
          "le début annonce le compte et les deux plafonds, sur 11 octets avant les noms", start)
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
    check(not any(e["flags"] & ENTRY_COSTUME for e in entries), "aucune pièce de l'amorçage ne porte le drapeau « costume »",
          [e for e in entries if e["flags"] & ENTRY_COSTUME][:3])
    blob = b"".join(frames)
    uids = [SEED_UID + n for n in range(1, SEED_COUNT + 1)] + [UID_BASE + k for k in (2, 3, 8, 900, 901)]
    check(not any(struct.pack("<Q", uid) in blob for uid in uids), "aucun unique_id dans les trames", "")
    wire_bytes = start["size"] + len(blob) + 6
    packed = len(zlib.compress(blob, 6))
    print("     mesure : %d octets sur le fil (%d par pièce), reçus en %.0f ms ; zlib les ramènerait à %d (%.0f %%)"
          % (wire_bytes, ENTRY_SIZE, elapsed * 1000, packed, 100.0 * packed / len(blob)))

    print("\n— Au-dessus du plafond, et les cibles forgées —")
    v, packets, _ = paced(a, CMD_DEPOSIT, sword + 2)
    check(v["result"] == "FULL" and packets == [] and v["piece_no"] == 0, "déposer au-dessus du plafond : FULL, sans différence", v)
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
    v, packets, _ = paced(a, CMD_DEPOSIT, sword + 2)
    check(v["result"] == "FULL" and packets == [] and count_rows(cur) == SEED_COUNT - 1,
          "un retrait ne ramène pas sous le plafond : déposer reste FULL, et aucune ligne ne part", (v, count_rows(cur)))
    # La place d'une pièce, pour la suite du scénario.
    a.command("@setbattleflag armory_max_pieces %d" % SEED_COUNT)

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
    # Ranger une pièce portée la retire du personnage : sous les refus qu'il
    # rencontrerait en la retirant à la main.
    a.command("@kill")
    v, packets, _ = paced(a, CMD_DEPOSIT_PIECE, PIECE_KNIFE)
    check(v["result"] == "EQUIP_LOCKED" and packets == [] and row_of(cur, PIECE_KNIFE)[0] == 1,
          "mort, la pièce portée ne se range pas par son numéro : EQUIP_LOCKED", v)
    v, packets, _ = paced(a, CMD_DEPOSIT, knife + 2)
    check(v["result"] == "EQUIP_LOCKED" and packets == [], "ni par sa place du sac : EQUIP_LOCKED", v)
    check(bag_state(a)[knife][1] == EQP_HAND_R, "elle est restée portée", bag_state(a)[knife])
    a.command("@alive")
    a.drain(0.5)
    lines = a.command("@refineui")
    v, packets, _ = paced(a, CMD_WITHDRAW, PIECE_KEPT)
    check(v["result"] == "BUSY" and packets == [] and row_of(cur, PIECE_KEPT)[0] == 0,
          "interface de raffinage ouverte : BUSY, la ligne ne bouge pas", (v, lines))
    a.send(0x0AA4)
    a.drain(0.5)
    v, packets, _ = paced(a, CMD_DEPOSIT_PIECE, PIECE_KNIFE)
    check(v["result"] == "OK" and v["piece_no"] == PIECE_KNIFE and row_of(cur, PIECE_KNIFE)[0] == 0,
          "vivant et libre, une pièce portée se range : elle est retirée du personnage", v)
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
    results = verdicts_within(a, CMD_WITHDRAW, 3.0)
    served, refused = results.count("NO_PIECE"), results.count("TOO_FAST")
    # Le refus a sa propre cadence : deux verdicts par seconde, pas un par paquet.
    check(served + refused == len(results) and 6 <= served <= 8 and 1 <= refused <= 5,
          "%d retraits d'affilée : %d servis, %d TOO_FAST, %d sans réponse" % (burst, served, refused, burst - len(results)), results)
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
    a.command("@setbattleflag armory_max_pieces %d" % DEFAULT_MAX_PIECES)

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


# ── Lot 3 : les sets ────────────────────────────────────────────────────────

EQP_GARMENT, EQP_ARMOR, EQP_HAND_L = 4, 16, 32
# slot = étage * 10 + place ; la place est le rang du bit d'emplacement.
SLOT_WEAPON, SLOT_GARMENT, SLOT_ACC_R, SLOT_ARMOR, SLOT_ACC_L, SLOT_HEAD_MID = 1, 2, 3, 4, 7, 9
COSTUME = 10
SET_PACE_S = 1.1  # au-dessus de l'intervalle de la cadence des gestes de set (1 s)
NOBODY = "Zq#Aucun~Nom#qZ"  # un nom qu'aucun personnage ne peut porter
SET_PACED = (CMD_SET_CREATE, CMD_SET_DELETE, CMD_SET_TAKE, CMD_SET_WEAR, CMD_SET_STORE)
SP_WEIGHT, SP_MAXWEIGHT = 24, 25
ANVIL = 986  # un objet lourd qui s'empile
SANDALS, RING, COSTUME_GLASSES = 2402, 2601, 19504


def set_name(text):
    """Le nom tel qu'il part : 24 octets, complétés de zéros."""
    raw = text if isinstance(text, bytes) else text.encode("utf-8")
    return raw.ljust(SET_NAME_BYTES, b"\0")[:SET_NAME_BYTES]


def set_rows(cur, user_id=USER_SHARED):
    """Les sets en base : {set_no: {name, kind, order, job, slots: {slot: piece_no}}}."""
    cur.execute("SELECT `set_no`, `name`, `kind`, `sort_order`, `job` FROM `armory_set` WHERE `user_id` = %s", (user_id,))
    sets = {r[0]: dict(name=bytes(r[1]), kind=r[2], order=r[3], job=r[4], slots={}) for r in cur.fetchall()}
    cur.execute("SELECT `set_no`, `slot`, `piece_no` FROM `armory_set_slot` WHERE `user_id` = %s", (user_id,))
    for set_no, slot, piece_no in cur.fetchall():
        sets.setdefault(set_no, dict(orphan=True, slots={}))["slots"][slot] = piece_no
    return sets


def piece_states(cur, user_id=USER_SHARED):
    """{piece_no: (state, holder_char)}."""
    settle(cur)
    cur.execute("SELECT `piece_no`, `state`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s", (user_id,))
    return {r[0]: (r[1], r[2]) for r in cur.fetchall()}


def row_by_uid(cur, unique_id, user_id=USER_SHARED):
    settle(cur)
    cur.execute("SELECT `piece_no`, `state`, `refine` FROM `armory_piece` WHERE `user_id` = %s AND `unique_id` = %s", (user_id, unique_id))
    return cur.fetchone()


def bag_place(player, prefix):
    """La place du sac de la pièce dont les champs commencent par `prefix`, et où elle est portée ; (None, 0) si elle n'y est pas."""
    found = [(place, s[1]) for place, s in bag_state(player).items() if s[0].startswith(prefix)]
    return found[0] if len(found) == 1 else (None, 0)


def cmd_lot3(_args=None):
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    char_ids = list(chars.values())
    check = Check()

    def sc(player, cmd, arg=0, tail=b"", pace=PACE_S):
        # Créer et supprimer un set sont à la cadence des gestes de set.
        time.sleep(SET_PACE_S if pace == PACE_S and cmd in SET_PACED else pace)
        return player.set_cmd(cmd, arg, tail)

    def place(player, set_no, slot, piece_no):
        return sc(player, CMD_SET_PLACE, set_no | slot << 16, struct.pack("<I", piece_no))

    def deposit(player, prefix):
        where, _ = bag_place(player, prefix)
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_DEPOSIT, (where if where is not None else 9000) + 2)[0]

    def withdraw(player, piece_no):
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_WITHDRAW, piece_no)[0]

    def untouched(v):
        return v["pieces"] == [] and v["gone"] == [] and v["sets"] == [] and v["sets_gone"] == []

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    a.command("@item %d 1" % SANDALS)
    a.command("@item %d 1" % RING)
    a.command("@item %d 1" % COSTUME_GLASSES)
    char_a = a.char_id

    print("\n— Avant d'ouvrir —")
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name("Chasse"))
    check(v["result"] == "NOT_OPEN" and untouched(v) and set_rows(cur) == {}, "créer un set sans ouvrir : NOT_OPEN", v)

    print("\n— L'ouverture donne la liste des sets —")
    v, start, entries, end, _frames = a.open_armory()
    lists = v["set_lists"]
    check(v["result"] == "OK" and len(lists) == 1 and len(lists[0]) == 8 and struct.unpack_from("<HH", lists[0], 4) == (60, 0),
          "ouvrir : OK, une liste de sets vide qui annonce le plafond de 60", (v["result"], lists))
    trace = v["trace"]
    check(ZC_ARMORY_SET_LIST in trace and trace.index(ZC_ARMORY_SET_LIST) == trace.index(ZC_ARMORY_LIST_END) + 1 and trace[-1] == ZC_ARMORY_VERDICT,
          "elle part après la fin de la liste des pièces, avant le verdict", ["%04x" % o for o in trace])

    print("\n— Créer, nommer —")
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name("  Chasse  "))
    s = v["sets"][0] if v["sets"] else {}
    check(v["result"] == "OK" and v["piece_no"] == 1 and v["set_sizes"] == [115] and v["pieces"] == [],
          "créer un set vide : OK, le verdict rend son numéro, une différence de 115 octets", v)
    check(s and (s["set_no"], s["name"], s["kind"], s["order"], s["job"]) == (1, b"Chasse", KIND_GENERAL, 1, NO_JOB) and not any(s["pieces"]),
          "le set porte son nom sans les blancs des bords, aucun job, aucune place tenue", s)
    check(set_rows(cur).get(1, {}).get("name") == b"Chasse", "il est en base", set_rows(cur))
    bad = [(b"", "vide"), (b"    ", "que des blancs"), (b"a\x01b", "caractère de contrôle"), (b"\xc3", "UTF-8 coupé"),
           (b"\xe9t\xe9", "latin-1"), (b"x" * 23 + b"\xc3", "caractère coupé par la limite"), (b"\xc2\x85", "contrôle C1"),
           (b"\xed\xa0\x80", "demi-codet")]
    for raw, label in bad:
        v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name(raw))
        check(v["result"] == "BAD_NAME" and v["piece_no"] == 0 and untouched(v), "nom refusé (%s) : BAD_NAME" % label, v)
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, b"abc")
    check(v["result"] == "FAIL" and untouched(v), "créer sans le nom entier (trame de 12 octets) : FAIL", v)
    v = sc(a, CMD_SET_CREATE, 0x200, set_name("Bits"))
    check(v["result"] == "FAIL" and untouched(v), "un drapeau inconnu dans l'argument : FAIL", v)
    v = sc(a, CMD_SET_CREATE, 2, set_name("Genre"))
    check(v["result"] == "FAIL" and untouched(v), "un genre inconnu : FAIL", v)
    check(len(set_rows(cur)) == 1, "la table n'a pas bougé après les refus", set_rows(cur))
    full = ("é" * 12).encode("utf-8")
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name(full))
    check(v["result"] == "OK" and v["piece_no"] == 2 and v["sets"] and v["sets"][0]["raw_name"] == full and set_rows(cur)[2]["name"] == full,
          "un nom de 24 octets d'UTF-8 passe entier, sans terminateur, et revient octet pour octet", v)
    v = sc(a, CMD_SET_RENAME, 2, set_name("Ville"))
    check(v["result"] == "OK" and v["piece_no"] == 2 and v["sets"] and v["sets"][0]["name"] == b"Ville" and set_rows(cur)[2]["name"] == b"Ville",
          "renommer : OK, le set revient sous son nouveau nom", v)
    v = sc(a, CMD_SET_RENAME, 999, set_name("Rien"))
    check(v["result"] == "NO_SET" and untouched(v), "renommer un set inconnu : NO_SET", v)
    v = sc(a, CMD_SET_RENAME, 2, set_name(b"\x02"))
    check(v["result"] == "BAD_NAME" and set_rows(cur)[2]["name"] == b"Ville", "renommer d'un nom refusé : BAD_NAME", v)

    print("\n— Composer —")
    no = {}
    for label, prefix in (("sword", "1101 +7"), ("shirt", "2301 +"), ("hood", "2501 +1"), ("sandals", "%d " % SANDALS),
                          ("ring", "%d " % RING), ("glasses", "%d " % COSTUME_GLASSES)):
        v = deposit(a, prefix)
        ok = check(v["result"] == "OK" and v["piece_no"] != 0, "ranger %s : OK" % label, v)
        no[label] = v["piece_no"]
        if ok and label == "ring":
            check(v["pieces"] and not v["pieces"][0]["flags"] & ENTRY_WEARABLE, "l'anneau n'est pas pour un novice (il éprouvera « non portable »)", v["pieces"])
    for label, slot in (("sword", SLOT_WEAPON), ("shirt", SLOT_ARMOR), ("hood", SLOT_GARMENT), ("ring", SLOT_ACC_R)):
        v = place(a, 1, slot, no[label])
        check(v["result"] == "OK" and v["piece_no"] == 1 and v["sets"] and v["sets"][0]["pieces"][slot] == no[label] and v["gone"] == [],
              "poser %s à sa place : OK, le set revient avec la place tenue" % label, v)
    v = place(a, 1, SLOT_ACC_L, no["ring"])
    s = v["sets"][0]["pieces"] if v["sets"] else []
    check(v["result"] == "OK" and s and s[SLOT_ACC_L] == no["ring"] and s[SLOT_ACC_R] == 0,
          "poser l'anneau à l'autre place d'accessoire : il quitte la première, une pièce tient une place par set", v)
    v = place(a, 1, COSTUME + SLOT_HEAD_MID, no["glasses"])
    check(v["result"] == "OK" and v["sets"] and v["sets"][0]["pieces"][COSTUME + SLOT_HEAD_MID] == no["glasses"],
          "un costume se pose à l'étage Costume", v)
    wanted = {SLOT_WEAPON: no["sword"], SLOT_ARMOR: no["shirt"], SLOT_GARMENT: no["hood"], SLOT_ACC_L: no["ring"],
              COSTUME + SLOT_HEAD_MID: no["glasses"]}
    check(set_rows(cur)[1]["slots"] == wanted, "en base, le set tient ses cinq places", set_rows(cur)[1])
    refused = [
        ("l'épée à la place de l'armure", CMD_SET_PLACE, 1 | SLOT_ARMOR << 16, no["sword"], "BAD_PLACE"),
        ("le costume à l'étage Général", CMD_SET_PLACE, 1 | SLOT_HEAD_MID << 16, no["glasses"], "BAD_PLACE"),
        ("l'épée à l'étage Costume", CMD_SET_PLACE, 1 | (COSTUME + SLOT_HEAD_MID) << 16, no["sword"], "BAD_PLACE"),
        ("une place hors du set (20)", CMD_SET_PLACE, 1 | 20 << 16, no["sword"], "BAD_PLACE"),
        ("une place que l'étage Costume n'a pas (11)", CMD_SET_PLACE, 1 | 11 << 16, no["sword"], "BAD_PLACE"),
        ("un argument qui déborde", CMD_SET_PLACE, 1 | SLOT_WEAPON << 16 | 1 << 24, no["sword"], "BAD_PLACE"),
        ("une pièce inconnue", CMD_SET_PLACE, 1 | SLOT_WEAPON << 16, 999999, "NO_PIECE"),
        ("la pièce 0", CMD_SET_PLACE, 1 | SLOT_WEAPON << 16, 0, "NO_PIECE"),
        ("un set inconnu", CMD_SET_PLACE, 999 | SLOT_WEAPON << 16, no["sword"], "NO_SET"),
        ("le set 0", CMD_SET_PLACE, 0 | SLOT_WEAPON << 16, no["sword"], "NO_SET"),
    ]
    for label, cmd, arg, piece_no, want in refused:
        v = sc(a, cmd, arg, struct.pack("<I", piece_no))
        check(v["result"] == want and untouched(v), "poser %s : %s" % (label, want), v)
    v = sc(a, CMD_SET_PLACE, 1 | SLOT_WEAPON << 16)
    check(v["result"] == "FAIL" and untouched(v), "poser sans numéro de pièce (trame de 9 octets) : FAIL", v)
    v = sc(a, CMD_SET_CLEAR, 1 | 25 << 16)
    check(v["result"] == "BAD_PLACE" and untouched(v), "ôter une place hors du set : BAD_PLACE", v)
    v = sc(a, CMD_SET_CLEAR, 999 | SLOT_WEAPON << 16)
    check(v["result"] == "NO_SET" and untouched(v), "ôter dans un set inconnu : NO_SET", v)
    check(set_rows(cur)[1]["slots"] == wanted, "la table n'a pas bougé après les refus", set_rows(cur)[1])
    v = place(a, 2, SLOT_WEAPON, no["sword"])
    check(v["result"] == "OK" and set_rows(cur)[2]["slots"] == {SLOT_WEAPON: no["sword"]} and set_rows(cur)[1]["slots"] == wanted,
          "D3 : la même épée sert un second set, sans quitter le premier", v)

    print("\n— Le sort d'une ligne se tire des sets —")
    v = withdraw(a, no["sandals"])
    check(v["result"] == "OK" and v["gone"] == [no["sandals"]] and v["pieces"] == [] and no["sandals"] not in piece_states(cur),
          "retirer une pièce hors set : sa ligne part", v)
    v = withdraw(a, no["sword"])
    e = v["pieces"][0] if v["pieces"] else {}
    check(v["result"] == "OK" and v["gone"] == [] and e and (e["piece_no"], e["where"]) == (no["sword"], WHERE_ON_ME) and e["index"] != 0 and
          piece_states(cur).get(no["sword"]) == (1, char_a),
          "retirer une pièce que deux sets citent : sa ligne reste, marquée sortie, et la différence la dit « sur moi »", v)
    v = sc(a, CMD_SET_CLEAR, 1 | SLOT_WEAPON << 16)
    check(v["result"] == "OK" and v["gone"] == [] and v["sets"] and v["sets"][0]["pieces"][SLOT_WEAPON] == 0 and no["sword"] in piece_states(cur),
          "l'ôter du premier set : un autre la cite encore, sa ligne reste", v)
    v = sc(a, CMD_SET_CLEAR, 2 | SLOT_WEAPON << 16)
    check(v["result"] == "OK" and v["gone"] == [no["sword"]] and no["sword"] not in piece_states(cur),
          "l'ôter du second : sortie et plus citée par aucun set, sa ligne part", v)
    check(bag_place(a, "1101 +7")[0] is not None, "l'épée, elle, est toujours dans le sac", bag_state(a))
    old_sword = no["sword"]
    v = deposit(a, "1101 +7")
    no["sword"] = v["piece_no"]
    check(v["result"] == "OK" and no["sword"] > old_sword, "rangée de nouveau, elle reçoit un numéro neuf", v)
    place(a, 1, SLOT_WEAPON, no["sword"])
    wanted[SLOT_WEAPON] = no["sword"]
    in_set = [no[k] for k in ("sword", "shirt", "hood", "ring", "glasses")]

    print("\n— Prendre —")
    v = sc(a, CMD_SET_TAKE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["piece_no"] == 1 and v["count"] == 5 and v["remaining"] == 0,
          "prendre le set : OK, cinq pièces, aucune laissée", v)
    check(sorted(e["piece_no"] for e in v["pieces"]) == sorted(in_set) and all(e["where"] == WHERE_ON_ME and e["index"] != 0 for e in v["pieces"]) and
          v["gone"] == [] and v["sets"] == [],
          "une différence par pièce, « sur moi », à sa place du sac ; aucune ligne ne part, le set ne change pas", v["pieces"])
    trace = v["trace"]
    check(trace[-1] == ZC_ARMORY_VERDICT and trace.index(ZC_ARMORY_PIECE) > 0 and all(o in (ZC_ARMORY_PIECE, ZC_ARMORY_VERDICT) for o in trace[trace.index(ZC_ARMORY_PIECE):]),
          "les trames du sac d'abord, puis les différences, puis le verdict", ["%04x" % o for o in trace])
    states = piece_states(cur)
    check(all(states.get(n) == (1, char_a) for n in in_set), "en base, les cinq lignes sont sorties, tenues par ce personnage", states)
    v = sc(a, CMD_SET_TAKE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 0 and untouched(v), "le prendre deux fois : OK, rien à prendre", v)

    print("\n— Ranger : les pièces portées et celles du sac —")
    a.wear(bag_place(a, "1101 +7")[0], 2)
    a.wear(bag_place(a, "2501 +1")[0], EQP_GARMENT)
    check(bag_place(a, "1101 +7")[1] == 2 and bag_place(a, "2501 +1")[1] == EQP_GARMENT and bag_place(a, "2301 +")[1] == 0,
          "le personnage porte l'épée et la capuche ; la chemise, l'anneau et le costume sont au sac", bag_state(a))
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 5 and v["remaining"] == 0 and
          sorted(e["piece_no"] for e in v["pieces"]) == sorted(in_set) and all(e["where"] == WHERE_STORED for e in v["pieces"]),
          "ranger le set : les cinq pièces reviennent, portées comprises", v)
    states = piece_states(cur)
    check(all(states.get(n) == (0, 0) for n in in_set) and bag_place(a, "1101 +7")[0] is None and bag_place(a, "2301 +")[0] is None,
          "en base elles sont rangées, et le sac ne les a plus", states)
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 0 and untouched(v), "le ranger deux fois : OK, rien à ranger", v)

    print("\n— Prendre refuse d'un bloc : les cases —")
    a.command("@item %d %d" % (FILLER_ID, FILLER_COUNT), timeout=20)
    fillers = [p for p, s in bag_state(a).items() if s[0].startswith("%d +0" % FILLER_ID) and s[1] == 0][:2]
    for where in fillers:
        time.sleep(PACE_S)
        a.armory_cmd(CMD_DEPOSIT, where + 2)
    before = bag_state(a)
    states = piece_states(cur)
    v = sc(a, CMD_SET_TAKE, 1, pace=SET_PACE_S)
    check(v["result"] == "INVENTORY_FULL" and v["count"] == 0 and untouched(v), "deux cases libres pour cinq pièces : INVENTORY_FULL, et il le dit", v)
    check(bag_state(a) == before and piece_states(cur) == states, "rien n'a bougé : ni le sac, ni la table", "")
    v = sc(a, CMD_SET_WEAR, 1, pace=SET_PACE_S)
    check(v["result"] == "INVENTORY_FULL" and untouched(v) and bag_state(a) == before and piece_states(cur) == states,
          "le porter demande trois cases (ni l'anneau ni la chemise non identifiée ne sont pour lui) : INVENTORY_FULL, rien n'a bougé", v)
    a.command("@delitem %d %d" % (FILLER_ID, FILLER_COUNT), timeout=20)
    a.drain(1.0)

    print("\n— Prendre refuse d'un bloc : le poids —")
    weight = a.status.get(SP_WEIGHT)
    a.command("@item %d 1" % ANVIL)
    a.drain(0.5)
    unit = (a.status.get(SP_WEIGHT) or 0) - (weight or 0)
    room = (a.status.get(SP_MAXWEIGHT) or 0) - (a.status.get(SP_WEIGHT) or 0)
    ballast = room // unit if unit > 0 else 0
    check(unit > 0 and ballast > 0, "le poids se lit : %s sur %s, une enclume pèse %s" % (a.status.get(SP_WEIGHT), a.status.get(SP_MAXWEIGHT), unit), a.status)
    a.command("@item %d %d" % (ANVIL, ballast))
    a.drain(0.5)
    before = bag_state(a)
    v = sc(a, CMD_SET_TAKE, 1, pace=SET_PACE_S)
    check(v["result"] == "OVERWEIGHT" and v["count"] == 0 and untouched(v), "le sac ne porte plus le poids du set : OVERWEIGHT, et il le dit", (v, a.status))
    check(bag_state(a) == before and piece_states(cur) == states, "rien n'a bougé", "")
    a.command("@delitem %d %d" % (ANVIL, ballast + 1))
    a.drain(0.5)

    print("\n— Prendre et porter —")
    a.wear(bag_place(a, "1201 +3")[0], 2)
    check(bag_place(a, "1201 +3")[1] == 2, "le personnage porte sa dague", bag_state(a))
    v = sc(a, CMD_SET_WEAR, 1 | SET_WEAR_STORE_REPLACED, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["piece_no"] == 1 and v["count"] == 3 and v["remaining"] == 2,
          "prendre et porter : OK, trois pièces portées, l'anneau (pas pour un novice) et la chemise (non identifiée) laissés rangés", v)
    worn = {label: bag_place(a, prefix)[1] for label, prefix in (("sword", "1101 +7"), ("hood", "2501 +1"), ("glasses", "%d " % COSTUME_GLASSES))}
    check(worn == dict(sword=2, hood=EQP_GARMENT, glasses=0x800), "l'épée, la capuche et le costume sont portés, chacun à sa place", worn)
    states = piece_states(cur)
    check(states.get(no["ring"]) == (0, 0) and bag_place(a, "%d " % RING)[0] is None and
          states.get(no["shirt"]) == (0, 0) and bag_place(a, "2301 +")[0] is None,
          "une pièce non portable n'empêche pas le reste : ni l'anneau ni la chemise n'ont quitté l'armurerie", states)
    knife_row = row_by_uid(cur, UID_BASE + 3)
    check(knife_row is not None and knife_row[1] == 0 and bag_place(a, "1201 +3")[0] is None,
          "D9, case cochée : la dague que l'épée remplace est rangée à l'armurerie", knife_row)
    by_no = {e["piece_no"]: e for e in v["pieces"]}
    check(knife_row and by_no.get(knife_row[0], {}).get("where") == WHERE_STORED and
          all(by_no.get(no[k], {}).get("where") == WHERE_ON_ME and by_no[no[k]]["wear"] != 0 for k in ("sword", "hood", "glasses")) and len(v["pieces"]) == 4,
          "les différences le disent : trois pièces « sur moi » et portées, la dague rangée, rien d'autre", v["pieces"])
    a.command("@refine %d 2" % EQP_GARMENT)
    a.drain(0.5)
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    hood_row = row_by_uid(cur, UID_BASE + 8)
    check(v["result"] == "OK" and v["count"] == 3 and v["remaining"] == 0 and hood_row and hood_row[1:] == (0, 3) and
          any(e["piece_no"] == no["hood"] and e["refine"] == 3 for e in v["pieces"]),
          "une pièce qui revient modifiée (capuche raffinée en la portant) : sa ligne reprend l'objet tel qu'il revient", (v, hood_row))

    v = withdraw(a, knife_row[0] if knife_row else 0)
    check(v["result"] == "OK" and v["gone"] == [knife_row[0] if knife_row else 0], "la dague, hors set, ressort et perd sa ligne", v)
    a.wear(bag_place(a, "1201 +3")[0], 2)
    v = sc(a, CMD_SET_WEAR, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 3 and v["remaining"] == 2 and bag_place(a, "1201 +3") == (bag_place(a, "1201 +3")[0], 0) and
          bag_place(a, "1201 +3")[0] is not None and row_by_uid(cur, UID_BASE + 3) is None,
          "D9, case décochée : la dague remplacée reste au sac, sans ligne", (v, bag_state(a)))

    print("\n— Une pièce sortie puis détruite : le set reste utilisable —")
    a.command("@delitem 1101 1")
    a.drain(0.5)
    check(bag_place(a, "1101 +7")[0] is None and piece_states(cur).get(no["sword"]) == (1, char_a),
          "l'épée du set est détruite hors de l'armurerie : sa ligne dit toujours « sortie »", piece_states(cur))
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 2 and v["remaining"] == 1, "ranger : les deux pièces que j'ai reviennent, l'épée introuvable se compte à part", v)
    v = sc(a, CMD_SET_WEAR, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 2 and v["remaining"] == 3, "porter : le reste se porte ; l'épée, l'anneau et la chemise sont laissés", v)
    a.send_armory(CMD_CLOSE)
    time.sleep(5.0)
    v, start, entries, end, _frames = a.open_armory()
    ghost = [e for e in entries if e["piece_no"] == no["sword"]]
    check(v["result"] == "OK" and ghost and ghost[0]["where"] == WHERE_AWAY and start["holders"] == [ACCOUNTS[0][2]] and ghost[0]["holder"] == 1,
          "à la réouverture elle est « ailleurs », sous le nom de qui l'a sortie", (ghost, start))
    listed = {s["set_no"]: s for s in (parse_set(v["set_lists"][0], 8 + SET_SIZE * i) for i in range(struct.unpack_from("<H", v["set_lists"][0], 6)[0]))}
    check(sorted(listed) == [1, 2] and listed[1]["pieces"][SLOT_WEAPON] == no["sword"] and listed[1]["name"] == b"Chasse" and listed[2]["name"] == b"Ville",
          "la liste des sets revient entière, par rang, avec leurs places", listed)

    print("\n— Mort : l'équipement ne se change pas —")
    states = piece_states(cur)
    before = bag_state(a)
    a.command("@kill")
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    check(v["result"] == "EQUIP_LOCKED" and untouched(v) and piece_states(cur) == states, "ranger un set porté : EQUIP_LOCKED, d'un bloc, rien n'est rangé", v)
    v = sc(a, CMD_SET_WEAR, 1, pace=SET_PACE_S)
    check(v["result"] == "EQUIP_LOCKED" and untouched(v) and piece_states(cur) == states, "le porter : EQUIP_LOCKED", v)
    check(bag_state(a) == before, "le sac n'a pas bougé", "")
    a.command("@alive")
    a.drain(0.5)
    v = sc(a, CMD_SET_CLEAR, 1 | SLOT_WEAPON << 16)
    check(v["result"] == "OK" and v["gone"] == [no["sword"]] and no["sword"] not in piece_states(cur),
          "ôter la pièce détruite de sa place : sa ligne part, le set redevient complet", v)
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 2 and v["remaining"] == 0, "vivant, le set se range", v)
    in_set = [no[k] for k in ("shirt", "hood", "ring", "glasses")]

    print("\n— Photographier ce que je porte —")
    a.wear(bag_place(a, "1201 +3")[0], 2)
    a.wear(bag_place(a, "2101 ")[0], EQP_HAND_L)
    before = bag_state(a)
    check(bag_place(a, "1201 +3")[1] == 2 and bag_place(a, "2101 ")[1] == EQP_HAND_L, "le personnage porte sa dague et un bouclier de location", before)
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL | SET_CREATE_FROM_WORN, set_name("Photo"))
    s = v["sets"][0] if v["sets"] else {}
    e = v["pieces"][0] if len(v["pieces"]) == 1 else {}
    check(v["result"] == "OK" and v["piece_no"] == 3 and v["count"] == 1 and v["remaining"] == 1,
          "créer depuis ce que je porte : OK, une place photographiée, la location refusée (D5) comptée à part", v)
    check(s and e and s["pieces"][SLOT_WEAPON] == e["piece_no"] and sum(1 for p in s["pieces"] if p) == 1 and s["job"] == JOB_NOVICE and s["kind"] == KIND_GENERAL,
          "le set porte la dague à la place de l'arme, et le job du personnage", s)
    check(e and e["where"] == WHERE_ON_ME and e["wear"] == 2 and e["index"] == bag_place(a, "1201 +3")[0] + 2,
          "la dague reçoit une ligne « sur moi », portée, à sa place du sac", e)
    knife_row = row_by_uid(cur, UID_BASE + 3)
    check(bag_state(a) == before and knife_row is not None and knife_row[1] == 1 and row_by_uid(cur, UID_BASE + 4) is None,
          "rien n'a bougé : le sac est le même, la ligne de la dague naît sortie, la location n'a pas de ligne", (knife_row, row_by_uid(cur, UID_BASE + 4)))
    v = sc(a, CMD_SET_DELETE, 3)
    check(v["result"] == "OK" and v["sets_gone"] == [3] and v["gone"] == [knife_row[0] if knife_row else 0] and row_by_uid(cur, UID_BASE + 3) is None and bag_state(a) == before,
          "supprimer ce set : la ligne de la dague, sortie et plus citée, part ; la dague reste portée", v)
    v = sc(a, CMD_SET_CREATE, KIND_COSTUME | SET_CREATE_FROM_WORN, set_name("Look"))
    s = v["sets"][0] if v["sets"] else {}
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 0 and s and s["kind"] == KIND_COSTUME and s["job"] == NO_JOB and not any(s["pieces"]),
          "un set Costume ne photographie que l'étage Costume : vide ici, et sans job", v)
    look = v["piece_no"]

    print("\n— Le plafond de sets (D8) —")
    a.command("@setbattleflag armory_max_sets %d" % len(set_rows(cur)))
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name("Trop"))
    check(v["result"] == "SETS_FULL" and untouched(v), "au plafond : SETS_FULL", v)
    a.command("@setbattleflag armory_max_sets 60")
    v = sc(a, CMD_SET_DELETE, look)
    check(v["result"] == "OK" and v["sets_gone"] == [look] and sorted(set_rows(cur)) == [1, 2], "supprimer un set vide : OK", v)
    v = sc(a, CMD_SET_DELETE, 999)
    check(v["result"] == "NO_SET" and untouched(v), "supprimer un set inconnu : NO_SET", v)

    print("\n— D'un compte de jeu à l'autre (D6) —")
    a.send_armory(CMD_CLOSE)
    b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    v, start_b, entries_b, _end, _frames = b.open_armory()
    wearable_b = [e["piece_no"] for e in entries_b if e["piece_no"] in in_set and e["flags"] & ENTRY_WEARABLE]
    check(v["result"] == "OK" and struct.unpack_from("<H", v["set_lists"][0], 6)[0] == 2 and len(wearable_b) >= 3,
          "le second compte de jeu ouvre : il voit les deux sets, et peut porter %d des 4 pièces du premier" % len(wearable_b), v["result"])
    v = sc(b, CMD_SET_WEAR, 1 | SET_WEAR_STORE_REPLACED, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == len(wearable_b) and v["remaining"] == 4 - len(wearable_b),
          "il prend et porte le set rangé par le premier : « Ranger » ici, « Prendre et porter » là", v)
    check(bag_place(b, "2501 +3")[1] == EQP_GARMENT and piece_states(cur).get(no["hood"]) == (1, b.char_id) and
          piece_states(cur).get(no["shirt"]) == (0, 0),
          "la capuche rangée par le premier est portée par le second, et la ligne le nomme ; la chemise non identifiée reste rangée", (bag_state(b), piece_states(cur)))
    b.send_armory(CMD_CLOSE)
    time.sleep(5.0)
    v, start, entries, _end, _frames = a.open_armory()
    away = [e for e in entries if e["piece_no"] in wearable_b]
    check(v["result"] == "OK" and len(away) == len(wearable_b) and all(e["where"] == WHERE_AWAY and start["holders"][e["holder"] - 1] == ACCOUNTS[1][2] for e in away),
          "le premier rouvre : ces pièces sont « ailleurs », chez le second, par son nom", (away, start))
    states = piece_states(cur)
    v = sc(a, CMD_SET_WEAR, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 4 and v["pieces"] == [] and piece_states(cur) == states,
          "porter un set dont les pièces sont ailleurs : OK, rien à porter, tout est compté absent", v)
    v = sc(a, CMD_SET_STORE, 1, pace=SET_PACE_S)
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == len(wearable_b) and piece_states(cur) == states,
          "le ranger : OK, rien à ranger ; on ne range pas ce qu'un autre tient", v)

    print("\n— Les cibles forgées —")
    v, _start, _entries, _end, _frames = c.open_armory()
    check(v["result"] == "OK" and struct.unpack_from("<H", v["set_lists"][0], 6)[0] == 0, "un autre compte Moonlight ouvre la sienne : aucun set", v["result"])
    sets_before, states = set_rows(cur), piece_states(cur)
    for label, cmd, arg, tail in (("poser dans", CMD_SET_PLACE, 1 | SLOT_ARMOR << 16, struct.pack("<I", no["shirt"])),
                                  ("ôter de", CMD_SET_CLEAR, 1 | SLOT_ARMOR << 16, b""), ("renommer", CMD_SET_RENAME, 1, set_name("Vol")),
                                  ("supprimer", CMD_SET_DELETE, 1, b""), ("prendre", CMD_SET_TAKE, 1, b""),
                                  ("porter", CMD_SET_WEAR, 1, b""), ("ranger", CMD_SET_STORE, 1, b"")):
        v = sc(c, cmd, arg, tail, pace=SET_PACE_S)
        check(v["result"] == "NO_SET" and untouched(v), "%s le set 1 du premier compte Moonlight : NO_SET" % label, v)
    v = sc(c, CMD_SET_CREATE, KIND_GENERAL, set_name("Autre"))
    check(v["result"] == "OK" and v["piece_no"] == 1, "il crée son propre set, qui porte aussi le numéro 1 : les numéros sont locaux", v)
    v = place(c, 1, SLOT_ARMOR, no["shirt"])
    check(v["result"] == "NO_PIECE" and untouched(v), "y poser une pièce du premier par son numéro : NO_PIECE", v)
    check(set_rows(cur) == sets_before and piece_states(cur) == states and set_rows(cur, USER_OTHER)[1]["slots"] == {},
          "ni les sets ni les pièces du premier n'ont bougé", "")
    sc(c, CMD_SET_DELETE, 1)
    c.cut()

    print("\n— La cadence des gestes de set —")
    time.sleep(2.5)
    for _ in range(8):
        body = struct.pack("<BI", CMD_SET_TAKE, 999)
        a.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)
    results = verdicts_within(a, CMD_SET_TAKE, 3.0)
    check(2 <= results.count("NO_SET") <= 4 and 1 <= results.count("TOO_FAST") <= 5 and len(results) < 8,
          "8 « prendre » d'affilée : %d servis, %d TOO_FAST, %d sans réponse" % (results.count("NO_SET"), results.count("TOO_FAST"), 8 - len(results)), results)

    print("\n— Supprimer un set ne supprime aucune pièce —")
    a.send_armory(CMD_CLOSE)
    time.sleep(5.0)
    b.open_armory()
    v = sc(b, CMD_SET_STORE, 1, pace=SET_PACE_S)
    states = piece_states(cur)
    check(v["result"] == "OK" and v["count"] == len(wearable_b) and v["remaining"] == 0 and all(states.get(n) == (0, 0) for n in in_set),
          "le second range le set : tout est revenu à l'armurerie", v)
    v = sc(b, CMD_SET_DELETE, 1)
    states = piece_states(cur)
    check(v["result"] == "OK" and v["sets_gone"] == [1] and v["gone"] == [] and all(states.get(n) == (0, 0) for n in in_set) and sorted(set_rows(cur)) == [2],
          "supprimer le set : ses quatre pièces restent rangées, aucune ligne ne part", v)
    v = withdraw(b, no["shirt"])
    check(v["result"] == "OK" and v["gone"] == [no["shirt"]], "hors set désormais, la chemise perd sa ligne en sortant", v)
    b.send_armory(CMD_CLOSE)

    print("\n— Un exemplaire, un seul endroit ; aucune ligne sortie sans set —")
    time.sleep(2.5)
    for label, unique_id in (("chemise", UID_BASE + 2), ("dague", UID_BASE + 3), ("capuche", UID_BASE + 8)):
        where = places_of(cur, unique_id, char_ids)
        check(len(where) == 1, "%s : un seul exemplaire en base (%s)" % (label, ", ".join(where)), where)
    settle(cur)
    cur.execute("SELECT `piece_no` FROM `armory_piece` AS `p` WHERE `user_id` = %s AND `state` = 1 AND NOT EXISTS"
                " (SELECT 1 FROM `armory_set_slot` AS `s` WHERE `s`.`user_id` = `p`.`user_id` AND `s`.`piece_no` = `p`.`piece_no`)", (USER_SHARED,))
    stray = [r[0] for r in cur.fetchall()]
    check(stray == [], "aucune ligne « sortie » que nul set ne cite", stray)
    orphans = [n for n, s in set_rows(cur).items() if s.get("orphan")]
    check(orphans == [], "aucune place sans son set", orphans)
    a.cut()
    b.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def cmd_lot4(_args=None):
    """Le journal, les noms, le filet d'ouverture, l'inspection par le staff."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    account_a = accounts[ACCOUNTS[0][0]]
    char_a = chars[account_a]
    char_c = chars[accounts[ACCOUNTS[2][0]]]
    hood_uid, shirt_uid = UID_BASE + 8, UID_BASE + 2
    forged_hood, forged_shirt, forged_set = 9000, 9001, 901

    def sc(player, cmd, arg=0, tail=b"", pace=PACE_S):
        # Créer et supprimer un set sont à la cadence des gestes de set.
        time.sleep(SET_PACE_S if pace == PACE_S and cmd in SET_PACED else pace)
        return player.set_cmd(cmd, arg, tail)

    def deposit(player, prefix):
        where, _ = bag_place(player, prefix)
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_DEPOSIT, (where if where is not None else 9000) + 2)[0]

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def names(lines):
        return [line["name"] for line in lines]

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)

    print("\n— Chaque mouvement a sa ligne —")
    v = a.open_armory()[0]
    check(v["result"] == "OK", "ouvrir : OK", v["result"])
    mark = log_last_id(cur)
    v = deposit(a, "2501 +1 ")
    hood_no = v["piece_no"]
    lines = journal(mark)
    check(v["result"] == "OK" and names(lines) == ["DEPOSIT"], "déposer la capuche : OK, une ligne DEPOSIT", (v["result"], names(lines)))
    line = lines[0] if lines else {}
    check(line and (line["user_id"], line["char_id"], line["char_name"], line["piece_no"], line["unique_id"], line["nameid"], line["refine"], line["cause"])
          == (USER_SHARED, char_a, ACCOUNTS[0][2], hood_no, hood_uid, 2501, 1, 0),
          "la ligne dit qui, quelle pièce, quel exemplaire, quel objet", line)
    mark = log_last_id(cur)
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_WITHDRAW, hood_no)[0]
    lines = journal(mark)
    check(v["result"] == "OK" and names(lines) == ["WITHDRAW"] and lines[0]["unique_id"] == hood_uid and lines[0]["detail"] == 0,
          "la reprendre : OK, une ligne WITHDRAW, la ligne de la pièce n'est pas restée", (v["result"], lines))

    print("\n— Les noms de set —")
    mark = log_last_id(cur)
    for raw, label in ((b"\xc2\xa0\xe3\x80\x80", "que des blancs d'Unicode"), (b"a\xe2\x80\x8bb", "espace sans chasse"),
                       (b"a\xe2\x80\xaeb", "renversement de sens"), (b"\xef\xbb\xbfa", "marque d'ordre")):
        v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name(raw))
        check(v["result"] == "BAD_NAME" and v["sets"] == [], "nom refusé (%s) : BAD_NAME" % label, v)
    check(journal(mark) == [], "un refus ne laisse aucune ligne", names(journal(mark)))
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name(b"a\xc2\xa0b"), pace=1.2)
    set_no = v["piece_no"]
    lines = journal(mark)
    check(v["result"] == "OK" and names(lines) == ["SET_CREATE"] and lines[0]["set_no"] == set_no and bytes(lines[0]["set_name"]) == b"a\xc2\xa0b",
          "un blanc insécable au milieu : OK, une ligne SET_CREATE qui porte le nom", (v["result"], lines))
    mark = log_last_id(cur)
    v = sc(a, CMD_SET_DELETE, set_no, pace=1.2)
    lines = journal(mark)
    check(v["result"] == "OK" and names(lines) == ["SET_DELETE"] and lines[0]["set_no"] == set_no, "le supprimer : une ligne SET_DELETE", (v["result"], names(lines)))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)

    print("\n— Le filet de l'ouverture —")
    # Ce que laisse un arrêt entre l'écriture d'un dépôt et la sauvegarde du sac :
    # la ligne dit « rangée », le sac tient encore la pièce.
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`) VALUES (%s, %s, 0, 2501, 1, 1, %s)",
                (USER_SHARED, forged_hood, hood_uid))
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `refine`, `attribute`, `bound`, `unique_id`) VALUES (%s, %s, 0, 2301, 4, 1, %s, %s)",
                (USER_SHARED, forged_shirt, BOUND_ACCOUNT, shirt_uid))
    cur.execute("INSERT INTO `armory_set` (`user_id`, `set_no`, `name`) VALUES (%s, %s, 'lot4')", (USER_SHARED, forged_set))
    cur.execute("INSERT INTO `armory_set_slot` (`user_id`, `set_no`, `slot`, `piece_no`) VALUES (%s, %s, 2, %s)", (USER_SHARED, forged_set, forged_shirt))
    mark = log_last_id(cur)
    time.sleep(5.2)
    v, _start, entries, _end, _frames = a.open_armory()
    listed = {e["piece_no"]: e for e in entries}
    state = {r[0]: r for r in rows(cur, USER_SHARED)}
    check(v["result"] == "OK" and forged_hood not in listed and forged_hood not in state,
          "la capuche, rangée et au sac, que nul set ne cite : sa ligne est partie", (v["result"], sorted(listed), sorted(state)))
    check(forged_shirt in listed and listed[forged_shirt]["where"] == WHERE_ON_ME and state.get(forged_shirt, (0, 0, 0, 0, 0))[1] == 1
          and state[forged_shirt][4] == char_a,
          "la chemise, rangée et au sac, citée par un set : sa ligne redevient sortie, tenue par qui ouvre", (listed.get(forged_shirt), state.get(forged_shirt)))
    lines = journal(mark)
    found = sorted((line["name"], line["piece_no"]) for line in lines)
    check(found == sorted([("STORED_AND_HELD", forged_hood), ("ROW_DROPPED", forged_hood), ("STORED_AND_HELD", forged_shirt)]),
          "le journal garde les deux anomalies et la ligne retirée", found)
    check(all(line["unique_id"] in (hood_uid, shirt_uid) for line in lines if line["name"] == "STORED_AND_HELD"),
          "chaque anomalie nomme son exemplaire", [(line["name"], line["unique_id"]) for line in lines])

    print("\n— Un doublon n'entre pas, et le lot ne boucle pas sur lui —")
    forged_twin, forged_other = 9003, 9002
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`) VALUES (%s, %s, 0, 2501, 1, 1, %s)",
                (USER_SHARED, forged_twin, hood_uid))
    mark = log_last_id(cur)
    time.sleep(1.1)
    v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
    batch = {e["nameid"]: e["piece_no"] for e in v["pieces"]}
    check(v["result"] == "OK" and v["remaining"] == 0 and 2501 not in batch and bag_place(a, "2501 +1 ")[0] is not None,
          "ranger le non porté : la capuche, dont un jumeau est rangé, reste au sac et ne compte pas dans ce qui reste", (v["result"], v["count"], v["remaining"], batch))
    # L'épée est marquée favorite : le lot la laisse au sac (D15).
    check(batch.get(2301) == forged_shirt and 1101 not in batch and bag_place(a, "1101 +7")[0] is not None,
          "la chemise est rangée ; l'épée, favorite, reste au sac", batch)
    time.sleep(1.1)
    v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 0, "un second lot : rien à ranger, rien qui reste, donc rien à enchaîner", (v["result"], v["count"], v["remaining"]))
    twins = [line for line in journal(mark) if line["name"] == "DUPLICATE_DEPOSIT"]
    check(len(twins) == 1 and twins[0]["piece_no"] == forged_twin and twins[0]["unique_id"] == hood_uid,
          "l'anomalie est au journal une fois, pas une fois par lot", [(line["piece_no"], line["unique_id"]) for line in twins])
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, forged_twin))
    for nameid in (2301,):
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_WITHDRAW, batch.get(nameid, 0))[0]
        check(v["result"] == "OK", "reprendre l'objet %d pour la suite" % nameid, v["result"])

    print("\n— Le filet n'agit pas sur un autre objet du même identifiant —")
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    # Un identifiant réemployé : la ligne rangée est une armure, le sac tient la dague.
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `unique_id`) VALUES (%s, %s, 0, 2101, 1, %s)",
                (USER_SHARED, forged_other, UID_BASE + 3))
    mark = log_last_id(cur)
    time.sleep(5.2)
    v, _start, entries, _end, _frames = a.open_armory()
    listed = {e["piece_no"]: e for e in entries}
    state = {r[0]: r for r in rows(cur, USER_SHARED)}
    check(v["result"] == "OK" and forged_other in listed and listed[forged_other]["where"] == WHERE_STORED and state.get(forged_other, (0, 9))[1] == 0,
          "la ligne de l'autre objet reste rangée, telle quelle", (listed.get(forged_other), state.get(forged_other)))
    lines = journal(mark)
    found = [(line["name"], line["piece_no"]) for line in lines]
    check(found == [("STORED_AND_HELD", forged_other)] and lines[0]["detail"] < 0,
          "une anomalie seule, au détail négatif : rien n'a été écrit, aucune ligne retirée", [(line["name"], line["piece_no"], line["detail"]) for line in lines])
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, forged_other))

    print("\n— L'inspection par le staff —")
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    c.drain(1.0)
    lines_c = c.command("@armoryadmin list %s" % NOBODY, until="armoryadmin")
    check(verdict(lines_c[-1]) == "NO_PIECE", "un nom que personne ne porte : NO_PIECE", lines_c[-1])
    mark = log_last_id(cur)
    lines_c = c.command("@armoryadmin list %s" % ACCOUNTS[0][2], until="armoryadmin list :")
    check(verdict(lines_c[-1]).rstrip(",") == "OK" and any(l.startswith("#%d sortie" % forged_shirt) for l in lines_c) and any("lot4" in l for l in lines_c)
          and ("le compte %d" % account_a) in lines_c[-1],
          "lire l'armurerie d'un autre : ses pièces, ses sets, et qui la tient", lines_c)
    lines = journal(mark)
    check(names(lines) == ["STAFF_LIST"] and (lines[0]["char_id"], lines[0]["target_account_id"], lines[0]["target_char_id"]) == (char_c, account_a, char_a),
          "le geste est au journal du joueur visé, le staff pour auteur", lines)
    mark = log_last_id(cur)
    lines_c = c.command("@armoryadmin log %s" % ACCOUNTS[0][2], until="armoryadmin log :")
    check(verdict(lines_c[-1]).rstrip(",") == "OK" and any("STORED_AND_HELD" in l for l in lines_c) and any("STAFF_LIST" in l for l in lines_c),
          "lire son journal : les anomalies et la lecture du staff y sont", lines_c[-6:])
    check(names(journal(mark)) == ["STAFF_LOG"], "la lecture du journal est au journal", names(journal(mark)))
    lines_c = c.command("@armoryadmin restore %s" % ACCOUNTS[0][2], until="armoryadmin restore :")
    check(verdict(lines_c[-1]).rstrip(",") == "IN_USE", "rendre pendant que le joueur tient l'armurerie : IN_USE", lines_c[-1])

    v = deposit(a, "2501 +1 ")
    hood_no = v["piece_no"]
    check(v["result"] == "OK", "le joueur range la capuche", v["result"])
    v = deposit(a, "2301 +4 ")
    check(v["result"] == "OK" and v["piece_no"] == forged_shirt, "et la chemise, qui retrouve sa ligne", v)
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    lines_c = c.command("@armoryadmin restore %s" % ACCOUNTS[0][2], until="armoryadmin restore :")
    check(verdict(lines_c[-1]).rstrip(",") == "BUSY", "rendre pendant que le joueur est en ligne : BUSY", lines_c[-1])
    state = {r[0]: r for r in rows(cur, USER_SHARED)}
    check(state.get(hood_no, (0, 9))[1] == 0 and state.get(forged_shirt, (0, 9))[1] == 0, "rien n'a bougé", state)
    a.cut()
    for _ in range(40):
        time.sleep(0.5)
        cur.execute("SELECT COUNT(*) FROM `char` WHERE `account_id` = %s AND `online` <> 0", (account_a,))
        if cur.fetchone()[0] == 0:
            break
    time.sleep(1.5)
    mark = log_last_id(cur)
    lines_c = c.command("@armoryadmin restore %s" % ACCOUNTS[0][2], until="armoryadmin restore :")
    check(verdict(lines_c[-1]).rstrip(",") == "OK" and " 2 piece(s) rendue(s)" in lines_c[-1] and " 0 restee(s)" in lines_c[-1],
          "le joueur parti, rendre : OK, deux pièces, aucune restée", lines_c[-1])
    cur.execute("SELECT `unique_id`, `nameid`, `refine`, `amount`, `equip`, `bound`, `identify` FROM `storage` WHERE `account_id` = %s ORDER BY `nameid`", (account_a,))
    stored = list(cur.fetchall())
    check(stored == [(shirt_uid, 2301, 4, 1, 0, BOUND_ACCOUNT, 0), (hood_uid, 2501, 1, 1, 0, 0, 1)],
          "le storage du compte de jeu tient les deux pièces, champ pour champ", stored)
    state = {r[0]: r for r in rows(cur, USER_SHARED)}
    check(hood_no not in state, "la capuche, hors set, a perdu sa ligne", sorted(state))
    cur.execute("SELECT `state`, `holder_account`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, forged_shirt))
    check(cur.fetchone() == (1, account_a, 0), "la chemise garde la sienne, sortie, tenue par le compte de jeu", state.get(forged_shirt))
    for label, unique_id in (("capuche", hood_uid), ("chemise", shirt_uid)):
        cur.execute("SELECT (SELECT COUNT(*) FROM `inventory` WHERE `unique_id` = %s) + (SELECT COUNT(*) FROM `storage` WHERE `unique_id` = %s)"
                    " + (SELECT COUNT(*) FROM `armory_piece` WHERE `unique_id` = %s AND `state` = 0)", (unique_id, unique_id, unique_id))
        check(cur.fetchone()[0] == 1, "%s : un seul exemplaire, sacs, storage et armurerie comptés" % label)
    lines = journal(mark)
    found = sorted((line["name"], line["piece_no"], line["cause"]) for line in lines)
    check(found == sorted([("STAFF_RESTORE", 0, 0), ("STAFF_RESTORED", hood_no, LOG["STAFF_RESTORE"]), ("STAFF_RESTORED", forged_shirt, LOG["STAFF_RESTORE"])]),
          "le journal : l'en-tête de la restitution et une ligne par pièce rendue", found)
    head = [line for line in lines if line["name"] == "STAFF_RESTORE"]
    check(head and (head[0]["amount"], head[0]["amount_left"], head[0]["char_id"], head[0]["target_account_id"]) == (2, 0, char_c, account_a),
          "l'en-tête compte les pièces et nomme le staff et le compte de jeu servi", head)
    lines_c = c.command("@armoryadmin restore %s" % ACCOUNTS[0][2], until="armoryadmin restore :")
    check(verdict(lines_c[-1]).rstrip(",") == "OK" and " 0 piece(s) rendue(s)" in lines_c[-1], "rendre une seconde fois : OK, rien à rendre", lines_c[-1])
    c.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


SC_BERSERK = 112  # e_sc_type (src/map/status.hpp) : interdit d'enfiler et de retirer
SLOT_SHOES = 6
HOOD_B = 2502  # une seconde cape qu'un novice porte
HELD_CART, HELD_STORAGE = 2, 3  # e_armory_held
EQP_SHOES = 64
# Les champs de sandales saines, non liées, telles que `@armory bag` les montre.
PLAIN_SANDALS = "2401 +0 id1 at0 c0,0,0,0 o0:0:0;0:0:0;0:0:0;0:0:0;0:0:0 b0 "
CZ_OPEN_WRITE_MAIL, CZ_CANCEL_WRITE_MAIL = 0x0A08, 0x0A03


def cmd_lot4b(_args=None):
    """Le lot 4 bis : le budget commun, les lots de la photo et des pièces remplacées, et ce que le lot 4 a bâti sans l'éprouver."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    account_a, account_b, account_c = (accounts[ACCOUNTS[i][0]] for i in range(3))
    char_a, char_b = chars[account_a], chars[account_b]
    knife_uid, hood_uid = UID_BASE + 3, UID_BASE + 8
    uid_coffer, uid_cart, uid_broken, uid_collision = UID_BASE + 600, UID_BASE + 601, UID_BASE + 602, UID_BASE + 603
    uid_sandals = UID_BASE + 604
    forged_knife, forged_coffer, forged_cart = 9100, 9200, 9201

    def sc(player, cmd, arg=0, tail=b"", pace=PACE_S):
        time.sleep(SET_PACE_S if pace == PACE_S and cmd in SET_PACED else pace)
        return player.set_cmd(cmd, arg, tail)

    def place(player, set_no, slot, piece_no):
        return sc(player, CMD_SET_PLACE, set_no | slot << 16, struct.pack("<I", piece_no))

    def deposit(player, prefix):
        where, _ = bag_place(player, prefix)
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_DEPOSIT, (where if where is not None else 9000) + 2)[0]

    def withdraw(player, piece_no):
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_WITHDRAW, piece_no)[0]

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def names(lines):
        return sorted(line["name"] for line in lines)

    def untouched(v):
        return v["pieces"] == [] and v["gone"] == [] and v["sets"] == [] and v["sets_gone"] == []

    def wait_offline(account_id):
        for _ in range(40):
            time.sleep(0.5)
            cur.execute("SELECT COUNT(*) FROM `char` WHERE `account_id` = %s AND `online` <> 0", (account_id,))
            if cur.fetchone()[0] == 0:
                break
        time.sleep(1.5)

    # Avant d'entrer en jeu : ce que le personnage tient hors de son sac — une
    # armure au coffre, une cape au chariot —, et des sandales abîmées, que le
    # personnage peut porter par son métier mais qu'il ne peut pas enfiler.
    cur.execute("INSERT INTO `storage` (`account_id`, `nameid`, `amount`, `identify`, `unique_id`) VALUES (%s, 2301, 1, 1, %s)", (account_a, uid_coffer))
    cur.execute("INSERT INTO `cart_inventory` (`char_id`, `nameid`, `amount`, `identify`, `unique_id`) VALUES (%s, 2501, 1, 1, %s)", (char_a, uid_cart))
    cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `attribute`, `unique_id`) VALUES (%s, 2401, 1, 1, 1, %s)", (char_a, uid_broken))
    # Et des sandales saines, qu'il portera.
    cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `unique_id`) VALUES (%s, 2401, 1, 1, %s)", (char_a, uid_sandals))

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    a.command("@item %d 1" % RING)
    a.command("@item %d 1" % HOOD_B)
    a.command("@item %d 1" % COSTUME_GLASSES)
    a.wear(bag_place(a, "1201 +3")[0], EQP_HAND_R)
    a.wear(bag_place(a, "2501 +1")[0], EQP_GARMENT)
    a.wear(bag_place(a, PLAIN_SANDALS)[0], EQP_SHOES)
    check(bag_place(a, "1201 +3")[1] == EQP_HAND_R and bag_place(a, "2501 +1")[1] == EQP_GARMENT and bag_place(a, PLAIN_SANDALS)[1] == EQP_SHOES,
          "le personnage porte sa dague, sa capuche et des sandales", bag_state(a))

    print("\n— Le budget commun aux familles de cadence —")
    v = a.open_armory()[0]
    check(v["result"] == "OK", "ouvrir : OK", v["result"])
    time.sleep(2.5)
    # Deux « prendre » pèsent 40 des 60 unités du budget. Un lot en pèse 28 :
    # sa famille est libre, le budget ne l'est plus. Un retrait en pèse 4.
    for cmd, arg in ((CMD_SET_TAKE, 999), (CMD_SET_TAKE, 999), (CMD_DEPOSIT_UNWORN, 0), (CMD_WITHDRAW, 999999)):
        a.send_armory(cmd, arg)
    got = []
    deadline = time.monotonic() + 2.0
    while time.monotonic() < deadline:
        packet = a.wire.packet(0.3)
        if packet is None:
            continue
        a.note(packet)
        if packet[0] == ZC_ARMORY_VERDICT:
            got.append((packet[1][4], RESULTS[packet[1][5]]))
    check(got == [(CMD_SET_TAKE, "NO_SET"), (CMD_SET_TAKE, "NO_SET"), (CMD_DEPOSIT_UNWORN, "TOO_FAST"), (CMD_WITHDRAW, "NO_PIECE")],
          "deux « prendre », puis un lot : le lot est refusé TOO_FAST alors que sa famille est libre ; un retrait, moins cher, passe", got)
    check(rows(cur, USER_SHARED) == [] and bag_place(a, "1101 +7")[0] is not None, "le lot refusé n'a rien rangé", rows(cur, USER_SHARED))
    time.sleep(1.5)

    print("\n— Une pièce portée n'est retirée que si elle peut entrer —")
    v = deposit(a, "1101 +7")
    sword_no = v["piece_no"]
    check(v["result"] == "OK", "ranger l'épée : OK", v["result"])
    a.command("@setbattleflag armory_max_pieces 1")
    v = deposit(a, "1201 +3")
    check(v["result"] == "FULL" and bag_place(a, "1201 +3")[1] == EQP_HAND_R, "au plafond, ranger la dague portée : FULL, et elle reste portée", (v["result"], bag_place(a, "1201 +3")))
    a.command("@setbattleflag armory_max_pieces %d" % DEFAULT_MAX_PIECES)
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`) VALUES (%s, %s, 0, 1201, 1, 3, %s)",
                (USER_SHARED, forged_knife, knife_uid))
    mark = log_last_id(cur)
    v = deposit(a, "1201 +3")
    lines = journal(mark)
    check(v["result"] == "DUPLICATE" and bag_place(a, "1201 +3")[1] == EQP_HAND_R and names(lines) == ["DUPLICATE_DEPOSIT"],
          "un jumeau rangé : DUPLICATE, la dague reste portée, l'anomalie est au journal", (v["result"], bag_place(a, "1201 +3"), names(lines)))
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, forged_knife))

    print("\n— Les noms de set —")
    for raw, label in ((b"\xe2\xa0\x80", "un motif braille vide seul"), (b"\xcc\x81\xcc\x82", "des diacritiques sans caractère pour les porter"),
                       (b"\xc2\xa0\xe2\xa0\x80\xe3\x80\x80", "des blancs de trois sortes")):
        v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name(raw))
        check(v["result"] == "BAD_NAME" and v["sets"] == [], "nom refusé (%s) : BAD_NAME" % label, v["result"])
    for raw, want, label in ((b"\xc2\xa0Nom\xe3\x80\x80 ", b"Nom", "des blancs d'Unicode aux bords : rognés"),
                             (b"\xe2\xa0\x80e\xcc\x81", b"e\xcc\x81", "un diacritique sur sa lettre : gardé")):
        v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name(raw))
        got_name = v["sets"][0]["name"] if v["sets"] else None
        check(v["result"] == "OK" and got_name == want and set_rows(cur).get(v["piece_no"], {}).get("name") == want, "%s" % label, (v["result"], got_name))
        sc(a, CMD_SET_DELETE, v["piece_no"])

    print("\n— Composer : la place quittée dans le même set est au journal —")
    no = {"sword": sword_no}
    for label, prefix in (("ring", "%d " % RING), ("hood_b", "%d " % HOOD_B), ("broken", "2401 +0 id1 at1"), ("glasses", "%d " % COSTUME_GLASSES)):
        v = deposit(a, prefix)
        check(v["result"] == "OK" and v["piece_no"] != 0, "ranger %s : OK" % label, v["result"])
        no[label] = v["piece_no"]
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name("Bis"))
    s1 = v["piece_no"]
    check(v["result"] == "OK" and s1 != 0, "créer le set « Bis »", v["result"])
    for label, slot in (("sword", SLOT_WEAPON), ("ring", SLOT_ACC_R), ("hood_b", SLOT_GARMENT), ("broken", SLOT_SHOES)):
        v = place(a, s1, slot, no[label])
        check(v["result"] == "OK", "poser %s" % label, v["result"])
    mark = log_last_id(cur)
    v = place(a, s1, SLOT_ACC_L, no["ring"])
    lines = journal(mark)
    by_name = {line["name"]: line for line in lines}
    check(v["result"] == "OK" and names(lines) == ["SET_CLEAR", "SET_PLACE"] and
          (by_name["SET_CLEAR"]["slot"], by_name["SET_CLEAR"]["piece_no"], by_name["SET_CLEAR"]["set_no"]) == (SLOT_ACC_R, no["ring"], s1) and
          (by_name["SET_PLACE"]["slot"], by_name["SET_PLACE"]["piece_no"]) == (SLOT_ACC_L, no["ring"]),
          "poser l'anneau à l'autre place d'accessoire : une ligne pour la place quittée, une pour la place prise", [(l["name"], l["slot"], l["piece_no"]) for l in lines])

    print("\n— Prendre et porter : les pièces remplacées rangées d'un lot, comptées et journalisées —")
    mark = log_last_id(cur)
    v = sc(a, CMD_SET_WEAR, s1 | SET_WEAR_STORE_REPLACED)
    lines = journal(mark)
    check(v["result"] == "OK" and (v["count"], v["remaining"]) == (3, 1),
          "trois pièces déplacées — l'épée et la cape enfilées, les sandales abîmées sorties sans pouvoir être enfilées —, une laissée, l'anneau : aucune n'est comptée deux fois",
          (v["result"], v["count"], v["remaining"]))
    check(bag_place(a, "1101 +7")[1] == EQP_HAND_R and bag_place(a, "%d " % HOOD_B)[1] == EQP_GARMENT and bag_place(a, "2401 +0 id1 at1") == (bag_place(a, "2401 +0 id1 at1")[0], 0)
          and bag_place(a, "2401 +0 id1 at1")[0] is not None, "l'épée et la cape sont portées, les sandales abîmées sont au sac", bag_state(a))
    knife_row, hood_row = row_by_uid(cur, knife_uid), row_by_uid(cur, hood_uid)
    check(knife_row is not None and hood_row is not None and knife_row[1] == 0 and hood_row[1] == 0 and bag_place(a, "1201 +3")[0] is None and bag_place(a, "2501 +1")[0] is None,
          "la dague et la capuche remplacées sont rangées, et ont quitté le sac", (knife_row, hood_row))
    replaced = sorted((line["piece_no"], line["cause"], line["set_no"], line["detail"]) for line in lines if line["name"] == "DEPOSIT")
    want = sorted((row[0], LOG["SET_WEAR"], 0, 0) for row in (knife_row, hood_row) if row)
    check(replaced == want, "leurs lignes DEPOSIT nomment le geste pour cause, sans le numéro du set : elles n'en sont pas", replaced)
    taken = sorted((line["piece_no"], line["cause"], line["set_no"]) for line in lines if line["name"] == "WITHDRAW")
    head = [line for line in lines if line["name"] == "SET_WEAR"]
    check(taken == sorted((no[k], LOG["SET_WEAR"], s1) for k in ("sword", "hood_b", "broken")) and len(head) == 1 and
          (head[0]["amount"], head[0]["amount_left"], head[0]["detail"], head[0]["set_no"]) == (3, 1, 1, s1) and len(lines) == 6,
          "les pièces du set gardent son numéro ; l'en-tête compte 3 déplacées, 1 laissée, et dit « ranger ce que je retire »", [(l["name"], l["piece_no"], l["set_no"]) for l in lines])
    by_no = {e["piece_no"]: e for e in v["pieces"]}
    check(knife_row and hood_row and by_no.get(knife_row[0], {}).get("where") == WHERE_STORED and by_no.get(hood_row[0], {}).get("where") == WHERE_STORED and len(v["pieces"]) == 5,
          "les différences le disent au client : trois pièces sur moi, deux rangées", sorted(by_no))
    v = sc(a, CMD_SET_STORE, s1)
    check(v["result"] == "OK" and (v["count"], v["remaining"]) == (3, 0), "ranger le set : les trois reviennent", (v["result"], v["count"], v["remaining"]))

    print("\n— Photographier d'un lot ; le porteur d'une ligne qui change —")
    for row in (knife_row, hood_row):
        v = withdraw(a, row[0] if row else 0)
        check(v["result"] == "OK" and v["gone"] == [row[0] if row else 0], "reprendre la pièce %d, hors set : sa ligne part" % (row[0] if row else 0), v["result"])
    a.wear(bag_place(a, "1201 +3")[0], EQP_HAND_R)
    a.wear(bag_place(a, "2501 +1")[0], EQP_GARMENT)
    before = bag_state(a)
    mark = log_last_id(cur)
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL | SET_CREATE_FROM_WORN, set_name("Photo"))
    lines = journal(mark)
    photo = v["piece_no"]
    knife_row, hood_row = row_by_uid(cur, knife_uid), row_by_uid(cur, hood_uid)
    s = v["sets"][0]["pieces"] if v["sets"] else [0] * SET_SLOTS
    born = sorted(p for p in s if p)
    after = bag_state(a)
    shoes = bag_place(a, PLAIN_SANDALS)[0]
    same_bag = shoes is not None and after == before
    check(v["result"] == "OK" and (v["count"], v["remaining"]) == (3, 0) and len(born) == 3 and born == list(range(born[0], born[0] + 3)) and
          knife_row and hood_row and knife_row[1] == 1 and hood_row[1] == 1 and same_bag and after[shoes][1] == EQP_SHOES,
          "photographier trois pièces portées : trois lignes sorties, de numéros qui se suivent, et rien n'a bougé", (v["result"], v["count"], v["remaining"], born))
    check(names(lines) == ["REGISTERED", "REGISTERED", "REGISTERED", "SET_CREATE"] and sorted(l["piece_no"] for l in lines if l["name"] == "REGISTERED") == born and
          all(l["detail"] == 0 and l["set_no"] == photo for l in lines if l["name"] == "REGISTERED") and lines[0]["name"] == "SET_CREATE",
          "le journal : l'en-tête d'abord, puis une ligne REGISTERED par ligne née", [(l["name"], l["piece_no"], l["detail"]) for l in lines])
    check(knife_row and hood_row and s[SLOT_WEAPON] == knife_row[0] and s[SLOT_GARMENT] == hood_row[0] and s[SLOT_SHOES] != 0,
          "le set tient la dague, la capuche et les sandales à leurs places", s)
    cur.execute("SELECT `unique_id` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, s[SLOT_SHOES]))
    in_row = [r[0] for r in cur.fetchall()]
    check(in_row == [uid_sandals], "la ligne des sandales porte leur identifiant", in_row)
    # La pièce a changé de mains hors de l'armurerie : sa ligne nomme encore l'autre.
    cur.execute("UPDATE `armory_piece` SET `holder_account` = %s, `holder_char` = %s WHERE `user_id` = %s AND `piece_no` = %s", (account_b, char_b, USER_SHARED, knife_row[0]))
    count_before = count_rows(cur)
    mark = log_last_id(cur)
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL | SET_CREATE_FROM_WORN, set_name("Photo bis"))
    lines = journal(mark)
    photo_bis = v["piece_no"]
    moved = [(l["piece_no"], l["detail"], l["char_id"]) for l in lines if l["name"] == "REGISTERED"]
    check(v["result"] == "OK" and v["count"] == 3 and count_rows(cur) == count_before and piece_states(cur).get(knife_row[0]) == (1, char_a),
          "photographier de nouveau : aucune ligne neuve, et la ligne de la dague nomme qui la porte", (v["result"], v["count"], piece_states(cur).get(knife_row[0])))
    check(moved == [(knife_row[0], 1, char_a)] and names(lines) == ["REGISTERED", "SET_CREATE"],
          "le porteur changé laisse une ligne REGISTERED au détail 1, la capuche inchangée n'en laisse pas", moved)
    mark = log_last_id(cur)
    v = sc(a, CMD_SET_WEAR, s1 | SET_WEAR_STORE_REPLACED)
    lines = journal(mark)
    back = sorted((line["piece_no"], line["cause"], line["set_no"], line["detail"]) for line in lines if line["name"] == "DEPOSIT")
    check(v["result"] == "OK" and (v["count"], v["remaining"]) == (3, 1) and
          back == sorted((row[0], LOG["SET_WEAR"], 0, 1) for row in (knife_row, hood_row)) and
          piece_states(cur).get(knife_row[0]) == (0, 0) and piece_states(cur).get(hood_row[0]) == (0, 0),
          "porter le premier set de nouveau : la dague et la capuche, que deux sets citent, REVIENNENT à leurs lignes (détail 1)", (v["result"], v["count"], v["remaining"], back))

    print("\n— Les numéros de set réemployés ; le genre du set à la pose —")
    v = sc(a, CMD_SET_DELETE, photo)
    check(v["result"] == "OK" and v["sets_gone"] == [photo] and v["gone"] == [], "supprimer « Photo » : ses pièces, rangées, gardent leurs lignes", v["result"])
    cur.execute("UPDATE `armory_account` SET `last_set_no` = 65535 WHERE `user_id` = %s", (USER_SHARED,))
    free = min(n for n in range(1, 100) if n not in set_rows(cur))
    v = sc(a, CMD_SET_CREATE, KIND_GENERAL, set_name("Reprise"))
    reprise = v["piece_no"]
    check(v["result"] == "OK" and reprise == free and free < photo, "le compteur au bout du fil : le set neuf reprend le plus petit numéro libre (%d)" % free, (v["result"], reprise))
    free = min(n for n in range(1, 100) if n not in set_rows(cur))
    v = sc(a, CMD_SET_CREATE, KIND_COSTUME, set_name("Look"))
    look = v["piece_no"]
    check(v["result"] == "OK" and look == free and len(set_rows(cur)) == 4, "le suivant prend le numéro libre d'après (%d)" % free, (v["result"], look))
    v = place(a, look, SLOT_WEAPON, no["sword"])
    check(v["result"] == "BAD_PLACE" and untouched(v) and set_rows(cur)[look]["slots"] == {}, "poser une épée dans un set Costume : BAD_PLACE", v["result"])
    v = place(a, look, COSTUME + SLOT_HEAD_MID, no["glasses"])
    check(v["result"] == "OK" and set_rows(cur)[look]["slots"] == {COSTUME + SLOT_HEAD_MID: no["glasses"]}, "y poser un costume à l'étage Costume : OK", v["result"])
    v = place(a, reprise, SLOT_WEAPON, knife_row[0])
    check(v["result"] == "OK", "la dague, rangée, tient l'arme de « Reprise »", v["result"])

    print("\n— Le garde-fou du retrait : le chariot et le coffre —")
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `unique_id`) VALUES (%s, %s, 0, 2301, 1, %s), (%s, %s, 0, 2501, 1, %s)",
                (USER_SHARED, forged_coffer, uid_coffer, USER_SHARED, forged_cart, uid_cart))
    for piece_no, unique_id, held, label in ((forged_coffer, uid_coffer, HELD_STORAGE, "le coffre"), (forged_cart, uid_cart, HELD_CART, "le chariot")):
        mark = log_last_id(cur)
        v = withdraw(a, piece_no)
        lines = journal(mark)
        check(v["result"] == "DUPLICATE" and untouched(v) and piece_states(cur).get(piece_no) == (0, 0) and
              [(l["name"], l["piece_no"], l["unique_id"], l["detail"]) for l in lines] == [("STORED_AND_HELD", piece_no, unique_id, held)],
              "retirer une pièce rangée dont %s tient déjà l'exemplaire : DUPLICATE, rien ne sort, l'anomalie dit où" % label,
              (v["result"], [(l["name"], l["detail"]) for l in lines]))
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` IN (%s, %s)", (USER_SHARED, forged_coffer, forged_cart))

    print("\n— Un courrier en cours d'écriture —")
    a.send(CZ_OPEN_WRITE_MAIL, ACCOUNTS[1][2].encode().ljust(24, b"\0"))
    a.drain(0.5)
    states = piece_states(cur)
    v = withdraw(a, no["ring"])
    check(v["result"] == "BUSY" and untouched(v), "retirer pendant qu'un courrier s'écrit : BUSY", v["result"])
    v = sc(a, CMD_SET_TAKE, reprise)
    check(v["result"] == "BUSY" and untouched(v) and piece_states(cur) == states, "prendre un set : BUSY, rien n'a bougé", v["result"])
    a.send(CZ_CANCEL_WRITE_MAIL)
    a.drain(0.5)
    v = withdraw(a, 999999)
    check(v["result"] == "NO_PIECE", "le courrier abandonné, les gestes reprennent", v["result"])

    print("\n— Un lot dont la base écarte une ligne : ni « plein », ni silence —")
    a.command("@item 2301 3")
    cur.execute("SELECT `last_piece_no` FROM `armory_account` WHERE `user_id` = %s", (USER_SHARED,))
    taken_no = cur.fetchone()[0] + 1
    # Le prochain numéro du compteur est déjà pris : la première ligne neuve du lot bute sur la clé.
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `unique_id`) VALUES (%s, %s, 0, 2101, 1, %s)",
                (USER_SHARED, taken_no, uid_collision))
    eligible = len(unworn_places(bag_state(a)))
    time.sleep(1.1)
    mark = log_last_id(cur)
    v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
    lines = journal(mark)
    odd = [(l["piece_no"], l["detail"], l["cause"]) for l in lines if l["name"] == "CHANGED_UNDER"]
    check(eligible >= 3 and v["result"] == "FAIL" and (v["count"], v["remaining"]) == (eligible - 1, 1),
          "%d pièces à ranger, le numéro de l'une déjà pris : FAIL et non FULL, %d rangées, une restée" % (eligible, eligible - 1), (v["result"], v["count"], v["remaining"]))
    check(odd == [(taken_no, LOG["DEPOSIT"], LOG["DEPOSIT_UNWORN"])] and row_of(cur, taken_no)[3] == uid_collision,
          "la ligne écartée laisse une anomalie CHANGED_UNDER ; la ligne qui tenait le numéro n'a pas bougé", odd)
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, taken_no))
    time.sleep(1.1)
    v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
    check(v["result"] == "OK" and (v["count"], v["remaining"]) == (1, 0), "le lot suivant range la pièce restée", (v["result"], v["count"], v["remaining"]))

    print("\n— @armoryadmin : réservée au staff, la liste bornée —")
    seeded = 150
    cur.executemany("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `unique_id`) VALUES (%s, %s, 0, 2301, 1, %s)",
                    [(USER_SHARED, 20000 + n, UID_BASE + 700000 + n) for n in range(1, seeded + 1)])
    total = count_rows(cur)
    cur.execute("UPDATE `login` SET `group_id` = 0 WHERE `account_id` = %s", (account_c,))
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    mark = log_last_id(cur)
    lines_c = c.command("@armoryadmin list %s" % ACCOUNTS[0][2])
    check(not any(line.startswith(("#", "armoryadmin")) for line in lines_c) and journal(mark) == [],
          "un joueur hors du staff tape @armoryadmin : rien ne lui est montré, rien n'est lu", lines_c)
    c.cut()
    wait_offline(account_c)
    cur.execute("UPDATE `login` SET `group_id` = %s WHERE `account_id` = %s", (STAFF_GROUP, account_c))
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    lines_c = c.command("@armoryadmin list %s" % ACCOUNTS[0][2], until="armoryadmin list :", timeout=30)
    shown = [line for line in lines_c if line.startswith("#")]
    check(verdict(lines_c[-1]).rstrip(",") == "OK" and len(shown) == 100 and any(line.startswith("... et %d autre(s)" % (total - 100)) for line in lines_c)
          and (" %d piece(s)" % total) in lines_c[-1],
          "le staff lit une armurerie de %d pièces : 100 lignes montrées, le reste compté" % total, (len(shown), lines_c[-1]))
    c.cut()
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` > 20000", (USER_SHARED,))

    print("\n— Un statut qui interdit d'enfiler et de retirer —")
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    a.cut()
    wait_offline(account_a)
    cur.execute("REPLACE INTO `sc_data` (`account_id`, `char_id`, `type`, `tick`, `val1`) VALUES (%s, %s, %s, 600000, 1)", (account_a, char_a, SC_BERSERK))
    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    v = a.open_armory()[0]
    before, states = bag_state(a), piece_states(cur)
    check(v["result"] == "OK" and bag_place(a, "1101 +7")[1] == EQP_HAND_R, "le personnage revient en furie, l'épée à la main", (v["result"], bag_place(a, "1101 +7")))
    v = sc(a, CMD_SET_WEAR, reprise | SET_WEAR_STORE_REPLACED)
    check(v["result"] == "EQUIP_LOCKED" and untouched(v) and piece_states(cur) == states and bag_state(a) == before,
          "prendre et porter un set dont la pièce est rangée : EQUIP_LOCKED d'emblée, rien ne sort de l'armurerie", (v["result"], v["count"], v["remaining"]))
    v = sc(a, CMD_SET_STORE, s1)
    check(v["result"] == "EQUIP_LOCKED" and untouched(v) and piece_states(cur) == states, "ranger le set porté : EQUIP_LOCKED, d'un bloc", v["result"])
    v = deposit(a, "1101 +7")
    check(v["result"] == "EQUIP_LOCKED" and bag_state(a) == before and piece_states(cur) == states, "ranger l'épée portée : EQUIP_LOCKED, elle reste portée", v["result"])
    v = sc(a, CMD_SET_TAKE, reprise)
    check(v["result"] == "OK" and v["count"] == 1, "prendre sans porter reste permis : la dague va au sac", (v["result"], v["count"]))
    a.send_armory(CMD_CLOSE)
    a.cut()

    print("\n— Un exemplaire, un seul endroit —")
    wait_offline(account_a)
    for label, unique_id in (("épée", None), ("dague", knife_uid), ("capuche", hood_uid), ("sandales abîmées", uid_broken)):
        if unique_id is None:
            cur.execute("SELECT `unique_id` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, sword_no))
            unique_id = (cur.fetchone() or (0,))[0]
        where = places_of(cur, unique_id, list(chars.values()))
        check(len(where) == 1, "%s : un seul exemplaire en base (%s)" % (label, ", ".join(where)), where)

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


TRANSIT_LEAVING, TRANSIT_ENTERING = 2, 3  # e_armory_piece_state : les deux états de transit
HELD_LEAVING, HELD_ENTERING = 4, 5  # les deux états « à trancher » : rien ne les rejuge, seul le staff
IT_WEAPON = 5  # enum item_types (src/common/mmo.hpp)
PROCESS_SUSPEND_RESUME = 0x0800


def raw_states(cur, user_id=USER_SHARED):
    """{piece_no: (state, holder_char)}, tel qu'en base à l'instant : sans attendre la levée des transits."""
    cur.execute("SELECT `piece_no`, `state`, `holder_char` FROM `armory_piece` WHERE `user_id` = %s", (user_id,))
    return {r[0]: (r[1], r[2]) for r in cur.fetchall()}


def wait_raw(cur, wanted, timeout=10.0):
    """Attend que `wanted(raw_states)` soit vrai ; rend le dernier état lu."""
    deadline = time.monotonic() + timeout
    while True:
        raw = raw_states(cur)
        if wanted(raw) or time.monotonic() >= deadline:
            return raw
        time.sleep(0.05)


def wait_offline(cur, account_id):
    for _ in range(40):
        time.sleep(0.5)
        cur.execute("SELECT COUNT(*) FROM `char` WHERE `account_id` = %s AND `online` <> 0", (account_id,))
        if cur.fetchone()[0] == 0:
            break
    time.sleep(1.5)


def char_server_pid():
    """Le processus qui écoute sur le port du char-server d'essai, ou None."""
    out = subprocess.run(["netstat", "-ano", "-p", "TCP"], capture_output=True, text=True, errors="replace").stdout
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 5 and parts[0] == "TCP" and parts[1].endswith(":%d" % CHAR_PORT) and parts[2].endswith(":0"):
            return int(parts[-1])
    return None


class Frozen:
    """Suspend le char-server d'essai : ses accusés ne partent plus, comme s'il n'avait pas encore écrit. Le relance toujours."""

    def __init__(self, pid):
        self.pid = pid
        self.handle = None

    def __enter__(self):
        self.handle = ctypes.windll.kernel32.OpenProcess(PROCESS_SUSPEND_RESUME, False, self.pid)
        if not self.handle or ctypes.windll.ntdll.NtSuspendProcess(self.handle) != 0:
            raise OSError("le char-server (%d) ne se suspend pas" % self.pid)
        return self

    def __exit__(self, *_exc):
        ctypes.windll.ntdll.NtResumeProcess(self.handle)
        ctypes.windll.kernel32.CloseHandle(self.handle)
        return False


def pose_transit(cur, piece_no, state, holder_account, holder_char, nameid, unique_id, refine=0):
    """Écrit à la main une ligne en transit, comme un map-server arrêté avant l'accusé l'aurait laissée."""
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`,"
                " `stored_by_account`, `stored_by_char`, `holder_account`, `holder_char`) VALUES (%s, %s, %s, %s, 1, %s, %s, %s, %s, %s, %s)",
                (USER_SHARED, piece_no, state, nameid, refine, unique_id, holder_account, holder_char, holder_account, holder_char))


def cmd_lot4t(_args=None):
    """Le lot 4 ter : les favoris laissés au sac, le transit tenu jusqu'à l'accusé, et sa résolution au chargement."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    account_a, account_b, account_c = (accounts[ACCOUNTS[i][0]] for i in range(3))
    char_a, char_b, char_c = chars[account_a], chars[account_b], chars[account_c]
    name_a = ACCOUNTS[0][2]
    knife_uid, hood_uid, rental_uid, bound_uid = UID_BASE + 3, UID_BASE + 8, UID_BASE + 4, UID_BASE + 7

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def names(lines):
        return sorted(line["name"] for line in lines)

    def enter(rank):
        player = Player(ACCOUNTS[rank][0], ACCOUNTS[rank][2], password, lengths)
        player.send(0x0F24, struct.pack("<HI", 8, 0))
        player.drain(1.0)
        return player

    a = enter(0)
    b = enter(1)

    print("\n— « Ranger l'équipement non porté » laisse les favoris au sac (D15) —")
    v = a.open_armory()[0]
    check(v["result"] == "OK", "ouvrir : OK", v["result"])
    sword_place = bag_place(a, "1101 +7")[0]
    check(sword_place is not None and " f1 u" in bag_state(a)[sword_place][0], "l'épée est au sac, marquée favorite", bag_state(a))
    mark = log_last_id(cur)
    time.sleep(1.5)
    v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
    lot = {p["nameid"]: p["piece_no"] for p in v["pieces"]}
    check(v["result"] == "OK" and v["count"] == 2 and v["remaining"] == 0 and sorted(lot) == [2301, 2501],
          "le lot range la chemise et la capuche, rien ne reste à ranger : l'épée favorite ne compte ni dans le lot ni dans le reste",
          (v["result"], v["count"], v["remaining"], sorted(lot)))
    shirt_no, hood_no = lot.get(2301), lot.get(2501)
    check(bag_place(a, "1101 +7")[0] == sword_place, "l'épée favorite est restée au sac, à sa place", bag_state(a))
    lines = journal(mark)
    head = [l for l in lines if l["name"] == "DEPOSIT_UNWORN"]
    check(names(lines) == ["DEPOSIT", "DEPOSIT", "DEPOSIT_UNWORN"] and head and (head[0]["amount"], head[0]["amount_left"]) == (2, 0),
          "le journal : l'en-tête du lot dit 2 rangées et 0 restée, et deux dépôts", names(lines))
    time.sleep(1.5)
    v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 0 and v["pieces"] == [],
          "un second lot ne range rien et ne laisse rien : qui enchaîne tant qu'il en reste s'arrête", (v["result"], v["count"], v["remaining"]))
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_DEPOSIT, sword_place + 2)[0]
    sword_no = v["piece_no"]
    check(v["result"] == "OK" and bag_place(a, "1101 +7")[0] is None, "à la main, le favori se range encore", v["result"])
    settle(cur)
    check({n: s[0] for n, s in raw_states(cur).items()} == {shirt_no: 0, hood_no: 0, sword_no: 0},
          "les accusés venus, les trois lignes sont rangées, tenues par personne", raw_states(cur))

    print("\n— Le transit tient jusqu'à l'accusé du char-server, pas jusqu'au départ de la sauvegarde (D16) —")
    SETTLE = False
    pid = char_server_pid()
    if not check(pid is not None, "le char-server d'essai est trouvé par son port", pid):
        sys.exit("Sans char-server à suspendre, la suite ne prouve rien.")
    with Frozen(pid):
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_WITHDRAW, hood_no)[0]
        check(v["result"] == "OK" and v["gone"] == [hood_no] and bag_place(a, "2501 +1")[0] is not None,
              "retirer la capuche, hors set : OK, au sac, et le client la voit quitter la liste comme avant", (v["result"], v["gone"]))
        knife_place = bag_place(a, "1201 +3")[0]
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_DEPOSIT, knife_place + 2)[0]
        knife_no = v["piece_no"]
        check(v["result"] == "OK" and v["pieces"] and v["pieces"][0]["where"] == WHERE_STORED and bag_place(a, "1201 +3")[0] is None,
              "ranger la dague portée : OK, et le client la voit rangée comme avant", (v["result"], v["pieces"]))
        posed = raw_states(cur)
        check(posed.get(hood_no) == (TRANSIT_LEAVING, char_a) and posed.get(knife_no) == (TRANSIT_ENTERING, char_a),
              "en base : la capuche en transit de retrait, la dague en transit de dépôt, toutes deux au nom du sac d'ArmTestA", posed)
        time.sleep(1.5)
        check(raw_states(cur) == posed, "une seconde et demie après, sauvegardes parties et non accusées : toujours en transit", raw_states(cur))
        _, lines = a.armory("list")
        listed = {piece_fields(l)[0]: piece_fields(l)[1] for l in lines if l.startswith("#")}
        check(listed.get(knife_no) == "rangee" and hood_no not in listed, "pour ArmTestA rien ne change : la dague est rangée, la capuche n'est plus listée", listed)
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)

        v, start, entries, _end, _frames = b.open_armory()
        by_no = {e["piece_no"]: e for e in entries}
        k = by_no.get(knife_no)
        check(v["result"] == "OK" and k is not None and k["where"] == WHERE_AWAY and k["holder"] >= 1 and start["holders"][k["holder"] - 1] == name_a
              and hood_no not in by_no,
              "l'autre compte de jeu ouvre : la dague est « ailleurs », chez ArmTestA", (v["result"], k, start))
        for no, label in ((knife_no, "la dague en transit de dépôt"), (hood_no, "la capuche en transit de retrait")):
            time.sleep(PACE_S)
            v = b.armory_cmd(CMD_WITHDRAW, no)[0]
            check(v["result"] == "PIECE_AWAY" and v["pieces"] == [] and v["gone"] == [], "il ne peut pas retirer %s : PIECE_AWAY" % label, v["result"])
        time.sleep(PACE_S)
        v = b.armory_cmd(CMD_DEPOSIT_PIECE, knife_no)[0]
        check(v["result"] == "NOT_IN_BAG", "ni la poser par son numéro : NOT_IN_BAG", v["result"])
        check(raw_states(cur) == posed, "rien n'a bougé en base", raw_states(cur))
        b.send_armory(CMD_CLOSE)
        b.drain(0.5)

        v = a.open_armory()[0]
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_WITHDRAW, knife_no)[0]
        check(v["result"] == "OK" and raw_states(cur).get(knife_no) == (TRANSIT_LEAVING, char_a) and bag_place(a, "1201 +3")[0] is not None,
              "ArmTestA reprend la dague qu'il vient de ranger, sans attendre : OK, la ligne repart en transit de retrait", (v["result"], raw_states(cur).get(knife_no)))
        knife_place = bag_place(a, "1201 +3")[0]
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_DEPOSIT, knife_place + 2)[0]
        check(v["result"] == "OK" and v["piece_no"] == knife_no and raw_states(cur).get(knife_no) == (TRANSIT_ENTERING, char_a),
              "et la range de nouveau : sa ligne, son numéro, en transit de dépôt", (v["result"], v["piece_no"], raw_states(cur).get(knife_no)))

        mark = log_last_id(cur)
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_WITHDRAW, sword_no)[0]
        check(v["result"] == "OK" and raw_states(cur).get(sword_no) == (TRANSIT_LEAVING, char_a), "retirer l'épée : en transit de retrait", (v["result"], raw_states(cur).get(sword_no)))
        a.command("@dropall %d" % IT_WEAPON)
        time.sleep(0.5)
        lines = journal(mark)
        check(sword_no not in raw_states(cur) and bag_place(a, "1101 +7")[0] is None,
              "l'épée quitte le sac par une autre voie (lâchée au sol) avant l'accusé : son transit est levé d'abord, sa ligne part", raw_states(cur).get(sword_no))
        check(names(lines) == ["ROW_DROPPED", "TRANSIT_EARLY", "WITHDRAW"] and all(l["piece_no"] == sword_no for l in lines),
              "le journal le dit : le retrait, le transit levé avant l'accusé, la ligne partie", names(lines))
        frozen = raw_states(cur)
        check(frozen.get(knife_no) == (TRANSIT_ENTERING, char_a) and frozen.get(hood_no) == (TRANSIT_LEAVING, char_a),
              "le char-server toujours muet, les autres transits tiennent", frozen)
    raw = wait_raw(cur, lambda r: r.get(knife_no) == (0, 0) and hood_no not in r)
    check(raw.get(knife_no) == (0, 0) and hood_no not in raw and raw.get(shirt_no) == (0, 0),
          "le char-server repart : ses accusés lèvent les transits — la dague est rangée, la ligne de la capuche, hors set, est partie", raw)
    time.sleep(0.5)
    cur.execute("SELECT `unique_id` FROM `inventory` WHERE `char_id` = %s", (char_a,))
    saved = {r[0] for r in cur.fetchall()}
    check(hood_uid in saved and knife_uid not in saved, "et le sac sauvegardé d'ArmTestA tient la capuche, plus la dague", sorted(u - UID_BASE for u in saved if u >= UID_BASE))

    print("\n— Les transits restés en plan se résolvent au chargement du personnage, contre son sac sauvegardé —")
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    a.cut()
    wait_offline(cur, account_a)
    cur.execute("SELECT `unique_id`, `nameid` FROM `inventory` WHERE `char_id` = %s", (char_a,))
    saved = dict(cur.fetchall())
    check(saved.get(hood_uid) == 2501 and saved.get(bound_uid) == 2501 and saved.get(rental_uid) == 2101,
          "le sac sauvegardé d'ArmTestA tient la capuche, la capuche liée et le bouclier loué", saved)
    absent_a, absent_b, absent_c = UID_BASE + 700, UID_BASE + 701, UID_BASE + 702
    stuck_ghost = 9306
    # Reprise, la pièce au sac, citée par un set : la ligne doit rester, sortie.
    pose_transit(cur, 9301, TRANSIT_LEAVING, account_a, char_a, 2501, hood_uid, refine=1)
    cur.execute("INSERT INTO `armory_set` (`user_id`, `set_no`, `name`, `kind`, `sort_order`, `job`) VALUES (%s, 77, 'Transit', 0, 77, 65535)", (USER_SHARED,))
    cur.execute("INSERT INTO `armory_set_slot` (`user_id`, `set_no`, `slot`, `piece_no`) VALUES (%s, 77, %s, 9301)", (USER_SHARED, SLOT_GARMENT))
    # Reprise, la pièce absente du sac : la sauvegarde n'a pas eu lieu, elle est restée à l'armurerie.
    pose_transit(cur, 9302, TRANSIT_LEAVING, account_a, char_a, 2301, absent_a)
    # Rangée, la pièce encore au sac, hors set : la sauvegarde n'a pas eu lieu, la ligne n'a rien à tenir.
    pose_transit(cur, 9303, TRANSIT_ENTERING, account_a, char_a, 2501, bound_uid)
    # Rangée, la pièce absente du sac : elle est à l'armurerie.
    pose_transit(cur, 9304, TRANSIT_ENTERING, account_a, char_a, 2101, absent_b)
    # Le personnage d'un compte de jeu qui n'est pas de ce compte Moonlight.
    pose_transit(cur, 9305, TRANSIT_LEAVING, account_c, char_c, 2301, absent_c)
    # Un personnage supprimé : personne ne chargera jamais ce sac.
    pose_transit(cur, stuck_ghost, TRANSIT_ENTERING, account_a, GHOST_CHAR, 2501, UID_BASE + 703)
    # L'identifiant est au sac, sur un AUTRE objet : il ne prouve rien.
    pose_transit(cur, 9307, TRANSIT_LEAVING, account_a, char_a, 2301, rental_uid)
    posed = raw_states(cur)

    lines_b = b.command("@armoryadmin transit %s" % name_a, until="armoryadmin transit :")
    shown = [l for l in lines_b if l.startswith("#")]
    check(len(shown) == 7 and "7 piece(s) en transit, 2 personnage(s) rearme(s)" in lines_b[-1]
          and any(l.startswith("#9306 transit-depot") and "personnage supprime" in l for l in shown)
          and any(l.startswith("#9301 transit-retrait") and name_a in l and "rearme" in l for l in shown)
          and any(l.startswith("#9305 transit-retrait") and ACCOUNTS[2][2] in l and "compte Moonlight %d" % USER_OTHER in l for l in shown),
          "le staff lit les sept transits : leur sens, leur personnage, celui qui est supprimé ; deux personnages hors ligne sont réarmés", lines_b)

    v, start, entries, _end, _frames = b.open_armory()
    by_no = {e["piece_no"]: e for e in entries}

    def away_at(piece_no, holder):
        e = by_no.get(piece_no)
        return e is not None and e["where"] == WHERE_AWAY and (start["holders"][e["holder"] - 1] if e["holder"] else "") == holder

    check(v["result"] == "OK" and away_at(9301, name_a) and away_at(9303, name_a) and away_at(9304, name_a) and away_at(stuck_ghost, ""),
          "l'autre compte de jeu ouvre avant qu'ArmTestA revienne : ces pièces sont « ailleurs », chez lui ; celle du personnage supprimé, chez personne",
          {n: by_no.get(n) for n in (9301, 9303, 9304, stuck_ghost)})
    check(all(n not in by_no for n in (9302, 9305, 9307)) and by_no.get(shirt_no, {}).get("where") == WHERE_STORED,
          "une reprise hors set ne se liste pas ; le reste de l'armurerie se lit comme avant", sorted(by_no))
    refused = []
    for no in range(9301, 9308):
        time.sleep(PACE_S)
        refused.append(b.armory_cmd(CMD_WITHDRAW, no)[0]["result"])
    check(refused == ["PIECE_AWAY"] * 7, "il ne peut en retirer aucune : sept PIECE_AWAY", refused)
    time.sleep(PACE_S)
    v = b.armory_cmd(CMD_DEPOSIT_PIECE, 9303)[0]
    check(v["result"] == "NOT_IN_BAG", "ni en poser une par son numéro : NOT_IN_BAG", v["result"])
    time.sleep(SET_PACE_S)
    v = b.set_cmd(CMD_SET_TAKE, 77)
    check(v["result"] == "OK" and v["count"] == 0 and v["remaining"] == 1 and v["pieces"] == [], "prendre le set qui en cite une : rien ne sort, une pièce laissée", (v["result"], v["count"], v["remaining"]))
    time.sleep(PACE_S)
    v = b.armory_cmd(CMD_WITHDRAW, shirt_no)[0]
    check(v["result"] == "OK", "un transit en plan ne bloque pas le reste : il retire la chemise", v["result"])
    time.sleep(PACE_S)
    v = b.armory_cmd(CMD_DEPOSIT, bag_place(b, "2301 +4")[0] + 2)[0]
    shirt_no = v["piece_no"]
    check(v["result"] == "OK", "et la range", v["result"])
    still = wait_raw(cur, lambda r: r.get(shirt_no) == (0, 0))
    check({n: s for n, s in still.items() if n >= 9301} == {n: s for n, s in posed.items() if n >= 9301} and still.get(shirt_no) == (0, 0),
          "les sept lignes posées n'ont pas bougé", still)
    b.send_armory(CMD_CLOSE)
    b.drain(0.5)

    mark = log_last_id(cur)
    a = enter(0)
    raw = raw_states(cur)
    check(raw.get(9301) == (1, char_a), "ArmTestA se charge. Reprise, au sac, citée par un set : la ligne est sortie, chez lui", raw.get(9301))
    check(raw.get(9302) == (0, 0), "reprise, absente du sac : la ligne est rangée, la pièce n'est pas perdue", raw.get(9302))
    check(9303 not in raw, "rangée, encore au sac, hors set : la ligne part, la pièce n'est pas dupliquée", raw.get(9303))
    check(raw.get(9304) == (0, 0), "rangée, absente du sac : la ligne est rangée", raw.get(9304))
    check(raw.get(9305) == (TRANSIT_LEAVING, char_c) and raw.get(stuck_ghost) == (TRANSIT_ENTERING, GHOST_CHAR) and raw.get(9307) == (HELD_LEAVING, char_a),
          "le transit d'un autre personnage et celui du personnage supprimé restent tels quels ; celui dont l'identifiant est sur un autre objet est écrit « à trancher »",
          (raw.get(9305), raw.get(stuck_ghost), raw.get(9307)))
    lines = journal(mark)
    got = sorted((l["name"], l["piece_no"], l["detail"]) for l in lines)
    wanted = sorted([("TRANSIT_TO_BAG", 9301, TRANSIT_LEAVING), ("TRANSIT_TO_ARMORY", 9302, TRANSIT_LEAVING), ("TRANSIT_TO_BAG", 9303, TRANSIT_ENTERING),
                     ("ROW_DROPPED", 9303, 0), ("TRANSIT_TO_ARMORY", 9304, TRANSIT_ENTERING), ("TRANSIT_STUCK", 9307, TRANSIT_LEAVING)])
    check(got == wanted, "chaque résolution a sa ligne au journal, avec l'état de transit qu'avait la pièce", got)
    check(lines != [] and all((l["account_id"], l["char_id"]) == (account_a, char_a) and name_a in str(l["char_name"]) for l in lines),
          "au nom d'ArmTestA, de son compte de jeu, sous le compte Moonlight de l'armurerie", [(l["account_id"], l["char_id"], l["char_name"]) for l in lines])

    v, start, entries, _end, _frames = a.open_armory()
    by_no = {e["piece_no"]: e for e in entries}
    check(v["result"] == "OK" and by_no.get(9302, {}).get("where") == WHERE_STORED and by_no.get(9304, {}).get("where") == WHERE_STORED
          and by_no.get(9301, {}).get("where") == WHERE_ON_ME and 9303 not in by_no,
          "il ouvre : les deux pièces rendues à l'armurerie sont rangées, celle du set est sur lui", {n: by_no.get(n, {}).get("where") for n in (9301, 9302, 9303, 9304)})
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_WITHDRAW, 9302)[0]
    raw = wait_raw(cur, lambda r: 9302 not in r)
    check(v["result"] == "OK" and 9302 not in raw and bag_place(a, "2301 +0")[0] is not None, "il retire l'une d'elles : OK, elle est au sac", (v["result"], raw.get(9302)))
    time.sleep(SET_PACE_S)
    v = a.set_cmd(CMD_SET_STORE, 77)
    raw = wait_raw(cur, lambda r: r.get(9301) == (0, 0))
    check(v["result"] == "OK" and v["count"] == 1 and raw.get(9301) == (0, 0), "et range le set dont la pièce lui est revenue : OK, la ligne est rangée", (v["result"], v["count"], raw.get(9301)))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    a.cut()
    wait_offline(cur, account_a)
    mark = log_last_id(cur)
    a = enter(0)
    check(journal(mark) == [] and raw_states(cur).get(9307) == (HELD_LEAVING, char_a),
          "ArmTestA se recharge : rien ne se rejoue, la ligne à trancher n'est pas rejugée contre un sac qui a pu bouger", names(journal(mark)))

    mark = log_last_id(cur)
    c = enter(2)
    lines = journal(mark)
    check(raw_states(cur).get(9305) == (0, 0), "ArmTestC, d'un autre compte Moonlight, se charge : la pièce absente de son sac est rangée dans l'armurerie d'où elle venait", raw_states(cur).get(9305))
    check([(l["name"], l["piece_no"], l["detail"], l["account_id"], l["char_id"]) for l in lines] == [("TRANSIT_TO_ARMORY", 9305, TRANSIT_LEAVING, account_c, char_c)],
          "le journal de CETTE armurerie le dit, au nom d'ArmTestC", [(l["name"], l["piece_no"], l["char_id"]) for l in lines])
    c.cut()

    lines_b = b.command("@armoryadmin transit %s" % name_a, until="armoryadmin transit :")
    shown = [l for l in lines_b if l.startswith("#")]
    check(sorted(l.split()[0] for l in shown) == ["#9306", "#9307"] and "0 personnage(s) rearme(s)" in lines_b[-1]
          and any(l.startswith("#9306") and "personnage supprime" in l for l in shown),
          "le staff ne lit plus que les deux transits que rien ne résoudra seul ; un personnage revenu en jeu n'est pas réarmé", lines_b)
    lines_b = b.command("@armoryadmin list %s" % name_a, until="armoryadmin list :")
    check(any(l.startswith("#9306 transit-depot ") for l in lines_b) and any(l.startswith("#9307 retrait-a-trancher ") for l in lines_b),
          "et @armoryadmin list les montre en transit, sans les maquiller", [l for l in lines_b if l.startswith("#93")])

    print("\n— Un exemplaire, un seul endroit —")
    for label, unique_id in (("dague", knife_uid), ("capuche", hood_uid)):
        cur.execute("SELECT (SELECT COUNT(*) FROM `inventory` WHERE `unique_id` = %s) + (SELECT COUNT(*) FROM `cart_inventory` WHERE `unique_id` = %s)"
                    " + (SELECT COUNT(*) FROM `armory_piece` WHERE `unique_id` = %s AND `state` IN (0, 2, 3))", (unique_id, unique_id, unique_id))
        found = cur.fetchone()[0]
        check(found == 1, "%s : un seul exemplaire, sacs, chariots et armurerie comptés" % label, found)

    a.cut()
    b.cut()
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


SECOND_CHAR = "ArmTestA2"  # un second personnage du premier compte de jeu
LOCK_WAIT_S = 50  # innodb_lock_wait_timeout : ce qu'une écriture attend un verrou avant d'échouer


class RowLock:
    """Tient un verrou d'écriture sur des lignes de la base d'essai : toute écriture d'un serveur sur ces lignes attend
    LOCK_WAIT_S secondes puis ÉCHOUE. C'est la seule panne de base que le robot sait provoquer sans droit de plus."""

    def __init__(self, query, params):
        self.query, self.params = query, params
        self.conn = None

    def __enter__(self):
        self.conn = db_open(autocommit=False)
        cur = self.conn.cursor()
        cur.execute(self.query + " FOR UPDATE", self.params)
        cur.fetchall()
        return self

    def __exit__(self, *_exc):
        self.conn.rollback()
        self.conn.close()
        return False


def wait_char_offline(cur, char_id, timeout):
    """Attend que le char-server ait dit ce personnage hors ligne ; vrai s'il l'a dit."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        cur.execute("SELECT `online` FROM `char` WHERE `char_id` = %s", (char_id,))
        if cur.fetchone()[0] == 0:
            time.sleep(2.0)
            return True
        time.sleep(0.5)
    return False


def wait_writers_quiet(cur, calm_s=4.0, timeout=200.0):
    """Attend qu'aucun serveur ne soit plus en train d'écrire `inventory` (ni d'attendre un verrou pour le faire) pendant `calm_s`."""
    deadline = time.monotonic() + timeout
    calm_since = time.monotonic()
    while time.monotonic() < deadline:
        cur.execute("SELECT COUNT(*) FROM information_schema.PROCESSLIST WHERE `DB` = DATABASE() AND `ID` <> CONNECTION_ID()"
                    " AND `COMMAND` = 'Query' AND `INFO` LIKE '%%`inventory`%%'")
        if cur.fetchone()[0] != 0:
            calm_since = time.monotonic()
        elif time.monotonic() - calm_since >= calm_s:
            return True
        time.sleep(0.25)
    return False


def cmd_lot4t2(_args=None):
    """Le complément du lot 4 ter : le transit ne se lève qu'à la sauvegarde de SON personnage, le sac refusé déconnecte,
    la pièce partie par une autre voie se voit, et le staff ne réarme qu'un sac qui tranche encore — sinon il tranche à la main."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    account_a, account_b = accounts[ACCOUNTS[0][0]], accounts[ACCOUNTS[1][0]]
    char_a = chars[account_a]
    name_a = ACCOUNTS[0][2]
    hood_uid = UID_BASE + 8
    SETTLE = False

    cur.execute(
        "INSERT INTO `char` (`account_id`, `char_num`, `name`, `class`, `base_level`, `job_level`, `str`, `agi`, `vit`, `int`, `dex`, `luk`,"
        " `max_hp`, `hp`, `max_sp`, `sp`, `last_map`, `last_x`, `last_y`, `save_map`, `save_x`, `save_y`, `sex`)"
        " VALUES (%s, 1, %s, 0, 99, 10, 99, 1, 1, 1, 1, 1, 500, 500, 50, 50, %s, %s, %s, %s, %s, %s, 'M')",
        (account_a, SECOND_CHAR) + 2 * START)
    char_a2 = cur.lastrowid

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def enter(rank, **more):
        player = Player(ACCOUNTS[rank][0], ACCOUNTS[rank][2], password, lengths, **more)
        player.send(0x0F24, struct.pack("<HI", 8, 0))
        player.drain(1.0)
        return player

    def transits(player, timeout=10):
        lines = player.command("@armoryadmin transit %s" % name_a, until="armoryadmin transit :", timeout=timeout)
        return {int(l.split()[0][1:]): l for l in lines if l.startswith("#")}, lines[-1]

    def settle_by_hand(player, action, piece_no):
        return player.command("@armoryadmin %s %d %s" % (action, piece_no, name_a), until="armoryadmin %s :" % action)[-1]

    def old(piece_no):
        cur.execute("UPDATE `armory_piece` SET `moved_at` = NOW() - INTERVAL 1 DAY WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, piece_no))

    a = enter(0)
    b = enter(1)
    v = a.open_armory()[0]
    check(v["result"] == "OK", "ouvrir : OK", v["result"])
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_DEPOSIT, bag_place(a, "2501 +1")[0] + 2)[0]
    hood_no = v["piece_no"]
    time.sleep(PACE_S)
    v2 = a.armory_cmd(CMD_DEPOSIT, bag_place(a, "1101 +7")[0] + 2)[0]
    sword_no = v2["piece_no"]
    raw = wait_raw(cur, lambda r: r.get(hood_no) == (0, 0) and r.get(sword_no) == (0, 0))
    check(v["result"] == "OK" and v2["result"] == "OK" and raw.get(hood_no) == (0, 0) and raw.get(sword_no) == (0, 0),
          "ArmTestA range la capuche et l'épée : rangées", raw)
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    a.cut()
    wait_offline(cur, account_a)

    print("\n— Une ligne à trancher n'est à personne, et seul le staff la tranche (T6) —")
    # Reprise à trancher, absente du sac.
    pose_transit(cur, 9601, HELD_LEAVING, account_a, char_a, 2301, UID_BASE + 720)
    # Un personnage supprimé.
    pose_transit(cur, 9603, TRANSIT_ENTERING, account_a, GHOST_CHAR, 2501, UID_BASE + 722)
    # Reprise à trancher, citée par un set.
    pose_transit(cur, 9604, HELD_LEAVING, account_a, char_a, 2501, UID_BASE + 723)
    # Rangée à trancher.
    pose_transit(cur, 9602, HELD_ENTERING, account_a, char_a, 2101, UID_BASE + 721)
    cur.execute("INSERT INTO `armory_set` (`user_id`, `set_no`, `name`, `kind`, `sort_order`, `job`) VALUES (%s, 78, 'Tranche', 0, 78, 65535)", (USER_SHARED,))
    cur.execute("INSERT INTO `armory_set_slot` (`user_id`, `set_no`, `slot`, `piece_no`) VALUES (%s, 78, %s, 9604)", (USER_SHARED, SLOT_GARMENT))

    shown, last = transits(b)
    check(sorted(shown) == [9601, 9602, 9603, 9604] and "0 personnage(s) rearme(s)" in last, "le staff lit quatre lignes et ne réarme personne", last)
    check(all(shown.get(n, "").startswith("#%d bloque-" % n) and "laissee a trancher" in shown.get(n, "") for n in (9601, 9602, 9604)),
          "les trois lignes d'ArmTestA : laissées à trancher", [shown.get(n) for n in (9601, 9602, 9604)])
    check("personnage supprime" in shown.get(9603, "") and "a trancher" in shown.get(9603, ""), "le personnage supprimé : à trancher", shown.get(9603))
    posed = raw_states(cur)

    mark = log_last_id(cur)
    a = enter(0)
    check(raw_states(cur) == posed and journal(mark) == [],
          "ArmTestA se charge : une ligne à trancher n'est pas jugée contre son sac, rien au journal", raw_states(cur))
    v, start, entries, _end, _frames = a.open_armory()
    by_no = {e["piece_no"]: e for e in entries}
    check(v["result"] == "OK" and by_no.get(9602, {}).get("where") == WHERE_AWAY and by_no.get(9604, {}).get("where") == WHERE_AWAY and 9601 not in by_no,
          "ArmTestA ouvre : une ligne à trancher n'est à personne, il la voit « ailleurs » ; la reprise hors set ne se liste pas", (by_no.get(9602), by_no.get(9604)))
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_WITHDRAW, 9602)[0]
    check(v["result"] == "PIECE_AWAY" and raw_states(cur) == posed, "et ne peut pas retirer la pièce « en dépôt » à son nom : PIECE_AWAY", v["result"])
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)

    mark = log_last_id(cur)
    last = settle_by_hand(b, "toarmory", 9601)
    lines = journal(mark)
    check("OK" in last and "dite rangee" in last and raw_states(cur).get(9601) == (0, 0), "@armoryadmin toarmory : la ligne est rangée", (last, raw_states(cur).get(9601)))
    check([(l["name"], l["piece_no"], l["detail"], l["amount"], l["account_id"]) for l in lines] == [("STAFF_SETTLE", 9601, HELD_LEAVING, 0, account_b)],
          "une ligne au journal, au nom du staff : STAFF_SETTLE, vers l'armurerie, l'état qu'elle avait", [(l["name"], l["piece_no"], l["detail"], l["amount"]) for l in lines])
    mark = log_last_id(cur)
    last = settle_by_hand(b, "tobag", 9603)
    lines = journal(mark)
    check("OK" in last and 9603 not in raw_states(cur), "@armoryadmin tobag sur la pièce du personnage supprimé, hors set : dite sortie, sa ligne part", (last, raw_states(cur).get(9603)))
    check([(l["name"], l["piece_no"], l["amount"]) for l in lines] == [("STAFF_SETTLE", 9603, 1), ("ROW_DROPPED", 9603, 0)],
          "le journal : STAFF_SETTLE vers le sac, puis la ligne partie", [(l["name"], l["piece_no"], l["amount"]) for l in lines])
    last = settle_by_hand(b, "tobag", 9604)
    check("OK" in last and raw_states(cur).get(9604) == (1, char_a), "tobag sur la pièce qu'un set cite : sortie, chez ArmTestA, la ligne reste", (last, raw_states(cur).get(9604)))
    last = settle_by_hand(b, "toarmory", 9602)
    check("OK" in last and raw_states(cur).get(9602) == (0, 0), "toarmory sur le dépôt : rangée", (last, raw_states(cur).get(9602)))
    # Un costume tranché vers l'armurerie n'ouvre pas son look. La ligne part ensuite : la suite du lot ne la connaît pas.
    cur.execute("DELETE FROM `armory_look` WHERE `user_id` = %s AND `nameid` = %s", (USER_SHARED, LOOK_BATCH[0]))
    pose_transit(cur, 9605, HELD_ENTERING, account_a, char_a, LOOK_BATCH[0], UID_BASE + 724)
    cur.execute("UPDATE `armory_piece` SET `costume` = 1 WHERE `user_id` = %s AND `piece_no` = 9605", (USER_SHARED,))
    cur.execute("SELECT COUNT(*) FROM `armory_look`")
    looks_before = cur.fetchone()[0]
    mark = log_last_id(cur)
    last = settle_by_hand(b, "toarmory", 9605)
    lines = journal(mark)
    cur.execute("SELECT COUNT(*) FROM `armory_look`")
    looks_after = cur.fetchone()[0]
    check("OK" in last and raw_states(cur).get(9605) == (0, 0) and looks_after == looks_before and [l["name"] for l in lines] == ["STAFF_SETTLE"],
          "toarmory sur un costume : rangé, aucune ligne de look dans toute la base, STAFF_SETTLE seul au journal",
          (last, raw_states(cur).get(9605), looks_before, looks_after, [l["name"] for l in lines]))
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = 9605", (USER_SHARED,))
    last = settle_by_hand(b, "toarmory", 9602)
    check("ALREADY_STORED" in last and "inchangee" in last, "trancher une ligne qui n'est plus en transit : refusé, ALREADY_STORED", last)
    last = settle_by_hand(b, "tobag", 9999)
    check("NO_PIECE" in last, "un numéro qui n'existe pas : NO_PIECE", last)

    print("\n— Un transit vivant se dit tel, ne se tranche pas, et la pièce partie par une autre voie se voit (T6, T5) —")
    pid = char_server_pid()
    if not check(pid is not None, "le char-server d'essai est trouvé par son port", pid):
        sys.exit("Sans char-server à suspendre, la suite ne prouve rien.")
    v = a.open_armory()[0]
    with Frozen(pid):
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_WITHDRAW, sword_no)[0]
        check(v["result"] == "OK" and raw_states(cur).get(sword_no) == (TRANSIT_LEAVING, char_a), "char-server muet, ArmTestA retire l'épée : en transit de retrait", v["result"])
        shown, _last = transits(b)
        check("se leve a l'accuse" in shown.get(sword_no, ""), "le staff lit « se lève à l'accusé » : un transit en mémoire porte bien la pièce", shown.get(sword_no))
        last = settle_by_hand(b, "toarmory", sword_no)
        check("BUSY" in last and raw_states(cur).get(sword_no) == (TRANSIT_LEAVING, char_a), "et ne peut pas le trancher : BUSY, rien ne bouge", last)
        b.cut()
        # L'écriture qui doit dire l'épée « sortie » avant qu'elle quitte le sac va échouer.
        with RowLock("SELECT `piece_no` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, sword_no)):
            started = time.monotonic()
            a.command("@dropall %d" % IT_WEAPON)
            shown, _last = transits(a, timeout=LOCK_WAIT_S + 40)
            waited = time.monotonic() - started
            check(bag_place(a, "1101 +7")[0] is None and raw_states(cur).get(sword_no) == (TRANSIT_LEAVING, char_a) and waited >= LOCK_WAIT_S - 5,
                  "l'épée est lâchée au sol et l'écriture de sa ligne a échoué (verrou tenu %d s) : la pièce est partie, la ligne dit encore « en retrait »" % LOCK_WAIT_S,
                  (round(waited), raw_states(cur).get(sword_no)))
            check("partie du sac par une autre voie" in shown.get(sword_no, ""), "le staff la lit : partie du sac par une autre voie", shown.get(sword_no))
    raw = wait_raw(cur, lambda r: sword_no not in r)
    check(sword_no not in raw, "le char-server repart : la levée dit l'épée sortie, et sa ligne, hors set, part — elle n'est pas revenue à l'armurerie", raw.get(sword_no))
    shown, _last = transits(a)
    check(sword_no not in shown, "le staff ne la lit plus", sorted(shown))

    print("\n— Un sac refusé déconnecte le joueur, et le transit se résout au chargement suivant (T4, T2) —")
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    a.cut()
    wait_offline(cur, account_a)
    pose_transit(cur, 9701, TRANSIT_ENTERING, account_a, char_a, 2101, UID_BASE + 730)
    b = enter(1)
    shown, last = transits(b)
    check("rearme" in shown.get(9701, ""), "un transit posé à la main est réarmé par le staff", shown.get(9701))
    b.cut()
    mark = log_last_id(cur)
    refusal, waited = None, 0.0
    with RowLock("SELECT `piece_no` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, 9701)):
        started = time.monotonic()
        # Le client est accepté sur la carte AVANT que son sac arrive : il charge la carte, et c'est là que le refus tombe.
        refused = Player(ACCOUNTS[0][0], name_a, password, lengths, handshake=False)
        refusal = "pendu"
        while time.monotonic() - started < LOCK_WAIT_S + 40:
            try:
                got = refused.wire.packet(1.0)
            except OSError as error:
                refusal = "coupé sans message : %s" % error
                break
            if got is not None and got[0] == 0x0081:
                refusal = "refusé (%d)" % got[1][2]
                break
        waited = time.monotonic() - started
        refused.cut()
    check(refusal == "refusé (1)" and waited >= LOCK_WAIT_S - 5,
          "la résolution échoue (verrou tenu %d s) : ArmTestA n'est pas laissé pendu, il reçoit « serveur fermé » (0x0081, type 1)" % LOCK_WAIT_S, (refusal, round(waited)))
    check(raw_states(cur).get(9701) == (TRANSIT_ENTERING, char_a) and journal(mark) == [], "rien n'est résolu, rien au journal", raw_states(cur).get(9701))
    wait_offline(cur, account_a)
    a = enter(0)
    lines = journal(mark)
    check(raw_states(cur).get(9701) == (0, 0) and [(l["name"], l["piece_no"]) for l in lines] == [("TRANSIT_TO_ARMORY", 9701)],
          "il revient, sans que le staff ait rien refait : le transit n'a pas été oublié, il est résolu, une ligne au journal",
          (raw_states(cur).get(9701), [(l["name"], l["piece_no"]) for l in lines]))

    print("\n— Un transit ne se lève qu'à la sauvegarde de SON personnage (T1) —")
    v = a.open_armory()[0]
    cur.execute("SELECT COUNT(*) FROM `inventory` WHERE `char_id` = %s AND `unique_id` = %s", (char_a, hood_uid))
    check(v["result"] == "OK" and cur.fetchone()[0] == 0 and raw_states(cur).get(hood_no) == (0, 0), "la capuche est rangée, absente du sac sauvegardé d'ArmTestA", raw_states(cur).get(hood_no))
    # Toute écriture du sac d'ArmTestA va échouer : sa sauvegarde du retrait, puis celle de sa sortie.
    with RowLock("SELECT `id` FROM `inventory` WHERE `char_id` = %s", (char_a,)):
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_WITHDRAW, hood_no)[0]
        check(v["result"] == "OK" and raw_states(cur).get(hood_no) == (TRANSIT_LEAVING, char_a), "ArmTestA retire la capuche, hors set : en transit de retrait", v["result"])
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        a.cut()
        started = time.monotonic()
        gone = wait_char_offline(cur, char_a, 4 * LOCK_WAIT_S)
        quiet_writers = wait_writers_quiet(cur)
        waited = time.monotonic() - started
        check(gone and quiet_writers and waited >= LOCK_WAIT_S,
              "il quitte le jeu ; chacune des sauvegardes de son sac a attendu le verrou puis échoué, jusqu'à la dernière", round(waited))
    cur.execute("SELECT COUNT(*) FROM `inventory` WHERE `char_id` = %s AND `unique_id` = %s", (char_a, hood_uid))
    check(cur.fetchone()[0] == 0 and raw_states(cur).get(hood_no) == (TRANSIT_LEAVING, char_a),
          "la capuche n'est PAS dans son sac sauvegardé, et sa ligne est toujours en transit de retrait", raw_states(cur).get(hood_no))
    a2 = Player(ACCOUNTS[0][0], SECOND_CHAR, password, lengths, slot=1)
    check(a2.char_id == char_a2, "le joueur prend son autre personnage, du même compte de jeu", (a2.char_id, char_a2))
    a2.command("@item 501 1")
    a2.cut()
    wait_char_offline(cur, char_a2, 30)
    cur.execute("SELECT COUNT(*) FROM `inventory` WHERE `char_id` = %s AND `nameid` = 501", (char_a2,))
    check(cur.fetchone()[0] == 1, "la sauvegarde du sac de cet autre personnage a réussi", "")
    check(raw_states(cur).get(hood_no) == (TRANSIT_LEAVING, char_a),
          "elle n'a PAS levé le transit d'ArmTestA : la ligne de la capuche est toujours là, en transit — la pièce n'est pas perdue", raw_states(cur).get(hood_no))
    mark = log_last_id(cur)
    a = enter(0)
    lines = journal(mark)
    check(raw_states(cur).get(hood_no) == (0, 0) and [(l["name"], l["piece_no"]) for l in lines] == [("TRANSIT_TO_ARMORY", hood_no)],
          "ArmTestA revient : son sac sauvegardé, sans la capuche, tranche — elle est rangée à l'armurerie", (raw_states(cur).get(hood_no), [(l["name"], l["piece_no"]) for l in lines]))
    cur.execute("SELECT (SELECT COUNT(*) FROM `inventory` WHERE `unique_id` = %s) + (SELECT COUNT(*) FROM `armory_piece` WHERE `unique_id` = %s AND `state` IN (0, 2, 3))", (hood_uid, hood_uid))
    found = cur.fetchone()[0]
    check(found == 1, "la capuche : un seul exemplaire, sacs et armurerie comptés", found)
    a.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


REISSUE_NPC = "tests/armory_bot"  # moon/tests/armory_bot.npc, chargé par @reloadnpcfile
REISSUE_FLAG = "script_reissue_unique_id"
KNIFE, OTHER_KNIFE = 1201, 1204
CARD_FIRST, CARD_SECOND = 4702, 4703
CZ_NPC_NEXT, CZ_NPC_CLOSE, ZC_NPC_NEXT = 0x00B9, 0x0146, 0x00B5


def bag_by_uid(player):
    """Le sac d'équipement par identifiant : {unique_id: [(place, champs, emplacement porté)]}."""
    found = {}
    for place, (fields, equip, _entry) in bag_state(player).items():
        found.setdefault(int(fields.rsplit(" u", 1)[1]), []).append((place, fields, equip))
    return found


def uids_of(player, nameid):
    """Les identifiants des exemplaires de cet objet au sac."""
    return sorted(uid for uid, items in bag_by_uid(player).items() for _p, fields, _e in items if fields.startswith("%d +" % nameid))


def cmd_lot4q(_args=None):
    """Le lot 4 quater : une pièce qu'un script de PNJ détruit puis rend garde son identifiant, donc sa ligne et ses sets."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    char_ids = list(chars.values())
    check = Check()
    account_a = accounts[ACCOUNTS[0][0]]
    char_a = chars[account_a]
    knife_uid, hood_uid, shirt_uid = UID_BASE + 3, UID_BASE + 8, UID_BASE + 2

    def enter(rank):
        player = Player(ACCOUNTS[rank][0], ACCOUNTS[rank][2], password, lengths)
        player.send(0x0F24, struct.pack("<HI", 8, 0))
        player.drain(1.0)
        return player

    def armq(player, what, arg="", until="DONE"):
        lines = player.command("@armq %s %s" % (what, arg), until="armq %s : " % what)
        return lines[-1].endswith(until)

    def deposit_uid(player, unique_id):
        items = bag_by_uid(player).get(unique_id, [])
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_DEPOSIT, (items[0][0] if len(items) == 1 else 9000) + 2)[0]

    def withdraw(player, piece_no):
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_WITHDRAW, piece_no)[0]

    def wear_uid(player, unique_id, position):
        items = bag_by_uid(player).get(unique_id, [])
        if len(items) == 1:
            player.wear(items[0][0], position)
        now = bag_by_uid(player).get(unique_id, [])
        return len(now) == 1 and now[0][2] == position

    def row(piece_no):
        settle(cur)
        cur.execute("SELECT `state`, `nameid`, `refine`, `card3`, `unique_id` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s",
                    (USER_SHARED, piece_no))
        return cur.fetchone()

    def slots(set_no):
        return set_rows(cur).get(set_no, {}).get("slots")

    def saved_uids(char_id):
        cur.execute("SELECT `unique_id` FROM `inventory` WHERE `char_id` = %s AND `unique_id` <> 0", (char_id,))
        return [r[0] for r in cur.fetchall()]

    a = enter(0)
    a.command("@reloadnpcfile " + REISSUE_NPC)
    if not check(armq(a, "ping"), "le script d'essai est chargé : @armq répond"):
        sys.exit("Sans le script d'essai, la suite ne prouve rien.")
    a.command("@setbattleflag %s 1" % REISSUE_FLAG)

    print("\n— Une pièce citée par un set sort de l'armurerie —")
    v = a.open_armory()[0]
    check(v["result"] == "OK", "ouvrir : OK", v["result"])
    v = deposit_uid(a, knife_uid)
    knife_no = v["piece_no"]
    check(v["result"] == "OK" and knife_no != 0, "ranger la dague portée : OK", v["result"])
    v = deposit_uid(a, hood_uid)
    hood_no = v["piece_no"]
    check(v["result"] == "OK" and hood_no != 0, "ranger la capuche : OK", v["result"])
    time.sleep(SET_PACE_S)
    v = a.set_cmd(CMD_SET_CREATE, KIND_GENERAL, set_name("Quater"))
    set_no = v["piece_no"]
    check(v["result"] == "OK" and set_no != 0, "créer un set : OK", v["result"])
    for slot, piece_no in ((SLOT_WEAPON, knife_no), (SLOT_GARMENT, hood_no)):
        time.sleep(PACE_S)
        v = a.set_cmd(CMD_SET_PLACE, set_no | slot << 16, struct.pack("<I", piece_no))
        check(v["result"] == "OK", "poser la pièce %d à la place %d : OK" % (piece_no, slot), v["result"])
    wanted = {SLOT_WEAPON: knife_no, SLOT_GARMENT: hood_no}
    check(slots(set_no) == wanted, "le set cite la dague et la capuche", slots(set_no))
    for piece_no in (knife_no, hood_no):
        v = withdraw(a, piece_no)
        check(v["result"] == "OK", "retirer la pièce %d : OK" % piece_no, v["result"])
    states = piece_states(cur)
    check(states.get(knife_no) == (1, char_a) and states.get(hood_no) == (1, char_a),
          "les deux lignes restent, marquées sorties chez ce personnage", states)

    print("\n— Elle passe par un enchanteur (delequip puis getitem2 du même objet) et revient —")
    check(wear_uid(a, knife_uid, EQP_HAND_R), "le personnage porte sa dague")
    check(armq(a, "enchant", "hand"), "@armq enchant : le script va au bout")
    bag = bag_by_uid(a)
    mine = bag.get(knife_uid, [])
    check(len(mine) == 1 and mine[0][1].startswith("%d +3 " % KNIFE) and " c0,0,0,%d " % CARD_FIRST in mine[0][1] and mine[0][2] == 0,
          "la dague rendue garde son identifiant, son raffinement, et porte l'enchantement", bag)
    check(uids_of(a, KNIFE) == [knife_uid], "le sac ne porte qu'UNE dague, sous cet identifiant", uids_of(a, KNIFE))
    check(row(knife_no) == (1, KNIFE, 3, 0, knife_uid), "sa ligne n'a pas bougé : sortie, sous le même identifiant", row(knife_no))
    v = deposit_uid(a, knife_uid)
    check(v["result"] == "OK" and v["piece_no"] == knife_no, "la ranger : OK, elle retrouve SON numéro", (v["result"], v["piece_no"], knife_no))
    check(row(knife_no) == (0, KNIFE, 3, CARD_FIRST, knife_uid), "sa ligne est rangée et porte l'enchantement", row(knife_no))
    check(slots(set_no) == wanted, "le set la cite toujours", slots(set_no))
    check(count_rows(cur) == 2, "l'armurerie tient deux lignes, pas trois", count_rows(cur))
    check(places_of(cur, knife_uid, char_ids) == ["armurerie %d #%d" % (USER_SHARED, knife_no)],
          "l'exemplaire n'existe qu'à un endroit", places_of(cur, knife_uid, char_ids))

    print("\n— Une remise à neuf (delequip puis getitem du même objet) —")
    check(wear_uid(a, hood_uid, EQP_GARMENT), "le personnage porte sa capuche")
    check(armq(a, "reset", "garment"), "@armq reset : le script va au bout")
    mine = bag_by_uid(a).get(hood_uid, [])
    check(len(mine) == 1 and mine[0][1].startswith("2501 +0 "), "la capuche rendue garde son identifiant, raffinement remis à zéro", bag_by_uid(a))
    v = deposit_uid(a, hood_uid)
    check(v["result"] == "OK" and v["piece_no"] == hood_no and row(hood_no)[:3] == (0, 2501, 0) and slots(set_no) == wanted,
          "la ranger : elle retrouve son numéro, sa ligne prend le raffinement, le set la cite toujours", (v["result"], v["piece_no"], row(hood_no)))

    print("\n— Une pièce désignée par son objet (delitem puis getitem2), jamais passée par l'armurerie —")
    before = count_rows(cur)
    check(uids_of(a, 2301) == [shirt_uid], "la chemise est au sac sous son identifiant", uids_of(a, 2301))
    check(armq(a, "bag", "2301") and uids_of(a, 2301) == [shirt_uid], "@armq bag : la chemise rendue garde son identifiant", uids_of(a, 2301))
    check(armq(a, "func", "2301") and uids_of(a, 2301) == [shirt_uid], "@armq func : de même quand le retrait et le don sont dans une fonction appelée",
          uids_of(a, 2301))
    mine = bag_by_uid(a).get(shirt_uid, [])
    check(len(mine) == 1 and " c0,0,0,%d " % CARD_SECOND in mine[0][1], "elle porte l'enchantement de la fonction", mine)
    check(count_rows(cur) == before, "rien ne s'écrit dans l'armurerie pour une pièce qu'elle ne connaît pas", count_rows(cur))

    print("\n— Un compte qui n'a jamais ouvert l'armurerie —")
    c = enter(2)
    c.command("@item %d 1" % KNIFE)
    first = uids_of(c, KNIFE)
    check(len(first) == 1 and first[0] != 0, "ArmTestC reçoit une dague, qui a un identifiant", first)
    check(armq(c, "bag", str(KNIFE)) and uids_of(c, KNIFE) == first, "enchantée, elle le garde", uids_of(c, KNIFE))
    cur.execute("SELECT (SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` = %s) + (SELECT COUNT(*) FROM `armory_log` WHERE `user_id` = %s)"
                " + (SELECT COUNT(*) FROM `armory_account` WHERE `user_id` = %s)", (USER_OTHER, USER_OTHER, USER_OTHER))
    check(cur.fetchone()[0] == 0, "aucune ligne d'armurerie, de journal ni de verrou pour son compte Moonlight")
    c.cut()

    print("\n— Le transit : la pièce reprise passe par le PNJ avant l'accusé de sa sauvegarde —")
    pid = char_server_pid()
    if not check(pid is not None, "le char-server d'essai est trouvé par son port", pid):
        sys.exit("Sans char-server à suspendre, la suite ne prouve rien.")
    mark = log_last_id(cur)
    SETTLE = False
    with Frozen(pid):
        v = withdraw(a, knife_no)
        raw = raw_states(cur)
        check(v["result"] == "OK" and raw.get(knife_no) == (2, char_a), "retirer la dague, char-server suspendu : sa ligne est en transit", (v["result"], raw))
        check(armq(a, "bag", str(KNIFE)) and uids_of(a, KNIFE) == [knife_uid], "@armq bag : la dague rendue garde son identifiant", uids_of(a, KNIFE))
        raw = raw_states(cur)
        check(raw.get(knife_no) == (1, char_a), "sa ligne est dite sortie AVANT qu'elle quitte le sac : le transit est levé tôt", raw)
    SETTLE = True
    time.sleep(1.0)
    early = [l for l in log_rows(cur, mark, USER_SHARED) if l["name"] == "TRANSIT_EARLY"]
    check(len(early) == 1, "le journal porte UNE levée anticipée", [l["name"] for l in log_rows(cur, mark, USER_SHARED)])
    check(row(knife_no) == (1, KNIFE, 3, CARD_FIRST, knife_uid) and slots(set_no) == wanted,
          "les accusés venus, la ligne est sortie, toujours citée par le set", row(knife_no))
    v = deposit_uid(a, knife_uid)
    check(v["result"] == "OK" and v["piece_no"] == knife_no and row(knife_no)[:2] == (0, KNIFE) and row(knife_no)[2] == 0,
          "la ranger : elle retrouve son numéro, la ligne prend l'objet tel qu'il revient", (v["result"], v["piece_no"], row(knife_no)))

    print("\n— La différence : le même enchanteur, le mécanisme éteint —")
    a.command("@setbattleflag %s 0" % REISSUE_FLAG)
    v = withdraw(a, knife_no)
    check(v["result"] == "OK" and wear_uid(a, knife_uid, EQP_HAND_R), "retirer la dague et la porter", v["result"])
    check(armq(a, "enchant", "hand"), "@armq enchant : le script va au bout")
    a.command("@setbattleflag %s 1" % REISSUE_FLAG)
    fresh = uids_of(a, KNIFE)
    check(len(fresh) == 1 and fresh[0] != knife_uid, "la dague rendue porte un identifiant NEUF", (fresh, knife_uid))
    v = deposit_uid(a, fresh[0]) if len(fresh) == 1 else dict(result="?", piece_no=0)
    fresh_no = v["piece_no"]
    check(v["result"] == "OK" and fresh_no not in (0, knife_no), "rangée, elle prend un AUTRE numéro : l'armurerie ne la reconnaît pas", (v["result"], fresh_no))
    check(row(knife_no)[0] == 1 and slots(set_no) == wanted and count_rows(cur) == 3,
          "l'ancienne ligne reste sortie et le set la cite toujours : la place désigne une pièce qui n'existe plus", (row(knife_no), slots(set_no)))
    check(places_of(cur, knife_uid, char_ids) == [], "l'ancien identifiant n'est plus nulle part", places_of(cur, knife_uid, char_ids))
    fresh_uid = fresh[0] if len(fresh) == 1 else 0
    v = withdraw(a, fresh_no)
    check(v["result"] == "OK" and uids_of(a, KNIFE) == [fresh_uid], "reprendre cette dague pour la suite", v["result"])

    print("\n— L'objet change (delequip puis getitem d'un AUTRE objet) : l'identifiant ne suit pas —")
    check(wear_uid(a, fresh_uid, EQP_HAND_R) and armq(a, "other", "hand"), "@armq other : le script va au bout")
    other = uids_of(a, OTHER_KNIFE)
    check(len(other) == 1 and other[0] not in (0, fresh_uid) and uids_of(a, KNIFE) == [],
          "l'objet rendu porte un identifiant neuf, l'ancien n'est plus au sac", (other, fresh_uid))

    print("\n— Deux dons après un retrait : un seul reprend l'identifiant —")
    a.command("@item %d 1" % KNIFE)
    twice_uid = uids_of(a, KNIFE)[0]
    check(wear_uid(a, twice_uid, EQP_HAND_R) and armq(a, "twice", "hand"), "@armq twice : le script va au bout")
    both = uids_of(a, KNIFE)
    check(len(both) == 2 and len(set(both)) == 2 and twice_uid in both, "deux dagues, deux identifiants, dont celui de la pièce détruite", (both, twice_uid))
    for unique_id in both:
        if unique_id != twice_uid:
            deposit_uid(a, unique_id)
    check(uids_of(a, KNIFE) == [twice_uid], "la seconde dague est rangée : il en reste une au sac", uids_of(a, KNIFE))

    print("\n— Le script s'arrête entre le retrait et le don —")
    check(wear_uid(a, twice_uid, EQP_HAND_R) and armq(a, "drop", "hand") and uids_of(a, KNIFE) == [],
          "@armq drop : la dague est détruite, le script finit là", uids_of(a, KNIFE))
    check(armq(a, "give", str(KNIFE)), "@armq give, une AUTRE exécution : le script va au bout")
    given = uids_of(a, KNIFE)
    check(len(given) == 1 and given[0] not in (0, twice_uid), "la dague donnée porte un identifiant neuf : l'ancien est mort avec son script", (given, twice_uid))

    print("\n— Un « next » entre le retrait et le don —")
    wait_uid = given[0] if given else 0
    check(wear_uid(a, wait_uid, EQP_HAND_R), "le personnage porte sa dague")
    a.trace = []
    a.command("@armq wait hand", until="armq wait : NEXT")
    a.drain(0.5)
    asked = [struct.unpack_from("<I", d, 2)[0] for o, d in a.trace if o == ZC_NPC_NEXT]
    a.trace = None
    check(len(asked) == 1 and uids_of(a, KNIFE) == [], "le dialogue attend, la dague est détruite", (asked, uids_of(a, KNIFE)))
    a.lines = []
    a.send(CZ_NPC_NEXT, struct.pack("<I", asked[0] if asked else 0))
    a.drain(0.7)
    a.send(CZ_NPC_CLOSE, struct.pack("<I", asked[0] if asked else 0))
    a.drain(0.5)
    check(any(line.startswith("armq wait : DONE") for line in a.lines) and uids_of(a, KNIFE) == [wait_uid],
          "le joueur continue : la dague rendue garde son identifiant", (a.lines, uids_of(a, KNIFE), wait_uid))

    print("\n— Le joueur se déconnecte pendant ce « next » —")
    check(wear_uid(a, wait_uid, EQP_HAND_R), "le personnage porte sa dague")
    a.command("@armq wait hand", until="armq wait : NEXT")
    a.cut()
    check(wait_char_offline(cur, char_a, 30), "le personnage est dit hors ligne")
    check(wait_uid not in saved_uids(char_a), "son sac sauvegardé ne porte plus cet identifiant : la pièce est détruite, pas dupliquée", saved_uids(char_a))
    a = enter(0)
    check(uids_of(a, KNIFE) == [], "revenu en jeu, il n'a pas de dague")
    check(armq(a, "give", str(KNIFE)), "@armq give : le script va au bout")
    given = uids_of(a, KNIFE)
    check(len(given) == 1 and given[0] not in (0, wait_uid), "la dague donnée porte un identifiant neuf", (given, wait_uid))

    print("\n— Le don est refusé : le sac est plein —")
    full_uid = given[0] if given else 0
    check(wear_uid(a, full_uid, EQP_HAND_R) and armq(a, "full", "hand"), "@armq full : le script va au bout")
    check(uids_of(a, KNIFE) == [], "le don a été refusé : pas de dague au sac", uids_of(a, KNIFE))
    check(armq(a, "clear") and armq(a, "give", str(KNIFE)), "le sac vidé de ses Cutter, @armq give : le script va au bout")
    given = uids_of(a, KNIFE)
    check(len(given) == 1 and given[0] not in (0, full_uid), "la dague donnée porte un identifiant neuf : le refus a consommé l'ancien", (given, full_uid))

    print("\n— Aucun identifiant à deux endroits —")
    seen = [uid for uid, items in bag_by_uid(a).items() if uid != 0 and len(items) > 1]
    check(seen == [], "au sac d'ArmTestA, chaque identifiant ne désigne qu'un objet", seen)
    a.cut()
    check(wait_char_offline(cur, char_a, 30), "le personnage est dit hors ligne")
    settle(cur)
    cur.execute("SELECT `unique_id`, COUNT(*) FROM `inventory` WHERE `char_id` IN %s AND `unique_id` <> 0 GROUP BY `unique_id` HAVING COUNT(*) > 1", (char_ids,))
    twins = cur.fetchall()
    check(twins == (), "dans les sacs sauvegardés, aucun identifiant n'est porté deux fois", twins)
    cur.execute("SELECT `armory_piece`.`unique_id` FROM `armory_piece` JOIN `inventory` ON `inventory`.`unique_id` = `armory_piece`.`unique_id`"
                " WHERE `armory_piece`.`user_id` = %s AND `armory_piece`.`state` = 0 AND `inventory`.`char_id` IN %s", (USER_SHARED, char_ids))
    both = cur.fetchall()
    check(both == (), "aucune pièce n'est à la fois rangée et dans un sac", both)

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def cmd_lot4c(_args=None):
    """Les corrections de la relecture finale : la ligne à trancher (Q3), le staff contre le sac (Q4), le sac refusé (Q2)."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    account_a, account_b = accounts[ACCOUNTS[0][0]], accounts[ACCOUNTS[1][0]]
    char_a = chars[account_a]
    name_a = ACCOUNTS[0][2]
    rental_uid, bound_uid = UID_BASE + 4, UID_BASE + 7
    SETTLE = False

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def enter(rank, **more):
        player = Player(ACCOUNTS[rank][0], ACCOUNTS[rank][2], password, lengths, **more)
        player.send(0x0F24, struct.pack("<HI", 8, 0))
        player.drain(1.0)
        return player

    def transits(player):
        lines = player.command("@armoryadmin transit %s" % name_a, until="armoryadmin transit :")
        return {int(l.split()[0][1:]): l for l in lines if l.startswith("#")}, lines[-1]

    def settle_by_hand(player, action, piece_no):
        return player.command("@armoryadmin %s %d %s" % (action, piece_no, name_a), until="armoryadmin %s :" % action)[-1]

    def leave(player):
        player.cut()
        wait_offline(cur, account_a)

    def saved_char():
        cur.execute("SELECT `hp`, `sp`, `last_map`, `last_x`, `last_y` FROM `char` WHERE `char_id` = %s", (char_a,))
        return cur.fetchone()

    def saved_bag():
        cur.execute("SELECT `nameid`, `amount`, `unique_id` FROM `inventory` WHERE `char_id` = %s ORDER BY `nameid`, `unique_id`", (char_a,))
        return list(cur.fetchall())

    b = enter(1)
    # ArmTestA entre et sort : sa connexion est datée, comme celle de qui a choisi son personnage pendant une panne.
    leave(enter(0))

    print("\n— Chaque ligne se juge pour elle-même, et celle qui ne se résout pas est écrite « à trancher » (Q3) —")
    # Reprise ANCIENNE, absente du sac : sa date ne compte pas.
    pose_transit(cur, 9801, TRANSIT_LEAVING, account_a, char_a, 2301, UID_BASE + 740)
    cur.execute("UPDATE `armory_piece` SET `moved_at` = NOW() - INTERVAL 1 DAY WHERE `user_id` = %s AND `piece_no` = 9801", (USER_SHARED,))
    # Rangée, l'identifiant au sac sur un AUTRE objet : ne se résout pas.
    pose_transit(cur, 9802, TRANSIT_ENTERING, account_a, char_a, 2301, rental_uid)
    # Reprise récente, absente du sac.
    pose_transit(cur, 9803, TRANSIT_LEAVING, account_a, char_a, 2501, UID_BASE + 741)
    shown, last = transits(b)
    check(sorted(shown) == [9801, 9802, 9803] and "1 personnage(s) rearme(s)" in last and all("resolu a son prochain chargement" in l for l in shown.values()),
          "trois lignes écrites hors du map-server : le staff les réarme, comme un démarrage les aurait lues", last)
    mark = log_last_id(cur)
    a = enter(0)
    raw = raw_states(cur)
    check(raw.get(9801) == (0, 0) and raw.get(9803) == (0, 0),
          "ArmTestA se charge : la ligne ancienne et la récente se résolvent toutes deux — une ligne bloquée n'écarte pas les autres, une date n'écarte personne", raw)
    check(raw.get(9802) == (HELD_ENTERING, char_a), "celle dont l'identifiant est sur un autre objet est écrite À TRANCHER, en base", raw.get(9802))
    got = sorted((l["name"], l["piece_no"], l["detail"]) for l in journal(mark))
    check(got == sorted([("TRANSIT_TO_ARMORY", 9801, TRANSIT_LEAVING), ("TRANSIT_TO_ARMORY", 9803, TRANSIT_LEAVING), ("TRANSIT_STUCK", 9802, TRANSIT_ENTERING)]),
          "le journal : deux résolutions, une ligne laissée au staff", got)
    leave(a)
    # L'objet qui portait l'identifiant quitte le sac sauvegardé, comme s'il avait été échangé.
    cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `unique_id` = %s", (char_a, rental_uid))
    shown, last = transits(b)
    check(list(shown) == [9802] and shown[9802].startswith("#9802 bloque-depot") and "laissee a trancher" in shown[9802] and "0 personnage(s) rearme(s)" in last,
          "le staff la lit « laissée à trancher » et ne la réarme pas", shown.get(9802))
    mark = log_last_id(cur)
    a = enter(0)
    check(raw_states(cur).get(9802) == (HELD_ENTERING, char_a) and journal(mark) == [],
          "ArmTestA se recharge, l'objet parti : la ligne n'est PAS rejugée « rangée » — c'était la duplication", raw_states(cur).get(9802))
    leave(a)

    print("\n— Le staff ne tranche pas contre le sac, ni ce qui se résoudra seul (Q4) —")
    saved = {r[2]: r[0] for r in saved_bag()}
    check(saved.get(bound_uid) == 2501, "le sac sauvegardé d'ArmTestA tient la capuche liée", saved.get(bound_uid))
    # À trancher, et la pièce EST dans le sac sauvegardé de son personnage.
    pose_transit(cur, 9811, HELD_ENTERING, account_a, char_a, 2501, bound_uid)
    # En transit, hors ligne : elle se résoudra seule.
    pose_transit(cur, 9812, TRANSIT_ENTERING, account_a, char_a, 2101, UID_BASE + 742)
    posed = raw_states(cur)
    last = settle_by_hand(b, "toarmory", 9811)
    check("PIECE_AWAY" in last and "identifiant existe" in last and raw_states(cur) == posed,
          "porteur hors ligne, la pièce dans son sac sauvegardé : « rangée » est refusé, PIECE_AWAY", last)
    for action in ("toarmory", "tobag"):
        last = settle_by_hand(b, action, 9812)
        check("BUSY" in last and "se resout seule" in last and raw_states(cur) == posed,
              "une ligne qui attend le chargement de son personnage ne se tranche pas (%s) : BUSY" % action, last)
    a = enter(0)
    check(raw_states(cur).get(9812) == (0, 0) and raw_states(cur).get(9811) == (HELD_ENTERING, char_a),
          "ArmTestA se charge : la ligne en transit s'est résolue seule, celle à trancher n'a pas bougé", raw_states(cur))
    last = settle_by_hand(b, "toarmory", 9811)
    check("PIECE_AWAY" in last and raw_states(cur).get(9811) == (HELD_ENTERING, char_a), "porteur en ligne avec la pièce : « rangée » est refusé de même", last)
    last = settle_by_hand(b, "tobag", 9811)
    check("OK" in last and 9811 not in raw_states(cur), "« sortie » dit vrai : accepté, et la ligne, hors set, part", (last, raw_states(cur).get(9811)))
    last = settle_by_hand(b, "toarmory", 9802)
    check("OK" in last and raw_states(cur).get(9802) == (0, 0), "une ligne à trancher que rien ne contredit se tranche : rangée", last)
    cur.execute("SELECT COUNT(*) FROM `inventory` WHERE `unique_id` = %s", (bound_uid,))
    in_bags = cur.fetchone()[0]
    cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `unique_id` = %s AND `state` <> 1", (bound_uid,))
    check(in_bags + cur.fetchone()[0] == 1, "la capuche liée : un seul exemplaire, sacs et armurerie comptés", in_bags)
    leave(a)

    print("\n— Un sac refusé rend le personnage tel qu'il était (Q2) —")
    cur.execute("UPDATE `char` SET `hp` = 321, `sp` = 21 WHERE `char_id` = %s", (char_a,))
    cur.execute("INSERT INTO `sc_data` (`account_id`, `char_id`, `type`, `tick`, `val1`, `val2`, `val3`, `val4`) VALUES (%s, %s, 9999, 600000, 1, 0, 0, 0)", (account_a, char_a))
    before_char, before_bag = saved_char(), saved_bag()
    check(before_char[:2] == (321, 21) and len(before_bag) > 0, "ArmTestA, hors ligne : 321 PV, 21 PM, un statut sauvegardé, un sac", (before_char, len(before_bag)))
    pose_transit(cur, 9821, TRANSIT_ENTERING, account_a, char_a, 2101, UID_BASE + 743)
    shown, last = transits(b)
    check("rearme" in shown.get(9821, ""), "un transit l'attend", shown.get(9821))
    b.cut()
    mark = log_last_id(cur)
    with RowLock("SELECT `piece_no` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, 9821)):
        started = time.monotonic()
        refused = Player(ACCOUNTS[0][0], name_a, password, lengths, handshake=False)
        refusal = "pendu"
        while time.monotonic() - started < LOCK_WAIT_S + 40:
            try:
                got = refused.wire.packet(1.0)
            except OSError as error:
                refusal = "coupé sans message : %s" % error
                break
            if got is not None and got[0] == 0x0081:
                refusal = "refusé (%d)" % got[1][2]
                break
        refused.cut()
    check(refusal == "refusé (1)", "la résolution échoue (verrou tenu %d s) : le sac est refusé, « serveur fermé »" % LOCK_WAIT_S, refusal)
    wait_offline(cur, account_a)
    after_char, after_bag = saved_char(), saved_bag()
    check(after_char == before_char, "le personnage n'est PAS sauvegardé mort : mêmes PV, mêmes PM, même carte, même position", (before_char, after_char))
    check(after_bag == before_bag, "son sac sauvegardé est le même, ligne pour ligne", (len(before_bag), len(after_bag)))
    cur.execute("SELECT COUNT(*) FROM `sc_data` WHERE `char_id` = %s AND `type` = 9999", (char_a,))
    check(cur.fetchone()[0] == 1, "ses statuts sauvegardés n'ont pas été effacés", "")
    cur.execute("DELETE FROM `sc_data` WHERE `char_id` = %s AND `type` = 9999", (char_a,))
    check(raw_states(cur).get(9821) == (TRANSIT_ENTERING, char_a) and journal(mark) == [], "rien n'est résolu, rien au journal", raw_states(cur).get(9821))
    a = enter(0)
    check(raw_states(cur).get(9821) == (0, 0), "il revient : le transit est résolu", raw_states(cur).get(9821))
    bag_now = sorted(u for u in (int(l.rsplit(" u", 1)[1]) for l, _e, _v in bag_state(a).values()) if u)
    check(bag_now == sorted(r[2] for r in before_bag if r[2]), "en jeu, il a son sac", bag_now)
    leave(a)
    back = saved_char()
    check(back[0] == 321 and back[2:] == before_char[2:], "et ressort vivant, avec ses 321 PV, là où il était", back)

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


SP_HP, SP_MAXHP = 5, 6  # enum _sp : les types de la trame de statut (0x00B0)


def cmd_lot4s(_args=None):
    """La relecture du chemin de connexion : le staff ne dit pas « rangée » d'un identifiant qui existe encore, quel que soit
    l'objet (S2) ; l'autre objet d'une ligne à trancher n'est pas une alerte de duplication (s6) ; un sac refusé n'efface ni
    les délais de compétence ni les bonus de script (S3)."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    account_a = accounts[ACCOUNTS[0][0]]
    char_a = chars[account_a]
    name_a = ACCOUNTS[0][2]
    knife_uid, rental_uid, chest_uid = UID_BASE + 3, UID_BASE + 4, UID_BASE + 750
    SETTLE = False

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def enter(rank, **more):
        player = Player(ACCOUNTS[rank][0], ACCOUNTS[rank][2], password, lengths, **more)
        player.send(0x0F24, struct.pack("<HI", 8, 0))
        player.drain(1.0)
        return player

    def transits(player):
        lines = player.command("@armoryadmin transit %s" % name_a, until="armoryadmin transit :")
        return {int(l.split()[0][1:]): l for l in lines if l.startswith("#")}, lines[-1]

    def settle_by_hand(player, action, piece_no):
        return player.command("@armoryadmin %s %d %s" % (action, piece_no, name_a), until="armoryadmin %s :" % action)[-1]

    def leave(player):
        player.cut()
        wait_offline(cur, account_a)

    b = enter(1)
    leave(enter(0))

    print("\n— Le staff ne dit pas « rangée » d'un identifiant qui existe encore, sur quelque objet que ce soit (S2) —")
    # À trancher : la pièce était une chemise, et son identifiant est au sac sur le bouclier loué.
    pose_transit(cur, 9901, HELD_LEAVING, account_a, char_a, 2301, rental_uid)
    # À trancher : son identifiant est dans le COFFRE du compte, sur un autre objet.
    cur.execute("INSERT INTO `storage` (`account_id`, `nameid`, `amount`, `identify`, `unique_id`) VALUES (%s, 2101, 1, 1, %s)", (account_a, chest_uid))
    pose_transit(cur, 9902, HELD_ENTERING, account_a, char_a, 2301, chest_uid)
    posed = raw_states(cur)
    last = settle_by_hand(b, "toarmory", 9901)
    check("PIECE_AWAY" in last and "identifiant existe" in last and "inventory" in last and raw_states(cur) == posed,
          "porteur hors ligne, l'identifiant dans son sac sauvegardé sur un AUTRE objet : « rangée » est refusé", last)
    last = settle_by_hand(b, "toarmory", 9902)
    check("PIECE_AWAY" in last and "storage" in last and raw_states(cur) == posed, "l'identifiant dans le coffre du compte : refusé de même", last)
    a = enter(0)
    last = settle_by_hand(b, "toarmory", 9901)
    check("PIECE_AWAY" in last and "en jeu, chez %s" % name_a in last and raw_states(cur) == posed, "porteur en ligne, l'identifiant dans son sac : refusé, et dit chez qui", last)

    print("\n— L'autre objet d'une ligne à trancher n'est pas une alerte de duplication (s6) —")
    pose_transit(cur, 9903, HELD_ENTERING, account_a, char_a, 2301, knife_uid)
    v = a.open_armory()[0]
    mark = log_last_id(cur)
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_DEPOSIT, bag_place(a, "1201 +3")[0] + 2)[0]
    lines = journal(mark)
    check(v["result"] == "DUPLICATE" and bag_place(a, "1201 +3")[0] is not None, "déposer la dague, qui porte l'identifiant de la ligne à trancher : refusé, elle reste au sac", v["result"])
    check([(l["name"], l["piece_no"], l["nameid"]) for l in lines] == [("HELD_TWIN", 9903, 1201)],
          "le journal : HELD_TWIN, pas DUPLICATE_DEPOSIT", [(l["name"], l["piece_no"]) for l in lines])
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    last = settle_by_hand(b, "tobag", 9901)
    check("OK" in last and 9901 not in raw_states(cur), "« sortie » reste permis : la ligne part", last)
    leave(a)

    print("\n— Qui sort plein avec un bonus de PV maximum revient plein, et son délai de compétence le suit (S3) —")

    def saved_extras():
        cur.execute("SELECT `hp` FROM `char` WHERE `char_id` = %s", (char_a,))
        hp = cur.fetchone()[0]
        cur.execute("SELECT COUNT(*) FROM `skillcooldown` WHERE `char_id` = %s AND `skill` = 28", (char_a,))
        cooldowns = cur.fetchone()[0]
        cur.execute("SELECT COUNT(*) FROM `bonus_script` WHERE `char_id` = %s", (char_a,))
        return hp, cooldowns, cur.fetchone()[0]

    a = enter(0)
    a.command("@heal")
    time.sleep(0.5)
    leave(a)
    plain_hp = saved_extras()[0]
    cur.execute("INSERT INTO `skillcooldown` (`account_id`, `char_id`, `skill`, `tick`) VALUES (%s, %s, 28, 3600000)", (account_a, char_a))
    cur.execute("INSERT INTO `bonus_script` (`char_id`, `script`, `tick`, `flag`, `type`, `icon`) VALUES (%s, '{ bonus bMaxHP,2000; }', 3600000, 0, 0, -1)", (char_a,))
    a = enter(0)
    a.command("@heal")
    time.sleep(0.5)
    leave(a)
    full = saved_extras()
    check(full[0] >= plain_hp + 2000 and full[1:] == (1, 1),
          "ArmTestA sort plein, son bonus de PV maximum compté (au-dessus de %d + 2000), son délai et son bonus resauvegardés" % plain_hp, full)
    a = enter(0)
    time.sleep(1.0)
    seen_hp, seen_max = a.status.get(SP_HP), a.status.get(SP_MAXHP)
    check(seen_hp == full[0] and seen_max == full[0], "il revient : son CLIENT reçoit les PV pleins, pas ceux du premier calcul", (seen_hp, seen_max, full[0]))
    leave(a)
    back = saved_extras()
    check(back[0] == full[0], "il revient et ressort sans rien faire : toujours plein, aucun PV perdu à la connexion", (full[0], back[0]))
    check(back[1:] == (1, 1), "son délai de compétence et son bonus sont toujours là", back[1:])
    cur.execute("DELETE FROM `skillcooldown` WHERE `char_id` = %s", (char_a,))
    cur.execute("DELETE FROM `bonus_script` WHERE `char_id` = %s", (char_a,))

    print("\n— Un sac refusé n'efface ni les délais de compétence ni les bonus de script (S3) —")
    cur.execute("INSERT INTO `skillcooldown` (`account_id`, `char_id`, `skill`, `tick`) VALUES (%s, %s, 28, 3600000)", (account_a, char_a))
    cur.execute("INSERT INTO `bonus_script` (`char_id`, `script`, `tick`, `flag`, `type`, `icon`) VALUES (%s, '{ bonus bStr,1; }', 3600000, 0, 0, -1)", (char_a,))
    pose_transit(cur, 9911, TRANSIT_ENTERING, account_a, char_a, 2101, UID_BASE + 751)
    shown, _last = transits(b)
    check("prochain chargement" in shown.get(9911, ""), "un transit attend ArmTestA", shown.get(9911))
    b.cut()
    with RowLock("SELECT `piece_no` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, 9911)):
        started = time.monotonic()
        refused = Player(ACCOUNTS[0][0], name_a, password, lengths, handshake=False)
        refusal = "pendu"
        while time.monotonic() - started < LOCK_WAIT_S + 40:
            try:
                got = refused.wire.packet(1.0)
            except OSError as error:
                refusal = "coupé sans message : %s" % error
                break
            if got is not None and got[0] == 0x0081:
                refusal = "refusé (%d)" % got[1][2]
                break
        refused.cut()
    check(refusal == "refusé (1)", "la résolution échoue (verrou tenu %d s) : le sac est refusé" % LOCK_WAIT_S, refusal)
    wait_offline(cur, account_a)
    cur.execute("SELECT COUNT(*) FROM `skillcooldown` WHERE `char_id` = %s AND `skill` = 28", (char_a,))
    cooldowns = cur.fetchone()[0]
    cur.execute("SELECT COUNT(*) FROM `bonus_script` WHERE `char_id` = %s", (char_a,))
    bonuses = cur.fetchone()[0]
    check(cooldowns == 1, "son délai de compétence sauvegardé est toujours là", cooldowns)
    check(bonuses == 1, "son bonus de script sauvegardé est toujours là", bonuses)
    cur.execute("DELETE FROM `skillcooldown` WHERE `char_id` = %s", (char_a,))
    cur.execute("DELETE FROM `bonus_script` WHERE `char_id` = %s", (char_a,))
    a = enter(0)
    check(raw_states(cur).get(9911) == (0, 0), "il revient : le transit est résolu", raw_states(cur).get(9911))
    a.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


BROKEN_COLUMN = "state_illisible"


def cmd_lot4c_boot(args):
    """Rend `armory_piece` illisible pour la lecture du démarrage (`break`), puis la rétablit (`restore`). Entre les deux,
    le map-server doit refuser de démarrer : c'est le script qui le lance qui le constate."""
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SELECT DATABASE()")
    if cur.fetchone()[0] != "rathena-test":
        sys.exit("lot4c-boot ne touche que la base d'essai")
    cur.execute("SHOW COLUMNS FROM `armory_piece`")
    columns = [r[0] for r in cur.fetchall()]
    if args.stage == "break":
        if "state" not in columns:
            sys.exit("la colonne `state` manque déjà : lancer `lot4c-boot restore`")
        cur.execute("ALTER TABLE `armory_piece` RENAME COLUMN `state` TO `%s`" % BROKEN_COLUMN)
        print("`armory_piece`.`state` est renommée : la lecture du démarrage échouera. Lancer le map-server, puis : lot4c-boot restore")
        return 0
    if BROKEN_COLUMN in columns:
        cur.execute("ALTER TABLE `armory_piece` RENAME COLUMN `%s` TO `state`" % BROKEN_COLUMN)
    cur.execute("SHOW COLUMNS FROM `armory_piece`")
    ok = "state" in [r[0] for r in cur.fetchall()]
    print("`armory_piece`.`state` : %s" % ("rétablie" if ok else "MANQUANTE"))
    return 0 if ok else 1


def cmd_lot4t_boot(args):
    """La résolution après un VRAI démarrage : `pose` serveurs arrêtés, puis `check` une fois le map-server relancé."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    account_a, account_b = accounts[ACCOUNTS[0][0]], accounts[ACCOUNTS[1][0]]
    char_a, char_b = chars[account_a], chars[account_b]
    hood_uid = UID_BASE + 8
    if args.stage == "pose":
        pose_transit(cur, 9401, TRANSIT_LEAVING, account_a, char_a, 2301, UID_BASE + 710)
        pose_transit(cur, 9402, TRANSIT_ENTERING, account_a, char_a, 2501, hood_uid, refine=1)
        # ArmTestB a choisi son personnage PENDANT la panne : le char-server a daté sa connexion après le mouvement.
        # Son sac sauvegardé n'a pas bougé pour autant : sa ligne se résout comme les autres.
        pose_transit(cur, 9403, TRANSIT_LEAVING, account_b, char_b, 2301, UID_BASE + 711)
        cur.execute("UPDATE `armory_piece` SET `moved_at` = NOW() - INTERVAL 1 DAY WHERE `user_id` = %s AND `piece_no` = 9403", (USER_SHARED,))
        cur.execute("UPDATE `char` SET `last_login` = NOW() WHERE `char_id` IN (%s, %s)", (char_a, char_b))
        # Une ligne à trancher : aucun démarrage ne la rejuge.
        pose_transit(cur, 9404, HELD_LEAVING, account_a, char_a, 2301, UID_BASE + 712)
        print("Posé : #9401 reprise, absente du sac ; #9402 rangée, encore au sac ; #9403 reprise d'un personnage qui a retenté pendant la panne ;"
              " #9404 à trancher. Lancer le map-server, puis : lot4t-boot check")
        return 0
    check = Check()
    mark = log_last_id(cur)
    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], SECRET_FILE.read_text(encoding="ascii").strip(), load_lengths())
    time.sleep(0.5)
    raw = raw_states(cur)
    lines = log_rows(cur, mark, USER_SHARED)
    check(raw.get(9401) == (0, 0), "après un démarrage, sans aucune commande du staff : la reprise absente du sac est rangée", raw.get(9401))
    check(9402 not in raw, "le dépôt dont la pièce est encore au sac a perdu sa ligne", raw.get(9402))
    check(sorted((l["name"], l["piece_no"]) for l in lines) == [("ROW_DROPPED", 9402), ("TRANSIT_TO_ARMORY", 9401), ("TRANSIT_TO_BAG", 9402)],
          "le journal porte les trois lignes", [(l["name"], l["piece_no"]) for l in lines])
    a.cut()
    mark = log_last_id(cur)
    b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], SECRET_FILE.read_text(encoding="ascii").strip(), load_lengths())
    time.sleep(0.5)
    lines = log_rows(cur, mark, USER_SHARED)
    check(raw_states(cur).get(9403) == (0, 0) and [(l["name"], l["piece_no"]) for l in lines] == [("TRANSIT_TO_ARMORY", 9403)],
          "qui a choisi son personnage pendant la panne n'est pas écarté : sa ligne se résout à son chargement", raw_states(cur).get(9403))
    check(raw_states(cur).get(9404) == (HELD_LEAVING, char_a), "la ligne à trancher n'a pas été rejugée", raw_states(cur).get(9404))
    b.cut()
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def cmd_capture(args):
    """Un scénario court, dont chaque paquet de la liaison de carte est écrit dans l'ordre."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    target = Path(args.path).resolve()
    if REPO in target.parents or (REPO.parent / "moonclient") in target.parents:
        sys.exit("Refusé : la capture s'écrit hors des dépôts.")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    cur = db_connect().cursor()
    capture = []
    steps = []  # (rang du premier paquet du geste, ce qu'il fait)

    if args.scenario == "lot21":
        # Les quatre dagues identiques du lot 21, glissées au sac hors ligne.
        accounts, chars = test_ids(cur)
        char_a = chars[accounts[ACCOUNTS[0][0]]]
        cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `unique_id` BETWEEN %s AND %s",
                    (char_a, LOT21_KNIFE_UID, LOT21_KNIFE_UID + LOT21_KNIVES - 1))
        for i in range(LOT21_KNIVES):
            cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `refine`, `identify`, `unique_id`) VALUES (%s, 1201, 1, 5, 1, %s)",
                        (char_a, LOT21_KNIFE_UID + i))

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths, capture=capture)

    def step(label, cmd, arg=0, tail=b"", pace=PACE_S):
        # Créer et supprimer un set sont à la cadence des gestes de set.
        time.sleep(SET_PACE_S if pace == PACE_S and cmd in SET_PACED else pace)
        steps.append((len(capture), label))
        v = a.set_cmd(cmd, arg, tail)
        print("%-58s %s" % (label, v["result"]))
        # Une capture qui porte un refus de cadence ne dit pas ce que le geste fait.
        if v["result"] == "TOO_FAST":
            sys.exit("Refusé : « %s » est parti trop tôt (TOO_FAST) ; la capture n'est pas écrite." % label)
        return v

    steps.append((len(capture), "annoncer les capacités de l'interface : le serveur rend ses règles (0x0F38)"))
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    bag = {s[0].split(" u")[0]: where for where, s in bag_state(a).items()}
    sword, shirt, hood = (next(w for f, w in bag.items() if f.startswith(p)) for p in ("1101 +7", "2301 +4", "2501 +1"))
    if args.scenario == "lot21":
        step("ouvrir en 13 octets, en annonçant le 0x0F86", CMD_OPEN, 1, struct.pack("<I", FEATURE_SET_STYLE))
    else:
        step("ouvrir", CMD_OPEN)
    no_sword = step("ranger l'épée (place du sac)", CMD_DEPOSIT, sword + 2)["piece_no"]
    if args.scenario == "lot21":
        def piece(piece_no):
            return struct.pack("<I", piece_no)

        knives = sorted(w for w, s in bag_state(a).items() if s[0].startswith(LOT21_KNIFE))
        rental = bag_place(a, "2101 ")[0]
        v = step("ranger x4 les dagues +5, la location glissée en 3e : RENTAL en 3e, 4 rangées", CMD_DEPOSIT_MANY, 0x2101,
                 many_tail([knives[0] + 2, knives[1] + 2, rental + 2, knives[2] + 2, knives[3] + 2]), pace=SET_PACE_S)
        knife_nos = [e["piece_no"] for e in v["pieces"]]
        step("prendre x3 dont un numéro inconnu en 2e : NO_PIECE en 2e, 2 reprises", CMD_WITHDRAW_MANY, 0x2102,
             many_tail([knife_nos[0], 999999, knife_nos[1]]), pace=SET_PACE_S)
        # La capuche doit être NEUVE pour l'armurerie : c'est son dépôt qui tire le numéro pris. Son
        # identifiant est celui que `prepare` pose, lu sans commande qui s'inscrirait dans la capture.
        hood_uid = dict(BAG)["hood"]["unique_id"]
        cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` = %s AND `unique_id` = %s", (USER_SHARED, hood_uid))
        if cur.fetchone()[0] != 0:
            sys.exit("Refusé : la capuche a déjà une ligne dans l'armurerie, le lot ne s'arrêterait pas sur elle ;"
                     " la capture n'est pas écrite (lancer d'abord : armory_bot.py prepare).")
        forged = forge_next_piece(cur)
        v = step("ranger la location, puis la capuche, dont le numéro neuf est pris en base, puis une dague : "
                 "RENTAL en 1re, le lot ARRÊTÉ en 2e sur FAIL", CMD_DEPOSIT_MANY, 0x2103,
                 many_tail([rental + 2, hood + 2, knives[0] + 2]), pace=SET_PACE_S)
        cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, forged))
        if (v["result"], many_stop(v), v["count"], v["remaining"]) != ("RENTAL", (1, 2, "FAIL"), 0, 3):
            sys.exit("Refusé : le lot arrêté a rendu %s, %r, %d faites, %d non faites, au lieu de RENTAL, (1, 2, FAIL), 0, 3 ;"
                     " la capture n'est pas écrite." % (v["result"], many_stop(v), v["count"], v["remaining"]))
        first = step("créer le set « Garde »", CMD_SET_CREATE, KIND_GENERAL, set_name("Garde"))["piece_no"]
        step("poser l'épée à la place de l'arme", CMD_SET_PLACE, first | SLOT_WEAPON << 16, piece(no_sword))
        step("marquer « Garde » 5 et la verrouiller", CMD_SET_STYLE, first | 5 << 16 | STYLE_LOCKED << 24)
        step("un refus : renommer un set verrouillé (SET_LOCKED)", CMD_SET_RENAME, first, set_name("Autre"))
        step("un refus : ôter une place d'un set verrouillé (SET_LOCKED)", CMD_SET_CLEAR, first | SLOT_WEAPON << 16)
        step("copier « Garde » : la copie garde la marque, déverrouillée", CMD_SET_COPY, first, set_name("Garde bis"), pace=SET_PACE_S)
        third = step("créer le set « Trois »", CMD_SET_CREATE, KIND_GENERAL, set_name("Trois"))["piece_no"]
        step("déplacer « Trois » devant « Garde » : trois sets renumérotés", CMD_SET_MOVE, third | first << 16)
        step("déverrouiller « Garde »", CMD_SET_STYLE, first | 5 << 16)
        step("lire les 10 dernières lignes du journal", CMD_LOG, 10, struct.pack("<Q", 0), pace=SET_PACE_S)
    elif args.scenario == "lot19":
        def piece(piece_no):
            return struct.pack("<I", piece_no)

        no_hood = step("ranger la capuche", CMD_DEPOSIT, hood + 2)["piece_no"]
        step("étoiler la capuche rangée : sa ligne change", CMD_FAVORITE, 1, piece(no_hood))
        step("l'étoiler encore : rien ne change", CMD_FAVORITE, 1, piece(no_hood))
        step("ôter l'étoile de l'épée rangée", CMD_FAVORITE, 0, piece(no_sword))
        set_no = step("créer le set « Etoiles »", CMD_SET_CREATE, KIND_GENERAL, set_name("Etoiles"))["piece_no"]
        step("poser l'épée à la place de l'arme", CMD_SET_PLACE, set_no | SLOT_WEAPON << 16, piece(no_sword))
        step("poser la capuche à la place de la cape", CMD_SET_PLACE, set_no | SLOT_GARMENT << 16, piece(no_hood))
        step("retirer l'épée, qu'un set cite : elle est au sac", CMD_WITHDRAW, no_sword)
        step("étoiler l'épée au sac : 0x0908 puis 0x0F7E", CMD_FAVORITE, 1, piece(no_sword))
        step("la ranger par son numéro : sa ligne prend l'étoile", CMD_DEPOSIT_PIECE, no_sword)
        step("copier « Etoiles » en « Etoiles (copie) »", CMD_SET_COPY, set_no, set_name("Etoiles (copie)"), pace=SET_PACE_S)
        step("un refus : copier un set inconnu", CMD_SET_COPY, 999, set_name("Rien"), pace=SET_PACE_S)
        step("un refus : étoiler une pièce inconnue", CMD_FAVORITE, 1, piece(999999))
    else:
        no_shirt = step("ranger la chemise", CMD_DEPOSIT, shirt + 2)["piece_no"]
        no_hood = step("ranger la capuche", CMD_DEPOSIT, hood + 2)["piece_no"]
        step("retirer la capuche, hors set : sa ligne part", CMD_WITHDRAW, no_hood)
        hood = bag_place(a, "2501 +1")[0]
        no_hood = step("la ranger de nouveau : numéro neuf", CMD_DEPOSIT, hood + 2)["piece_no"]
        set_no = step("créer le set « Capture »", CMD_SET_CREATE, KIND_GENERAL, set_name("Capture"))["piece_no"]
        step("poser l'épée à la place de l'arme", CMD_SET_PLACE, set_no | SLOT_WEAPON << 16, struct.pack("<I", no_sword))
        step("poser la chemise à la place de l'armure", CMD_SET_PLACE, set_no | SLOT_ARMOR << 16, struct.pack("<I", no_shirt))
        step("poser la capuche à la place de la cape", CMD_SET_PLACE, set_no | SLOT_GARMENT << 16, struct.pack("<I", no_hood))
        step("retirer la capuche, qu'un set cite : sa ligne reste", CMD_WITHDRAW, no_hood)
        step("la ranger par son numéro", CMD_DEPOSIT_PIECE, no_hood)
        step("prendre le set", CMD_SET_TAKE, set_no, pace=SET_PACE_S)
        step("ranger le set", CMD_SET_STORE, set_no, pace=SET_PACE_S)
        step("prendre et porter, en rangeant ce qu'il remplace (la dague)", CMD_SET_WEAR, set_no | SET_WEAR_STORE_REPLACED, pace=SET_PACE_S)
        step("créer « Photo » depuis ce que je porte", CMD_SET_CREATE, KIND_GENERAL | SET_CREATE_FROM_WORN, set_name("Photo"))
        step("renommer le premier set « Chasse »", CMD_SET_RENAME, set_no, set_name("Chasse"))
        step("ôter la capuche de sa place", CMD_SET_CLEAR, set_no | SLOT_GARMENT << 16)
        step("ranger le set", CMD_SET_STORE, set_no, pace=SET_PACE_S)
        step("supprimer « Chasse »", CMD_SET_DELETE, set_no)
        step("un refus : prendre un set inconnu", CMD_SET_TAKE, 999, pace=SET_PACE_S)
    steps.append((len(capture), "fermer : aucune réponse"))
    a.send_armory(CMD_CLOSE)
    a.drain(1.0)
    time.sleep(2.0)

    settle(cur)
    cur.execute("SELECT `piece_no`, `state`, `nameid`, `refine`, `favorite` FROM `armory_piece` WHERE `user_id` = %s ORDER BY `piece_no`", (USER_SHARED,))
    pieces = list(cur.fetchall())
    sets = set_rows(cur)
    attrs = set_attrs(cur) if args.scenario == "lot21" else {}
    a.cut()

    lines = [
        "# Capture de l'armurerie (%s) : tools/armory_bot.py capture --scenario %s, serveur d'essai local, base d'essai."
        % ({"lot19": "lot 19 a, l'étoile et la copie d'un set", "lot21": "lot 21 a, l'organisation de l'armurerie"}.get(args.scenario, "lot 3"),
           args.scenario),
        "# Liaison de carte d'un personnage d'essai, de l'entrée en carte à la fermeture de l'armurerie.",
        "# Une ligne par paquet, dans l'ordre : <sens> <opcode> <longueur> <octets en hexadécimal>.",
        "#   C : émis par le client. S : reçu du serveur. L'opcode d'un paquet émis est en clair.",
        "# Une ligne « # geste » précède le premier paquet de chaque geste.",
        "# Le sac du personnage : épée 1101 +7 favorite, chemise 2301 +4, dague 1201 +3 portée, capuche 2501 +1, et ce que l'armurerie refuse."
        + (" S'y ajoutent quatre dagues 1201 +5 identiques ; la location est l'objet 2101." if args.scenario == "lot21" else ""),
    ] + ([
        "# Pour arrêter un lot, une ligne « rangée » est posée en base au numéro de pièce que le serveur tire ensuite,"
        " puis retirée : elle n'est pas dans l'état final.",
    ] if args.scenario == "lot21" else []) + [
        "#",
        "# État final attendu, lu en base après le dernier geste :",
    ]
    lines += ["#   pièce %d : %s, objet %d, +%d%s" % (p[0], "rangée" if p[1] == 0 else "sortie", p[2], p[3], ", étoilée" if p[4] else "") for p in pieces]
    lines += ["#   set %d : %r, genre %d, job %d, places %r%s" % (n, s["name"].decode("utf-8"), s["kind"], s["job"], s["slots"],
                                                         ", rang %d, marque %d, %s" % (attrs[n][2], attrs[n][0], "verrouillé" if attrs[n][1] else "ouvert")
                                                         if n in attrs else "")
              for n, s in sorted(sets.items())]
    lines.append("#")
    marks = dict()
    for rank, label in steps:
        marks.setdefault(rank, []).append(label)
    for rank, (way, data) in enumerate(capture):
        for label in marks.get(rank, []):
            lines.append("# geste : " + label)
        lines.append("%s %04x %d %s" % (way, struct.unpack_from("<H", data)[0], len(data), data.hex()))
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n%d paquets (%d émis, %d reçus) écrits dans %s" % (len(capture), sum(1 for w, _ in capture if w == "C"), sum(1 for w, _ in capture if w == "S"), target))
    return 0


# ── Lot 12 a : la collection de looks ───────────────────────────────────────

ZC_ARMORY_LOOK_LIST, ZC_ARMORY_LOOK = 0x0F84, 0x0F85
ARMORY_LENGTHS.update({ZC_ARMORY_LOOK_LIST: -1, ZC_ARMORY_LOOK: -1})
RULE_ARMORY_LOOKS = 39
CMD_LOOKS = 14
LOOK_ACQUIRED, LOOK_GARMENT = 0x01, 0x02
LOOK_ENTRY_SIZE, LOOK_LIST_HEADER, LOOK_NEWS_HEADER = 7, 12, 8
LOG.update(LOOK=7, STAFF_LOOKS=26)
LOG_NAMES.update({7: "LOOK", 26: "STAFF_LOOKS"})
LOOKS_PACE_S = 5.2  # au-dessus de l'intervalle de la cadence de la collection (5 s)

# Les costumes du scénario (db/import/items/item_db_costumes.yml).
LOOK_TWIN, LOOK_TWIN_OTHER = 5912, 31525  # deux coiffes du même sprite : un seul look, représenté par la première
LOOK_CAPE, LOOK_CAPE_SPRITE = 20502, 12  # une cape vendue
LOOK_NO_SPRITE = 19602  # une coiffe sans sprite : un look à elle seule
LOOK_BATCH = [5909, 5911, 5913, 5915, 5977, 5980, 5981, 15840]  # huit coiffes vendues, huit sprites
LOOK_UID = UID_BASE + 0x1200
# Une coiffe rangée par DEPOSIT_MANY, une par `@armory put`, une pendant que la collection est illisible : en
# favori au sac d'ArmTestA, pour que « ranger l'équipement non porté » les laisse.
LOOK_MANY, LOOK_PUT, LOOK_BLIND = 15825, 31900, 18742
LOOK_SET_PLACE_TOP = 8  # la coiffe haute, à l'étage Costume d'un set (COSTUME + 8)
LOOK_COSTUME_HEAD_TOP = 0x400  # EQP_COSTUME_HEAD_TOP
LOOK_NO_STORAGE = 31537  # un costume que sa fiche interdit de déposer : hors du catalogue
BLIND_COLUMN = "nameid_lot12"  # le nom que prend `armory_look`.`nameid` le temps de faire échouer les lectures
BLIND_COLUMNS_WAS = {"char_id_lot12": "char_id"}  # ce qu'un passage interrompu d'une version précédente a pu laisser
ACHIEVEMENT_FIRST_LOOK, ACHIEVEMENT_TEN_LOOKS, ACHIEVEMENT_25_LOOKS = 900020, 900021, 900022


def blind_restore(cur):
    """Rend à `armory_look` la colonne que la relecture en échec lui ôte, si un scénario interrompu l'a laissée ainsi."""
    for renamed, column in [(BLIND_COLUMN, "nameid")] + list(BLIND_COLUMNS_WAS.items()):
        cur.execute("SHOW COLUMNS FROM `armory_look` LIKE %s", (renamed,))
        if cur.fetchone():
            cur.execute("ALTER TABLE `armory_look` RENAME COLUMN `%s` TO `%s`" % (renamed, column))


def blind_break(cur):
    """Ôte à `armory_look` sa colonne `nameid` : toute lecture de la collection échoue jusqu'à blind_restore."""
    cur.execute("SELECT DATABASE()")
    if "test" not in cur.fetchone()[0]:
        sys.exit("la relecture en échec ne touche que la base d'essai")
    cur.execute("ALTER TABLE `armory_look` RENAME COLUMN `nameid` TO `%s`" % BLIND_COLUMN)


def clean_looks(cur, char_ids):
    """Retire ce que le lot 12 a laisse en base : les looks des comptes d'essai et les succès de leurs personnages."""
    cur.execute("SHOW TABLES LIKE 'armory_look'")
    if cur.fetchone():
        blind_restore(cur)
        cur.execute("DELETE FROM `armory_look` WHERE `user_id` IN (%s, %s)", (USER_SHARED, USER_OTHER))
    if char_ids:
        cur.execute("DELETE FROM `achievement` WHERE `char_id` IN %s", (list(char_ids),))
    # Un succès se range au compte Moonlight : `char_id` 0, `user_id`.
    cur.execute("DELETE FROM `achievement` WHERE `user_id` IN (%s, %s)", (USER_SHARED, USER_OTHER))


def yaml_bodies(path):
    """Les entrées `Body` d'une table YAML du serveur et de ses imports, dans l'ordre où le serveur les lit. Un import
    réservé à l'autre mode (pré-renouveau) est sauté."""
    import yaml
    text = (REPO / path).read_text(encoding="latin-1")
    text = "".join(c if (c in "\t\n\r" or " " <= c <= "~") else "?" for c in text)
    doc = yaml.load(text, Loader=getattr(yaml, "CSafeLoader", yaml.SafeLoader)) or {}
    body = list(doc.get("Body") or [])
    for imported in (doc.get("Footer") or {}).get("Imports") or []:
        if imported.get("Mode", "Renewal") == "Renewal":
            body += yaml_bodies(imported["Path"])
    return body


_CATALOG = None
CASH_TABS = ("NEW", "HOT", "LIMITED", "RENTAL", "PERMANENT", "SCROLLS", "CONSUMABLES", "OTHER", "SALE")  # CASHSHOP_TAB_*
CASH_DEFAULT_PRICE = 20  # CashShopDatabase::defaultPrice
CASH_MAX_PRICE = 2 ** 31 - 1  # MAX_CASHPOINT : INT_MAX


def cash_shop_items(by_aegis):
    """Les objets que la boutique de votes vend, lus comme CashShopDatabase::parseBodyNode les lit : un onglet
    inconnu (CASHSHOP_TAB_<Tab>, sans casse) est sauté ; un nom inconnu ou un prix manquant (sans prix par défaut) saute l'objet ; un prix nul, trop
    grand ou illisible arrête la lecture de l'entrée, qui ne garde ce qu'elle avait pris que si son onglet existait
    déjà."""
    tabs = {}
    for entry in yaml_bodies("db/item_cash.yml"):
        tab = str(entry.get("Tab", "")).upper()  # une constante de script se résout sans casse
        if tab not in CASH_TABS:
            continue
        existed = tab in tabs
        taken = set(tabs.get(tab, set()))
        if not existed and "Items" not in entry:
            continue
        aborted = False
        for it in entry.get("Items") or []:
            nameid = by_aegis.get(str(it.get("Item", "")).lower())
            if nameid is None:
                continue
            price = it.get("Price", CASH_DEFAULT_PRICE)
            if not isinstance(price, int) or price <= 0 or price > CASH_MAX_PRICE:
                aborted = True
                break
            taken.add(nameid)
        if existed:
            tabs[tab] = taken
        elif not aborted:
            tabs[tab] = taken
    return set().union(*tabs.values()) if tabs else set()


def look_representative(nameid):
    """Le représentant du look de ce costume selon le catalogue relu, ou None s'il n'est pas de la collection."""
    catalog = expected_catalog()
    rank = catalog["rank_of"].get(nameid)
    return None if rank is None else catalog["looks"][rank][0]


def expected_catalog():
    """Le catalogue des looks (D33), relu de la base d'objets et de la boutique de votes sans passer par le serveur.
    Rend un dict : `looks` [(représentant, sprite, drapeau de cape)] par représentant croissant, `rank_of` {costume:
    rang}, et les comptes que le map-server annonce au démarrage."""
    global _CATALOG
    if _CATALOG is not None:
        return _CATALOG
    items = {}
    for item in yaml_bodies("db/item_db.yml"):
        # Une fiche plus tardive complète la précédente ; ses emplacements et ses interdits d'échange se posent un
        # à un, comme le serveur les lit (itemdb.cpp : `equip |=` ou `&= ~` par emplacement).
        merged = {**items.get(item["Id"], {}), **item}
        for field in ("Locations", "Trade"):
            if field in item and field in items.get(item["Id"], {}):
                merged[field] = {**(items[item["Id"]][field] or {}), **(item[field] or {})}
        items[item["Id"]] = merged
    # Le serveur résout un nom Aegis sans casse (ItemDatabase::search_aegisname).
    by_aegis = {str(item.get("AegisName", "")).lower(): nameid for nameid, item in items.items()}
    sold = cash_shop_items(by_aegis)
    groups, costumes, unstorable = {}, 0, 0
    for nameid, item in items.items():
        locations = item.get("Locations") or {}
        head = any(locations.get(k) for k in ("Costume_Head", "Costume_Head_Top", "Costume_Head_Mid", "Costume_Head_Low"))
        cape = bool(locations.get("Costume_Garment"))
        if item.get("Type") != "Armor" or not (head or cape):
            continue
        costumes += 1
        # Un costume que sa fiche interdit de déposer n'entre jamais à l'armurerie : il n'est pas de la collection.
        if (item.get("Trade") or {}).get("NoStorage"):
            unstorable += 1
            continue
        garment = LOOK_GARMENT if not head else 0
        view = item.get("View", 0) or 0
        # Un costume sans sprite fait son groupe à lui seul.
        groups.setdefault((garment, view) if view else ("seul", nameid), (garment, view, []))[2].append(nameid)
    looks, members = [], []
    counts = dict(looks=0, sold=0, others=0, closed=0, costumes=costumes, unstorable=unstorable)
    for garment, view, ids in groups.values():
        on_sale = [nameid for nameid in ids if nameid in sold]
        if not on_sale:
            counts["closed"] += len(ids)
            continue
        counts["sold"] += len(on_sale)
        counts["others"] += len(ids) - len(on_sale)
        looks.append((min(on_sale), view, garment))
        members.append((min(on_sale), ids))
    looks.sort()
    rank_of = {}
    for rank, (_representative, ids) in enumerate(sorted(members)):
        for nameid in ids:
            rank_of[nameid] = rank
    counts["looks"] = len(looks)
    _CATALOG = dict(looks=looks, rank_of=rank_of, sold=sold, counts=counts)
    return _CATALOG


def expected_looks():
    """Le catalogue, relu sans passer par le serveur : [(représentant, sprite, drapeau de cape)]."""
    return expected_catalog()["looks"]


def looks_exchange(player, cmd, arg=0, timeout=20):
    """Émet une commande et lit jusqu'à son verdict. Rend (verdict, [(opcode, octets)] reçus avant lui)."""
    player.send_armory(cmd, arg)
    player.trace = []
    deadline = time.monotonic() + timeout
    try:
        while time.monotonic() < deadline:
            got = player.wire.packet(0.5)
            if got is None:
                continue
            player.note(got)
            if got[0] != ZC_ARMORY_VERDICT:
                continue
            v_cmd, result, _arg, piece_no, count, remaining = struct.unpack_from("<BBIIHH", got[1], 4)
            if v_cmd == cmd:
                return (dict(result=RESULTS[result] if result < len(RESULTS) else "?%d" % result, piece_no=piece_no,
                             count=count, remaining=remaining), list(player.trace[:-1]))
        raise TimeoutError("%s : pas de verdict pour la commande %d" % (player.name, cmd))
    finally:
        player.trace = None


def looks_exchange_read(player, cmd, timeout=20):
    """Lit jusqu'au verdict d'une commande déjà émise. Rend (verdict, [(opcode, octets)] reçus avant lui)."""
    player.trace = []
    deadline = time.monotonic() + timeout
    try:
        while time.monotonic() < deadline:
            got = player.wire.packet(0.5)
            if got is None:
                continue
            player.note(got)
            if got[0] != ZC_ARMORY_VERDICT:
                continue
            v_cmd, result, _arg, piece_no, count, remaining = struct.unpack_from("<BBIIHH", got[1], 4)
            if v_cmd == cmd:
                return (dict(result=RESULTS[result] if result < len(RESULTS) else "?%d" % result, piece_no=piece_no,
                             count=count, remaining=remaining), list(player.trace[:-1]))
        raise TimeoutError("%s : pas de verdict pour la commande %d" % (player.name, cmd))
    finally:
        player.trace = None


def parse_look_list(trace):
    """Les trames 0x0F84 d'une réponse : (total, acquis, [(nameid, sprite, drapeaux)], bien formées)."""
    looks, total, acquired, sound = [], None, None, True
    for opcode, data in trace:
        if opcode != ZC_ARMORY_LOOK_LIST:
            continue
        length, frame_total, frame_acquired, first, count = struct.unpack_from("<HHHHH", data, 2)
        sound = (sound and length == len(data) == LOOK_LIST_HEADER + LOOK_ENTRY_SIZE * count and first == len(looks)
                 and total in (None, frame_total) and len(data) <= MAX_FRAME)
        total, acquired = frame_total, frame_acquired
        looks += [struct.unpack_from("<IHB", data, LOOK_LIST_HEADER + LOOK_ENTRY_SIZE * i) for i in range(count)]
    return total, acquired, looks, sound and total == len(looks)


def parse_look_news(trace):
    """Les trames 0x0F85 d'une réponse : [(acquis, [représentants])]."""
    news = []
    for opcode, data in trace:
        if opcode == ZC_ARMORY_LOOK:
            length, acquired, count = struct.unpack_from("<HHH", data, 2)
            if length != len(data) or length != LOOK_NEWS_HEADER + 4 * count:
                news.append((acquired, None))
            else:
                news.append((acquired, list(struct.unpack_from("<%dI" % count, data, LOOK_NEWS_HEADER))))
    return news


def look_opcodes(trace):
    return [opcode for opcode, _ in trace if opcode in (ZC_ARMORY_LOOK_LIST, ZC_ARMORY_LOOK)]


def look_rows(cur, user_id):
    cur.execute("SELECT `nameid`, `account_id`, `char_id` FROM `armory_look` WHERE `user_id` = %s ORDER BY `nameid`", (user_id,))
    return list(cur.fetchall())


def cmd_lot12(_args=None):
    """La collection de looks : ranger n'ouvre aucun look ; ceux qui sont acquis le restent, au compte Moonlight."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SHOW TABLES LIKE 'armory_look'")
    if not cur.fetchone():
        sys.exit("La table `armory_look` manque à la base d'essai : sql-files/armory_look.sql")
    accounts, chars = test_ids(cur)
    check = Check()
    account_a, account_b = accounts[ACCOUNTS[0][0]], accounts[ACCOUNTS[1][0]]
    char_a, char_b, char_c = chars[account_a], chars[account_b], chars[accounts[ACCOUNTS[2][0]]]
    test_users = (USER_SHARED, USER_OTHER)

    # Le scénario part de deux looks acquis avant la règle — la coiffe jumelle, au nom d'ArmTestA, et la cape, sans
    # auteur — et de costumes au sac d'ArmTestA. Les trois derniers en favori : le lot les laisse.
    clean_looks(cur, [char_a, char_b, char_c])
    costumes = [LOOK_TWIN, LOOK_TWIN_OTHER, LOOK_CAPE, LOOK_NO_SPRITE] + LOOK_BATCH
    favorites = [LOOK_MANY, LOOK_PUT, LOOK_BLIND]
    cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `nameid` IN %s", (char_a, costumes + favorites))
    for rank, nameid in enumerate(costumes):
        cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `unique_id`) VALUES (%s, %s, 1, 1, %s)",
                    (char_a, nameid, LOOK_UID + rank))
    for offset, nameid in enumerate(favorites):
        cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `unique_id`, `favorite`) VALUES (%s, %s, 1, 1, %s, 1)",
                    (char_a, nameid, LOOK_UID + 0x40 + offset))
    seeded = [(LOOK_TWIN, account_a, char_a), (LOOK_CAPE, 0, 0)]
    for row in seeded:
        cur.execute("INSERT INTO `armory_look` (`user_id`, `nameid`, `account_id`, `char_id`) VALUES (%s, %s, %s, %s)", (USER_SHARED,) + row)
    # Hors des comptes d'essai, rien ne doit bouger.
    cur.execute("SELECT `user_id`, `nameid` FROM `armory_look` WHERE `user_id` NOT IN %s", (test_users,))
    foreign_before = set(cur.fetchall())
    catalog = expected_looks()
    last_looks = {}

    def journal(after, user_id=USER_SHARED):
        time.sleep(0.3)
        return log_rows(cur, after, user_id)

    def names(lines):
        return [line["name"] for line in lines]

    def deposit(player, nameid):
        where, _ = bag_place(player, "%d " % nameid)
        time.sleep(PACE_S)
        return looks_exchange(player, CMD_DEPOSIT, (where if where is not None else 9000) + 2)

    def looks(player):
        """Demande la collection, à la cadence de sa famille."""
        wait = LOOKS_PACE_S - (time.monotonic() - last_looks.get(player.name, 0))
        if wait > 0:
            time.sleep(wait)
        last_looks[player.name] = time.monotonic()
        v, trace = looks_exchange(player, CMD_LOOKS)
        total, acquired, entries, sound = parse_look_list(trace)
        return v, trace, total, acquired, entries, sound

    def flags_of(entries, nameid):
        found = [flags for entry, _look, flags in entries if entry == nameid]
        return found[0] if len(found) == 1 else None

    def acquired_of(entries):
        return [e[0] for e in entries if e[2] & LOOK_ACQUIRED]

    def heard(player, seconds):
        """Les 0x0F85 que la session reçoit sans rien demander, pendant `seconds` secondes."""
        player.trace = []
        player.drain(seconds)
        told = parse_look_news(player.trace)
        player.trace = None
        return told

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    # Les règles du serveur partent à l'annonce des capacités de l'interface (CZ 0x0F24).
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)

    print("\n— Le serveur annonce la collection —")
    check(a.rules.get(RULE_ARMORY_LOOKS) == 1 and a.rules.get(RULE_ARMORY) == 1, "la règle 39 vaut 1, la règle 38 n'a pas bougé",
          (a.rules.get(RULE_ARMORY_LOOKS), a.rules.get(RULE_ARMORY)))

    print("\n— Sans tenir l'armurerie, pas de collection —")
    v, trace, *_ = looks(a)
    check(v["result"] == "NOT_OPEN" and look_opcodes(trace) == [], "LOOKS sans ouverture : NOT_OPEN, aucune trame", (v["result"], look_opcodes(trace)))

    print("\n— Un client qui n'a pas demandé la collection ne reçoit rien —")
    b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
    v, trace = looks_exchange(b, CMD_OPEN)
    check(v["result"] == "OK" and look_opcodes(trace) == [], "ArmTestB ouvre : OK, ni 0x0F84 ni 0x0F85", (v["result"], look_opcodes(trace)))
    looks_exchange(b, CMD_WITHDRAW, 9999)  # un verdict de plus, pour lire ce qui traînerait
    b.send_armory(CMD_CLOSE)
    b.drain(0.5)

    v, trace = looks_exchange(a, CMD_OPEN)
    check(v["result"] == "OK" and look_opcodes(trace) == [], "ArmTestA ouvre : OK, ni 0x0F84 ni 0x0F85", (v["result"], look_opcodes(trace)))

    print("\n— La collection, demandée : les deux looks d'avant la règle —")
    v, trace, total, acquired, entries, sound = looks(a)
    check(v["result"] == "OK" and v["count"] == 2 and sound, "LOOKS : OK, une liste bien formée, le verdict compte 2 looks acquis", (v, sound))
    check(total == len(catalog) and [(e[0], e[1], e[2] & LOOK_GARMENT) for e in entries] == catalog,
          "la liste est le catalogue relu de la base d'objets : %d looks, un par sprite, par représentant croissant" % len(catalog),
          (total, len(entries)))
    check(acquired == 2 and acquired_of(entries) == sorted([LOOK_TWIN, LOOK_CAPE]), "deux looks acquis : la coiffe et la cape d'avant la règle",
          (acquired, acquired_of(entries)))
    check(flags_of(entries, LOOK_TWIN_OTHER) is None, "le second objet du sprite n'a pas d'entrée : il partage le look du premier")
    check(flags_of(entries, LOOK_NO_STORAGE) is None, "un costume que sa fiche interdit de déposer n'est pas de la collection")
    # 0x01 annonce la garde-robe (lot 27) : tout autre bit est refusé.
    v, trace = looks_exchange(a, CMD_LOOKS, 0x02)
    check(v["result"] == "FAIL" and look_opcodes(trace) == [], "LOOKS avec un argument inconnu : FAIL, aucune trame", (v["result"], look_opcodes(trace)))
    last_looks[a.name] = time.monotonic() + LOOKS_PACE_S
    cape = [e for e in entries if e[0] == LOOK_CAPE]
    plain = [e for e in entries if e[0] == LOOK_NO_SPRITE]
    check(cape == [(LOOK_CAPE, LOOK_CAPE_SPRITE, LOOK_GARMENT | LOOK_ACQUIRED)] and plain == [(LOOK_NO_SPRITE, 0, 0)],
          "la cape porte son sprite et son drapeau, le costume sans sprite porte 0", (cape, plain))

    print("\n— Ranger un costume d'un look NON acquis n'ouvre rien —")
    mark = log_last_id(cur)
    v, trace = deposit(a, LOOK_NO_SPRITE)
    lines = journal(mark)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and names(lines) == ["DEPOSIT"],
          "ranger le costume sans sprite : OK, aucune trame de look, pas de ligne LOOK", (v["result"], parse_look_news(trace), names(lines)))
    check(look_rows(cur, USER_SHARED) == seeded, "aucune ligne neuve : le look n'est pas dans `armory_look`", look_rows(cur, USER_SHARED))

    print("\n— Ranger un costume d'un look acquis n'écrit rien non plus —")
    mark = log_last_id(cur)
    v, trace = deposit(a, LOOK_TWIN_OTHER)
    lines = journal(mark)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and names(lines) == ["DEPOSIT"],
          "ranger l'autre objet du sprite acquis : OK, rien d'annoncé, pas de ligne LOOK", (v["result"], look_opcodes(trace), names(lines)))
    v, trace = deposit(a, LOOK_TWIN)
    twin_no = v["piece_no"]
    check(v["result"] == "OK" and look_opcodes(trace) == [], "ranger la coiffe dont la ligne existe : OK, rien d'annoncé", (v["result"], look_opcodes(trace)))
    check(look_rows(cur, USER_SHARED) == seeded, "les lignes sont celles d'avant la règle, ni plus ni moins", look_rows(cur, USER_SHARED))

    print("\n— Le look acquis le reste après le retrait —")
    time.sleep(PACE_S)
    v, trace = looks_exchange(a, CMD_WITHDRAW, twin_no)
    check(v["result"] == "OK" and look_opcodes(trace) == [], "reprendre la coiffe : OK, aucune trame de look", (v["result"], look_opcodes(trace)))
    v, trace, total, acquired, entries, sound = looks(a)
    check(v["result"] == "OK" and v["count"] == 2 and acquired == 2 and sound and flags_of(entries, LOOK_TWIN) == LOOK_ACQUIRED
          and flags_of(entries, LOOK_NO_SPRITE) == 0, "LOOKS : 2 acquis, la coiffe reprise comprise, le costume sans sprite rangé non", (v, acquired))

    print("\n— Un lot n'ouvre rien —")
    mark = log_last_id(cur)
    time.sleep(SET_PACE_S)
    v, trace = looks_exchange(a, CMD_DEPOSIT_UNWORN)
    lines = journal(mark)
    deposited = {line["nameid"] for line in lines if line["name"] == "DEPOSIT"}
    check(v["result"] == "OK" and look_opcodes(trace) == [] and set([LOOK_TWIN, LOOK_CAPE] + LOOK_BATCH) <= deposited
          and not deposited & set(favorites), "ranger l'équipement non porté : OK, les dix costumes rangés, les favoris laissés, aucune trame de look",
          (v, look_opcodes(trace), sorted(deposited)))
    check(lines and lines[0]["name"] == "DEPOSIT_UNWORN" and "LOOK" not in names(lines), "le journal : l'en-tête du lot, et aucune ligne LOOK", names(lines))

    print("\n— DEPOSIT_MANY n'ouvre rien —")
    mark = log_last_id(cur)
    where, _ = bag_place(a, "%d " % LOOK_MANY)
    time.sleep(SET_PACE_S)
    a.send(CZ_ARMORY_CMD, struct.pack("<HBI", 4 + 5 + 4, CMD_DEPOSIT_MANY, 0x2701) + many_tail([(where if where is not None else 9000) + 2]))
    v, trace = looks_exchange_read(a, CMD_DEPOSIT_MANY)
    lines = journal(mark)
    check(v["result"] == "OK" and v["count"] == 1 and look_opcodes(trace) == [] and "LOOK" not in names(lines),
          "ranger une coiffe par DEPOSIT_MANY : OK, 1 rangée, aucune trame de look, pas de ligne LOOK", (v, look_opcodes(trace), names(lines)))

    print("\n— Un set de costumes n'ouvre rien, ni rangé ni quand il remplace —")
    def piece_of(nameid):
        cur.execute("SELECT `piece_no` FROM `armory_piece` WHERE `user_id` = %s AND `nameid` = %s AND `state` = 0", (USER_SHARED, nameid))
        found = [r[0] for r in cur.fetchall()]
        return found[0] if len(found) == 1 else None

    in_set, replaced = piece_of(LOOK_BATCH[0]), piece_of(LOOK_BATCH[1])
    time.sleep(SET_PACE_S)
    v = a.set_cmd(CMD_SET_CREATE, KIND_COSTUME, set_name("Looks"))
    look_set = v["piece_no"]
    time.sleep(PACE_S)
    placed = a.set_cmd(CMD_SET_PLACE, look_set | (COSTUME + LOOK_SET_PLACE_TOP) << 16, struct.pack("<I", in_set or 0))
    check(None not in (in_set, replaced) and v["result"] == "OK" and placed["result"] == "OK",
          "un set Costume, une coiffe rangée à sa place haute", (in_set, replaced, v["result"], placed["result"]))
    # Prise, la pièce est sortie : le set cite sa ligne, qu'un dépôt par son numéro retrouve.
    time.sleep(SET_PACE_S)
    taken = a.set_cmd(CMD_SET_TAKE, look_set)
    mark = log_last_id(cur)
    time.sleep(PACE_S)
    v, trace = looks_exchange(a, CMD_DEPOSIT_PIECE, in_set or 0)
    lines = journal(mark)
    check(taken["result"] == "OK" and taken["count"] == 1 and v["result"] == "OK" and look_opcodes(trace) == [] and names(lines) == ["DEPOSIT"]
          and look_rows(cur, USER_SHARED) == seeded,
          "le prendre, puis ranger la pièce sortie par son numéro (DEPOSIT_PIECE) : OK, aucune trame de look, pas de ligne LOOK",
          (taken["result"], v["result"], look_opcodes(trace), names(lines)))
    time.sleep(SET_PACE_S)
    taken = a.set_cmd(CMD_SET_TAKE, look_set)
    mark = log_last_id(cur)
    time.sleep(SET_PACE_S)
    v = a.set_cmd(CMD_SET_STORE, look_set)
    lines = journal(mark)
    check(taken["result"] == "OK" and v["result"] == "OK" and v["count"] == 1 and ZC_ARMORY_LOOK not in v["trace"]
          and "LOOK" not in names(lines) and look_rows(cur, USER_SHARED) == seeded,
          "le prendre, puis le ranger : OK, aucune trame de look, pas de ligne LOOK, aucune ligne neuve", (taken["result"], v["result"], names(lines)))
    # La coiffe d'un autre look, portée à la place que le set habille : il la range en la remplaçant.
    time.sleep(PACE_S)
    v, _ = looks_exchange(a, CMD_WITHDRAW, replaced)
    a.wear(bag_place(a, "%d " % LOOK_BATCH[1])[0], LOOK_COSTUME_HEAD_TOP)
    check(v["result"] == "OK" and bag_place(a, "%d " % LOOK_BATCH[1])[1] == LOOK_COSTUME_HEAD_TOP,
          "une autre coiffe, reprise, est portée en coiffe haute de costume", bag_state(a))
    mark = log_last_id(cur)
    time.sleep(SET_PACE_S)
    v = a.set_cmd(CMD_SET_WEAR, look_set | SET_WEAR_STORE_REPLACED)
    lines = journal(mark)
    check(v["result"] == "OK" and ZC_ARMORY_LOOK not in v["trace"] and LOOK_BATCH[1] in [l["nameid"] for l in lines if l["name"] == "DEPOSIT"]
          and "LOOK" not in names(lines) and look_rows(cur, USER_SHARED) == seeded,
          "le porter en rangeant ce qu'il remplace : OK, la coiffe remplacée rangée, aucune trame de look, aucune ligne neuve",
          (v["result"], names(lines), [l["nameid"] for l in lines]))
    time.sleep(SET_PACE_S)
    stored = a.set_cmd(CMD_SET_STORE, look_set)
    time.sleep(SET_PACE_S)
    gone = a.set_cmd(CMD_SET_DELETE, look_set)
    check(stored["result"] == "OK" and gone["result"] == "OK" and look_rows(cur, USER_SHARED) == seeded,
          "le ranger, puis le supprimer : la base n'a que les deux lignes d'avant la règle", (stored["result"], gone["result"]))

    print("\n— La commande du staff n'ouvre rien —")
    mark = log_last_id(cur)
    where, _ = bag_place(a, "%d " % LOOK_PUT)
    time.sleep(PACE_S)
    a.trace = []
    line, _ = a.armory("put %d" % (where if where is not None else 9000))
    told = parse_look_news(a.trace)
    a.trace = None
    lines = journal(mark)
    check(verdict(line) == "OK" and told == [] and "LOOK" not in names(lines), "@armory put d'une coiffe : OK, aucune trame de look, pas de ligne LOOK",
          (line, told, names(lines)))
    check(look_rows(cur, USER_SHARED) == seeded, "après tous les gestes de dépôt : les deux lignes d'avant la règle, seules",
          look_rows(cur, USER_SHARED))

    print("\n— La cadence de la collection —")
    looks(a)
    first, _ = looks_exchange(a, CMD_LOOKS)
    second, trace = looks_exchange(a, CMD_LOOKS)
    check((first["result"], second["result"]) == ("OK", "TOO_FAST") and look_opcodes(trace) == [],
          "trois LOOKS d'affilée : la troisième est TOO_FAST et ne reçoit aucune trame", (first["result"], second["result"]))
    last_looks[a.name] = time.monotonic() + LOOKS_PACE_S

    print("\n— Depuis un autre compte de jeu du même compte Moonlight —")
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    v, _ = looks_exchange(b, CMD_OPEN)
    check(v["result"] == "OK", "ArmTestB ouvre : OK", v["result"])
    v, trace, total, acquired, entries_b, sound = looks(b)
    check(v["result"] == "OK" and acquired == 2 and sound and acquired_of(entries_b) == sorted([LOOK_TWIN, LOOK_CAPE]),
          "ArmTestB voit les deux looks du compte, et rien de ce qu'ArmTestA a rangé", (v, acquired, acquired_of(entries_b)))
    b.send_armory(CMD_CLOSE)
    b.drain(0.5)

    print("\n— Pas depuis un autre compte Moonlight —")
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    v, _ = looks_exchange(c, CMD_OPEN)
    v2, trace, total, acquired, entries_c, sound = looks(c)
    check(v["result"] == "OK" and v2["result"] == "OK" and v2["count"] == 0 and acquired == 0 and sound and total == len(catalog)
          and not any(e[2] & LOOK_ACQUIRED for e in entries_c), "ArmTestC reçoit le même catalogue, sans aucun look acquis", (v2, acquired))
    check(look_rows(cur, USER_OTHER) == [], "aucune ligne à son compte Moonlight", look_rows(cur, USER_OTHER))
    c.send_armory(CMD_CLOSE)
    c.drain(0.5)

    print("\n— Le rattrapage du staff refuse, et ne pose rien —")
    cur.execute("SELECT COUNT(*) FROM `armory_look`")
    rows_before = cur.fetchone()[0]
    mark = log_last_id(cur)
    refused = [c.command(text, until="armoryadmin looks :")[-1] for text in ("@armoryadmin looks", "@armoryadmin looks %s" % ACCOUNTS[0][2])]
    time.sleep(1.0)
    cur.execute("SELECT COUNT(*) FROM `armory_look`")
    check(all(line.startswith("armoryadmin looks : REFUSED") for line in refused) and cur.fetchone()[0] == rows_before
          and look_rows(cur, USER_SHARED) == seeded,
          "@armoryadmin looks, seul ou suivi d'un nom : REFUSED, aucune ligne dans toute la base", refused)
    cur.execute("SELECT COUNT(*) FROM `armory_log` WHERE `id` > %s AND `action` = %s", (mark, LOG["STAFF_LOOKS"]))
    check(cur.fetchone()[0] == 0, "aucune ligne STAFF_LOOKS au journal")

    print("\n— Un look posé en base s'apprend à l'ouverture, avant son verdict —")
    # ArmTestA et ArmTestB connaissent la collection ; ArmTestA l'a fermée. Deux lignes naissent en base hors de toute
    # session : un look neuf, et la jumelle de la coiffe acquise, un objet de plus qui n'est pas un look de plus. Le
    # compte des objets (4) et celui des looks (3) divergent dès lors.
    for nameid in (LOOK_NO_SPRITE, LOOK_TWIN_OTHER):
        seeded.append((nameid, 0, 0))
        cur.execute("INSERT INTO `armory_look` (`user_id`, `nameid`, `account_id`, `char_id`) VALUES (%s, %s, 0, 0)", (USER_SHARED, nameid))
    told_before = heard(a, 0.5)
    v, trace = looks_exchange(a, CMD_OPEN)
    news = parse_look_news(trace)
    told_b = heard(b, 1.0)
    check(told_before == [] and v["result"] == "OK" and news == [(3, [LOOK_NO_SPRITE])],
          "ArmTestA ouvre : elle relit sous le verrou, et le 0x0F85 part avant le verdict d'OPEN : 3 looks, le seul neuf ; la jumelle "
          "n'en ajoute pas", (told_before, v["result"], news))
    check(told_b == [(3, [LOOK_NO_SPRITE])], "ArmTestB, en jeu, l'apprend aussitôt", told_b)
    v, trace = looks_exchange(a, CMD_WITHDRAW, 9999)
    check(look_opcodes(trace) == [], "le verdict suivant ne le redit pas", look_opcodes(trace))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    acquired_now = 3

    print("\n— La collection illisible à la connexion et à l'ouverture —")
    # ArmTestA revient pendant que la collection est illisible : ni sa connexion ni son ouverture ne la lisent.
    a.cut()
    gone = wait_char_offline(cur, char_a, 30)
    blind_break(cur)
    try:
        a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
        v, _ = looks_exchange(a, CMD_OPEN)
    finally:
        blind_restore(cur)
    check(gone and v["result"] == "OK", "collection illisible : ArmTestA se connecte et ouvre quand même l'armurerie, OK", (gone, v["result"]))
    mark = log_last_id(cur)
    v, trace = deposit(a, LOOK_BLIND)
    lines = journal(mark)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and names(lines) == ["DEPOSIT"] and look_rows(cur, USER_SHARED) == sorted(seeded),
          "la collection relisible, elle range une coiffe d'un look non acquis : rien d'annoncé, aucune ligne", (v["result"], names(lines)))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)
    v, trace = looks_exchange(a, CMD_OPEN)
    told_b = heard(b, 0.5)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and told_b == [],
          "elle rouvre et relit sous le verrou : rien pour elle, qui n'a pas demandé la collection, ni pour ArmTestB, qui la sait", (v, look_opcodes(trace), told_b))
    v2, trace, total, acquired, entries, sound = looks(a)
    check(v2["result"] == "OK" and acquired == acquired_now and sound and flags_of(entries, look_representative(LOOK_BLIND)) == 0,
          "LOOKS : %d acquis, pas la coiffe rangée à l'instant" % acquired_now, (v2, acquired))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)

    print("\n— Les paliers de succès —")
    for player in (a, b, c):
        player.cut()
    offline = all(wait_char_offline(cur, char_id, 30) for char_id in (char_a, char_b, char_c))
    time.sleep(1.0)
    # Sur ce serveur un succès se range au COMPTE MOONLIGHT (`char_id` 0, `user_id`) : src/char/int_achievement.cpp.
    cur.execute("SELECT `user_id`, `id`, `count1`, `completed` IS NOT NULL FROM `achievement` WHERE `user_id` IN %s AND `id` BETWEEN 900020 AND 900029",
                (test_users,))
    done = {}
    for user_id, achievement_id, count, completed in cur.fetchall():
        done.setdefault(user_id, {})[achievement_id] = (count, bool(completed))
    shared = done.get(USER_SHARED, {})
    check(offline and shared.get(ACHIEVEMENT_FIRST_LOOK) == (1, True) and shared.get(ACHIEVEMENT_TEN_LOOKS) == (acquired_now, False),
          "le compte Moonlight d'ArmTestA et d'ArmTestB a franchi le palier 1, et le palier 10 compte ses %d looks" % acquired_now,
          shared or "aucune ligne")
    check(shared.get(ACHIEVEMENT_25_LOOKS) == (acquired_now, False), "le palier 25 compte les mêmes %d looks, pas les objets" % acquired_now,
          shared.get(ACHIEVEMENT_25_LOOKS) or "aucune ligne")
    check(done.get(USER_OTHER, {}) == {}, "le compte Moonlight d'ArmTestC n'a aucun palier", done.get(USER_OTHER))
    cur.execute("SELECT `user_id`, `nameid` FROM `armory_look` WHERE `user_id` NOT IN %s", (test_users,))
    check(set(cur.fetchall()) == foreign_before, "hors des comptes d'essai, `armory_look` n'a pas bougé")

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


# ── Lot 14 a : les deux plafonds ────────────────────────────────────────────

MAX_CEILING = 5000  # ARMORY_MAX_PIECES_CEILING et ARMORY_MAX_COSTUMES_CEILING (armory.hpp)
LOT14_COSTUMES = LOOK_BATCH[:5]  # cinq coiffes de costume, des objets distincts
LOT14_PIECES, LOT14_COSTUME_CAP = 5, 3  # les plafonds bas du scénario
LOT14_RACED = LOOK_BATCH[5]  # le costume que la garde de la requête retient
LOT14_FORGED = (9500, LOOK_BATCH[6], UID_BASE + 0x1500)  # la ligne de costume posée sans être validée
FORGE_HOLD_S = 1.0  # ce que la ligne posée reste sans validation : l'écriture du serveur l'attend
COSTUME_GLASSES_PLACE = 0x800  # la coiffe basse de costume, où se portent les lunettes COSTUME_GLASSES
# Le `piece_no` du verdict de SET_WEAR (packets_struct.hpp) : le set, puis les pièces remplacées restées au sac.
SET_NO_MASK, SET_WEAR_KEPT_SHIFT, SET_WEAR_KEPT_RESULT_SHIFT, BYTE_MASK = 0xFFFF, 16, 24, 0xFF


def set_wear_kept(v):
    """Le verdict de SET_WEAR : (numéro du set, pièces remplacées restées au sac, ce qui les a retenues)."""
    no = v["piece_no"]
    kept_result = no >> SET_WEAR_KEPT_RESULT_SHIFT
    return (no & SET_NO_MASK, (no >> SET_WEAR_KEPT_SHIFT) & BYTE_MASK,
            RESULTS[kept_result] if kept_result < len(RESULTS) else "?%d" % kept_result)
SHIRT = 2301
HELD_SHIRTS = 30  # plus qu'un lot n'en range : ce que le plafond retient ne doit pas prendre sa place


def family_rows(cur, user_id=USER_SHARED):
    """Les lignes de l'armurerie, par famille : (pièces, costumes)."""
    settle(cur)
    cur.execute("SELECT `costume`, COUNT(*) FROM `armory_piece` WHERE `user_id` = %s GROUP BY `costume`", (user_id,))
    got = {int(costume): n for costume, n in cur.fetchall()}
    return got.get(0, 0), got.get(1, 0)


def cmd_lot14(_args=None):
    """Les deux plafonds (lot 14 a, D32) : chaque famille se remplit et se refuse sous le sien, un geste mixte range
    l'une quand l'autre est pleine, la photographie d'un set reste d'un bloc, et la liste dit les deux plafonds et la
    famille de chaque entrée."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    check = Check()

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)

    def places(prefix):
        return sorted(place for place, s in bag_state(a).items() if s[0].startswith(prefix) and s[1] == 0)

    def deposit_place(place):
        time.sleep(PACE_S)
        return a.armory_cmd(CMD_DEPOSIT, place + 2)[0]

    def deposit(prefix):
        where, _ = bag_place(a, prefix)
        return deposit_place(where if where is not None else 9000)

    def unworn():
        time.sleep(1.1)
        return a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]

    def costume_flags(v):
        return [bool(e["flags"] & ENTRY_COSTUME) for e in v["pieces"]]

    def caps(pieces, costumes):
        a.command("@setbattleflag armory_max_pieces %d" % pieces)
        a.command("@setbattleflag armory_max_costumes %d" % costumes)

    try:
        caps(LOT14_PIECES, LOT14_COSTUME_CAP)
        for nameid in LOT14_COSTUMES[:4]:
            a.command("@item %d 1" % nameid)
        a.command("@item %d 4" % SHIRT)
        a.drain(0.5)

        print("\n— L'ouverture annonce les deux plafonds —")
        v, start, entries, end, _frames = a.open_armory()
        check(v["result"] == "OK" and start is not None and (start["total"], start["max_pieces"], start["max_costumes"]) == (0, LOT14_PIECES, LOT14_COSTUME_CAP)
              and start["size"] == LIST_START_HEAD and end == 0,
              "ouvrir : OK, le début dit %d pièces et %d costumes au plus, sur 11 octets" % (LOT14_PIECES, LOT14_COSTUME_CAP), start)

        print("\n— L'étagère des costumes se remplit, puis refuse : COSTUMES_FULL —")
        for nameid in LOT14_COSTUMES[:3]:
            v = deposit("%d " % nameid)
            check(v["result"] == "OK" and v["count"] == 1 and costume_flags(v) == [True],
                  "ranger le costume %d : OK, sa différence porte le drapeau « costume »" % nameid, v)
        check(family_rows(cur) == (0, 3), "la table : 0 pièce, 3 costumes", family_rows(cur))
        fourth = LOT14_COSTUMES[3]
        v = deposit("%d " % fourth)
        check(v["result"] == "COSTUMES_FULL" and v["count"] == 0 and v["pieces"] == [] and bag_place(a, "%d " % fourth)[0] is not None,
              "le quatrième costume : COSTUMES_FULL, sans différence, il reste au sac", v)
        line, _ = a.armory("put %d" % (bag_place(a, "%d " % fourth)[0] or 9000))
        check(verdict(line) == "COSTUMES_FULL", "@armory put le refuse de même", line)
        check(family_rows(cur) == (0, 3), "la table n'a pas bougé", family_rows(cur))

        print("\n— L'étagère des pièces : les costumes n'y comptent pas —")
        stored = []
        for place in [bag_place(a, "2501 +1")[0], bag_place(a, "2301 +4")[0]] + places("%d +0 " % SHIRT)[:3]:
            v = deposit_place(place if place is not None else 9000)
            stored.append(v["result"])
            check(v["result"] == "OK" and costume_flags(v) == [False], "ranger une pièce (place %s) : OK, sans le drapeau « costume »" % place, v)
        check(stored == ["OK"] * LOT14_PIECES and family_rows(cur) == (LOT14_PIECES, 3),
              "trois costumes rangés n'ont rien pris aux %d pièces" % LOT14_PIECES, family_rows(cur))
        left_shirt = places("%d +0 " % SHIRT)
        v = deposit_place(left_shirt[0] if left_shirt else 9000)
        check(len(left_shirt) == 1 and v["result"] == "FULL" and v["pieces"] == [], "la sixième pièce : FULL, pas COSTUMES_FULL", v)
        check(family_rows(cur) == (LOT14_PIECES, 3), "la table n'a pas bougé", family_rows(cur))

        print("\n— Un geste mixte : l'étagère des costumes pleine n'arrête pas les pièces —")
        caps(LOT14_PIECES + 1, LOT14_COSTUME_CAP)
        v = unworn()
        check(v["result"] == "COSTUMES_FULL" and v["count"] == 1 and v["remaining"] == 1 and costume_flags(v) == [False],
              "ranger l'équipement non porté : la chemise rangée, le costume retenu et compté dans ce qui reste, COSTUMES_FULL", v)
        check(family_rows(cur) == (LOT14_PIECES + 1, 3) and bag_place(a, "%d " % fourth)[0] is not None and places("%d +0 " % SHIRT) == [],
              "la table : une pièce de plus, aucun costume ; le costume est au sac", family_rows(cur))

        print("\n— L'inverse : l'étagère des pièces pleine n'arrête pas les costumes, ni ne prend la place du lot —")
        a.command("@item %d %d" % (SHIRT, HELD_SHIRTS), timeout=20)
        a.command("@item %d 1" % LOT14_COSTUMES[4])
        a.drain(0.5)
        caps(LOT14_PIECES + 1, LOT14_COSTUME_CAP + 2)
        held = places("%d +0 " % SHIRT)
        fifth_place = bag_place(a, "%d " % LOT14_COSTUMES[4])[0]
        check(len(held) == HELD_SHIRTS and fifth_place is not None and sum(1 for p in held if p < fifth_place) >= UNWORN_BATCH,
              "%d chemises, dont au moins %d avant le cinquième costume dans l'ordre du sac" % (HELD_SHIRTS, UNWORN_BATCH), (len(held), fifth_place))
        v = unworn()
        check(v["result"] == "FULL" and v["count"] == 2 and v["remaining"] == HELD_SHIRTS and costume_flags(v) == [True, True],
              "un seul lot range les deux costumes, le dernier derrière %d chemises retenues : FULL, %d restent" % (HELD_SHIRTS, HELD_SHIRTS), v)
        check(family_rows(cur) == (LOT14_PIECES + 1, LOT14_COSTUME_CAP + 2) and len(places("%d +0 " % SHIRT)) == HELD_SHIRTS,
              "la table : les pièces n'ont pas bougé, deux costumes de plus", family_rows(cur))
        v = unworn()
        check(v["result"] == "FULL" and v["count"] == 0 and v["remaining"] == HELD_SHIRTS and v["pieces"] == [],
              "le lot suivant ne range rien et le dit : le client s'arrête là", v)

        print("\n— La photographie d'un set reste d'un bloc —")
        a.command("@item %d 1" % COSTUME_GLASSES)
        a.drain(0.5)
        a.wear(bag_place(a, "%d " % COSTUME_GLASSES)[0], 0x800)
        worn = (bag_place(a, "1201 +3")[1], bag_place(a, "%d " % COSTUME_GLASSES)[1])
        check(worn == (EQP_HAND_R, 0x800), "le personnage porte sa dague et un costume, que l'armurerie ne connaît pas", worn)
        rows_before, sets_before = family_rows(cur), set_rows(cur)
        general, look = KIND_GENERAL | SET_CREATE_FROM_WORN, KIND_COSTUME | SET_CREATE_FROM_WORN

        def photo(kind, name):
            time.sleep(SET_PACE_S)
            return a.set_cmd(CMD_SET_CREATE, kind, set_name(name))

        # Une photographie générale prend les deux étages : la dague ET le costume.
        v = photo(general, "Deux pleins")
        check(v["result"] == "FULL" and v["sets"] == [] and v["pieces"] == [], "les deux étagères pleines : FULL, les pièces d'abord, ni set ni ligne", v)
        v = photo(look, "Costumes pleins")
        check(v["result"] == "COSTUMES_FULL" and v["sets"] == [] and v["pieces"] == [], "photographier l'étage Costume, costumes pleins : COSTUMES_FULL", v)
        caps(LOT14_PIECES + 2, LOT14_COSTUME_CAP + 2)
        v = photo(look, "Toujours plein")
        check(v["result"] == "COSTUMES_FULL" and v["sets"] == [], "une place de pièce de plus ne fait pas entrer un costume", v)
        v = photo(general, "A moitie")
        check(v["result"] == "COSTUMES_FULL" and v["sets"] == [] and v["pieces"] == [],
              "place pour la dague, pas pour le costume : COSTUMES_FULL, et la dague n'entre pas non plus", v)
        check(family_rows(cur) == rows_before and set_rows(cur) == sets_before, "ni ligne ni set ne sont nés", (family_rows(cur), set_rows(cur)))
        caps(LOT14_PIECES + 2, LOT14_COSTUME_CAP + 3)
        v = photo(general, "Photo")
        check(v["result"] == "OK" and v["count"] == 2 and len(v["sets"]) == 1 and sorted(costume_flags(v)) == [False, True],
              "les deux ont leur place : la photographie entre, une ligne de chaque famille", v)
        check(family_rows(cur) == (LOT14_PIECES + 2, LOT14_COSTUME_CAP + 3), "la table compte chaque ligne sous sa famille", family_rows(cur))
        photo_set = v["piece_no"]
        v = photo(look, "Look")
        check(v["result"] == "OK" and len(v["sets"]) == 1 and family_rows(cur) == (LOT14_PIECES + 2, LOT14_COSTUME_CAP + 3),
              "les étagères pleines, la photographie Costume entre : le costume a déjà sa ligne", (v, family_rows(cur)))
        look_set = v["piece_no"]

        print("\n— La réouverture : chaque entrée dit sa famille —")
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        time.sleep(LOOKS_PACE_S)
        v, start, entries, end, _frames = a.open_armory()
        costumes = sorted(e["nameid"] for e in entries if e["flags"] & ENTRY_COSTUME)
        others = [e["nameid"] for e in entries if not e["flags"] & ENTRY_COSTUME]
        check(v["result"] == "OK" and (start["max_pieces"], start["max_costumes"]) == (LOT14_PIECES + 2, LOT14_COSTUME_CAP + 3),
              "le début dit les plafonds du moment", start)
        check(costumes == sorted(LOT14_COSTUMES + [COSTUME_GLASSES]) and len(others) == LOT14_PIECES + 2 and end == len(entries),
              "six costumes et sept pièces, chacun sous son drapeau", (costumes, others))
        cur.execute("SELECT `nameid`, `costume` FROM `armory_piece` WHERE `user_id` = %s", (USER_SHARED,))
        by_flag = {e["nameid"]: bool(e["flags"] & ENTRY_COSTUME) for e in entries}
        check(all(by_flag.get(nameid) == bool(costume) for nameid, costume in cur.fetchall()),
              "le drapeau de chaque entrée est la colonne `costume` de sa ligne", by_flag)

        print("\n— Une pièce qui revient entre, son étagère pleine —")
        out = {e["nameid"]: e["piece_no"] for e in entries if e["where"] != WHERE_STORED}
        check(sorted(out) == sorted([1201, COSTUME_GLASSES]), "la dague et le costume photographiés sont sortis, portés", out)
        for nameid in (1201, COSTUME_GLASSES):
            time.sleep(PACE_S)
            v = a.armory_cmd(CMD_DEPOSIT_PIECE, out.get(nameid, 0))[0]
            check(v["result"] == "OK" and v["piece_no"] == out.get(nameid), "ranger la pièce sortie %d, sa famille pleine : OK, sa ligne l'attend" % nameid, v)
        check(family_rows(cur) == (LOT14_PIECES + 2, LOT14_COSTUME_CAP + 3), "la table compte autant de lignes : aucune n'est née", family_rows(cur))

        print("\n— La garde de la requête : une ligne née entre la lecture et l'écriture —")
        caps(LOT14_PIECES + 2, LOT14_COSTUME_CAP + 4)
        a.command("@item %d 1" % LOT14_RACED)
        a.drain(0.5)
        raced_place = bag_place(a, "%d " % LOT14_RACED)[0]
        check(raced_place is not None and family_rows(cur) == (LOT14_PIECES + 2, LOT14_COSTUME_CAP + 3),
              "une place de costume reste : la lecture d'avant le dépôt la verra", family_rows(cur))
        forge = db_open(autocommit=False)
        try:
            fcur = forge.cursor()
            fcur.execute("SELECT DATABASE()")
            if fcur.fetchone()[0] != "rathena-test":
                raise RuntimeError("la ligne posée ne se pose que dans la base d'essai")
            piece_no, nameid, unique_id = LOT14_FORGED
            fcur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `costume`, `identify`, `unique_id`)"
                         " VALUES (%s, %s, 0, %s, 1, 1, %s)", (USER_SHARED, piece_no, nameid, unique_id))
            time.sleep(PACE_S)
            a.send_armory(CMD_DEPOSIT, (raced_place if raced_place is not None else 9000) + 2)
            # Tant que la ligne posée n'est pas validée, l'écriture du serveur, qui la compte sous verrou, l'attend :
            # aucun verdict ne doit arriver.
            try:
                early = a.read_armory(CMD_DEPOSIT, timeout=FORGE_HOLD_S)[0]
            except TimeoutError:
                early = None
            forge.commit()
            v = early if early is not None else a.read_armory(CMD_DEPOSIT)[0]
        finally:
            forge.rollback()
            forge.close()
        check(early is None, "avant que la ligne posée soit validée, aucun verdict : l'écriture du serveur l'attend", early)
        check(v["result"] == "COSTUMES_FULL" and v["pieces"] == [] and bag_place(a, "%d " % LOT14_RACED)[0] is not None,
              "la base juge de nouveau : COSTUMES_FULL, et le costume reste au sac", v)
        check(family_rows(cur) == (LOT14_PIECES + 2, LOT14_COSTUME_CAP + 4), "la table : la seule ligne posée, aucune du dépôt", family_rows(cur))

        print("\n— Porter un set : les pièces remplacées que l'étagère pleine retient le disent —")
        def glasses_worn():
            """Où chaque exemplaire du costume des lunettes est porté, 0 s'il est au sac sans l'être."""
            return sorted(s[1] for s in bag_state(a).values() if s[0].startswith("%d " % COSTUME_GLASSES))

        a.command("@item 1201 1")
        a.command("@item %d 1" % COSTUME_GLASSES)
        a.drain(0.5)
        a.wear(bag_place(a, "1201 +0")[0], EQP_HAND_R)
        a.wear(bag_place(a, "%d " % COSTUME_GLASSES)[0], COSTUME_GLASSES_PLACE)
        worn = (bag_place(a, "1201 +0")[1], glasses_worn())
        check(worn == (EQP_HAND_R, [COSTUME_GLASSES_PLACE]), "le personnage porte une dague neuve et des lunettes neuves, aux places du set", worn)
        caps(LOT14_PIECES + 3, LOT14_COSTUME_CAP + 4)
        time.sleep(SET_PACE_S)
        v = a.set_cmd(CMD_SET_WEAR, photo_set | SET_WEAR_STORE_REPLACED)
        check(v["result"] == "OK" and v["count"] == 2 and v["remaining"] == 0 and set_wear_kept(v) == (photo_set, 1, "COSTUMES_FULL"),
              "porter le set, place pour une pièce, pas pour un costume : OK, et le verdict dit 1 pièce remplacée restée, COSTUMES_FULL", (v, set_wear_kept(v)))
        check(bag_place(a, "1201 +0")[0] is None and glasses_worn() == [0, COSTUME_GLASSES_PLACE] and family_rows(cur) == (LOT14_PIECES + 3, LOT14_COSTUME_CAP + 4),
              "la dague remplacée est rangée ; les lunettes remplacées sont au sac, ôtées", (glasses_worn(), family_rows(cur)))
        caps(LOT14_PIECES + 3, LOT14_COSTUME_CAP + 5)
        a.wear(next(p for p, s in bag_state(a).items() if s[0].startswith("%d " % COSTUME_GLASSES) and s[1] == 0), COSTUME_GLASSES_PLACE)
        time.sleep(SET_PACE_S)
        v = a.set_cmd(CMD_SET_WEAR, look_set | SET_WEAR_STORE_REPLACED)
        check(v["result"] == "OK" and v["piece_no"] == look_set and glasses_worn() == [COSTUME_GLASSES_PLACE],
              "tout ce que le set remplace entre : le verdict porte le seul numéro du set, comme avant", (v, set_wear_kept(v), glasses_worn()))
        check(family_rows(cur) == (LOT14_PIECES + 3, LOT14_COSTUME_CAP + 5), "la table : le costume remplacé a sa ligne", family_rows(cur))

        def fresh(command):
            """La place du sac de l'objet que cette commande vient d'y mettre, None si ce n'est pas exactement un."""
            before = set(bag_state(a))
            a.command(command)
            a.drain(0.5)
            new = [place for place in bag_state(a) if place not in before]
            return new[0] if len(new) == 1 else None

        print("\n— Les deux étagères pleines : la pièce et le costume remplacés restent, FULL d'abord —")
        dagger, glasses = fresh("@item 1201 1"), fresh("@item %d 1" % COSTUME_GLASSES)
        a.wear(dagger, EQP_HAND_R)
        a.wear(glasses, COSTUME_GLASSES_PLACE)
        state = bag_state(a)
        check(dagger in state and glasses in state and (state[dagger][1], state[glasses][1]) == (EQP_HAND_R, COSTUME_GLASSES_PLACE),
              "une dague neuve et des lunettes neuves portées aux places du set, les deux étagères pleines", (dagger, glasses))
        time.sleep(SET_PACE_S)
        v = a.set_cmd(CMD_SET_WEAR, photo_set | SET_WEAR_STORE_REPLACED)
        state = bag_state(a)
        check(v["result"] == "OK" and set_wear_kept(v) == (photo_set, 2, "FULL"),
              "porter le set : OK, 2 pièces remplacées restées, et FULL avant COSTUMES_FULL", (v, set_wear_kept(v)))
        check(state.get(dagger, (None, -1))[1] == 0 and state.get(glasses, (None, -1))[1] == 0
              and family_rows(cur) == (LOT14_PIECES + 3, LOT14_COSTUME_CAP + 5),
              "les deux sont au sac, ôtées, et la table n'a pas bougé", family_rows(cur))

        print("\n— Une pièce remplacée liée reste au sac : le verdict la compte et dit pourquoi —")
        caps(LOT14_PIECES + 10, LOT14_COSTUME_CAP + 10)
        bound = fresh("@itembound 1201 1 4")
        check(bound is not None and bag_state(a)[bound][2] == "BOUND", "une dague liée au personnage : l'armurerie la refuse, BOUND",
              bound is not None and bag_state(a)[bound])
        a.wear(bound, EQP_HAND_R)
        time.sleep(SET_PACE_S)
        v = a.set_cmd(CMD_SET_WEAR, photo_set | SET_WEAR_STORE_REPLACED)
        state = bag_state(a)
        check(v["result"] == "OK" and set_wear_kept(v) == (photo_set, 1, "BOUND") and state.get(bound, (None, -1))[1] == 0,
              "porter le set, place libre : OK, 1 pièce remplacée restée, BOUND — et non « tout rangé »", (v, set_wear_kept(v)))
        check(family_rows(cur) == (LOT14_PIECES + 3, LOT14_COSTUME_CAP + 5), "la table n'a pas bougé : la dague liée n'y est pas", family_rows(cur))

        print("\n— Une pièce favorite remplacée n'est pas proposée au rangement, et ne compte pas —")
        favorite = fresh("@item 1201 1")
        # CZ_INVENTORY_TAB (0x0907) : [type:2][place:2][vers l'onglet ordinaire:1] ; 0 la range dans l'onglet favori.
        a.send(0x0907, struct.pack("<HB", (favorite if favorite is not None else 9000) + 2, 0))
        a.drain(0.5)
        check(favorite is not None and " f1 " in bag_state(a)[favorite][0] + " ", "une dague neuve, marquée favorite",
              favorite is not None and bag_state(a)[favorite])
        a.wear(favorite, EQP_HAND_R)
        time.sleep(SET_PACE_S)
        v = a.set_cmd(CMD_SET_WEAR, photo_set | SET_WEAR_STORE_REPLACED)
        state = bag_state(a)
        check(v["result"] == "OK" and v["piece_no"] == photo_set and set_wear_kept(v) == (photo_set, 0, "OK"),
              "porter le set, place aux deux étagères : le verdict porte le seul numéro du set, (set, 0, 0)", (v, set_wear_kept(v)))
        check(state.get(favorite, (None, -1))[1] == 0 and " f1 " in state.get(favorite, ("",))[0] + " "
              and family_rows(cur) == (LOT14_PIECES + 3, LOT14_COSTUME_CAP + 5),
              "la dague favorite est au sac, ôtée, toujours favorite ; la table n'a pas bougé", (state.get(favorite), family_rows(cur)))

        print("\n— Une armurerie pleine des deux familles part entière —")
        import armory_bench  # noqa: PLC0415 — le banc importe ce module : l'importer en tête ferait une boucle
        accounts, chars = test_ids(cur)
        account_b = accounts[ACCOUNTS[1][0]]
        armory_bench.seed(cur, MAX_CEILING, account_b, chars[account_b], costumes=MAX_CEILING)
        caps(MAX_CEILING, MAX_CEILING)
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        time.sleep(LOOKS_PACE_S)
        v, start, entries, end, frames = a.open_armory()
        full = 2 * MAX_CEILING
        check(v["result"] == "OK" and start is not None and start["total"] == full and end == full and len(entries) == full,
              "ouvrir : %d entrées annoncées, reçues et confirmées" % full, (v["result"], start and start["total"], end, len(entries)))
        check(sum(1 for e in entries if e["flags"] & ENTRY_COSTUME) == MAX_CEILING and [e["piece_no"] for e in entries] == list(range(1, full + 1)),
              "%d sous le drapeau « costume », toutes dans l'ordre des numéros" % MAX_CEILING, "")
        check(frames and max(len(f) for f in frames) <= MAX_FRAME and sum(len(f) for f in frames) == len(frames) * 6 + full * ENTRY_SIZE,
              "%d trames de %d octets au plus, %d octets de liste" % (len(frames), MAX_FRAME, sum(len(f) for f in frames)), [len(f) for f in frames])
    finally:
        caps(DEFAULT_MAX_PIECES, DEFAULT_MAX_COSTUMES)

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


UPGRADE_COSTUME = REPO / "sql-files/upgrade_armory_costume.sql"
# Les lignes que le démarrage doit reclasser : (piece_no, objet, famille écrite, famille attendue, ce qu'elle éprouve).
BOOT_PROBES = [
    (9601, LOOK_BATCH[0], 0, 1, "un costume écrit pièce devient costume"),
    (9602, SHIRT, 1, 0, "une chemise écrite costume devient pièce"),
    (9603, GONE_ITEM, 1, 1, "un objet absent de la base d'objets garde sa famille, costume"),
    (9604, GONE_ITEM, 0, 0, "un objet absent de la base d'objets garde sa famille, pièce"),
    (9605, GONE_ITEM, 7, 1, "une famille hors de 0 et 1 devient costume, même d'un objet inconnu"),
    (9606, SHIRT, 2, 0, "une famille hors de 0 et 1 se juge ensuite contre la base d'objets"),
]


def cmd_lot14_boot(args):
    """Le démarrage et la colonne des familles. `break` la retire : le map-server doit REFUSER de démarrer, ce que
    constate le script qui le lance. `restore` la rend par sql-files/upgrade_armory_costume.sql et pose des lignes à
    la famille fausse ; `check`, une fois le map-server démarré, vérifie qu'il les a reclassées, puis les retire."""
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SELECT DATABASE()")
    if cur.fetchone()[0] != "rathena-test":
        sys.exit("lot14-boot ne touche que la base d'essai")
    cur.execute("SHOW COLUMNS FROM `armory_piece`")
    has_column = "costume" in [r[0] for r in cur.fetchall()]
    if args.stage == "break":
        if not has_column:
            sys.exit("la colonne `costume` manque déjà : lancer `lot14-boot restore`")
        cur.execute("ALTER TABLE `armory_piece` DROP KEY `family`, DROP COLUMN `costume`")
        print("`armory_piece`.`costume` est retirée : le map-server doit refuser de démarrer. Puis : lot14-boot restore")
        return 0
    if args.stage == "restore":
        text = UPGRADE_COSTUME.read_text(encoding="latin-1")
        cur.execute("\n".join(line for line in text.splitlines() if not line.startswith("--")).strip().rstrip(";"))
        cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` IN %s", (USER_OTHER, [p[0] for p in BOOT_PROBES]))
        for piece_no, nameid, written, _wanted, _label in BOOT_PROBES:
            cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `costume`, `identify`, `unique_id`)"
                        " VALUES (%s, %s, 0, %s, %s, 1, %s)", (USER_OTHER, piece_no, nameid, written, UID_BASE + 0x1600 + piece_no))
        print("colonne `costume` %s, %d lignes à la famille fausse posées. Lancer le map-server, puis : lot14-boot check"
              % ("déjà là" if has_column else "rendue", len(BOOT_PROBES)))
        return 0
    check = Check()
    cur.execute("SHOW CREATE TABLE `armory_piece`")
    schema = cur.fetchone()[1]
    check("`costume` tinyint(3) unsigned NOT NULL DEFAULT 0" in schema and "KEY `family` (`user_id`,`costume`)" in schema,
          "le schéma porte la colonne et son index, tels que le fichier de mise à jour les écrit", schema)
    for piece_no, nameid, written, wanted, label in BOOT_PROBES:
        cur.execute("SELECT `costume` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_OTHER, piece_no))
        got = cur.fetchone()
        check(got is not None and got[0] == wanted, "%s (objet %d, écrite %d)" % (label, nameid, written), got)
    cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `costume` NOT IN (0, 1)")
    check(cur.fetchone()[0] == 0, "plus aucune ligne de la table hors de 0 et 1", "")
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` IN %s", (USER_OTHER, [p[0] for p in BOOT_PROBES]))
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


# ── Lot 15 a : l'album de la boutique de votes ──────────────────────────────

LOT15_SOLD_ALONE = 15841  # une coiffe vendue, seule à son sprite
LOT15_SOLD, LOT15_KIN = 20025, 15844  # une coiffe vendue, et sa jumelle hors boutique d'identifiant plus petit
LOT15_CLOSED, LOT15_CLOSED_SPRITE = 20533, 38  # une cape hors boutique dont aucun costume vendu ne porte le sprite
LOT15_STRAY = 15836  # une coiffe hors catalogue, dont une ligne de `armory_look` traîne en base
LOT15_UID = LOOK_UID + 0x80
STARTUP_LINE = re.compile(r"Armory: (\d+) looks to collect from the vote shop: (\d+) costumes it sells, (\d+) other costumes "
                          r"of their sprites, (\d+) costumes that open none \((\d+) in the item database, (\d+) that the storage refuses\)")


def cmd_lot15(args=None):
    """L'album de la boutique de votes (lot 15 a, D33) : le catalogue reçu est celui que la base d'objets et
    `item_cash.yml` donnent, seule la ligne d'un costume dont le sprite est vendu compte, et ranger n'ouvre rien."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SHOW TABLES LIKE 'armory_look'")
    if not cur.fetchone():
        sys.exit("La table `armory_look` manque à la base d'essai : sql-files/armory_look.sql")
    accounts, chars = test_ids(cur)
    check = Check()
    account_a = accounts[ACCOUNTS[0][0]]
    char_a = chars[account_a]
    catalog = expected_catalog()
    looks_expected, rank_of, sold, counts = catalog["looks"], catalog["rank_of"], catalog["sold"], catalog["counts"]
    last_looks = {}

    print("\n— Le catalogue, relu de la base d'objets et de la boutique —")
    print("    %(looks)d looks : %(sold)d costumes vendus, %(others)d hors boutique qui en ouvrent un, %(closed)d qui n'en ouvrent "
          "aucun (%(costumes)d costumes, %(unstorable)d que le storage refuse)" % counts)
    check(LOT15_SOLD_ALONE in sold and LOT15_SOLD in sold and LOT15_KIN not in sold and LOT15_CLOSED not in sold,
          "les costumes du scénario : deux vendus, deux hors boutique")
    check(rank_of.get(LOT15_KIN) is not None and rank_of.get(LOT15_KIN) == rank_of.get(LOT15_SOLD) and LOT15_KIN < LOT15_SOLD,
          "la jumelle hors boutique partage le look de la coiffe vendue, avec un identifiant plus petit",
          (rank_of.get(LOT15_KIN), rank_of.get(LOT15_SOLD)))
    check(LOT15_CLOSED not in rank_of and LOT15_STRAY not in rank_of, "la cape et la coiffe au sprite non vendu n'ont pas de look")
    check(all(look[0] in sold for look in looks_expected) and counts["sold"] + counts["others"] == len(rank_of),
          "chaque représentant est vendu, et chaque costume du catalogue est compté une fois")

    if args is not None and getattr(args, "log", None):
        found = None
        for line in Path(args.log).read_text(encoding="utf-8", errors="replace").splitlines():
            m = STARTUP_LINE.search(line)
            if m:
                found = tuple(int(g) for g in m.groups())
        wanted = tuple(counts[k] for k in ("looks", "sold", "others", "closed", "costumes", "unstorable"))
        check(found == wanted, "la ligne de démarrage du map-server dit les comptes que le robot calcule", (found, wanted))

    # Le scénario part des quatre costumes au sac d'ArmTestA et de deux lignes d'avant la règle : la jumelle hors
    # boutique, dont le look est celui de la coiffe vendue, et une ligne qui traîne, un costume que le catalogue ne
    # connaît pas. Il se rejoue sans `prepare` : les pièces qu'un passage précédent a rangées sous ses identifiants
    # sont retirées, et le sac n'est écrit que personnage hors ligne.
    check(wait_char_offline(cur, char_a, 30), "ArmTestA est hors ligne : son sac peut s'écrire")
    clean_looks(cur, [char_a])
    costumes = [LOT15_SOLD_ALONE, LOT15_KIN, LOT15_SOLD, LOT15_CLOSED]
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `unique_id` IN %s",
                (USER_SHARED, [LOT15_UID + offset for offset in range(len(costumes))]))
    cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `nameid` IN %s", (char_a, costumes))
    for offset, nameid in enumerate(costumes):
        cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `unique_id`) VALUES (%s, %s, 1, 1, %s)",
                    (char_a, nameid, LOT15_UID + offset))
    seeded = [(LOT15_STRAY, account_a, char_a), (LOT15_KIN, 0, 0)]
    for row in seeded:
        cur.execute("INSERT INTO `armory_look` (`user_id`, `nameid`, `account_id`, `char_id`) VALUES (%s, %s, %s, %s)", (USER_SHARED,) + row)
    seeded.sort()

    def journal(after):
        time.sleep(0.3)
        return [line["name"] for line in log_rows(cur, after, USER_SHARED)], log_rows(cur, after, USER_SHARED)

    def deposit(player, nameid):
        where, _ = bag_place(player, "%d " % nameid)
        time.sleep(PACE_S)
        return looks_exchange(player, CMD_DEPOSIT, (where if where is not None else 9000) + 2)

    def looks(player):
        wait = LOOKS_PACE_S - (time.monotonic() - last_looks.get(player.name, 0))
        if wait > 0:
            time.sleep(wait)
        last_looks[player.name] = time.monotonic()
        v, trace = looks_exchange(player, CMD_LOOKS)
        total, acquired, entries, sound = parse_look_list(trace)
        return v, total, acquired, entries, sound

    def flags_of(entries, nameid):
        found = [flags for entry, _look, flags in entries if entry == nameid]
        return found[0] if len(found) == 1 else None

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)

    print("\n— Le catalogue reçu —")
    v, _ = looks_exchange(a, CMD_OPEN)
    v2, total, acquired, entries, sound = looks(a)
    check(v["result"] == "OK" and v2["result"] == "OK" and sound, "ouvrir puis demander la collection : OK, une liste bien formée", (v, v2, sound))
    check(total == len(looks_expected) and [(e[0], e[1], e[2] & LOOK_GARMENT) for e in entries] == looks_expected,
          "le catalogue reçu est celui que le robot calcule depuis item_cash.yml : %d looks" % len(looks_expected),
          (total, len(entries), len(looks_expected)))
    check(acquired == 1 and v2["count"] == 1 and [e[0] for e in entries if e[2] & LOOK_ACQUIRED] == [LOT15_SOLD],
          "1 look acquis : la ligne de la jumelle hors boutique compte sous la coiffe vendue, celle qui traîne est ignorée",
          (acquired, v2["count"], [e[0] for e in entries if e[2] & LOOK_ACQUIRED]))
    check(flags_of(entries, LOT15_SOLD) == LOOK_ACQUIRED and flags_of(entries, LOT15_KIN) is None,
          "le look de la jumelle est représenté par la coiffe vendue, pas par le plus petit identifiant")
    check(not any(e[1] == LOT15_CLOSED_SPRITE and e[2] & LOOK_GARMENT for e in entries) and flags_of(entries, LOT15_CLOSED) is None,
          "le sprite de cape qu'aucun costume vendu ne porte n'est pas de l'album")

    print("\n— Ranger un costume vendu n'ouvre pas son look —")
    mark = log_last_id(cur)
    v, trace = deposit(a, LOT15_SOLD_ALONE)
    names, lines = journal(mark)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and names == ["DEPOSIT"],
          "ranger la coiffe vendue : OK, aucune trame de look, pas de ligne LOOK", (v["result"], parse_look_news(trace), names))
    check(look_rows(cur, USER_SHARED) == seeded, "aucune ligne neuve", look_rows(cur, USER_SHARED))

    print("\n— Ni la jumelle hors boutique, ni la cape au sprite non vendu —")
    mark = log_last_id(cur)
    v, trace = deposit(a, LOT15_KIN)
    names, _ = journal(mark)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and names == ["DEPOSIT"],
          "ranger la jumelle dont le look est acquis : OK, rien d'annoncé, pas de ligne LOOK", (v["result"], look_opcodes(trace), names))
    mark = log_last_id(cur)
    v, trace = deposit(a, LOT15_CLOSED)
    names, _ = journal(mark)
    check(v["result"] == "OK" and look_opcodes(trace) == [] and names == ["DEPOSIT"],
          "ranger la cape : OK, aucune trame de look, pas de ligne LOOK", (v["result"], look_opcodes(trace), names))
    cur.execute("SELECT `costume` FROM `armory_piece` WHERE `user_id` = %s AND `nameid` = %s", (USER_SHARED, LOT15_CLOSED))
    check([r[0] for r in cur.fetchall()] == [1] and look_rows(cur, USER_SHARED) == seeded,
          "elle est rangée sur l'étagère des costumes, et les lignes sont celles d'avant", look_rows(cur, USER_SHARED))

    print("\n— La collection redemandée —")
    v2, total, acquired, entries, sound = looks(a)
    check(v2["result"] == "OK" and sound and acquired == 1 and v2["count"] == 1
          and [e[0] for e in entries if e[2] & LOOK_ACQUIRED] == [LOT15_SOLD],
          "LOOKS : 1 acquis, le look de la jumelle ; ni la coiffe vendue rangée, ni la cape, ni la ligne qui traîne",
          (acquired, [e[0] for e in entries if e[2] & LOOK_ACQUIRED]))

    print("\n— Le catalogue reste celui du démarrage après @reloadcashdb —")
    line = a.command("@reloadcashdb", until="Cash shop database has been reloaded", timeout=30)[-1]
    v2, total2, acquired2, entries2, sound2 = looks(a)
    check(line.startswith("Cash shop database has been reloaded") and v2["result"] == "OK" and sound2 and entries2 == entries
          and total2 == total and acquired2 == 1,
          "après le rechargement de la boutique : la même liste, entrée pour entrée, et le même acquis", (line, total2, acquired2))
    if args is not None and getattr(args, "log", None):
        time.sleep(1.0)
        built = [l for l in Path(args.log).read_text(encoding="utf-8", errors="replace").splitlines() if STARTUP_LINE.search(l)]
        check(len(built) == 1, "la console n'annonce qu'un catalogue : le rechargement ne l'a pas rebâti", len(built))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)

    print("\n— Le rattrapage du staff refuse, et ne pose rien —")
    c = Player(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    cur.execute("SELECT COUNT(*) FROM `armory_look`")
    rows_before = cur.fetchone()[0]
    line = c.command("@armoryadmin looks", until="armoryadmin looks :")[-1]
    time.sleep(1.0)
    cur.execute("SELECT COUNT(*) FROM `armory_look`")
    check(line.startswith("armoryadmin looks : REFUSED") and cur.fetchone()[0] == rows_before and look_rows(cur, USER_SHARED) == seeded,
          "@armoryadmin looks : REFUSED, aucune ligne, ni la coiffe vendue rangée, ni la jumelle, ni la cape", line)
    c.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


# ── Lot 19 a : l'étoile et la copie d'un set ────────────────────────────────

CMD_FAVORITE, CMD_SET_COPY = 15, 16
LOG.update(FAVORITE=8, SET_COPY=18)
LOG_NAMES.update({8: "FAVORITE", 18: "SET_COPY"})
DEFAULT_MAX_SETS = 60  # conf/import/battle_conf.txt
# ZC_INVENTORY_TAB : [type:2][place+2:2][favorite:1], l'étoile À L'ENVERS (0 pour un objet étoilé).
ZC_INVENTORY_TAB = 0x0908
# ZC_ITEM_PICKUP_ACK à ce PACKETVER : `favorite` suit les cinq options, 72 octets en tout.
ZC_ITEM_PICKUP_ACK, PICKUP_ACK_SIZE, PICKUP_ACK_FAVORITE = 0x0B41, 72, 67
LOT19_SWORD, LOT19_HOOD = "1101 +7 ", "2501 +1 "  # l'épée favorite et la capuche ordinaire du sac de `prepare`
LOT19_UNKNOWN_PIECE, LOT19_UNKNOWN_SET = 999999, 4242
LOT19_SWAPPED_UID = UID_BASE + 0x1900  # l'exemplaire qu'une ligne prend sous FAVORITE
LOT19_FORGED_SET = 65000  # le set posé sous SET_COPY, loin des numéros que le compteur donne
SAVE_WAIT_S = 10.0  # ce que le char-server a pour écrire le sac après une déconnexion
LOT19_STAR_BURST = 7  # la famille ARMORY admet six gestes d'un coup, puis un toutes les 300 ms
BURST_REST_S, BURST_LISTEN_S = 2.0, 3.0  # le temps de remplir la famille et le budget ; celui d'entendre la rafale


def starred(state, place):
    """L'objet de cette place du sac porte-t-il l'étoile ? (`f1` dans les champs de `@armory bag`)"""
    return place in state and " f1 " in state[place][0] + " "


def favorite_column(cur, piece_no):
    """`armory_piece`.`favorite` de cette pièce, None sans ligne."""
    settle(cur)
    cur.execute("SELECT `favorite` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, piece_no))
    row = cur.fetchone()
    return None if row is None else row[0]


def inventory_tabs(v):
    """Les 0x0908 reçus avant le verdict : [(place du sac, étoile)], l'octet remis à l'endroit."""
    return [(struct.unpack_from("<H", data, 2)[0] - 2, 1 - data[4]) for opcode, data in v["frames"] if opcode == ZC_INVENTORY_TAB]


def pickup_stars(v):
    """L'octet `favorite` de chaque accusé d'ajout au sac reçu avant le verdict."""
    return [data[PICKUP_ACK_FAVORITE] if len(data) == PICKUP_ACK_SIZE else "taille %d" % len(data)
            for opcode, data in v["frames"] if opcode == ZC_ITEM_PICKUP_ACK]


def saved_star(cur, unique_id, wanted):
    """`inventory`.`favorite` de cet exemplaire, attendu jusqu'à valoir `wanted` ; None sans ligne."""
    deadline = time.monotonic() + SAVE_WAIT_S
    while True:
        cur.execute("SELECT `favorite` FROM `inventory` WHERE `unique_id` = %s", (unique_id,))
        row = cur.fetchone()
        value = None if row is None else row[0]
        if value == wanted or time.monotonic() >= deadline:
            return value
        time.sleep(0.1)


def under_forge(player, cmd, arg, tail, statement, params):
    """Pose `statement` dans la base d'essai sans le valider, émet la commande, valide, et rend
    (le verdict arrivé avant la validation, None s'il n'en est pas venu ; le verdict)."""
    forge = db_open(autocommit=False)
    try:
        fcur = forge.cursor()
        fcur.execute("SELECT DATABASE()")
        if fcur.fetchone()[0] != "rathena-test":
            raise RuntimeError("la ligne forgée ne se pose que dans la base d'essai")
        if fcur.execute(statement, params) != 1:
            raise RuntimeError("la ligne forgée n'a pas été posée : %s" % statement)
        body = struct.pack("<BI", cmd, arg & MASK32) + tail
        player.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)
        # Tant que la ligne forgée n'est pas validée, l'écriture du serveur, qui la touche sous verrou, l'attend.
        try:
            early = player.read_armory(cmd, timeout=FORGE_HOLD_S)[0]
        except TimeoutError:
            early = None
        forge.commit()
        return early, early if early is not None else player.read_armory(cmd)[0]
    finally:
        forge.rollback()
        forge.close()


def cmd_lot19(_args=None):
    """L'étoile et la copie d'un set (lot 19 a) : l'étoile suit la pièce entre le sac et l'armurerie, FAVORITE la pose
    sur une pièce rangée ou au sac et refuse une pièce sortie ailleurs, et SET_COPY recopie un set sans créer de ligne."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    check = Check()

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    b = None

    def deposit(prefix):
        place = bag_place(a, prefix)[0]
        time.sleep(PACE_S)
        return a.armory_cmd(CMD_DEPOSIT, (place if place is not None else 9000) + 2)[0]

    def withdraw(player, piece_no):
        time.sleep(PACE_S)
        return player.armory_cmd(CMD_WITHDRAW, piece_no)[0]

    def star(piece_no, arg):
        time.sleep(PACE_S)
        return a.set_cmd(CMD_FAVORITE, arg, struct.pack("<I", piece_no))

    def set_gesture(cmd, arg, tail=b""):
        time.sleep(SET_PACE_S)
        return a.set_cmd(cmd, arg, tail)

    def place_in(set_no, slot, piece_no):
        time.sleep(PACE_S)
        return a.set_cmd(CMD_SET_PLACE, set_no | slot << 16, struct.pack("<I", piece_no))

    def stars_of(v):
        return [e["favorite"] for e in v["pieces"]]

    def favorite_lines(after_id):
        return [(line["piece_no"], line["amount"], line["detail"]) for line in log_rows(cur, after_id, USER_SHARED) if line["name"] == "FAVORITE"]

    try:
        mark = log_last_id(cur)
        v, _start, _entries, end, _frames = a.open_armory()
        check(v["result"] == "OK" and end == 0, "ouvrir : OK, une armurerie vide", (v["result"], end))

        print("\n— Un favori rangé à la main garde son étoile —")
        sword_place = bag_place(a, LOT19_SWORD)[0]
        check(sword_place is not None and starred(bag_state(a), sword_place), "l'épée du sac est favorite", sword_place)
        v = deposit(LOT19_SWORD)
        sword = v["piece_no"]
        check(v["result"] == "OK" and stars_of(v) == [1], "la ranger : OK, sa différence porte l'étoile (PlaceETCTab)", v)
        check(favorite_column(cur, sword) == 1 and bag_place(a, LOT19_SWORD)[0] is None,
              "sa ligne : `favorite` = 1 ; le sac ne l'a plus", favorite_column(cur, sword))

        print("\n— Le retrait la rend favorite au sac —")
        v = withdraw(a, sword)
        sword_place = bag_place(a, LOT19_SWORD)[0]
        check(v["result"] == "OK" and pickup_stars(v) == [1], "la reprendre : OK, l'accusé d'ajout au sac dit « favorite »",
              (v["result"], pickup_stars(v)))
        check(sword_place is not None and starred(bag_state(a), sword_place) and v["gone"] == [sword],
              "l'épée est au sac, favorite ; hors de tout set, sa ligne part", v["gone"])
        v = deposit(LOT19_SWORD)
        sword = v["piece_no"]
        check(v["result"] == "OK" and stars_of(v) == [1] and favorite_column(cur, sword) == 1,
              "la ranger de nouveau : l'étoile a fait l'aller-retour", v)

        print("\n— FAVORITE sur une pièce rangée : sa ligne change —")
        v = deposit(LOT19_HOOD)
        hood = v["piece_no"]
        check(v["result"] == "OK" and stars_of(v) == [0] and favorite_column(cur, hood) == 0, "une capuche ordinaire rangée : sans étoile", v)
        v = star(hood, 1)
        check(v["result"] == "OK" and v["count"] == 1 and v["piece_no"] == hood
              and [(e["piece_no"], e["where"], e["favorite"]) for e in v["pieces"]] == [(hood, WHERE_STORED, 1)] and inventory_tabs(v) == [],
              "l'étoiler : OK, un 0x0F7E étoilé, aucun 0x0908", v)
        check(favorite_column(cur, hood) == 1, "sa ligne : `favorite` = 1", favorite_column(cur, hood))
        v = star(hood, 1)
        check(v["result"] == "OK" and v["count"] == 0 and v["pieces"] == [], "l'étoiler encore : OK, sans différence", v)
        v = star(sword, 0)
        check(v["result"] == "OK" and v["count"] == 1 and stars_of(v) == [0] and favorite_column(cur, sword) == 0,
              "ôter l'étoile de l'épée rangée : OK, sa ligne passe à 0", (v, favorite_column(cur, sword)))
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        time.sleep(LOOKS_PACE_S)
        v, _start, entries, _end, _frames = a.open_armory()
        stars = {e["piece_no"]: e["favorite"] for e in entries}
        check(v["result"] == "OK" and stars == {sword: 0, hood: 1}, "à la réouverture, la liste dit les deux étoiles", stars)
        check(favorite_lines(mark) == [(hood, 1, 0), (sword, 0, 0)],
              "le journal : une ligne FAVORITE par étoile changée, aucune pour l'étoile déjà là", favorite_lines(mark))

        print("\n— La ligne changée entre la lecture et l'écriture : CHANGED_UNDER, l'étoile n'est pas écrite —")
        sword_uid = row_of(cur, sword)[3]
        mark = log_last_id(cur)
        time.sleep(PACE_S)
        early, v = under_forge(a, CMD_FAVORITE, 1, struct.pack("<I", sword),
                               "UPDATE `armory_piece` SET `unique_id` = %s WHERE `user_id` = %s AND `piece_no` = %s",
                               (LOT19_SWAPPED_UID, USER_SHARED, sword))
        check(early is None, "tant que l'exemplaire changé n'est pas validé, aucun verdict : l'écriture de l'étoile l'attend", early)
        check(v["result"] == "FAIL" and v["piece_no"] == sword and v["pieces"] == [] and inventory_tabs(v) == [],
              "étoiler l'épée, son exemplaire changé sous la commande : FAIL, aucune différence", v)
        lines = [(line["name"], line["piece_no"], line["detail"]) for line in log_rows(cur, mark, USER_SHARED)]
        check(lines == [("CHANGED_UNDER", sword, LOG["FAVORITE"])] and favorite_column(cur, sword) == 0,
              "le journal : CHANGED_UNDER, FAVORITE dans `detail`, aucune ligne FAVORITE ; la ligne n'a pas pris l'étoile",
              (lines, favorite_column(cur, sword)))
        cur.execute("UPDATE `armory_piece` SET `unique_id` = %s WHERE `user_id` = %s AND `piece_no` = %s", (sword_uid, USER_SHARED, sword))
        check(row_of(cur, sword)[3] == sword_uid, "l'épée retrouve son exemplaire", row_of(cur, sword))

        print("\n— Une pièce reprise hors de tout set n'a plus de numéro —")
        v = withdraw(a, hood)
        hood_place = bag_place(a, LOT19_HOOD)[0]
        check(v["result"] == "OK" and hood_place is not None and starred(bag_state(a), hood_place),
              "reprendre la capuche étoilée : elle arrive favorite au sac", v["result"])
        v = star(hood, 0)
        check(v["result"] == "NO_PIECE" and v["pieces"] == [] and starred(bag_state(a), hood_place),
              "FAVORITE sur son ancien numéro : NO_PIECE, le sac n'a pas bougé", v)

        print("\n— FAVORITE sur une pièce sortie, au sac : c'est l'objet du sac qui change —")
        v = set_gesture(CMD_SET_CREATE, KIND_GENERAL, set_name("Favoris"))
        favorites_set = v["piece_no"]
        check(v["result"] == "OK" and favorites_set != 0, "un set « Favoris », fait pour aucun job", v)
        v = place_in(favorites_set, SLOT_WEAPON, sword)
        check(v["result"] == "OK" and v["sets"] and v["sets"][0]["pieces"][SLOT_WEAPON] == sword, "l'épée y tient la place de l'arme", v)
        v = withdraw(a, sword)
        sword_place = bag_place(a, LOT19_SWORD)[0]
        check(v["result"] == "OK" and v["gone"] == [] and sword_place is not None and not starred(bag_state(a), sword_place),
              "la reprendre : citée par le set, sa ligne reste ; au sac, sans étoile", v)
        mark = log_last_id(cur)
        v = star(sword, 1)
        on_me = [(e["where"], e["index"], e["favorite"]) for e in v["pieces"]]
        order = [opcode for opcode in v["trace"] if opcode in (ZC_INVENTORY_TAB, ZC_ARMORY_PIECE)]
        check(v["result"] == "OK" and v["count"] == 1 and inventory_tabs(v) == [(sword_place, 1)]
              and on_me == [(WHERE_ON_ME, sword_place + 2, 1)] and order == [ZC_INVENTORY_TAB, ZC_ARMORY_PIECE],
              "l'étoiler : OK, un 0x0908 (son octet à 0 : étoilé) PUIS un 0x0F7E « au sac », étoilé", (inventory_tabs(v), on_me, order))
        check(starred(bag_state(a), sword_place) and favorite_column(cur, sword) == 0,
              "le sac porte l'étoile ; la ligne de la pièce sortie n'est pas écrite", favorite_column(cur, sword))
        check(favorite_lines(mark) == [(sword, 1, 1)], "le journal : FAVORITE, `detail` 1, la pièce au sac", favorite_lines(mark))
        v = star(sword, 0)
        check(v["result"] == "OK" and inventory_tabs(v) == [(sword_place, 0)] and not starred(bag_state(a), sword_place),
              "ôter l'étoile : un 0x0908 (son octet à 1), le sac ne l'a plus", inventory_tabs(v))
        v = star(sword, 1)
        check(v["result"] == "OK" and starred(bag_state(a), sword_place), "l'étoiler de nouveau", v["result"])
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_DEPOSIT_PIECE, sword)[0]
        check(v["result"] == "OK" and stars_of(v) == [1] and favorite_column(cur, sword) == 1,
              "la rendre à sa ligne : la ligne prend l'étoile que le sac lui avait donnée", (v, favorite_column(cur, sword)))

        print("\n— Une pièce sortie ailleurs : PIECE_AWAY, et l'étoile qu'elle avait en sortant —")
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        b = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
        v = b.open_armory()[0]
        check(v["result"] == "OK", "ArmTestB, du même compte Moonlight, ouvre l'armurerie", v["result"])
        v = withdraw(b, sword)
        b_place = bag_place(b, LOT19_SWORD)[0]
        check(v["result"] == "OK" and pickup_stars(v) == [1] and b_place is not None and starred(bag_state(b), b_place),
              "ArmTestB reprend l'épée : elle arrive favorite dans SON sac", (v["result"], pickup_stars(v)))
        b.send_armory(CMD_CLOSE)
        b.drain(0.5)
        time.sleep(LOOKS_PACE_S)
        v, _start, entries, _end, _frames = a.open_armory()
        away = next((e for e in entries if e["piece_no"] == sword), None)
        check(v["result"] == "OK" and away is not None and away["where"] == WHERE_AWAY and away["favorite"] == 1,
              "ArmTestA rouvre : l'épée est ailleurs, avec l'étoile qu'elle avait en sortant", away)
        v = star(sword, 0)
        check(v["result"] == "PIECE_AWAY" and v["pieces"] == [] and inventory_tabs(v) == [] and favorite_column(cur, sword) == 1,
              "FAVORITE sur elle : PIECE_AWAY, sa ligne n'est pas écrite", (v, favorite_column(cur, sword)))

        print("\n— « Ranger le non porté » laisse le favori au sac —")
        time.sleep(1.1)
        v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
        hood_place = bag_place(a, LOT19_HOOD)[0]
        check(v["result"] == "OK" and 2501 not in [e["nameid"] for e in v["pieces"]] and hood_place is not None and starred(bag_state(a), hood_place),
              "le lot range ce qu'il accepte, et pas la capuche favorite", v)

        print("\n— Un favori rangé à la main, puis porté avec son set : il sort étoilé —")
        v = deposit(LOT19_HOOD)
        hood = v["piece_no"]
        check(v["result"] == "OK" and stars_of(v) == [1], "ranger la capuche favorite à la main : elle entre, étoilée", v)
        v = place_in(favorites_set, SLOT_GARMENT, hood)
        check(v["result"] == "OK", "elle tient la place de la cape du set", v)
        v = set_gesture(CMD_SET_WEAR, favorites_set)
        hood_place, hood_worn = bag_place(a, LOT19_HOOD)
        check(v["result"] == "OK" and v["remaining"] == 1 and hood_place is not None and hood_worn != 0 and starred(bag_state(a), hood_place),
              "porter le set : la capuche sort, portée, toujours favorite ; l'épée, ailleurs, est laissée", (v, hood_worn))

        print("\n— Les refus de FAVORITE —")
        v = star(LOT19_UNKNOWN_PIECE, 1)
        check(v["result"] == "NO_PIECE" and v["piece_no"] == LOT19_UNKNOWN_PIECE, "un numéro inconnu : NO_PIECE, et le verdict le rend", v)
        v = star(hood, 2)
        check(v["result"] == "FAIL" and v["piece_no"] == hood and v["pieces"] == [] and inventory_tabs(v) == [],
              "`arg` 2 : FAIL, le verdict rend la pièce, rien ne change", v)
        # Le client rattache le verdict d'une étoile à sa pièce : refusée pour la cadence, elle doit la porter aussi.
        time.sleep(BURST_REST_S)
        burst = [LOT19_UNKNOWN_PIECE - i for i in range(LOT19_STAR_BURST)]
        for piece_no in burst:
            body = struct.pack("<BII", CMD_FAVORITE, 1, piece_no)
            a.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)
        got = []
        deadline = time.monotonic() + BURST_LISTEN_S
        while time.monotonic() < deadline:
            packet = a.wire.packet(0.3)
            if packet is None:
                continue
            a.note(packet)
            if packet[0] == ZC_ARMORY_VERDICT and packet[1][4] == CMD_FAVORITE:
                got.append((RESULTS[packet[1][5]], struct.unpack_from("<I", packet[1], 10)[0]))
        check(got == [("NO_PIECE", no) for no in burst[:-1]] + [("TOO_FAST", burst[-1])],
              "%d étoiles d'affilée : six jugées, la septième TOO_FAST, et chaque verdict rend sa pièce" % LOT19_STAR_BURST, got)
        time.sleep(PACE_S)
        a.send_armory(CMD_FAVORITE, 1)
        v = a.read_armory(CMD_FAVORITE)[0]
        check(v["result"] == "FAIL", "une trame sans numéro de pièce : FAIL", v)

        print("\n— Copier un set : les mêmes places, le même genre, le même job —")
        v = set_gesture(CMD_SET_CREATE, KIND_GENERAL | SET_CREATE_FROM_WORN, set_name("Photo"))
        photo = v["piece_no"]
        sets = set_rows(cur)
        check(v["result"] == "OK" and photo in sets and sets[photo]["job"] == JOB_NOVICE and len(sets[photo]["slots"]) >= 2,
              "photographier ce que porte ArmTestA : un set fait pour le novice, au moins deux places", sets.get(photo))
        rows_before = count_rows(cur)
        mark = log_last_id(cur)
        v = set_gesture(CMD_SET_COPY, photo, set_name("Photo"))
        copy_no = v["piece_no"]
        sets = set_rows(cur)
        source, copied = sets.get(photo, {}), sets.get(copy_no, {})
        sent = v["sets"][0] if v["sets"] else {}
        check(v["result"] == "OK" and copy_no not in (0, photo) and v["count"] == len(source.get("slots", {})) and v["remaining"] == 0,
              "copier « Photo » sous le même nom : OK, deux sets du même nom sont permis, le verdict compte les places", v)
        check(copied.get("slots") == source.get("slots") and copied.get("order") == copy_no
              and (copied.get("kind"), copied.get("job"), copied.get("name")) == (source.get("kind"), source.get("job"), source.get("name")),
              "la copie en base : mêmes places, même genre, même job, en fin de grille", (source, copied))
        check(sent.get("set_no") == copy_no and sent.get("pieces") == [source.get("slots", {}).get(s, 0) for s in range(SET_SLOTS)]
              and (sent.get("kind"), sent.get("job"), sent.get("order")) == (source.get("kind"), source.get("job"), copy_no)
              and v["set_sizes"] == [SET_SIZE + 4], "un 0x0F82 dit la copie telle qu'elle est écrite", sent)
        check(count_rows(cur) == rows_before and v["pieces"] == [] and v["gone"] == [],
              "aucune ligne de pièce n'est née ni partie", (rows_before, count_rows(cur)))
        lines = [(line["name"], line["set_no"], line["detail"], line["amount"]) for line in log_rows(cur, mark, USER_SHARED)]
        check(lines == [("SET_COPY", copy_no, photo, v["count"])], "le journal : SET_COPY, la source dans `detail`, les places dans `amount`", lines)

        v = set_gesture(CMD_SET_COPY, favorites_set, set_name("Favoris (copie)"))
        sets = set_rows(cur)
        copied = sets.get(v["piece_no"], {})
        check(v["result"] == "OK" and copied.get("slots") == sets.get(favorites_set, {}).get("slots")
              and copied.get("slots", {}).get(SLOT_WEAPON) == sword and copied.get("job") == NO_JOB,
              "copier « Favoris » : la place de l'épée, sortie chez ArmTestB, se recopie telle quelle", (sets.get(favorites_set), copied))
        check(piece_states(cur).get(sword, (None,))[0] == 1 and count_rows(cur) == rows_before,
              "l'épée reste sortie, et aucune ligne n'est née", piece_states(cur).get(sword))

        print("\n— Les refus de SET_COPY —")
        before = set_rows(cur)
        v = set_gesture(CMD_SET_COPY, LOT19_UNKNOWN_SET, set_name("Rien"))
        check(v["result"] == "NO_SET" and v["piece_no"] == 0 and v["sets"] == [], "un set inconnu : NO_SET", v)
        v = set_gesture(CMD_SET_COPY, photo | 1 << 16, set_name("Rien"))
        check(v["result"] == "NO_SET" and v["sets"] == [], "un numéro au-delà de 16 bits : NO_SET", v)
        v = set_gesture(CMD_SET_COPY, photo, set_name("   "))
        check(v["result"] == "BAD_NAME" and v["sets"] == [], "un nom blanc : BAD_NAME", v)
        time.sleep(SET_PACE_S)
        a.send_armory(CMD_SET_COPY, photo)
        v = a.read_armory(CMD_SET_COPY)[0]
        check(v["result"] == "FAIL" and v["sets"] == [], "une trame sans nom : FAIL", v)
        a.command("@setbattleflag armory_max_sets %d" % len(before))
        v = set_gesture(CMD_SET_COPY, photo, set_name("Une de trop"))
        check(v["result"] == "SETS_FULL" and v["piece_no"] == 0 and v["sets"] == [], "au plafond des sets : SETS_FULL", v)

        # Une place reste au compte que la copie lit d'abord ; un set né sous elle la prend avant son écriture.
        a.command("@setbattleflag armory_max_sets %d" % (len(before) + 1))
        time.sleep(SET_PACE_S)
        early, v = under_forge(a, CMD_SET_COPY, photo, set_name("Une de trop"),
                               "INSERT INTO `armory_set` (`user_id`, `set_no`, `name`) VALUES (%s, %s, 'Forge')",
                               (USER_SHARED, LOT19_FORGED_SET))
        check(early is None, "un set posé sans être validé : la copie, qui compte les sets sous verrou, l'attend", early)
        check(v["result"] == "SETS_FULL" and v["piece_no"] == 0 and v["sets"] == [],
              "la garde de l'écriture juge de nouveau : SETS_FULL, la dernière place prise sous la copie", v)
        check(sorted(set_rows(cur)) == sorted(list(before) + [LOT19_FORGED_SET]),
              "en base, le seul set posé : la copie n'a rien laissé", sorted(set_rows(cur)))
        cur.execute("DELETE FROM `armory_set` WHERE `user_id` = %s AND `set_no` = %s", (USER_SHARED, LOT19_FORGED_SET))
        check(set_rows(cur) == before, "aucun refus n'a laissé de set", sorted(set_rows(cur)))

        print("\n— Sans l'armurerie, pas d'étoile —")
        hood_place = bag_place(a, LOT19_HOOD)[0]
        v = star(hood, 0)
        check(v["result"] == "OK" and v["count"] == 1 and inventory_tabs(v) == [(hood_place, 0)],
              "ôter l'étoile de la capuche portée, armurerie ouverte : OK, un 0x0908", v)
        v = star(hood, 1)
        check(v["result"] == "OK" and v["count"] == 1 and inventory_tabs(v) == [(hood_place, 1)] and starred(bag_state(a), hood_place),
              "la lui rendre par FAVORITE : OK, un 0x0908", v)
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        v = star(hood, 0)
        check(v["result"] == "NOT_OPEN" and v["pieces"] == [] and inventory_tabs(v) == [] and starred(bag_state(a), hood_place),
              "FAVORITE armurerie fermée : NOT_OPEN, la capuche garde son étoile", v)

        # Le sac de `prepare` la tenait sans étoile : la ligne `inventory` ne la porte que si la sauvegarde l'a écrite.
        print("\n— L'étoile posée au sac suit dans `inventory` quand le sac est sauvegardé —")
        hood_uid = re.search(r" u(\d+)$", bag_state(a).get(hood_place, ("",))[0])
        hood_uid = int(hood_uid.group(1)) if hood_uid else None
        a.command("@setbattleflag armory_max_sets %d" % DEFAULT_MAX_SETS)
        # La déconnexion sauvegarde le sac (CSAVE_INVENTORY) ; @save ne sauvegarde que le personnage.
        a.cut()
        a = None
        saved = saved_star(cur, hood_uid, 1) if hood_uid else None
        check(saved == 1, "ArmTestA déconnecté : la ligne `inventory` de la capuche porte l'étoile", (hood_uid, saved))
    finally:
        if a is not None:
            a.command("@setbattleflag armory_max_sets %d" % DEFAULT_MAX_SETS)
        if b is not None:
            b.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


# ── Lot 21 a : l'organisation de l'armurerie ────────────────────────────────

ZC_ARMORY_SET_STYLE, ZC_ARMORY_LOG = 0x0F86, 0x0F87
ARMORY_LENGTHS.update({ZC_ARMORY_SET_STYLE: -1, ZC_ARMORY_LOG: -1})
RULE_ARMORY_ORGANIZE = 40
CMD_WITHDRAW_MANY, CMD_DEPOSIT_MANY, CMD_SET_STYLE, CMD_SET_MOVE, CMD_LOG = range(17, 22)
RESULTS.append("SET_LOCKED")
RESULTS.append("NO_UNIQUE_ID")  # lot 26 : une pièce sans identifiant n'entre pas
LOG.update(DEPOSIT_MANY=50, WITHDRAW_MANY=51, SET_STYLE=52, SET_MOVE=53)
LOG_NAMES.update({50: "DEPOSIT_MANY", 51: "WITHDRAW_MANY", 52: "SET_STYLE", 53: "SET_MOVE"})
FEATURE_SET_STYLE = 0x01  # MOONLIGHT_ARMORY_FEATURE_SET_STYLE : le client lit le 0x0F86
STYLE_LOCKED = 0x01  # MOONLIGHT_ARMORY_SET_STYLE_LOCKED
MANY_MAX = 16  # MOONLIGHT_ARMORY_MANY_MAX
ZC_TAKEOFF_ACK = 0x099A  # ZC_REQ_TAKEOFF_EQUIP_ACK : une pièce quitte le personnage
ZC_DELETE_ITEM = 0x07FA  # une pièce quitte le sac
LOT21_EMPTY_PLACE = 199  # la dernière place du sac de base (INVENTORY_BASE_SIZE 200) : le personnage d'essai n'y a rien
LOG_PAGE = 50  # MOONLIGHT_ARMORY_LOG_PAGE
# Une ligne du 0x0F87 : cursor, time, action, cause, piece_no, set_no, slot, detail, amount, amount_left, nameid,
# refine, enchantgrade, quatre cartes, cinq options (id, valeur, paramètre), char_name, set_name, set_name_was.
LOG_LINE = struct.Struct("<QIBBIHBiHHIBB4I" + "hhB" * 5 + "24s24s24s")
assert LOG_LINE.size == 148
# Les actions que le joueur lit (ARMORY_LOG_PLAYER_ACTIONS), et celles du staff qu'il lit sans leur auteur.
PLAYER_ACTIONS = (1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 50, 51, 52, 53, 40, 41, 42, 22, 23, 25)
STAFF_MOVES = (22, 23, 25)
LOT21_KNIFE = "1201 +5 "  # les quatre dagues identiques que le scénario glisse au sac d'ArmTestA
LOT21_KNIVES = 4
LOT21_KNIFE_UID = UID_BASE + 0x2100
LOT21_STAFF = "Zq#Staff#qZ"  # l'auteur des lignes du staff posées à la main
LOT21_SETTLED = 9621  # la ligne en transit que le staff tranche vers le sac
LOT21_FORGED = 9622  # une ligne « rangée » forgée à l'identifiant de la dague portée
LOT21_COLLIDING_UID = UID_BASE + 0x2180  # la ligne forgée au prochain numéro de pièce
# Le `piece_no` du verdict de WITHDRAW_MANY et DEPOSIT_MANY (packets_struct.hpp) : le premier refus, puis l'arrêt.
MANY_STOP_SHIFT, MANY_STOP_RESULT_SHIFT = 16, 24
LOT21_COLOR, LOT21_OTHER_COLOR = 7, 3
UPGRADE_SET_STYLE = REPO / "sql-files/upgrade_armory_set_style.sql"


def many_tail(entries):
    return b"".join(struct.pack("<I", entry & MASK32) for entry in entries)


def many_stop(v):
    """Le verdict d'un geste groupé : (rang du premier refus, rang de l'arrêt, raison de l'arrêt)."""
    no = v["piece_no"]
    stop = no >> MANY_STOP_RESULT_SHIFT
    return (no & SET_NO_MASK, (no >> MANY_STOP_SHIFT) & BYTE_MASK, RESULTS[stop] if stop < len(RESULTS) else "?%d" % stop)


def forge_next_piece(cur):
    """Une ligne « rangée » au numéro que l'armurerie tirera ensuite : le prochain dépôt d'une pièce NEUVE échoue en
    base (FAIL), ce qui arrête un lot. Rend ce numéro."""
    cur.execute("SELECT `last_piece_no` FROM `armory_account` WHERE `user_id` = %s", (USER_SHARED,))
    row = cur.fetchone()
    piece_no = (row[0] if row else 0) + 1
    cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`,"
                " `stored_by_account`, `stored_by_char`, `holder_account`, `holder_char`) VALUES (%s, %s, 0, 1201, 1, 0, %s, 0, 0, 0, 0)",
                (USER_SHARED, piece_no, LOT21_COLLIDING_UID))
    return piece_no


def styles_of(v):
    """Les 0x0F86 reçus avant le verdict : une liste de [(set_no, color, flags)] par trame."""
    frames = []
    for opcode, data in v["frames"]:
        if opcode == ZC_ARMORY_SET_STYLE:
            count = struct.unpack_from("<H", data, 4)[0]
            frames.append([struct.unpack_from("<HBB", data, 6 + 4 * i) for i in range(count)])
    return frames


def log_lines_of(v):
    """Les lignes des 0x0F87 reçus avant le verdict, en dictionnaires."""
    lines = []
    for opcode, data in v["frames"]:
        if opcode != ZC_ARMORY_LOG:
            continue
        count = struct.unpack_from("<H", data, 4)[0]
        for i in range(count):
            f = LOG_LINE.unpack_from(data, 6 + LOG_LINE.size * i)
            lines.append(dict(cursor=f[0], time=f[1], action=f[2], cause=f[3], piece_no=f[4], set_no=f[5], slot=f[6],
                              detail=f[7], amount=f[8], amount_left=f[9], nameid=f[10], refine=f[11], grade=f[12],
                              cards=tuple(f[13:17]), options=[tuple(f[17 + 3 * k:20 + 3 * k]) for k in range(5)],
                              char_name=f[32].rstrip(b"\0").decode("latin-1"), set_name=f[33].rstrip(b"\0"),
                              set_name_was=f[34].rstrip(b"\0")))
    return lines


def set_attrs(cur, user_id=USER_SHARED):
    """{set_no: (color, locked, sort_order, name)} en base."""
    cur.execute("SELECT `set_no`, `color`, `locked`, `sort_order`, `name` FROM `armory_set` WHERE `user_id` = %s", (user_id,))
    return {r[0]: (r[1], r[2], r[3], bytes(r[4])) for r in cur.fetchall()}


def player_log(cur, limit, before=0):
    """Ce que LOG doit rendre, lu en base : [(id, action, piece_no, nameid, auteur)], du plus récent au plus ancien.
    Un geste du staff, et toute ligne qu'il cause, se lit sans auteur."""
    cur.execute("SELECT `id`, `action`, `piece_no`, `nameid`, `char_name`, `cause` FROM `armory_log` WHERE `user_id` = %%s%s"
                " AND `action` IN %%s ORDER BY `id` DESC LIMIT %d" % (" AND `id` < %s" % int(before) if before else "", limit),
                (USER_SHARED, list(PLAYER_ACTIONS)))
    return [(r[0], r[1], r[2], r[3], "" if r[1] in STAFF_MOVES or r[5] in STAFF_MOVES else r[4]) for r in cur.fetchall()]


def sets_then_styles(v):
    """Chaque 0x0F82 du geste est-il suivi aussitôt d'un 0x0F86 qui porte ce set ?"""
    frames = v["frames"]
    for i, (opcode, data) in enumerate(frames):
        if opcode == ZC_ARMORY_SET:
            nxt = frames[i + 1] if i + 1 < len(frames) else (None, b"")
            if nxt[0] != ZC_ARMORY_SET_STYLE or struct.unpack_from("<H", nxt[1], 6)[0] != struct.unpack_from("<H", data, 4)[0]:
                return False
    return True


def cmd_lot21(_args=None):
    """L'organisation de l'armurerie (lot 21 a) : prendre et ranger plusieurs pièces d'une commande, la marque, le
    verrou et l'ordre des sets, et le journal que le joueur lit."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    check = Check()

    # Quatre dagues identiques au sac d'ArmTestA, hors ligne : le groupe que le client montre « x4 ».
    _accounts, chars = test_ids(cur)
    char_a = chars[_accounts[ACCOUNTS[0][0]]]
    cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `unique_id` BETWEEN %s AND %s",
                (char_a, LOT21_KNIFE_UID, LOT21_KNIFE_UID + LOT21_KNIVES - 1))
    for i in range(LOT21_KNIVES):
        cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `refine`, `identify`, `unique_id`) VALUES (%s, 1201, 1, 5, 1, %s)",
                    (char_a, LOT21_KNIFE_UID + i))

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    request = [0x2100]

    def next_request():
        request[0] += 1
        return request[0]

    def many(cmd, entries, raw=None):
        time.sleep(SET_PACE_S)
        arg = next_request()
        v = a.set_cmd(cmd, arg, many_tail(entries) if raw is None else raw)
        v["asked"] = arg
        return v

    def style(set_no, color, flags):
        time.sleep(PACE_S)
        return a.set_cmd(CMD_SET_STYLE, set_no | color << 16 | flags << 24)

    def move(set_no, before_no):
        time.sleep(PACE_S)
        return a.set_cmd(CMD_SET_MOVE, set_no | before_no << 16)

    def set_gesture(cmd, arg, tail=b""):
        time.sleep(SET_PACE_S)
        return a.set_cmd(cmd, arg, tail)

    def paced(cmd, arg, tail=b""):
        time.sleep(PACE_S)
        return a.set_cmd(cmd, arg, tail)

    def place_in(set_no, slot, piece_no):
        return paced(CMD_SET_PLACE, set_no | slot << 16, struct.pack("<I", piece_no))

    def log_page(limit, before=0):
        time.sleep(SET_PACE_S)
        return a.set_cmd(CMD_LOG, limit, struct.pack("<Q", before))

    def open_with(features):
        time.sleep(LOOKS_PACE_S)
        tail = b"" if features is None else struct.pack("<I", features)
        return a.set_cmd(CMD_OPEN, next_request(), tail)

    def close():
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)

    def places(prefix):
        return sorted(p for p, s in bag_state(a).items() if s[0].startswith(prefix))

    try:
        check(a.rules.get(RULE_ARMORY_ORGANIZE) == 1, "le serveur annonce l'organisation (règle 40 = 1)", a.rules.get(RULE_ARMORY_ORGANIZE))
        v = open_with(FEATURE_SET_STYLE)
        trace = [o for o, _ in v["frames"]]
        check(v["result"] == "OK" and v["arg"] == request[0] and styles_of(v) == [[]]
              and ZC_ARMORY_SET_LIST in trace and trace.index(ZC_ARMORY_SET_LIST) < trace.index(ZC_ARMORY_SET_STYLE),
              "OPEN de 13 octets, le bit posé : la liste des sets, puis un 0x0F86 vide, puis le verdict", (v["result"], trace))

        print("\n— Ranger plusieurs pièces d'une commande —")
        knives = places(LOT21_KNIFE)
        rental = bag_place(a, "2101 ")[0]
        sword_place = bag_place(a, "1101 +7 ")[0]
        check(len(knives) == LOT21_KNIVES and rental is not None and sword_place is not None,
              "au sac : quatre dagues +5, la location, l'épée favorite", (knives, rental, sword_place))
        mark = log_last_id(cur)
        listed = [knives[0], knives[1], rental, knives[2], knives[3], sword_place]
        v = many(CMD_DEPOSIT_MANY, [p + 2 for p in listed])
        stored = [e["piece_no"] for e in v["pieces"]]
        check(v["result"] == "RENTAL" and v["arg"] == v["asked"] and v["piece_no"] == 3 and v["count"] == 5 and v["remaining"] == 1,
              "six places, la troisième une location : RENTAL en 3e, 5 rangées, 1 non faite, le numéro de requête rendu", v)
        check([e["nameid"] for e in v["pieces"]] == [1201] * 4 + [1101] and all(e["where"] == WHERE_STORED for e in v["pieces"])
              and [e["favorite"] for e in v["pieces"]] == [0, 0, 0, 0, 1] and len(set(stored)) == 5,
              "cinq 0x0F7E, dans l'ordre de la liste ; l'épée rangée avec son étoile", v["pieces"])
        check(places(LOT21_KNIFE) == [] and bag_place(a, "1101 +7 ")[0] is None and bag_place(a, "2101 ")[0] == rental,
              "le sac n'a plus ni les dagues ni l'épée ; la location y reste", bag_state(a))
        states = piece_states(cur)
        check(all(states.get(n, (None,))[0] == 0 for n in stored), "en base, cinq lignes rangées", states)
        lines = log_rows(cur, mark, USER_SHARED)
        check([(l["name"], l["cause"], l["amount"], l["amount_left"]) for l in lines]
              == [("DEPOSIT_MANY", 0, 5, 1)] + [("DEPOSIT", 50, 0, 0)] * 5,
              "le journal : l'en-tête DEPOSIT_MANY (5 faites, 1 non), puis cinq DEPOSIT qui le nomment", lines)
        if len(stored) != 5:
            # La suite du scénario se règle sur ces cinq pièces : sans elles, elle ne prouverait plus rien.
            print("\nARRÊT : le lot n'a pas rangé ses cinq pièces, la suite du scénario est sans objet.")
            print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
            return 1
        knife_nos, sword_no = stored[:4], stored[4]

        worn = bag_place(a, "1201 +3 ")
        hood_place = bag_place(a, "2501 +1 ")[0]
        check(worn[1] != 0 and hood_place is not None, "la dague +3 est portée, la capuche au sac", worn)
        a.command("@kill")
        v = many(CMD_DEPOSIT_MANY, [LOT21_EMPTY_PLACE + 2, 1, worn[0] + 2])
        check(v["result"] == "ITEM_GONE" and v["piece_no"] == 1 and v["count"] == 0 and v["remaining"] == 3
              and bag_place(a, "1201 +3 ")[1] == worn[1] and ZC_TAKEOFF_ACK not in v["trace"],
              "mort : une place vide, une place hors du sac, la dague portée retenue — ITEM_GONE en 1er, rien n'est fait, "
              "la dague reste portée", v)
        a.command("@alive")
        a.drain(1.0)

        # Une ligne « rangée » à l'identifiant de la dague : la pièce portée est un doublon.
        worn_uid = int(re.search(r" u(\d+)", bag_state(a)[worn[0]][0]).group(1))
        cur.execute("INSERT INTO `armory_piece` (`user_id`, `piece_no`, `state`, `nameid`, `identify`, `refine`, `unique_id`,"
                    " `stored_by_account`, `stored_by_char`, `holder_account`, `holder_char`) VALUES (%s, %s, 0, 1201, 1, 3, %s, 0, 0, 0, 0)",
                    (USER_SHARED, LOT21_FORGED, worn_uid))
        mark = log_last_id(cur)
        v = many(CMD_DEPOSIT_MANY, [worn[0] + 2])
        lines = log_rows(cur, mark, USER_SHARED)
        check(v["result"] == "DUPLICATE" and v["piece_no"] == 1 and v["count"] == 0 and bag_place(a, "1201 +3 ")[1] == worn[1]
              and ZC_TAKEOFF_ACK not in v["trace"],
              "la dague portée, doublon d'une ligne rangée : DUPLICATE, elle reste portée", v)
        check([(l["name"], l["cause"]) for l in lines] == [("DUPLICATE_DEPOSIT", LOG["DEPOSIT_MANY"])],
              "l'anomalie d'une pièce portée a le lot pour cause", [(l["name"], l["cause"]) for l in lines])
        cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, LOT21_FORGED))

        v = many(CMD_DEPOSIT_MANY, [hood_place + 2, worn[0] + 2, worn[0] + 2])
        trace = v["trace"]
        check(v["result"] == "ITEM_GONE" and v["piece_no"] == 3 and v["count"] == 2 and v["remaining"] == 1
              and bag_place(a, "1201 +3 ")[0] is None and bag_place(a, "2501 +1 ")[0] is None,
              "la capuche puis la dague PORTÉE, citée deux fois : 2 rangées, ITEM_GONE en 3e", v)
        check(trace.count(ZC_TAKEOFF_ACK) == 1, "la dague citée deux fois ne se retire qu'une fois : un seul accusé de retrait",
              ["%04x" % o for o in trace])
        check(ZC_TAKEOFF_ACK in trace and ZC_DELETE_ITEM in trace and trace.index(ZC_TAKEOFF_ACK) < trace.index(ZC_DELETE_ITEM),
              "la dague quitte le personnage avant que la capuche quitte le sac : aucun script de retrait entre deux dépôts",
              ["%04x" % o for o in trace])
        hood_no, worn_no = v["pieces"][0]["piece_no"], v["pieces"][1]["piece_no"]

        print("\n— Les trames mal formées —")
        before = piece_states(cur)
        for label, raw in (("une liste vide", b""), ("dix-sept entrées", many_tail(knife_nos * 5)[:4 * (MANY_MAX + 1)]),
                           ("une entrée tronquée", many_tail(knife_nos[:1]) + b"\x01\x02")):
            v = many(CMD_WITHDRAW_MANY, [], raw=raw)
            check(v["result"] == "FAIL" and v["piece_no"] == 0 and v["count"] == 0 and v["pieces"] == [] and v["gone"] == [],
                  "WITHDRAW_MANY, %s : FAIL, la liste n'est pas lue (piece_no 0)" % label, v)
        check(piece_states(cur) == before, "rien n'a bougé", "")

        close()
        v = many(CMD_WITHDRAW_MANY, knife_nos[:2])
        check(v["result"] == "NOT_OPEN" and many_stop(v) == (1, 1, "NOT_OPEN") and v["count"] == 0 and v["remaining"] == 2,
              "l'armurerie fermée : NOT_OPEN, le lot arrêté avant sa 1re entrée, et le verdict le dit", (v, many_stop(v)))
        check(piece_states(cur) == before, "rien n'a bougé", "")
        check(open_with(FEATURE_SET_STYLE)["result"] == "OK", "la rouvrir", "")

        print("\n— Reprendre plusieurs pièces d'une commande —")
        mark = log_last_id(cur)
        v = many(CMD_WITHDRAW_MANY, [knife_nos[0], knife_nos[1], LOT19_UNKNOWN_PIECE, knife_nos[2]])
        check(v["result"] == "NO_PIECE" and v["piece_no"] == 3 and v["count"] == 3 and v["remaining"] == 1
              and v["gone"] == knife_nos[:3] and v["pieces"] == [],
              "trois dagues et un numéro inconnu en 3e : NO_PIECE en 3e, 3 reprises, trois 0x0F7F", v)
        check(len(places(LOT21_KNIFE)) == 3, "le sac a trois dagues +5", places(LOT21_KNIFE))
        lines = log_rows(cur, mark, USER_SHARED)
        check([(l["name"], l["cause"]) for l in lines] == [("WITHDRAW_MANY", 0)] + [("WITHDRAW", 51)] * 3
              and lines[0]["amount"] == 3 and lines[0]["amount_left"] == 1,
              "le journal : l'en-tête WITHDRAW_MANY, puis trois WITHDRAW", lines)

        print("\n— Un refus de contexte arrête le lot, et le verdict le dit à part du premier refus —")
        a.command("@item %d %d" % (FILLER_ID, FILLER_COUNT), timeout=20)
        cutter = "%d +0" % FILLER_ID
        filler = [p for p, s in bag_state(a).items() if s[0].startswith(cutter) and s[1] == 0][:2]
        forged = forge_next_piece(cur)
        mark = log_last_id(cur)
        v = many(CMD_DEPOSIT_MANY, [1] + [p + 2 for p in filler])
        bag = bag_state(a)
        check(v["result"] == "ITEM_GONE" and many_stop(v) == (1, 2, "FAIL") and v["count"] == 0 and v["remaining"] == 3
              and v["pieces"] == [] and all(bag.get(p, ("",))[0].startswith(cutter) for p in filler),
              "une place hors du sac, puis un Cutter neuf dont le numéro est pris en base : ITEM_GONE en 1er, "
              "le lot ARRÊTÉ en 2e sur FAIL, le 3e pas tenté", (v, many_stop(v)))
        check(log_rows(cur, mark, USER_SHARED) == [], "rien de fait : ni en-tête ni ligne au journal", log_rows(cur, mark, USER_SHARED))
        cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, forged))
        v = many(CMD_DEPOSIT_MANY, [filler[0] + 2])
        check(v["result"] == "OK" and v["count"] == 1 and v["piece_no"] == 0, "une case libérée en rangeant un Cutter : aucun refus, aucun arrêt", v)
        v = many(CMD_WITHDRAW_MANY, [knife_nos[3], LOT19_UNKNOWN_PIECE, sword_no, hood_no])
        check(v["result"] == "NO_PIECE" and many_stop(v) == (2, 3, "INVENTORY_FULL") and v["count"] == 1 and v["remaining"] == 3
              and v["gone"] == [knife_nos[3]],
              "une case pour quatre entrées, un numéro inconnu en 2e : NO_PIECE en 2e, le lot ARRÊTÉ en 3e sur INVENTORY_FULL",
              (v, many_stop(v)))
        v = many(CMD_WITHDRAW_MANY, [sword_no, hood_no])
        check(v["result"] == "INVENTORY_FULL" and many_stop(v) == (1, 1, "INVENTORY_FULL") and v["count"] == 0 and v["remaining"] == 2,
              "le sac plein dès la 1re entrée : INVENTORY_FULL, le premier refus et l'arrêt au même rang", (v, many_stop(v)))
        states = piece_states(cur)
        check(states.get(sword_no, (None,))[0] == 0 and states.get(hood_no, (None,))[0] == 0, "l'épée et la capuche restent rangées", states)
        a.command("@delitem %d %d" % (FILLER_ID, FILLER_COUNT), timeout=20)
        a.drain(1.0)

        print("\n— La marque et le verrou d'un set —")
        v = set_gesture(CMD_SET_CREATE, KIND_GENERAL, set_name("Garde"))
        s1 = v["piece_no"]
        check(v["result"] == "OK" and styles_of(v) == [[(s1, 0, 0)]] and sets_then_styles(v),
              "créer « Garde » : le 0x0F82, puis son 0x0F86 (sans marque, déverrouillé)", v)
        check(place_in(s1, SLOT_WEAPON, sword_no)["result"] == "OK" and place_in(s1, SLOT_GARMENT, hood_no)["result"] == "OK",
              "l'épée et la capuche y tiennent leur place", set_rows(cur).get(s1))
        mark = log_last_id(cur)
        v = style(s1, LOT21_COLOR, STYLE_LOCKED)
        check(v["result"] == "OK" and v["count"] == 1 and v["piece_no"] == s1 and [s["set_no"] for s in v["sets"]] == [s1]
              and styles_of(v) == [[(s1, LOT21_COLOR, STYLE_LOCKED)]] and sets_then_styles(v),
              "SET_STYLE marque 7, verrouillé : OK, un 0x0F82 puis un 0x0F86", v)
        check(set_attrs(cur)[s1][:2] == (LOT21_COLOR, 1), "en base : color 7, locked 1", set_attrs(cur).get(s1))
        lines = log_rows(cur, mark, USER_SHARED)
        check([(l["name"], l["set_no"], l["detail"], l["amount"], l["amount_left"]) for l in lines] == [("SET_STYLE", s1, LOT21_COLOR, 1, 0)],
              "le journal : SET_STYLE, la marque, le verrou, et ce qu'ils étaient", lines)
        v = style(s1, LOT21_COLOR, STYLE_LOCKED)
        check(v["result"] == "OK" and v["count"] == 0 and v["sets"] == [] and styles_of(v) == [], "le même état : OK, rien ne part", v)
        v = style(s1, LOT21_COLOR, STYLE_LOCKED | 0x02)
        check(v["result"] == "FAIL" and set_attrs(cur)[s1][:2] == (LOT21_COLOR, 1), "un drapeau inconnu : FAIL", v)

        print("\n— Un set verrouillé garde ses places, son nom, son existence —")
        before = (set_rows(cur), set_attrs(cur))
        refusals = [
            ("SET_PLACE", place_in(s1, SLOT_WEAPON, worn_no), "SET_LOCKED"),
            ("SET_CLEAR", paced(CMD_SET_CLEAR, s1 | SLOT_GARMENT << 16), "SET_LOCKED"),
            ("SET_RENAME", paced(CMD_SET_RENAME, s1, set_name("Autre")), "SET_LOCKED"),
            ("SET_RENAME, un nom blanc", paced(CMD_SET_RENAME, s1, set_name("   ")), "BAD_NAME"),
            ("SET_RENAME, un set inconnu", paced(CMD_SET_RENAME, LOT19_UNKNOWN_SET, set_name("Autre")), "NO_SET"),
            ("SET_DELETE", set_gesture(CMD_SET_DELETE, s1), "SET_LOCKED"),
        ]
        for label, v, wanted in refusals:
            check(v["result"] == wanted and v["sets"] == [] and v["sets_gone"] == [], "%s : %s" % (label, wanted), v)
        check((set_rows(cur), set_attrs(cur)) == before, "le set n'a pas bougé", "")
        v = set_gesture(CMD_SET_TAKE, s1)
        check(v["result"] == "OK" and v["count"] == 2, "SET_TAKE d'un set verrouillé : OK", v)
        v = set_gesture(CMD_SET_STORE, s1)
        check(v["result"] == "OK" and v["count"] == 2, "SET_STORE : OK", v)
        v = set_gesture(CMD_SET_COPY, s1, set_name("Garde bis"))
        s2 = v["piece_no"]
        check(v["result"] == "OK" and styles_of(v) == [[(s2, LOT21_COLOR, 0)]] and set_attrs(cur).get(s2, (None, None))[:2] == (LOT21_COLOR, 0)
              and set_rows(cur)[s2]["slots"] == set_rows(cur)[s1]["slots"],
              "SET_COPY : la copie garde la marque et naît déverrouillée", v)
        v = style(s1, LOT21_COLOR, 0)
        check(v["result"] == "OK" and v["count"] == 1 and styles_of(v) == [[(s1, LOT21_COLOR, 0)]], "le déverrouiller : OK", v)
        v = set_gesture(CMD_SET_RENAME, s1, set_name("Garde libre"))
        check(v["result"] == "OK" and set_rows(cur)[s1]["name"] == b"Garde libre", "déverrouillé, il se renomme", v)

        print("\n— L'ordre des sets —")
        v = set_gesture(CMD_SET_CREATE, KIND_GENERAL, set_name("Trois"))
        s3 = v["piece_no"]
        orders = {n: a_[2] for n, a_ in set_attrs(cur).items()}
        check(orders == {s1: s1, s2: s2, s3: s3}, "trois sets, chacun au rang de son numéro", orders)
        mark = log_last_id(cur)
        v = move(s3, s1)
        check(v["result"] == "OK" and v["count"] == 3 and v["piece_no"] == s3 and sets_then_styles(v)
              and {s["set_no"]: s["order"] for s in v["sets"]} == {s3: 1, s1: 2, s2: 3},
              "« Trois » avant « Garde libre » : trois 0x0F82 (et leurs 0x0F86), rangs 1 à 3", v)
        check({n: a_[2] for n, a_ in set_attrs(cur).items()} == {s3: 1, s1: 2, s2: 3}, "en base, les rangs de 1 à 3", set_attrs(cur))
        lines = log_rows(cur, mark, USER_SHARED)
        check([(l["name"], l["set_no"], l["detail"], l["amount"]) for l in lines] == [("SET_MOVE", s3, s1, 3)],
              "le journal : SET_MOVE, devant quel set, combien renumérotés", lines)
        v = move(s1, 0)
        check(v["result"] == "OK" and v["count"] == 2 and {s["set_no"]: s["order"] for s in v["sets"]} == {s2: 2, s1: 3},
              "« Garde libre » en fin : deux sets seulement changent de rang", v)
        v = move(s1, s1)
        check(v["result"] == "OK" and v["count"] == 0 and v["sets"] == [], "devant lui-même : OK, rien ne bouge", v)
        for label, arg_set, arg_before in (("un set inconnu", LOT19_UNKNOWN_SET, s1), ("devant un set inconnu", s1, LOT19_UNKNOWN_SET)):
            v = move(arg_set, arg_before)
            check(v["result"] == "NO_SET" and v["sets"] == [], "%s : NO_SET" % label, v)
        check(style(s2, LOT21_COLOR, STYLE_LOCKED)["result"] == "OK", "verrouiller la copie", "")
        v = move(s2, s3)
        check(v["result"] == "OK" and {s["set_no"]: s["order"] for s in v["sets"]} == {s2: 1, s3: 2},
              "un set verrouillé se déplace", v)
        v = set_gesture(CMD_SET_CREATE, KIND_GENERAL, set_name("Quatre"))
        s4 = v["piece_no"]
        ranked = [n for n, _ in sorted(set_attrs(cur).items(), key=lambda kv: (kv[1][2], kv[0]))]
        check(ranked == [s2, s3, s1, s4], "un set neuf après un déplacement va en fin de grille", ranked)

        print("\n— Un client du lot 20 ne reçoit aucun 0x0F86 —")
        close()
        v = open_with(None)
        trace = [o for o, _ in v["frames"]]
        listed = [parse_set(d, 8 + SET_SIZE * i) for o, d in v["frames"] if o == ZC_ARMORY_SET_LIST
                  for i in range(struct.unpack_from("<H", d, 6)[0])]
        check(v["result"] == "OK" and ZC_ARMORY_SET_LIST in trace and ZC_ARMORY_SET_STYLE not in trace
              and [s["set_no"] for s in listed] == ranked,
              "OPEN de 9 octets : la liste des sets, dans l'ordre, et aucun 0x0F86", trace)
        v = style(s4, LOT21_OTHER_COLOR, 0)
        check(v["result"] == "OK" and [s["set_no"] for s in v["sets"]] == [s4] and styles_of(v) == [],
              "SET_STYLE : le 0x0F82 part, le 0x0F86 non", v)
        close()
        v = open_with(FEATURE_SET_STYLE)
        attrs = set_attrs(cur)
        check(v["result"] == "OK" and styles_of(v) == [[(n, attrs[n][0], attrs[n][1]) for n in ranked]],
              "rouvrir en 13 octets : un 0x0F86 de tous les sets, dans l'ordre de la liste", styles_of(v))

        print("\n— Le journal lu par le joueur —")
        v = log_page(5)
        got = [(l["cursor"], l["action"], l["piece_no"], l["nameid"], l["char_name"]) for l in log_lines_of(v)]
        check(v["result"] == "OK" and v["count"] == 5 and v["remaining"] == 1 and got == player_log(cur, 5),
              "LOG 5 : les cinq lignes les plus récentes du compte, et il en reste", (got, player_log(cur, 5)))
        check(got and got[0][1] == LOG["SET_STYLE"] and got[0][4] == ACCOUNTS[0][2], "la plus récente : le SET_STYLE d'ArmTestA", got[:1])
        v2 = log_page(5, got[-1][0])
        got2 = [(l["cursor"], l["action"], l["piece_no"], l["nameid"], l["char_name"]) for l in log_lines_of(v2)]
        check(v2["result"] == "OK" and got2 == player_log(cur, 5, got[-1][0]) and got2 and got2[0][0] < got[-1][0],
              "la page suivante part sous le curseur, sans recouvrement", got2)
        pages, before_id, whole, raw = 0, 0, [], b""
        while pages < 10:
            v = log_page(LOG_PAGE, before_id)
            page = log_lines_of(v)
            whole += page
            raw += b"".join(d for o, d in v["frames"] if o == ZC_ARMORY_LOG)
            pages += 1
            if v["result"] != "OK" or not v["remaining"] or not page:
                break
            before_id = page[-1]["cursor"]
        swords = [l for l in whole if l["action"] == LOG["DEPOSIT"] and l["nameid"] == 1101]
        check(swords and swords[-1]["refine"] == 7 and swords[-1]["grade"] == 2 and swords[-1]["cards"] == (4001, 4002, 0, 0)
              and swords[-1]["options"][:2] == [(1, 5, 0), (2, 10, 1)] and swords[-1]["cause"] == LOG["DEPOSIT_MANY"],
              "l'épée rangée se nomme : +7, grade 2, ses cartes, ses options, le geste groupé pour cause", swords[-1:] if swords else whole[:3])
        check(all(struct.pack("<Q", LOT21_KNIFE_UID + i) not in raw for i in range(LOT21_KNIVES)),
              "aucun identifiant d'objet sur le fil", "")

        print("\n— Rien d'un autre compte, ni des lectures du staff, ni des anomalies —")
        cur.execute("INSERT INTO `armory_log` (`action`, `user_id`, `char_name`, `nameid`) VALUES (%s, %s, %s, 2301)",
                    (LOG["DEPOSIT"], USER_OTHER, ACCOUNTS[2][2]))
        other_id = cur.lastrowid
        hidden = []
        for action in (LOG["STAFF_LIST"], LOG["DUPLICATE_DEPOSIT"]):
            cur.execute("INSERT INTO `armory_log` (`action`, `user_id`, `char_name`) VALUES (%s, %s, %s)", (action, USER_SHARED, LOT21_STAFF))
            hidden.append(cur.lastrowid)
        cur.execute("INSERT INTO `armory_log` (`action`, `user_id`, `char_name`, `nameid`, `piece_no`) VALUES (%s, %s, %s, 1101, %s)",
                    (LOG["STAFF_RESTORED"], USER_SHARED, LOT21_STAFF, sword_no))
        restored_id = cur.lastrowid
        v = log_page(10)
        page = log_lines_of(v)
        cursors = [l["cursor"] for l in page]
        check(page and page[0]["cursor"] == restored_id and page[0]["action"] == LOG["STAFF_RESTORED"] and page[0]["char_name"] == "",
              "la restitution du staff se lit, sans le nom de son auteur", page[:1])
        check(not set(hidden) & set(cursors) and other_id not in cursors and all(l["char_name"] != LOT21_STAFF for l in page),
              "ni la lecture du staff, ni l'anomalie, ni la ligne d'un autre compte", cursors)

        print("\n— Une ligne que le staff cause ne dit pas son nom —")
        # Un dépôt d'un personnage supprimé, hors set : tranché vers le sac, sa ligne part.
        pose_transit(cur, LOT21_SETTLED, TRANSIT_ENTERING, _accounts[ACCOUNTS[0][0]], GHOST_CHAR, 2501, LOT21_KNIFE_UID + 0x80)
        staff = Player(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
        try:
            staff.send(0x0F24, struct.pack("<HI", 8, 0))
            staff.drain(1.0)
            last = staff.command("@armoryadmin tobag %d %s" % (LOT21_SETTLED, ACCOUNTS[0][2]), until="armoryadmin tobag :")[-1]
        finally:
            staff.cut()
        time.sleep(0.3)
        v = log_page(5)
        settled = [(l["action"], l["cause"], l["char_name"]) for l in log_lines_of(v) if l["piece_no"] == LOT21_SETTLED]
        check("OK" in last and settled == [(LOG["ROW_DROPPED"], LOG["STAFF_SETTLE"], ""), (LOG["STAFF_SETTLE"], 0, "")],
              "le staff tranche vers le sac : la ligne partie a le règlement pour cause, et ni elle ni lui ne nomment le staff",
              (last, settled))
        got = [(l["cursor"], l["action"], l["piece_no"], l["nameid"], l["char_name"]) for l in log_lines_of(v)]
        check(got == player_log(cur, 5), "la page entière : ce que la base dit, auteurs du staff effacés", (got, player_log(cur, 5)))

        print("\n— Les refus de LOG —")
        for label, limit in (("0 ligne", 0), ("51 lignes", LOG_PAGE + 1)):
            v = log_page(limit)
            check(v["result"] == "FAIL" and log_lines_of(v) == [] and v["count"] == 0, "%s : FAIL, aucune trame" % label, v)
        time.sleep(SET_PACE_S)
        a.send_armory(CMD_LOG, 5)
        v = a.read_armory(CMD_LOG)[0]
        check(v["result"] == "FAIL" and log_lines_of(v) == [], "une trame sans curseur : FAIL", v)
        close()
        v = log_page(5)
        check(v["result"] == "NOT_OPEN" and log_lines_of(v) == [], "armurerie fermée : NOT_OPEN", v)
    finally:
        if a is not None:
            a.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def cmd_lot21_boot(args):
    """Le démarrage et les colonnes des attributs de set. `break` les retire : le map-server doit REFUSER de démarrer.
    `restore` les rend par sql-files/upgrade_armory_set_style.sql, joué DEUX fois (il est rejouable) ; `check`, le
    map-server démarré, vérifie le schéma."""
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SELECT DATABASE()")
    if cur.fetchone()[0] != "rathena-test":
        sys.exit("lot21-boot ne touche que la base d'essai")
    cur.execute("SHOW COLUMNS FROM `armory_set`")
    columns = [r[0] for r in cur.fetchall()]
    if args.stage == "break":
        if "color" not in columns or "locked" not in columns:
            sys.exit("les colonnes manquent déjà : lancer `lot21-boot restore`")
        cur.execute("ALTER TABLE `armory_set` DROP COLUMN `color`, DROP COLUMN `locked`")
        print("`armory_set`.`color` et `locked` sont retirées : le map-server doit refuser de démarrer. Puis : lot21-boot restore")
        return 0
    if args.stage == "restore":
        text = UPGRADE_SET_STYLE.read_text(encoding="ascii")
        statement = "\n".join(line for line in text.splitlines() if not line.startswith("--")).strip().rstrip(";")
        cur.execute(statement)
        cur.execute(statement)
        print("colonnes %s ; le fichier de mise à jour, rejoué, passe" % ("déjà là" if "color" in columns and "locked" in columns else "rendues"))
        return 0
    check = Check()
    cur.execute("SHOW CREATE TABLE `armory_set`")
    schema = cur.fetchone()[1]
    check("`color` tinyint(3) unsigned NOT NULL DEFAULT 0" in schema and "`locked` tinyint(3) unsigned NOT NULL DEFAULT 0" in schema,
          "le schéma porte `color` et `locked`, tels que le fichier de mise à jour les écrit", schema)
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


LOT26_FRESH = 1104  # une arme neuve, que `@item` fait entrer au sac comme un échange ou un retrait du storage
LOT26_FRESH_PREFIX = "%d +0" % LOT26_FRESH
# Deux lignes forgées, hors de la plage des numéros que l'armurerie tire. Une anomalie ne s'écrit qu'une fois par
# séance du map-server et par ligne : chaque passe prend des numéros neufs.
LOT26_FORGED_BASE = 100000 + (int(time.time()) % 100000) * 2
LOT26_TWIN_NO, LOT26_DUP_NO = LOT26_FORGED_BASE, LOT26_FORGED_BASE + 1
LOT26_TRANSIT_NO, LOT26_TRANSIT_UID = 2603, UID_BASE + 2603
LOT26_BARE_PREFIX = "%d +2" % LOT26_FRESH  # la même arme, raffinée, posée en base sans identifiant
LOT26_MANY_REQUEST = 0x2601
LOT26_STARS = 505  # au-delà de la borne du jour des gestes sans mouvement (500), quoi qu'aient écrit les suites d'avant
LOT26_TOO_FAST_WAIT_S = 1.0
LOT26_LOG_SPACING_S = 0.7  # au-dessus d'une demi-seconde : trois lectures du journal passent leur cadence à l'arrivée
WAIT_MAX_S = 3.0  # la borne de l'attente d'un geste qui range, côté serveur (MOONLIGHT_ARMORY_WAIT_MAX_MS)
OPEN_PACE_S = 2.6  # au-dessus de la cadence des ouvertures (deux par 5 s)


def all_verdicts(player, seconds):
    """Les verdicts reçus pendant `seconds` secondes, dans l'ordre : [(commande, résultat)]."""
    found = []
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        got = player.wire.packet(0.2)
        if got is None:
            continue
        player.note(got)
        if got[0] == ZC_ARMORY_VERDICT:
            v_cmd, result = struct.unpack_from("<BB", got[1], 4)
            found.append((v_cmd, RESULTS[result] if result < len(RESULTS) else "?%d" % result))
    return found


def watch(player, seconds):
    """Ce qui arrive pendant `seconds` secondes : les verdicts dans l'ordre, et l'ensemble des opcodes reçus."""
    verdicts, opcodes = [], set()
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        got = player.wire.packet(0.2)
        if got is None:
            continue
        player.note(got)
        opcodes.add(got[0])
        if got[0] == ZC_ARMORY_VERDICT:
            v_cmd, result = struct.unpack_from("<BB", got[1], 4)
            verdicts.append((v_cmd, RESULTS[result] if result < len(RESULTS) else "?%d" % result))
    return verdicts, opcodes


def say(player, text):
    """Tape `text` sans lire la réponse : ce qui suit la lit."""
    message = ("%s : %s" % (player.name, text)).encode("latin-1") + b"\0"
    player.send(0x00F3, struct.pack("<H", 4 + len(message)) + message)


def log_count(cur, after_id, action, user_id=USER_SHARED):
    cur.execute("SELECT COUNT(*) FROM `armory_log` WHERE `id` > %s AND `user_id` = %s AND `action` = %s", (after_id, user_id, action))
    return cur.fetchone()[0]


def cmd_lot26(_args=None):
    """Le lot 26 : rien ne se range d'un sac qui n'est pas en base (B1), un identifiant partagé ne redresse que la même
    pièce (R1), et le journal n'écrit une anomalie qu'une fois et les gestes sans mouvement qu'à concurrence d'une borne (R3)."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    char_ids = list(chars.values())
    check = Check()
    account_a = accounts[ACCOUNTS[0][0]]
    char_a = chars[account_a]
    hood_uid = UID_BASE + 8

    def saved_uids():
        cur.execute("SELECT `unique_id` FROM `inventory` WHERE `char_id` = %s", (char_a,))
        return {r[0] for r in cur.fetchall()}

    def reopen():
        a.send_armory(CMD_CLOSE)
        a.drain(0.5)
        time.sleep(OPEN_PACE_S)
        return a.open_armory()[0]

    # Une pièce sans identifiant, comme l'équipement de départ que le char-server écrit.
    cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `refine`) VALUES (%s, %s, 1, 1, 2)", (char_a, LOT26_FRESH))
    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)

    print("\n— Un identifiant partagé ne redresse que la même pièce (R1) —")
    # Une ligne rangée porte l'identifiant de la capuche du sac, mais pas son
    # raffinement : un identifiant réémis après un recul du compteur.
    pose_transit(cur, LOT26_TWIN_NO, 0, 0, 0, 2501, hood_uid, refine=0)
    mark = log_last_id(cur)
    v = a.open_armory()[0]
    check(v["result"] == "OK", "ouvrir : OK", v["result"])
    check(raw_states(cur).get(LOT26_TWIN_NO) == (0, 0), "la ligne d'un autre objet sous le même identifiant reste rangée", raw_states(cur).get(LOT26_TWIN_NO))
    cur.execute("SELECT `detail` FROM `armory_log` WHERE `id` > %s AND `action` = %s AND `piece_no` = %s", (mark, LOG["STORED_AND_HELD"], LOT26_TWIN_NO))
    noted = [r[0] for r in cur.fetchall()]
    check(len(noted) == 1 and noted[0] < 0, "le journal le dit une fois, son détail en négatif : rien n'a été redressé", noted)
    v = reopen()
    check(v["result"] == "OK" and log_count(cur, mark, LOG["STORED_AND_HELD"]) == 1 and raw_states(cur).get(LOT26_TWIN_NO) == (0, 0),
          "rouvrir : la ligne ne bouge pas, et l'anomalie ne se répète pas", log_count(cur, mark, LOG["STORED_AND_HELD"]))
    cur.execute("UPDATE `armory_piece` SET `refine` = 1 WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, LOT26_TWIN_NO))
    mark = log_last_id(cur)
    v = reopen()
    check(v["result"] == "OK" and LOT26_TWIN_NO not in raw_states(cur) and log_count(cur, mark, LOG["ROW_DROPPED"]) == 1,
          "la même pièce, champ pour champ : le sac la tient, sa ligne hors set part",
          (v["result"], raw_states(cur).get(LOT26_TWIN_NO), log_count(cur, mark, LOG["ROW_DROPPED"])))
    # L'anomalie de la même pièce est déjà notée : le redressement, lui, change
    # l'état de la ligne, et s'écrit quand même.
    cur.execute("SELECT `detail` FROM `armory_log` WHERE `id` > %s AND `action` = %s AND `piece_no` = %s", (mark, LOG["STORED_AND_HELD"], LOT26_TWIN_NO))
    redressed = [r[0] for r in cur.fetchall()]
    check(len(redressed) == 1 and redressed[0] > 0, "le redressement s'écrit au journal, son détail en positif, bien que l'anomalie soit déjà notée", redressed)

    print("\n— Une pièce sans identifiant n'entre pas : dépôt, commande du staff, lot (B1 ; le rangement du non porté en fin de suite) —")
    bare_place, sword_place = bag_place(a, LOT26_BARE_PREFIX)[0], bag_place(a, "1101 +7")[0]
    check(bare_place is not None and bag_state(a)[bare_place][0].endswith(" u0") and sword_place is not None,
          "le sac porte une arme sans identifiant, et l'épée", bag_state(a).get(bare_place))
    before = raw_states(cur)
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_DEPOSIT, bare_place + 2)[0]
    check(v["result"] == "NO_UNIQUE_ID" and raw_states(cur) == before, "la déposer : NO_UNIQUE_ID, aucune ligne", (v["result"], raw_states(cur)))
    line, _ = a.armory("put %d" % bare_place)
    check(verdict(line) == "NO_UNIQUE_ID" and raw_states(cur) == before, "par la commande du staff : NO_UNIQUE_ID", line)
    time.sleep(SET_PACE_S)
    v = a.set_cmd(CMD_DEPOSIT_MANY, LOT26_MANY_REQUEST, many_tail([bare_place + 2, sword_place + 2]))
    stored = {p["nameid"]: p["piece_no"] for p in v["pieces"]}
    sword_no = stored.get(1101)
    check(v["result"] == "NO_UNIQUE_ID" and v["count"] == 1 and sword_no is not None and list(stored) == [1101],
          "un lot, l'arme nue en tête : NO_UNIQUE_ID est un refus de la pièce, l'épée se range quand même", (v["result"], v["count"], v["remaining"], stored))
    bag = bag_state(a)
    check(bare_place in bag and bag[bare_place][0].endswith(" u0") and bag_place(a, "1101 +7")[0] is None,
          "l'arme nue est restée au sac, toujours sans identifiant : l'armurerie n'en pose aucun", bag.get(bare_place))
    raw = wait_raw(cur, lambda r: r.get(sword_no) == (0, 0))
    cur.execute("SELECT `unique_id` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, sword_no))
    row = cur.fetchone()
    sword_uid = row[0] if row else None
    time.sleep(0.5)
    check(raw.get(sword_no) == (0, 0) and sword_uid == UID_BASE + 1 and len(places_of(cur, sword_uid, char_ids)) == 1 and sword_uid not in saved_uids(),
          "l'épée : un seul exemplaire en base, à l'armurerie", (sword_uid, places_of(cur, sword_uid, char_ids)))
    SETTLE = False
    pid = char_server_pid()
    if not check(pid is not None, "le char-server d'essai est trouvé par son port", pid):
        sys.exit("Sans char-server à suspendre, la suite ne prouve rien.")

    print("\n— Une pièce reçue attend que son sac soit sauvegardé (variante de B1) ; au-delà de la borne, le dépôt refuse sans rien écrire —")
    a.command("@item %d 1" % LOT26_FRESH)
    a.drain(0.5)
    fresh_place = bag_place(a, LOT26_FRESH_PREFIX)[0]
    fresh_uid = int(bag_state(a)[fresh_place][0].rsplit(" u", 1)[1]) if fresh_place is not None else None
    check(fresh_place is not None and fresh_uid, "une arme neuve entre au sac, avec son identifiant", fresh_place)
    time.sleep(1.0)
    before = raw_states(cur)
    with Frozen(pid):
        time.sleep(PACE_S)
        a.send_armory(CMD_DEPOSIT, fresh_place + 2)
        early = all_verdicts(a, 1.5)
        check(early == [], "char-server muet : le dépôt de la pièce reçue attend", early)
        v = a.read_armory(CMD_DEPOSIT, timeout=WAIT_MAX_S + 2)[0]
        check(v["result"] == "UNAVAILABLE" and raw_states(cur) == before and bag_place(a, LOT26_FRESH_PREFIX)[0] == fresh_place,
              "la borne de l'attente passée : UNAVAILABLE, aucune ligne, la pièce au sac", (v["result"], raw_states(cur)))
    time.sleep(1.0)
    check(fresh_uid in saved_uids(), "l'accusé venu, le sac en base porte la pièce reçue", fresh_uid)
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_DEPOSIT, fresh_place + 2)[0]
    fresh_no = v["piece_no"]
    raw = wait_raw(cur, lambda r: r.get(fresh_no) == (0, 0))
    check(v["result"] == "OK" and raw.get(fresh_no) == (0, 0), "le sac sauvegardé, le même geste range : OK", v["result"])

    print("\n— Derrière un geste qui attend, les commandes attendent leur tour, et leur cadence se juge à l'arrivée —")
    a.command("@item %d 1" % LOT26_FRESH)
    a.drain(0.5)
    second_place = bag_place(a, LOT26_FRESH_PREFIX)[0]
    time.sleep(1.0)
    with Frozen(pid):
        time.sleep(PACE_S)
        a.send_armory(CMD_DEPOSIT, second_place + 2)
        time.sleep(PACE_S)
        a.send_armory(CMD_WITHDRAW, sword_no)
        time.sleep(PACE_S)
        a.send_armory(CMD_WITHDRAW, fresh_no)
        early = all_verdicts(a, 0.8)
        check(early == [], "char-server muet : aucune des trois n'a de verdict", early)
    got = all_verdicts(a, 3.0)
    check(got == [(CMD_DEPOSIT, "OK"), (CMD_WITHDRAW, "OK"), (CMD_WITHDRAW, "OK")],
          "l'accusé venu : le dépôt, puis les deux retraits, dans l'ordre, sans TOO_FAST", got)
    SETTLE = True
    settle(cur)
    second_no = [n for n, s in raw_states(cur).items() if n not in (sword_no, fresh_no, LOT26_TWIN_NO)]
    check(sword_no not in raw_states(cur) and fresh_no not in raw_states(cur) and len(second_no) == 1,
          "l'épée et la première arme sont au sac, la seconde à l'armurerie", raw_states(cur))
    # Le journal a la cadence la plus serrée (une échéance d'une seconde, deux
    # d'avance) : trois lectures espacées de plus d'une demi-seconde la passent à
    # l'arrivée, mais rejouées d'un coup, la troisième la manquerait si elle se
    # jugeait au rejeu. À 0,7 s, le char-server reste muet moins de deux
    # secondes, loin de la borne de trois.
    held = {p for p, s in bag_state(a).items() if s[0].startswith(LOT26_FRESH_PREFIX)}
    a.command("@item %d 1" % LOT26_FRESH)
    a.drain(0.5)
    new = [p for p, s in bag_state(a).items() if s[0].startswith(LOT26_FRESH_PREFIX) and p not in held]
    time.sleep(SET_PACE_S)
    with Frozen(pid):
        time.sleep(PACE_S)
        a.send_armory(CMD_DEPOSIT, (new[0] if len(new) == 1 else 9999) + 2)
        for _ in range(3):
            time.sleep(0.1 if _ == 0 else LOT26_LOG_SPACING_S)
            body = struct.pack("<BI", CMD_LOG, 5) + struct.pack("<Q", 0)
            a.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)
        early = all_verdicts(a, 0.3)
        check(early == [], "char-server muet : ni le dépôt ni les trois lectures du journal n'ont de verdict", early)
    got = all_verdicts(a, 3.0)
    check(got == [(CMD_DEPOSIT, "OK"), (CMD_LOG, "OK"), (CMD_LOG, "OK"), (CMD_LOG, "OK")],
          "l'accusé venu : le dépôt, puis les trois lectures, sans TOO_FAST : leur cadence a été jugée à l'arrivée", got)
    settle(cur)

    print("\n— Pendant un changement de carte, un geste qui attend attend l'arrivée sur la carte (m1) —")
    held = {p for p, s in bag_state(a).items() if s[0].startswith(LOT26_FRESH_PREFIX)}
    a.command("@item %d 1" % LOT26_FRESH)
    a.drain(0.5)
    new = [p for p, s in bag_state(a).items() if s[0].startswith(LOT26_FRESH_PREFIX) and p not in held]
    rows_before = count_rows(cur)
    with Frozen(pid):
        time.sleep(PACE_S)
        a.send_armory(CMD_DEPOSIT, (new[0] if len(new) == 1 else 9999) + 2)
        say(a, "@jump")
        verdicts, opcodes = watch(a, 0.5)
        check(verdicts == [] and ZC_CHANGE_MAP in opcodes, "char-server muet : le dépôt attend, et le personnage quitte la carte pour s'y reposer",
              (verdicts, sorted(opcodes)))
    verdicts, _ = watch(a, 0.8)
    check(verdicts == [] and count_rows(cur) == rows_before, "l'accusé venu hors de la carte : rien ne s'exécute", (verdicts, count_rows(cur)))
    a.send(0x007D)
    verdicts, _ = watch(a, 1.0)
    check(verdicts == [(CMD_DEPOSIT, "OK")] and count_rows(cur) == rows_before + 1,
          "arrivé sur la carte, bien avant la borne : le dépôt s'exécute, OK", (verdicts, count_rows(cur)))
    settle(cur)

    print("\n— Par la commande du staff, le dépôt d'une pièce reçue refuse jusqu'à la sauvegarde —")
    held = {p for p, s in bag_state(a).items() if s[0].startswith(LOT26_FRESH_PREFIX)}
    a.command("@item %d 1" % LOT26_FRESH)
    a.drain(0.5)
    new = [p for p, s in bag_state(a).items() if s[0].startswith(LOT26_FRESH_PREFIX) and p not in held]
    third_place = new[0] if len(new) == 1 else 9999
    rows_before = count_rows(cur)
    line, _ = a.armory("put %d" % third_place)
    check(verdict(line) == "UNAVAILABLE" and count_rows(cur) == rows_before, "@armory put : UNAVAILABLE, aucune ligne", line)
    time.sleep(1.5)
    line, _ = a.armory("put %d" % third_place)
    check(verdict(line) == "OK" and count_rows(cur) == rows_before + 1, "le sac sauvegardé : OK", line)

    print("\n— Une anomalie qu'un geste répète ne s'écrit qu'une fois (R3) —")
    pose_transit(cur, LOT26_DUP_NO, 0, 0, 0, 2501, hood_uid, refine=1)
    mark = log_last_id(cur)
    hood_place = bag_place(a, "2501 +1")[0]
    for attempt in (1, 2, 3):
        time.sleep(PACE_S)
        v = a.armory_cmd(CMD_DEPOSIT, hood_place + 2)[0]
        check(v["result"] == "DUPLICATE", "déposer la capuche, dont l'identifiant est déjà rangé (%d) : DUPLICATE" % attempt, v["result"])
    time.sleep(0.3)
    check(log_count(cur, mark, LOG["DUPLICATE_DEPOSIT"]) == 1, "le journal ne le dit qu'une fois", log_count(cur, mark, LOG["DUPLICATE_DEPOSIT"]))
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, LOT26_DUP_NO))

    print("\n— Les gestes sans mouvement sont bornés par jour ; les mouvements jamais (R3) —")
    star_no = second_no[0] if second_no else 0
    mark = log_last_id(cur)
    done, refused = 0, 0
    while done < LOT26_STARS and refused < 50:
        time.sleep(PACE_S)
        v = a.set_cmd(CMD_FAVORITE, (done + 1) % 2, struct.pack("<I", star_no))
        if v["result"] == "TOO_FAST":
            refused += 1
            time.sleep(LOT26_TOO_FAST_WAIT_S)
            continue
        if v["result"] != "OK":
            check(False, "une étoile refusée", v["result"])
            break
        done += 1
    time.sleep(0.3)
    stars = log_count(cur, mark, LOG["FAVORITE"])
    check(done == LOT26_STARS and 0 < stars < done and stars <= 500,
          "%d étoiles posées et ôtées : %d lignes écrites, la borne du jour passée" % (done, stars), (done, stars, refused))
    for _ in range(3):
        time.sleep(PACE_S)
        a.set_cmd(CMD_FAVORITE, 1, struct.pack("<I", star_no))
    time.sleep(0.3)
    check(log_count(cur, mark, LOG["FAVORITE"]) == stars, "au-delà, plus aucune", log_count(cur, mark, LOG["FAVORITE"]))
    time.sleep(PACE_S)
    v = a.armory_cmd(CMD_WITHDRAW, star_no)[0]
    time.sleep(0.3)
    check(v["result"] == "OK" and log_count(cur, mark, LOG["WITHDRAW"]) == 1, "un retrait s'écrit toujours", (v["result"], log_count(cur, mark, LOG["WITHDRAW"])))

    print("\n— Le rangement du non porté laisse au sac la pièce sans identifiant (B1) —")
    bare_place = bag_place(a, LOT26_BARE_PREFIX)[0]
    batches, stored_total = 0, 0
    while batches < 6:
        time.sleep(SET_PACE_S)
        v = a.armory_cmd(CMD_DEPOSIT_UNWORN)[0]
        batches += 1
        stored_total += v["count"]
        if v["count"] == 0:
            break
    bag = bag_state(a)
    cur.execute("SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` = %s AND `nameid` = %s AND `refine` = 2", (USER_SHARED, LOT26_FRESH))
    bare_rows = cur.fetchone()[0]
    check(stored_total > 0 and bare_place in bag and bag[bare_place][0].endswith(" u0") and bare_rows == 0,
          "le reste du sac se range, l'arme nue y reste, toujours sans identifiant, et aucune ligne ne la porte",
          (stored_total, bag.get(bare_place), bare_rows, v["result"]))

    a.cut()
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def cmd_lot26_boot(args):
    """Le contrôle du schéma au démarrage (R4). `break` retire la clé unique (user_id, unique_id) de `armory_piece` et pose
    un transit ; `check`, le map-server démarré, vérifie que les gestes sont fermés et que le transit se résout ;
    `restore` rend la clé."""
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SELECT DATABASE()")
    if cur.fetchone()[0] != "rathena-test":
        sys.exit("lot26-boot ne touche que la base d'essai")
    cur.execute("SHOW INDEX FROM `armory_piece` WHERE `Key_name` = 'user_unique_id'")
    has_key = bool(cur.fetchall())
    if args.stage == "break":
        if not has_key:
            sys.exit("la clé manque déjà : lancer `lot26-boot restore`")
        accounts, chars = test_ids(cur)
        account_a = accounts[ACCOUNTS[0][0]]
        cur.execute("ALTER TABLE `armory_piece` DROP KEY `user_unique_id`")
        pose_transit(cur, LOT26_TRANSIT_NO, TRANSIT_LEAVING, account_a, chars[account_a], 2301, LOT26_TRANSIT_UID)
        print("Clé `user_unique_id` retirée, transit #%d posé. Lancer le map-server, puis : lot26-boot check" % LOT26_TRANSIT_NO)
        return 0
    if args.stage == "restore":
        if not has_key:
            cur.execute("ALTER TABLE `armory_piece` ADD UNIQUE KEY `user_unique_id` (`user_id`,`unique_id`)")
        print("clé %s" % ("déjà là" if has_key else "rendue"))
        return 0
    check = Check()
    mark = log_last_id(cur)
    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], SECRET_FILE.read_text(encoding="ascii").strip(), load_lengths())
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    raw = raw_states(cur)
    check(raw.get(LOT26_TRANSIT_NO) == (0, 0) and log_count(cur, mark, LOG["TRANSIT_TO_ARMORY"]) == 1,
          "le schéma incomplet, le transit laissé en plan se résout au chargement", raw.get(LOT26_TRANSIT_NO))
    v = a.open_armory()[0]
    check(v["result"] == "UNAVAILABLE", "mais l'armurerie est fermée à tout geste : UNAVAILABLE", v["result"])
    line, _ = a.armory("open")
    check(verdict(line) == "UNAVAILABLE", "par la commande du staff aussi", line)
    a.cut()
    cur.execute("DELETE FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, LOT26_TRANSIT_NO))
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


# ── Lot 28 : un costume n'a aucun bonus ─────────────────────────────────────

COSTUME_HEAD_TOP = 0x400  # EQP_COSTUME_HEAD_TOP
COSTUME_HEAD_MID = 0x800  # EQP_COSTUME_HEAD_MID
COSTUME_GARMENT = 0x2000  # EQP_COSTUME_GARMENT
REFINE_PLUS = 10
# (titre, [(nameid, emplacement, champs du sac)]) : ce qui se porte ensemble.
LOT28_CASES = [
    ("C_Panda_Cap, script bAllStats,1", [(19733, COSTUME_HEAD_TOP, {})]),
    ("C_Gloomy_Pumpkin_Hat, script bSpeedRate,25", [(19917, COSTUME_HEAD_TOP, {})]),
    ("C_Adv_Whisper_Mask, script bFlee,20", [(19920, COSTUME_HEAD_TOP, {})]),
    ("RPC13_1ST_Wreath, script bAllStats,3 ; bMdef,3", [(19897, COSTUME_HEAD_TOP, {})]),
    ("C_Halloween_Hat raffinable, raffiné +10", [(19910, COSTUME_HEAD_TOP, {"refine": REFINE_PLUS})]),
    ("Angel_Feather, Defense 6", [(20826, COSTUME_GARMENT, {})]),
    # Un raffinage resté sur un objet NON raffinable ne compte pas (no_refine) : la base n'en marque aucun.
    ("C_Gigant_Helm non raffinable, raffiné +10", [(19288, COSTUME_HEAD_TOP, {"refine": REFINE_PLUS})]),
    ("l'ensemble C_12_Anniversary (bAllStats,12), ses deux costumes",
     [(20135, COSTUME_HEAD_TOP, {}), (20136, COSTUME_HEAD_MID, {})]),
    ("Earmuff_Flowerform, son effet de coiffe", [(5914, COSTUME_HEAD_TOP, {})]),
]
LOT28_HAT = 5914  # le costume dont l'effet de coiffe doit s'annoncer
LOT28_UID = UID_BASE + 0x2800
LOT28_SETTLE_S = 1.0  # ce que le serveur met à renvoyer les caractéristiques d'un changement d'équipement
# Ce que la régénération fait bouger sans rien porter : les points de vie et de magie COURANTS (enum _sp).
SP_SP = 7
LOT28_REGEN = {SP_HP, SP_SP}


def stats(player):
    """Ce que les trames de statut ont dit du personnage, sans les points courants qui se régénèrent."""
    return {kind: value for kind, value in player.status.items() if kind not in LOT28_REGEN}


def moved(before, after):
    return sorted(((k, before.get(k), after.get(k)) for k in set(before) | set(after) if before.get(k) != after.get(k)), key=str)


def cmd_lot28(_args=None):
    """Un costume n'a aucun bonus (D37) : porter puis ôter un costume ne change aucune caractéristique."""
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    accounts, chars = test_ids(cur)
    check = Check()
    tool = subprocess.run([sys.executable, str(REPO / "tools/check_costume_bonus.py"), "--root", str(REPO)],
                          capture_output=True, text=True, encoding="utf-8")
    check(tool.returncode == 0, "tools/check_costume_bonus.py admet tous les costumes de la base du dépôt",
          tool.stdout.strip().splitlines()[-4:])
    char_a = chars[accounts[ACCOUNTS[0][0]]]
    pieces = [piece for _title, worn in LOT28_CASES for piece in worn]

    check(wait_char_offline(cur, char_a, 30), "ArmTestA est hors ligne : son sac peut s'écrire")
    cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `nameid` IN %s", (char_a, [nameid for nameid, _pos, _f in pieces]))
    for offset, (nameid, _position, fields) in enumerate(pieces):
        columns = {"char_id": char_a, "nameid": nameid, "amount": 1, "identify": 1, "unique_id": LOT28_UID + offset}
        columns.update(fields)
        cur.execute("INSERT INTO `inventory` (%s) VALUES (%s)" % (", ".join("`%s`" % c for c in columns), ", ".join(["%s"] * len(columns))),
                    list(columns.values()))

    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.drain(LOT28_SETTLE_S)
    shown = {k: v for k, v in a.status.items() if isinstance(k, tuple)}
    check(len(shown) >= 6, "la connexion a dit les six caractéristiques (0x0141)", sorted(shown))

    for title, worn in LOT28_CASES:
        print("\n— %s —" % title)
        places = [bag_place(a, "%d " % nameid)[0] for nameid, _pos, _f in worn]
        check(None not in places, "les pièces sont dans le sac", places)
        if None in places:
            continue
        before = stats(a)
        a.hat_effects = []
        for place, (_nameid, position, _f) in zip(places, worn):
            a.wear(place, position)
        a.drain(LOT28_SETTLE_S)
        on = stats(a)
        lit = [(aid, state, effect) for aid, state, effect in a.hat_effects if aid == a.account_id]
        positions = [bag_place(a, "%d " % nameid)[1] for nameid, _pos, _f in worn]
        a.hat_effects = []
        for place in places:
            a.take_off(place)
        a.drain(LOT28_SETTLE_S)
        after = stats(a)
        unlit = [(aid, state, effect) for aid, state, effect in a.hat_effects if aid == a.account_id]
        off = [bag_place(a, "%d " % nameid)[1] for nameid, _pos, _f in worn]
        check(positions == [position for _n, position, _f in worn] and off == [0] * len(worn),
              "elles se portent là où on les met, puis s'ôtent", (positions, off))
        check(moved(before, on) == [], "portées : aucune caractéristique ne bouge", moved(before, on))
        check(moved(before, after) == [], "ôtées : tout est comme avant", moved(before, after))
        if any(nameid == LOT28_HAT for nameid, _pos, _f in worn):
            effects = {effect for _aid, state, effect in lit if state == 1}
            check(len(effects) == 1, "portée, la coiffe annonce son effet", lit)
            check({effect for _aid, state, effect in unlit if state == 0} == effects, "ôtée, elle l'éteint", unlit)
    a.cut()

    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


# ── Lot 27 : la garde-robe ──────────────────────────────────────────────────

ZC_ARMORY_LOOK_WORN = 0x0F88
ARMORY_LENGTHS[ZC_ARMORY_LOOK_WORN] = -1
RULE_ARMORY_WARDROBE = 41
CMD_LOOK_WEAR, CMD_LOOK_REMOVE, CMD_LOOK_UNLOCK = 22, 23, 24
WARDROBE_RESULTS_FROM = 31  # e_armory_result : les verdicts de la garde-robe suivent NO_UNIQUE_ID
assert len(RESULTS) == WARDROBE_RESULTS_FROM, RESULTS
RESULTS.extend(["LOOK_NOT_ACQUIRED", "LOOK_JOB", "LOOK_NOT_IN_ALBUM", "LOOK_ALREADY"])
LOG.update(LOOK_UNLOCK=9)
LOG_NAMES.update({9: "LOOK_UNLOCK"})
LOOKS_WARDROBE = 0x01  # l'argument de LOOKS qui annonce la garde-robe
LOOK_WEARABLE, LOOK_PLACE_TOP, LOOK_PLACE_MID, LOOK_PLACE_LOW = 0x04, 0x08, 0x10, 0x20
LOOK_FLOORS = LOOK_PLACE_TOP | LOOK_PLACE_MID | LOOK_PLACE_LOW
WORN_HIDDEN_JOB = 0x01
ENTRY_BIND_FIELD = 14  # le rang de bindOnEquipType dans ENTRY : 2 pour une pièce liée
WORN_HEAD, WORN_ENTRY = 5, 10  # 0x0F88 : [type:2][len:2][count:1], puis [place:1][nameid:4][transmog:4][flags:1]
PLACE_LOW, PLACE_GARMENT, PLACE_TOP, PLACE_MID = 0, 2, 8, 9
# enum look (map.hpp) de chaque place, et la colonne de `char` où sa vue s'enregistre.
LOOK_TYPE_OF = {PLACE_LOW: 3, PLACE_TOP: 4, PLACE_MID: 5, PLACE_GARMENT: 12}
CHAR_COLUMN_OF = {PLACE_LOW: "head_bottom", PLACE_TOP: "head_top", PLACE_MID: "head_mid", PLACE_GARMENT: "robe"}
ZC_SPRITE_CHANGE = 0x01D7  # [type:2][aid:4][look:1][val:4][val2:4]
ZC_STATUS_ICONS = (0x0983, 0x043F, 0x0196)  # [type:2][efst:2][aid:4][state:1]…
CZ_CONFIG, CONFIG_DISABLE_SHOWCOSTUMES = 0x02D8, 5
CZ_TRADE_REQUEST, ZC_TRADE_REQUESTED, CZ_TRADE_ANSWER, ZC_TRADE_ANSWERED = 0x00E4, 0x01F4, 0x00E6, 0x01F5
CZ_TRADE_ADD, ZC_TRADE_ADDED, CZ_TRADE_CANCEL = 0x00E8, 0x00EA, 0x00ED
TRADE_ACCEPT, EXITEM_ADD_SUCCEED, EXITEM_ADD_FAILED_CLOSED = 3, 0, 2
ZC_SELL_LIST, CZ_SELL, ZC_SELL_RESULT = 0x00C7, 0x00C9, 0x00CB
COSTUME_HEAD_ALL = 0x400 | 0x800 | 0x1000  # EQP_COSTUME_HEAD_TOP | MID | LOW
JOB_SUMMONER = 4218
NOCOSTUME_MAP = "teg_dun01"  # npc/re/mapflag/nocostume.txt
WARDROBE_NPC = "tests/armory_wardrobe_bot"  # moon/tests/armory_wardrobe_bot.npc, chargé par @reloadnpcfile
STYLIST_VIEW = 777  # une vue que le styliste pose
VIEW_SETTLE_S = 0.8  # ce que les trames de vue mettent à arriver chez l'observateur
CHAR_SAVE_S = 8.0  # l'écriture de `char` par le char-server, après @save
TOO_FAST_FLOOD = 20  # plus de gestes d'un coup que la cadence n'en laisse passer
FLOOD_QUIET_S = 3.0  # le silence qui dit que les verdicts du flot sont tous venus

# Les looks du scénario : (le costume envoyé, le représentant, la vue).
W_TOP = 5909, 5909, 940
W_LOW = 5911, 5911, 935
W_TWIN = 31525, 5912, 1036  # un autre costume du look de 5912 : le serveur porte le représentant
W_CAPE = 20502, 20502, 12
W_NO_SPRITE = 19602, 19602, 0
W_EFFECT = 15842, 15842, 1998  # son script pose un effet de chapeau
W_EFFECT_ITEM = 400074  # un costume d'un autre look qui pose le même effet
W_STATUS = 18741, 18741, 880  # son script d'équipement pose un statut d'affichage
W_JOB = 31847, 31847, 1945  # interdit au Summoner, le seul costume de son look
W_JOB_MIXED = 19598, 19598, 490  # 19598 interdit au Novice, 400325 du même look le permet
W_LOCKED = 5913, 5913, 906  # non débloqué : la pièce du déblocage
W_REAL = 5977  # un vrai costume porté sous un look
U_ALREADY, U_BOUND, U_AWAY = 5909, 5915, 5980  # pièces : look déjà débloqué, liée, sortie
U_NOT_COSTUME = 1101  # l'épée du sac d'ArmTestA
W_HAT = 2220, 16  # une coiffe NORMALE du haut, et sa vue : le setlook que pose la remise à zéro du styliste
UNLOCK_WAIT_S = 2.5  # au moins ce que dure l'attente de l'accusé (3 s au plus) avant que le déblocage s'exécute quand même
LOT27_UID = UID_BASE + 0x2700
SEEDED_LOOKS = [W_TOP, W_LOW, W_TWIN, W_CAPE, W_NO_SPRITE, W_EFFECT, W_STATUS, W_JOB, W_JOB_MIXED]


class WardrobePlayer(Player):
    """Un joueur qui retient aussi les vues, les icônes de statut et l'état porté qu'il reçoit."""

    def __init__(self, *args, **kwargs):
        self.sprites = []  # (aid, type de vue, valeur)
        self.icons = []  # (aid, efst, état)
        self.worn_frames = []  # chaque 0x0F88 reçu, analysé
        self.trade_frames = []  # (opcode, octets) des trames d'échange et de vente
        super().__init__(*args, **kwargs)

    def note(self, got):
        opcode, data = got
        if opcode == ZC_SPRITE_CHANGE:
            aid, kind, value = struct.unpack_from("<IBi", data, 2)
            self.sprites.append((aid, kind, value))
        elif opcode in ZC_STATUS_ICONS:
            efst, aid, state = struct.unpack_from("<HIB", data, 2)
            self.icons.append((aid, efst, state))
        elif opcode == ZC_ARMORY_LOOK_WORN:
            self.worn_frames.append(parse_worn(data))
        elif opcode in (ZC_TRADE_REQUESTED, ZC_TRADE_ANSWERED, ZC_TRADE_ADDED, ZC_SELL_LIST, ZC_SELL_RESULT):
            self.trade_frames.append(got)
        return super().note(got)

    def view(self, aid, place):
        """La dernière valeur reçue pour cette place de ce joueur ; None si rien n'est venu."""
        found = [value for who, kind, value in self.sprites if who == aid and kind == LOOK_TYPE_OF[place]]
        return found[-1] if found else None


def parse_worn(data):
    """Un 0x0F88 : [(place, représentant, transmog, drapeaux)], ou None s'il est mal formé."""
    length, count = struct.unpack_from("<HB", data, 2)
    if length != len(data) or length != WORN_HEAD + WORN_ENTRY * count:
        return None
    return [struct.unpack_from("<BIIB", data, WORN_HEAD + WORN_ENTRY * i) for i in range(count)]


def worn_of(trace):
    return [parse_worn(d) for o, d in trace if o == ZC_ARMORY_LOOK_WORN]


def worn_rows(cur, char_id):
    cur.execute("SELECT `place`, `nameid` FROM `armory_look_worn` WHERE `char_id` = %s ORDER BY `place`", (char_id,))
    return list(cur.fetchall())


def wait_char_view(cur, char_id, wanted, timeout=CHAR_SAVE_S):
    """Attend que `char` enregistre ces vues {place: vue}. Rend ce qu'elle tient au bout du délai."""
    columns = [CHAR_COLUMN_OF[place] for place in sorted(wanted)]
    deadline = time.monotonic() + timeout
    while True:
        cur.execute("SELECT %s FROM `char` WHERE `char_id` = %%s" % ", ".join("`%s`" % c for c in columns), (char_id,))
        got = dict(zip(sorted(wanted), cur.fetchone()))
        if got == wanted or time.monotonic() >= deadline:
            return got
        time.sleep(0.2)


def clean_wardrobe(cur, char_ids):
    """Retire les places portées des personnages d'essai."""
    cur.execute("SHOW TABLES LIKE 'armory_look_worn'")
    if cur.fetchone() and char_ids:
        cur.execute("DELETE FROM `armory_look_worn` WHERE `char_id` IN %s", (list(char_ids),))


def cmd_lot27(_args=None):
    """La garde-robe (lot 27) : porter un look débloqué sans l'objet, et débloquer un look en liant la pièce au compte."""
    global SETTLE
    if not SECRET_FILE.exists():
        sys.exit("Lancer d'abord : armory_bot.py prepare")
    password = SECRET_FILE.read_text(encoding="ascii").strip()
    lengths = load_lengths()
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SHOW TABLES LIKE 'armory_look_worn'")
    has_table = bool(cur.fetchone())
    cur.execute("SHOW COLUMNS FROM `armory_look` LIKE 'bound_unique_id'")
    if not has_table or not cur.fetchone():
        sys.exit("La garde-robe manque à la base d'essai : sql-files/armory_wardrobe.sql")
    accounts, chars = test_ids(cur)
    check = Check()
    account_a = accounts[ACCOUNTS[0][0]]
    char_a, char_b, char_c = chars[account_a], chars[accounts[ACCOUNTS[1][0]]], chars[accounts[ACCOUNTS[2][0]]]

    print("— Le catalogue relu : les représentants du scénario —")
    reps = {sent: look_representative(sent) for sent, _rep, _view in SEEDED_LOOKS + [W_LOCKED]}
    check(all(reps[sent] == rep for sent, rep, _view in SEEDED_LOOKS + [W_LOCKED]) and look_representative(U_NOT_COSTUME) is None,
          "chaque costume du scénario est du look attendu, l'épée d'aucun", reps)
    views = {rep: view for rep, view, _garment in expected_looks()}
    check(all(views.get(rep) == view for _sent, rep, view in SEEDED_LOOKS + [W_LOCKED]), "et chaque look a la vue attendue",
          {rep: views.get(rep) for _s, rep, _v in SEEDED_LOOKS})

    # ArmTestA est hors ligne : son sac et la collection s'écrivent.
    check(all(wait_char_offline(cur, char_id, 30) for char_id in (char_a, char_b, char_c)), "les trois personnages sont hors ligne")
    clean_looks(cur, [char_a, char_b, char_c])
    clean_wardrobe(cur, [char_a, char_b, char_c])
    for _sent, rep, _view in SEEDED_LOOKS:
        cur.execute("INSERT INTO `armory_look` (`user_id`, `nameid`, `account_id`, `char_id`) VALUES (%s, %s, 0, 0)", (USER_SHARED, rep))
    bag = [(W_EFFECT_ITEM, 0), (W_REAL, 0), (W_LOCKED[0], 0), (U_ALREADY, 0), (U_BOUND, BOUND_ACCOUNT), (U_AWAY, 0), (W_HAT[0], 0)]
    cur.execute("DELETE FROM `inventory` WHERE `char_id` = %s AND `nameid` IN %s", (char_a, [nameid for nameid, _b in bag]))
    uid_of = {}
    for offset, (nameid, bound) in enumerate(bag):
        uid_of[nameid] = LOT27_UID + offset
        cur.execute("INSERT INTO `inventory` (`char_id`, `nameid`, `amount`, `identify`, `bound`, `unique_id`) VALUES (%s, %s, 1, 1, %s, %s)",
                    (char_a, nameid, bound, uid_of[nameid]))
    cur.execute("DELETE FROM `char_reg_num` WHERE `char_id` = %s AND `key` LIKE 'Transmog%%'", (char_a,))
    last_looks = {}

    def looks(player, arg=0):
        wait = LOOKS_PACE_S - (time.monotonic() - last_looks.get(player.name, 0))
        if wait > 0:
            time.sleep(wait)
        last_looks[player.name] = time.monotonic()
        v, trace = looks_exchange(player, CMD_LOOKS, arg)
        total, acquired, entries, sound = parse_look_list(trace)
        return v, trace, {e[0]: e[2] for e in entries}, sound

    def wear(player, place, nameid, length=None):
        time.sleep(PACE_S)
        body = struct.pack("<BII", CMD_LOOK_WEAR, place, nameid)
        if length is not None:
            body = body[:length - 4]
        player.send(CZ_ARMORY_CMD, struct.pack("<H", 4 + len(body)) + body)
        return looks_exchange_read(player, CMD_LOOK_WEAR)

    def remove(player, place):
        time.sleep(PACE_S)
        return looks_exchange(player, CMD_LOOK_REMOVE, place)

    def unlock(player, piece_no):
        time.sleep(PACE_S)
        return looks_exchange(player, CMD_LOOK_UNLOCK, piece_no)

    def seen(place):
        """Ce que l'observateur voit à cette place d'ArmTestA."""
        c.drain(VIEW_SETTLE_S)
        return c.view(a.account_id, place)

    def deposit(player, nameid):
        where, _ = bag_place(player, "%d " % nameid)
        time.sleep(PACE_S)
        return looks_exchange(player, CMD_DEPOSIT, (where if where is not None else 9000) + 2)[0]

    def heard_worn(player, seconds=VIEW_SETTLE_S):
        before = len(player.worn_frames)
        player.drain(seconds)
        return player.worn_frames[before:]

    def efst_events(player, since):
        return [(efst, state) for aid, efst, state in player.icons[since:] if aid == player.account_id]

    def effect_events(player, since):
        return [(effect, lit) for aid, lit, effect in player.hat_effects[since:] if aid == player.account_id]

    def last_state(events, key):
        found = [state for k, state in events if k == key]
        return found[-1] if found else None

    # L'autre compte de jeu du compte Moonlight connaît la collection, sans la garde-robe.
    b = WardrobePlayer(ACCOUNTS[1][0], ACCOUNTS[1][2], password, lengths)
    v, _ = looks_exchange(b, CMD_OPEN)
    vb, trace_b, _flags, _s = looks(b)
    check(v["result"] == "OK" and vb["result"] == "OK" and ZC_ARMORY_LOOK_WORN not in [o for o, _ in trace_b],
          "ArmTestB ouvre et demande la collection sans la garde-robe : aucun 0x0F88", (v["result"], vb["result"]))
    b.send_armory(CMD_CLOSE)
    b.drain(0.5)

    a = WardrobePlayer(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    c = WardrobePlayer(ACCOUNTS[2][0], ACCOUNTS[2][2], password, lengths)
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    c.drain(1.0)
    c.trace = []  # tout ce que l'observateur reçoit : il ne doit jamais voir un 0x0F88
    # Le styliste, la vente, et la carte sans costume du scénario.
    a.command("@reloadnpcfile " + WARDROBE_NPC)

    print("\n— La règle 41 —")
    check(a.rules.get(RULE_ARMORY_WARDROBE) == 1 and a.rules.get(RULE_ARMORY_LOOKS) == 1,
          "la règle 41 vaut 1, la règle 39 aussi", (a.rules.get(RULE_ARMORY_WARDROBE), a.rules.get(RULE_ARMORY_LOOKS)))

    print("\n— Sans l'annonce, rien —")
    v, trace = wear(a, PLACE_TOP, W_TOP[0])
    check(v["result"] == "NOT_OPEN" and worn_of(trace) == [], "LOOK_WEAR sans tenir l'armurerie : NOT_OPEN", v)
    v, _ = looks_exchange(a, CMD_OPEN)
    check(v["result"] == "OK", "ArmTestA ouvre", v["result"])
    results = [wear(a, PLACE_TOP, W_TOP[0])[0]["result"], remove(a, PLACE_TOP)[0]["result"], unlock(a, 1)[0]["result"]]
    check(results == ["FAIL"] * 3 and a.worn_frames == [], "sans l'annonce, LOOK_WEAR, LOOK_REMOVE et LOOK_UNLOCK : FAIL, aucun 0x0F88", results)
    v, trace, flags, sound = looks(a)
    check(v["result"] == "OK" and sound and worn_of(trace) == [] and not any(f & (LOOK_WEARABLE | LOOK_FLOORS) for f in flags.values()),
          "LOOKS sans le drapeau : la liste d'aujourd'hui, sans les bits neufs ni 0x0F88", (v, sound))
    v, trace, _flags, _s = looks(a, 0x02)
    check(v["result"] == "FAIL" and look_opcodes(trace) == [] and worn_of(trace) == [], "LOOKS avec un autre bit : FAIL, aucune trame", v)

    print("\n— L'annonce —")
    v, trace, flags, sound = looks(a, LOOKS_WARDROBE)
    order = [o for o, _ in trace if o in (ZC_ARMORY_LOOK_LIST, ZC_ARMORY_LOOK_WORN)]
    check(v["result"] == "OK" and sound and order.count(ZC_ARMORY_LOOK_WORN) == 1 and order[-1] == ZC_ARMORY_LOOK_WORN
          and worn_of(trace) == [[]], "LOOKS avec 0x01 : les 0x0F84, puis UN 0x0F88 vide, puis le verdict", (v, order, worn_of(trace)))
    head = LOOK_ACQUIRED | LOOK_WEARABLE | LOOK_FLOORS
    expected_flags = {W_TOP[1]: head, W_TWIN[1]: head, W_CAPE[1]: LOOK_ACQUIRED | LOOK_GARMENT | LOOK_WEARABLE,
                      W_NO_SPRITE[1]: LOOK_ACQUIRED | LOOK_WEARABLE, W_JOB[1]: head, W_JOB_MIXED[1]: head,
                      W_LOCKED[1]: LOOK_WEARABLE | LOOK_FLOORS}
    check({rep: flags.get(rep) for rep in expected_flags} == expected_flags,
          "les bits : une coiffe aux trois étages, une cape sans étage, un look sans sprite à aucune place ; portable "
          "si un costume du look permet le job", {rep: flags.get(rep) for rep in expected_flags})

    print("\n— Les refus de LOOK_WEAR —")
    cases = [("place 1", 1, W_TOP[0], None, "BAD_PLACE", 0), ("une épée", PLACE_TOP, 1101, None, "LOOK_NOT_IN_ALBUM", 0),
             ("un look non débloqué", PLACE_TOP, W_LOCKED[0], None, "LOOK_NOT_ACQUIRED", W_LOCKED[1]),
             ("une cape en coiffe", PLACE_TOP, W_CAPE[0], None, "BAD_PLACE", W_CAPE[1]),
             ("une coiffe en cape", PLACE_GARMENT, W_TOP[0], None, "BAD_PLACE", W_TOP[1]),
             ("un look sans sprite", PLACE_TOP, W_NO_SPRITE[0], None, "BAD_PLACE", W_NO_SPRITE[1]),
             ("une trame courte", PLACE_TOP, W_TOP[0], 9, "FAIL", 0)]
    for label, place, nameid, length, result, piece_no in cases:
        v, trace = wear(a, place, nameid, length)
        check((v["result"], v["piece_no"], v["count"]) == (result, piece_no, 0) and worn_of(trace) == [],
              "%s : %s, piece_no %d, aucun 0x0F88" % (label, result, piece_no), v)
    check(worn_rows(cur, char_a) == [], "rien en base", worn_rows(cur, char_a))

    print("\n— Porter aux trois étages et en cape —")
    stats_before = stats(a)
    v, trace = wear(a, PLACE_TOP, W_TOP[0])
    check((v["result"], v["piece_no"], v["count"]) == ("OK", W_TOP[1], 1) and worn_of(trace) == [[(PLACE_TOP, W_TOP[1], 0, 0)]],
          "coiffe haute : OK, le 0x0F88 avant le verdict", (v, worn_of(trace)))
    check(seen(PLACE_TOP) == W_TOP[2], "l'observateur la voit", c.view(a.account_id, PLACE_TOP))
    v, trace = wear(a, PLACE_TOP, W_TOP[0])
    check((v["result"], v["count"]) == ("OK", 0) and worn_of(trace) == [], "la même : OK, count 0, aucun 0x0F88", v)
    v, trace = wear(a, PLACE_MID, W_TWIN[0])
    check((v["result"], v["piece_no"]) == ("OK", W_TWIN[1]) and worn_of(trace) == [[(PLACE_TOP, W_TOP[1], 0, 0), (PLACE_MID, W_TWIN[1], 0, 0)]],
          "coiffe du milieu par un AUTRE costume du look : le représentant est porté, deux places à la fois", (v, worn_of(trace)))
    v, trace = wear(a, PLACE_LOW, W_LOW[0])
    v2, trace2 = wear(a, PLACE_GARMENT, W_CAPE[0])
    check(v["result"] == v2["result"] == "OK" and worn_of(trace2) == [[(PLACE_LOW, W_LOW[1], 0, 0), (PLACE_GARMENT, W_CAPE[1], 0, 0),
                                                                     (PLACE_TOP, W_TOP[1], 0, 0), (PLACE_MID, W_TWIN[1], 0, 0)]],
          "coiffe basse et cape : quatre places, par place croissante", worn_of(trace2))
    check([seen(p) for p in (PLACE_MID, PLACE_LOW, PLACE_GARMENT)] == [W_TWIN[2], W_LOW[2], W_CAPE[2]], "l'observateur voit les quatre",
          [c.view(a.account_id, p) for p in (PLACE_MID, PLACE_LOW, PLACE_GARMENT)])
    full = [(PLACE_LOW, W_LOW[1]), (PLACE_GARMENT, W_CAPE[1]), (PLACE_TOP, W_TOP[1]), (PLACE_MID, W_TWIN[1])]
    check(worn_rows(cur, char_a) == full, "`armory_look_worn` tient une ligne par place, au représentant", worn_rows(cur, char_a))
    a.drain(LOT28_SETTLE_S)
    check(moved(stats_before, stats(a)) == [], "un look ne porte aucun bonus (D37) : aucune caractéristique n'a bougé", moved(stats_before, stats(a)))
    a.command("@save")
    shown = {PLACE_TOP: W_TOP[2], PLACE_MID: W_TWIN[2], PLACE_LOW: W_LOW[2], PLACE_GARMENT: W_CAPE[2]}
    check(wait_char_view(cur, char_a, shown) == shown, "la vue enregistrée dans `char`, celle de l'écran de sélection, porte les looks",
          wait_char_view(cur, char_a, shown, 0))

    print("\n— Un vrai costume sous un look —")
    a.wear(bag_place(a, "%d " % W_REAL)[0], 0x400)
    check(bag_place(a, "%d " % W_REAL)[1] & 0x400 and seen(PLACE_TOP) == W_TOP[2] and seen(PLACE_MID) == W_TWIN[2],
          "le costume porté, le look passe au-dessus : l'observateur voit toujours les looks", bag_state(a))
    v, trace = remove(a, PLACE_TOP)
    check((v["result"], v["count"]) == ("OK", 1) and seen(PLACE_TOP) == views[W_REAL] and worn_of(trace)
          and (PLACE_TOP, W_TOP[1], 0, 0) not in worn_of(trace)[-1], "ôter le look haut : le costume se montre", (v, c.view(a.account_id, PLACE_TOP)))
    v, trace = remove(a, PLACE_TOP)
    check((v["result"], v["count"]) == ("OK", 0) and worn_of(trace) == [], "ôter une place vide : OK, count 0, aucun 0x0F88", v)
    a.take_off(bag_place(a, "%d " % W_REAL)[0])
    v, _ = wear(a, PLACE_TOP, W_TOP[0])
    check(v["result"] == "OK" and seen(PLACE_TOP) == W_TOP[2], "le costume ôté, le look revient", (v, c.view(a.account_id, PLACE_TOP)))

    print("\n— Un effet de chapeau qui survit au retrait d'un costume —")
    mark = len(a.hat_effects)
    v, _ = wear(a, PLACE_TOP, W_EFFECT[0])
    a.drain(VIEW_SETTLE_S)
    lit = {effect for effect, state in effect_events(a, mark) if state == 1}
    check(v["result"] == "OK" and len(lit) == 1, "le look à effet porté : son effet s'allume", effect_events(a, mark))
    effect = next(iter(lit)) if len(lit) == 1 else None
    item_place = bag_place(a, "%d " % W_EFFECT_ITEM)[0]
    a.wear(item_place, 0x800)
    mark = len(a.hat_effects)
    a.take_off(item_place)
    a.drain(VIEW_SETTLE_S)
    check(effect is not None and last_state(effect_events(a, mark), effect) in (None, 1),
          "un costume du même effet porté puis ôté : l'effet du look reste allumé", effect_events(a, mark))
    mark = len(a.hat_effects)
    v, _ = remove(a, PLACE_TOP)
    a.drain(VIEW_SETTLE_S)
    check(v["result"] == "OK" and last_state(effect_events(a, mark), effect) == 0, "le look ôté : l'effet s'éteint", effect_events(a, mark))
    a.wear(item_place, 0x800)
    v, _ = wear(a, PLACE_TOP, W_EFFECT[0])
    mark = len(a.hat_effects)
    v2, _ = remove(a, PLACE_TOP)
    a.drain(VIEW_SETTLE_S)
    check(v["result"] == v2["result"] == "OK" and last_state(effect_events(a, mark), effect) is None,
          "l'ordre inverse : le look ôté, l'effet que le costume porté nomme reste allumé", effect_events(a, mark))
    mark = len(a.hat_effects)
    a.take_off(item_place)
    a.drain(VIEW_SETTLE_S)
    check(last_state(effect_events(a, mark), effect) == 0, "puis le costume ôté l'éteint", effect_events(a, mark))

    print("\n— Un statut d'affichage —")
    mark = len(a.icons)
    v, _ = wear(a, PLACE_MID, W_STATUS[0])
    a.drain(VIEW_SETTLE_S)
    on = {efst for efst, state in efst_events(a, mark) if state == 1}
    check(v["result"] == "OK" and len(on) == 1, "le look au statut porté : une icône s'allume", efst_events(a, mark))
    mark = len(a.icons)
    v, _ = wear(a, PLACE_MID, W_TWIN[0])
    a.drain(VIEW_SETTLE_S)
    check(v["result"] == "OK" and len(on) == 1 and last_state(efst_events(a, mark), next(iter(on))) == 0,
          "un autre look à la même place : elle s'éteint", efst_events(a, mark))
    v, _ = wear(a, PLACE_TOP, W_TOP[0])

    print("\n— Masquer les costumes, et la carte sans costume —")
    a.send(CZ_CONFIG, struct.pack("<II", CONFIG_DISABLE_SHOWCOSTUMES, 1))
    told = heard_worn(a)
    check([seen(p) for p in (PLACE_TOP, PLACE_MID, PLACE_LOW, PLACE_GARMENT)] == [0, 0, 0, 0] and told == [],
          "le réglage posé : l'observateur ne voit plus aucun look ; l'état porté ne change pas, aucun 0x0F88",
          ([c.view(a.account_id, p) for p in (PLACE_TOP, PLACE_MID, PLACE_LOW, PLACE_GARMENT)], told))
    a.send(CZ_CONFIG, struct.pack("<II", CONFIG_DISABLE_SHOWCOSTUMES, 0))
    check([seen(p) for p in (PLACE_TOP, PLACE_MID, PLACE_LOW, PLACE_GARMENT)] == [W_TOP[2], W_TWIN[2], W_LOW[2], W_CAPE[2]],
          "levé : ils reviennent", [c.view(a.account_id, p) for p in (PLACE_TOP, PLACE_MID, PLACE_LOW, PLACE_GARMENT)])

    def warp(player, where):
        player.trace = []
        player.command("@warp " + where)
        deadline = time.monotonic() + 10
        while ZC_CHANGE_MAP not in [o for o, _ in player.trace] and time.monotonic() < deadline:
            player.drain(0.3)
        player.trace = None
        player.send(0x007D)
        player.drain(1.0)

    warp(a, NOCOSTUME_MAP)
    a.command("@save")
    hidden = {PLACE_TOP: 0, PLACE_MID: 0, PLACE_LOW: 0, PLACE_GARMENT: 0}
    check(wait_char_view(cur, char_a, hidden) == hidden, "sur %s (nocostume), la vue enregistrée n'a aucun look" % NOCOSTUME_MAP,
          wait_char_view(cur, char_a, hidden, 0))
    mark = len(a.sprites)
    v, trace = remove(a, PLACE_MID)
    v2, trace2 = wear(a, PLACE_MID, W_TWIN[0])
    a.drain(VIEW_SETTLE_S)
    own = [(kind, value) for aid, kind, value in a.sprites[mark:] if aid == a.account_id and value != 0]
    check(v["result"] == v2["result"] == "OK" and worn_of(trace2) and (PLACE_MID, W_TWIN[1], 0, 0) in worn_of(trace2)[-1] and own == [],
          "y ôter puis porter un look : OK, le 0x0F88 le dit, aucune vue ne se montre", (v, v2, own))
    warp(a, "%s %d %d" % START)
    a.command("@save")
    check(wait_char_view(cur, char_a, shown) == shown, "revenu sur %s, la vue enregistrée porte de nouveau les quatre looks" % START[0],
          wait_char_view(cur, char_a, shown, 0))
    c.drain(VIEW_SETTLE_S)

    print("\n— La reprise à la connexion —")
    a.cut()
    check(wait_char_offline(cur, char_a, 30), "ArmTestA se déconnecte")
    check(wait_char_view(cur, char_a, shown) == shown, "la sauvegarde de sortie garde les looks dans `char`", wait_char_view(cur, char_a, shown, 0))
    a = WardrobePlayer(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.drain(1.0)
    v, _ = looks_exchange(a, CMD_OPEN)
    v2, _ = looks_exchange(a, CMD_WITHDRAW, 999999)
    check(v["result"] == "OK" and a.worn_frames == [], "revenue : aucun 0x0F88 avant son LOOKS", a.worn_frames)
    a.command("@save")
    check(wait_char_view(cur, char_a, shown) == shown, "la vue se pose au chargement, sans le client", wait_char_view(cur, char_a, shown, 0))
    last_looks.pop(a.name, None)
    v, trace, flags, _s = looks(a, LOOKS_WARDROBE)
    check(worn_of(trace) == [[(PLACE_LOW, W_LOW[1], 0, 0), (PLACE_GARMENT, W_CAPE[1], 0, 0), (PLACE_TOP, W_TOP[1], 0, 0), (PLACE_MID, W_TWIN[1], 0, 0)]],
          "son LOOKS annoncé : l'état porté relu de la base", worn_of(trace))

    print("\n— Le job —")
    v, _ = wear(a, PLACE_LOW, W_JOB[0])
    check(v["result"] == "OK" and seen(PLACE_LOW) == W_JOB[2], "Novice, ArmTestA porte en bas un look interdit au seul Summoner", v)
    mark = len(a.worn_frames)
    a.command("@job %d" % JOB_SUMMONER)
    a.drain(2.0)
    told = a.worn_frames[mark:]
    check(told and told[-1] is not None and (PLACE_LOW, W_JOB[1], 0, WORN_HIDDEN_JOB) in told[-1], "devenue Summoner : un 0x0F88 seul, la place basse HIDDEN_JOB", told)
    check(seen(PLACE_LOW) == 0 and seen(PLACE_TOP) == W_TOP[2], "l'observateur ne voit plus le look du bas, toujours celui du haut",
          (c.view(a.account_id, PLACE_LOW), c.view(a.account_id, PLACE_TOP)))
    v, trace = wear(a, PLACE_MID, W_JOB[0])
    check((v["result"], v["piece_no"]) == ("LOOK_JOB", W_JOB[1]) and worn_of(trace) == [], "le porter au milieu : LOOK_JOB", v)
    v, trace, flags, _s = looks(a, LOOKS_WARDROBE)
    check(flags.get(W_JOB[1], 0) & LOOK_WEARABLE == 0 and flags.get(W_TOP[1], 0) & LOOK_WEARABLE, "LOOKS : le look interdit perd WEARABLE, les autres le gardent",
          (flags.get(W_JOB[1]), flags.get(W_TOP[1])))
    check(worn_rows(cur, char_a)[0] == (PLACE_LOW, W_JOB[1]), "la place reste en base", worn_rows(cur, char_a))
    mark = len(a.worn_frames)
    a.command("@job 0")
    a.drain(2.0)
    told = a.worn_frames[mark:]
    check(told and told[-1] is not None and (PLACE_LOW, W_JOB[1], 0, 0) in told[-1] and seen(PLACE_LOW) == W_JOB[2],
          "de nouveau Novice : le look du bas se montre", (told, c.view(a.account_id, PLACE_LOW)))
    v, _ = wear(a, PLACE_LOW, W_LOW[0])

    print("\n— Le styliste : le dernier geste l'emporte —")
    mark = len(a.worn_frames)
    line = a.command("@wardq pose top %d" % STYLIST_VIEW, until="wardq pose :")[-1]
    a.drain(VIEW_SETTLE_S)
    told = a.worn_frames[mark:]
    check(line.endswith("DONE") and told and told[-1] is not None and (PLACE_TOP, 0, STYLIST_VIEW, 0) in told[-1] and seen(PLACE_TOP) == STYLIST_VIEW,
          "le styliste pose un transmog en haut : le look s'en va, un 0x0F88 seul le dit, l'observateur voit le transmog", (line, told))
    check((PLACE_TOP, W_TOP[1]) not in worn_rows(cur, char_a), "la place haute quitte la base", worn_rows(cur, char_a))
    v, trace = wear(a, PLACE_TOP, W_TOP[0])
    check(v["result"] == "OK" and worn_of(trace) and (PLACE_TOP, W_TOP[1], 0, 0) in worn_of(trace)[-1] and seen(PLACE_TOP) == W_TOP[2],
          "porter un look en haut efface le transmog : le look se montre", (v, worn_of(trace)))
    a.command("@save")
    time.sleep(1.0)
    cur.execute("SELECT COALESCE(MAX(`value`), 0) FROM `char_reg_num` WHERE `char_id` = %s AND `key` = 'TransmogTop'", (char_a,))
    check(cur.fetchone()[0] == 0, "la variable TransmogTop est à 0")
    # La remise à zéro pose le setlook de la coiffe normale portée : il en faut une.
    hat_place = bag_place(a, "%d " % W_HAT[0])[0]
    a.wear(hat_place, 0x100)
    check(bag_place(a, "%d " % W_HAT[0])[1] & 0x100 and seen(PLACE_TOP) == W_TOP[2], "une coiffe normale portée en haut, sous le look",
          (bag_state(a), c.view(a.account_id, PLACE_TOP)))
    mark = len(a.worn_frames)
    line = a.command("@wardq reset top", until="wardq reset :")[-1]
    a.drain(VIEW_SETTLE_S)
    told = a.worn_frames[mark:]
    check(line.endswith("DONE") and told == [] and seen(PLACE_TOP) == W_TOP[2] != W_HAT[1],
          "remettre le transmog à zéro laisse le look se montrer, et non la vue %d de la coiffe" % W_HAT[1], (line, told, c.view(a.account_id, PLACE_TOP)))
    a.take_off(bag_place(a, "%d " % W_HAT[0])[0])

    print("\n— La cadence —")
    for _ in range(TOO_FAST_FLOOD):
        a.send_armory(CMD_LOOK_REMOVE, 1)
    # Un refus de cadence a lui-même sa cadence : certains gestes n'ont aucun verdict.
    got = []
    while True:
        try:
            got.append(looks_exchange_read(a, CMD_LOOK_REMOVE, timeout=FLOOD_QUIET_S)[0]["result"])
        except TimeoutError:
            break
    check("TOO_FAST" in got and set(got) <= {"BAD_PLACE", "TOO_FAST"}, "%d LOOK_REMOVE d'un coup : la cadence en refuse" % TOO_FAST_FLOOD, got)
    time.sleep(2.0)

    print("\n— Les refus de LOOK_UNLOCK —")
    pieces = {}
    for nameid in (U_ALREADY, U_BOUND, U_AWAY, U_NOT_COSTUME):
        v = deposit(a, nameid)
        pieces[nameid] = v["piece_no"]
        check(v["result"] == "OK", "ranger %d" % nameid, v)
    time.sleep(SET_PACE_S)
    created = a.set_cmd(CMD_SET_CREATE, KIND_COSTUME, set_name("Away"))
    time.sleep(PACE_S)
    placed = a.set_cmd(CMD_SET_PLACE, created["piece_no"] | (COSTUME + LOOK_SET_PLACE_TOP) << 16, struct.pack("<I", pieces[U_AWAY]))
    time.sleep(SET_PACE_S)
    taken = a.set_cmd(CMD_SET_TAKE, created["piece_no"])
    check(created["result"] == placed["result"] == taken["result"] == "OK", "un set cite une pièce sortie", (created, placed, taken))
    mark = log_last_id(cur)
    for label, piece_no, result in [("aucune pièce", 999999, "NO_PIECE"), ("une pièce sortie", pieces[U_AWAY], "PIECE_AWAY"),
                                    ("l'épée", pieces[U_NOT_COSTUME], "LOOK_NOT_IN_ALBUM"), ("une pièce liée", pieces[U_BOUND], "BOUND"),
                                    ("un look déjà débloqué", pieces[U_ALREADY], "LOOK_ALREADY")]:
        v, trace = unlock(a, piece_no)
        check((v["result"], v["piece_no"], v["count"]) == (result, piece_no, 0) and ZC_ARMORY_PIECE not in [o for o, _ in trace]
              and parse_look_news(trace) == [], "%s : %s, rien d'envoyé" % (label, result), v)
    cur.execute("SELECT `bound` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, pieces[U_ALREADY]))
    check(cur.fetchone()[0] == 0 and log_rows(cur, mark, USER_SHARED) == [], "rien n'est lié, rien au journal")

    print("\n— Une pièce qui entre encore ne se lie pas —")
    pid = char_server_pid()
    check(pid is not None, "le char-server d'essai est trouvé par son port", pid)
    time.sleep(1.0)  # les accusés des dépôts d'avant sont venus : le sac est sauvegardé
    SETTLE = False
    with Frozen(pid):
        v = deposit(a, W_LOCKED[0])
        piece_no = pieces[W_LOCKED[0]] = v["piece_no"]
        started = time.monotonic()
        v2, trace = unlock(a, piece_no)
        waited = time.monotonic() - started
        cur.execute("SELECT `state`, `bound` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, piece_no))
        raw = cur.fetchone()
    SETTLE = True
    check(v["result"] == "OK", "char-server suspendu, ranger %d : sa ligne entre" % W_LOCKED[0], v)
    check((v2["result"], v2["count"]) == ("PIECE_AWAY", 0) and waited >= UNLOCK_WAIT_S and ZC_ARMORY_PIECE not in [o for o, _ in trace]
          and raw == (TRANSIT_ENTERING, 0), "la débloquer aussitôt : elle attend l'accusé, puis PIECE_AWAY ; la ligne entre encore, non liée",
          (v2, round(waited, 2), raw))
    settle(cur)
    time.sleep(1.0)

    print("\n— Débloquer —")
    b.drain(0.3)
    time.sleep(PACE_S)
    v, _ = looks_exchange(a, CMD_WITHDRAW, piece_no)
    check(v["result"] == "OK", "ArmTestA la reprend au sac", v)
    settle(cur)
    v = deposit(a, W_LOCKED[0])
    piece_no = v["piece_no"]
    mark = log_last_id(cur)
    # Aussitôt après le dépôt : le déblocage attend l'accusé qui range la pièce.
    v, trace = looks_exchange(a, CMD_LOOK_UNLOCK, piece_no)
    order = [o for o, _ in trace if o in (ZC_ARMORY_PIECE, ZC_ARMORY_LOOK)]
    entry = [parse_entry(d, 4) for o, d in trace if o == ZC_ARMORY_PIECE]
    bind = [ENTRY.unpack_from(d, 4)[ENTRY_BIND_FIELD] for o, d in trace if o == ZC_ARMORY_PIECE]
    check((v["result"], v["piece_no"], v["count"]) == ("OK", piece_no, 1) and order == [ZC_ARMORY_PIECE, ZC_ARMORY_LOOK]
          and entry and entry[0]["piece_no"] == piece_no and bind == [2] and parse_look_news(trace)[0][1] == [W_LOCKED[1]],
          "LOOK_UNLOCK : OK ; la pièce liée (bindOnEquipType 2), puis le look appris, puis le verdict", (v, order, bind, parse_look_news(trace)))
    cur.execute("SELECT `bound`, `state` FROM `armory_piece` WHERE `user_id` = %s AND `piece_no` = %s", (USER_SHARED, piece_no))
    check(cur.fetchone() == (BOUND_ACCOUNT, 0), "la ligne de la pièce : liée au compte, toujours rangée")
    cur.execute("SELECT `account_id`, `char_id`, `bound_unique_id` FROM `armory_look` WHERE `user_id` = %s AND `nameid` = %s", (USER_SHARED, W_LOCKED[1]))
    check(cur.fetchall() == ((account_a, char_a, uid_of[W_LOCKED[0]]),), "la ligne du look naît, avec l'exemplaire lié")
    lines = log_rows(cur, mark, USER_SHARED)
    check([(l["name"], l["piece_no"], l["detail"]) for l in lines] == [("LOOK_UNLOCK", piece_no, W_LOCKED[1])], "une ligne LOOK_UNLOCK au journal",
          [(l["name"], l["piece_no"], l["detail"]) for l in lines])
    b.trace = []
    b.drain(1.0)
    check([news[1] for news in parse_look_news(b.trace)] == [[W_LOCKED[1]]], "ArmTestB, en jeu, l'apprend", parse_look_news(b.trace))
    b.trace = None
    v, _ = unlock(a, piece_no)
    check(v["result"] == "BOUND", "la débloquer encore : BOUND", v)
    v, trace = wear(a, PLACE_TOP, W_LOCKED[0])
    check(v["result"] == "OK" and seen(PLACE_TOP) == W_LOCKED[2], "le look débloqué se porte", v)

    print("\n— La pièce liée ne s'échange ni ne se vend —")
    time.sleep(PACE_S)
    v, _ = looks_exchange(a, CMD_WITHDRAW, piece_no)
    where, _ = bag_place(a, "%d " % W_LOCKED[0])
    # Le témoin : un costume libre du même sac, que l'échange et la vente acceptent.
    control, _ = bag_place(a, "%d " % W_REAL)
    check(v["result"] == "OK" and where is not None and control is not None, "ArmTestA la reprend au sac", (v, where, control))
    a.command("@adjgroup 0")
    a.send(CZ_TRADE_REQUEST, struct.pack("<I", c.account_id))
    c.drain(1.0)
    c.send(CZ_TRADE_ANSWER, struct.pack("<B", TRADE_ACCEPT))
    a.drain(1.0)
    a.send(CZ_TRADE_ADD, struct.pack("<Hi", where + 2, 1))
    a.send(CZ_TRADE_ADD, struct.pack("<Hi", control + 2, 1))
    a.drain(1.0)
    added = [struct.unpack_from("<HB", d, 2) for o, d in a.trade_frames if o == ZC_TRADE_ADDED]
    check(added == [(where + 2, EXITEM_ADD_FAILED_CLOSED), (control + 2, EXITEM_ADD_SUCCEED)],
          "un joueur sans droit d'échanger un objet lié : la pièce est refusée à l'échange, le témoin passe", added)
    a.send(CZ_TRADE_CANCEL)
    a.drain(0.5)
    c.drain(0.5)
    line = a.command("@wardq sell", until="wardq sell :")[-1]
    a.drain(1.0)
    sellable = [[struct.unpack_from("<H", d, 4 + 10 * i)[0] for i in range((len(d) - 4) // 10)] for o, d in a.trade_frames if o == ZC_SELL_LIST]
    check(line.endswith("DONE") and sellable and where + 2 not in sellable[-1] and control + 2 in sellable[-1],
          "la vente d'une boutique : la pièce n'est pas dans la liste, le témoin oui", (line, sellable))
    a.send(CZ_SELL, struct.pack("<HHi", 4 + 6, where + 2, 1))
    a.drain(1.0)
    sold = [d[2] for o, d in a.trade_frames if o == ZC_SELL_RESULT]
    check(bool(sold) and sold[-1] != 0, "la vendre quand même : refusé", sold)
    time.sleep(PACE_S)
    v, _ = looks_exchange(a, CMD_DEPOSIT, where + 2)
    check(v["result"] == "OK", "elle était toujours au sac, et se range de nouveau, liée", v)
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)

    print("\n— Chez un autre compte de jeu du compte Moonlight —")
    v, _ = looks_exchange(b, CMD_OPEN)
    time.sleep(PACE_S)
    v2, _ = looks_exchange(b, CMD_WITHDRAW, deposit_no(cur, uid_of[W_LOCKED[0]]))
    check(v["result"] == v2["result"] == "OK", "ArmTestB l'ouvre et la reprend", (v, v2))
    b.cut()
    check(wait_char_offline(cur, char_b, 30), "ArmTestB se déconnecte")
    cur.execute("SELECT `bound` FROM `inventory` WHERE `char_id` = %s AND `unique_id` = %s", (char_b, uid_of[W_LOCKED[0]]))
    check(cur.fetchall() == ((BOUND_ACCOUNT,),), "elle est au sac d'ArmTestB, liée au compte")

    print("\n— Au chargement : un look que le compte ne sait plus, un transmog sous un look —")
    a.cut()
    check(wait_char_offline(cur, char_a, 30), "ArmTestA se déconnecte")
    cur.execute("DELETE FROM `armory_look` WHERE `user_id` = %s AND `nameid` = %s", (USER_SHARED, W_LOCKED[1]))
    cur.execute("INSERT INTO `char_reg_num` (`char_id`, `key`, `index`, `value`) VALUES (%s, 'TransmogMid', 0, %s)"
                " ON DUPLICATE KEY UPDATE `value` = VALUES(`value`)", (char_a, STYLIST_VIEW))
    rows = worn_rows(cur, char_a)
    check((PLACE_TOP, W_LOCKED[1]) in rows and (PLACE_MID, W_TWIN[1]) in rows, "en base : le look débloqué en haut, un look au milieu", rows)
    a = WardrobePlayer(ACCOUNTS[0][0], ACCOUNTS[0][2], password, lengths)
    a.drain(1.0)
    v, _ = looks_exchange(a, CMD_OPEN)
    a.command("@save")
    reloaded = {PLACE_TOP: 0, PLACE_LOW: W_LOW[2], PLACE_GARMENT: W_CAPE[2]}
    check(wait_char_view(cur, char_a, reloaded) == reloaded, "la vue enregistrée n'a plus le look que le compte ne sait plus",
          wait_char_view(cur, char_a, reloaded, 0))
    last_looks.pop(a.name, None)
    v, trace, _flags, _s = looks(a, LOOKS_WARDROBE)
    check(v["result"] == "OK" and worn_of(trace) == [[(PLACE_LOW, W_LOW[1], 0, 0), (PLACE_GARMENT, W_CAPE[1], 0, 0), (PLACE_MID, 0, STYLIST_VIEW, 0)]],
          "le 0x0F88 : aucun look en haut ; au milieu le transmog seul", worn_of(trace))
    rows = worn_rows(cur, char_a)
    check((PLACE_TOP, W_LOCKED[1]) in rows and all(place != PLACE_MID for place, _n in rows),
          "la ligne du haut reste en base, celle du milieu, sous le transmog, s'efface", rows)
    v, trace = remove(a, PLACE_TOP)
    check((v["result"], v["count"]) == ("OK", 1) and worn_of(trace) and all(entry[0] != PLACE_TOP for entry in worn_of(trace)[-1])
          and all(place != PLACE_TOP for place, _n in worn_rows(cur, char_a)),
          "ôter la place haute, que la session ne montrait pas : count 1, sa ligne s'efface, le 0x0F88 part", (v, worn_of(trace)))
    a.send_armory(CMD_CLOSE)
    a.drain(0.5)

    print("\n— L'observateur n'a jamais reçu de 0x0F88 —")
    check(ZC_ARMORY_LOOK_WORN not in [o for o, _ in c.trace], "ArmTestC, qui n'a rien annoncé, n'en a reçu aucun")
    c.trace = None

    a.cut()
    c.cut()
    for char_id in (char_a, char_c):
        wait_char_offline(cur, char_id, 30)
    cur.execute("DELETE FROM `char_reg_num` WHERE `char_id` = %s AND `key` LIKE 'Transmog%%'", (char_a,))
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


WARDROBE_SQL = "sql-files/armory_wardrobe.sql"
WARDROBE_COLUMN_OFF = "nameid_lot27"  # le nom que prend `armory_look_worn`.`nameid` le temps d'un démarrage sans elle
GESTURES_COLUMN_OFF = "time_lot27"  # le nom que prend `armory_log`.`time` le temps d'un démarrage aux gestes fermés


def sql_statements(path):
    """Les instructions d'un fichier SQL du dépôt, sans ses commentaires."""
    text = "\n".join(line for line in (REPO / path).read_text(encoding="latin-1").splitlines() if not line.lstrip().startswith("--"))
    return [statement.strip() for statement in text.split(";") if statement.strip()]


def cmd_lot27_boot(args):
    """Le démarrage de la garde-robe. `install` joue sql-files/armory_wardrobe.sql dans la base d'essai, deux fois ;
    `break` renomme la colonne `nameid` d'`armory_look_worn` ; `check`, le map-server démarré, vérifie que la garde-robe est fermée et que
    la collection sert ; `restore` rend le nom."""
    conn = db_connect()
    cur = conn.cursor()
    cur.execute("SELECT DATABASE()")
    if cur.fetchone()[0] != TEST_DATABASE:
        sys.exit("lot27-boot ne touche que la base d'essai")
    if args.stage == "install":
        for _ in range(2):
            for statement in sql_statements(WARDROBE_SQL):
                cur.execute(statement)
        cur.execute("SHOW COLUMNS FROM `armory_look` LIKE 'bound_unique_id'")
        column = cur.fetchone()
        cur.execute("SHOW INDEX FROM `armory_look_worn` WHERE `Key_name` = 'PRIMARY'")
        key = [row[4] for row in cur.fetchall()]
        print("%s joué deux fois : colonne %s, clé %s" % (WARDROBE_SQL, column[:2] if column else None, key))
        return 0 if column and key == ["char_id", "place"] else 1
    cur.execute("SHOW COLUMNS FROM `armory_log` LIKE %s", (GESTURES_COLUMN_OFF,))
    gestures_broken = bool(cur.fetchone())
    if args.stage == "break-gestures":
        if gestures_broken:
            sys.exit("la colonne est déjà renommée : lancer `lot27-boot restore`")
        cur.execute("ALTER TABLE `armory_log` RENAME COLUMN `time` TO `%s`" % GESTURES_COLUMN_OFF)
        print("`armory_log`.`time` renommée. Lancer le map-server, puis : lot27-boot check-gestures")
        return 0
    if args.stage == "check-gestures":
        check = Check()
        a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], SECRET_FILE.read_text(encoding="ascii").strip(), load_lengths())
        a.drain(1.0)
        results = [looks_exchange(a, CMD_OPEN)[0]["result"]]
        for cmd, arg in ((CMD_LOOK_WEAR, PLACE_TOP), (CMD_LOOK_REMOVE, PLACE_TOP), (CMD_LOOK_UNLOCK, 1)):
            time.sleep(PACE_S)
            results.append(looks_exchange(a, cmd, arg)[0]["result"])
        check(results == ["UNAVAILABLE"] * 4, "les gestes de l'armurerie fermés : OPEN, LOOK_WEAR, LOOK_REMOVE, LOOK_UNLOCK rendent UNAVAILABLE", results)
        a.cut()
        print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
        return 1 if check.failed else 0
    cur.execute("SHOW COLUMNS FROM `armory_look_worn` LIKE %s", (WARDROBE_COLUMN_OFF,))
    broken = bool(cur.fetchone())
    if args.stage == "break":
        if broken:
            sys.exit("la colonne est déjà renommée : lancer `lot27-boot restore`")
        cur.execute("ALTER TABLE `armory_look_worn` RENAME COLUMN `nameid` TO `%s`" % WARDROBE_COLUMN_OFF)
        print("`armory_look_worn`.`nameid` renommée. Lancer le map-server, puis : lot27-boot check")
        return 0
    if args.stage == "restore":
        if broken:
            cur.execute("ALTER TABLE `armory_look_worn` RENAME COLUMN `%s` TO `nameid`" % WARDROBE_COLUMN_OFF)
        if gestures_broken:
            cur.execute("ALTER TABLE `armory_log` RENAME COLUMN `%s` TO `time`" % GESTURES_COLUMN_OFF)
        print("colonnes %s" % ("rendues" if broken or gestures_broken else "déjà là"))
        return 0
    check = Check()
    a = Player(ACCOUNTS[0][0], ACCOUNTS[0][2], SECRET_FILE.read_text(encoding="ascii").strip(), load_lengths())
    a.send(0x0F24, struct.pack("<HI", 8, 0))
    a.drain(1.0)
    check(a.rules.get(RULE_ARMORY_WARDROBE) == 0 and a.rules.get(RULE_ARMORY_LOOKS) == 1,
          "la table n'a plus sa forme : la règle 41 vaut 0, la collection reste ouverte (règle 39 à 1)",
          (a.rules.get(RULE_ARMORY_WARDROBE), a.rules.get(RULE_ARMORY_LOOKS)))
    v, _ = looks_exchange(a, CMD_OPEN)
    v_bit, trace_bit = looks_exchange(a, CMD_LOOKS, LOOKS_WARDROBE)
    time.sleep(LOOKS_PACE_S)
    v_plain, trace_plain = looks_exchange(a, CMD_LOOKS)
    check(v["result"] == "OK" and v_bit["result"] == "FAIL" and look_opcodes(trace_bit) == [] and v_plain["result"] == "OK"
          and parse_look_list(trace_plain)[3], "LOOKS avec 0x01 : FAIL ; sans lui, la collection", (v, v_bit, v_plain))
    results = []
    for cmd, arg in ((CMD_LOOK_WEAR, PLACE_TOP), (CMD_LOOK_REMOVE, PLACE_TOP), (CMD_LOOK_UNLOCK, 1)):
        time.sleep(PACE_S)
        results.append(looks_exchange(a, cmd, arg)[0]["result"])
    check(results == ["UNAVAILABLE"] * 3, "LOOK_WEAR, LOOK_REMOVE, LOOK_UNLOCK : UNAVAILABLE", results)
    check(ZC_ARMORY_LOOK_WORN not in [o for o, _ in trace_bit + trace_plain], "aucun 0x0F88")
    a.cut()
    print("\n%d contrôle(s), %d échec(s)." % (check.count, check.failed))
    return 1 if check.failed else 0


def deposit_no(cur, unique_id):
    """Le numéro de la pièce rangée de cet exemplaire, 0 s'il n'y en a pas."""
    settle(cur)
    cur.execute("SELECT `piece_no` FROM `armory_piece` WHERE `user_id` = %s AND `unique_id` = %s AND `state` = 0", (USER_SHARED, unique_id))
    found = cur.fetchall()
    return found[0][0] if len(found) == 1 else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("prepare").set_defaults(func=cmd_prepare)
    sub.add_parser("lot1").set_defaults(func=cmd_lot1)
    sub.add_parser("lot2").set_defaults(func=cmd_lot2)
    sub.add_parser("lot3").set_defaults(func=cmd_lot3)
    sub.add_parser("lot4").set_defaults(func=cmd_lot4)
    sub.add_parser("lot4b").set_defaults(func=cmd_lot4b)
    sub.add_parser("lot4t").set_defaults(func=cmd_lot4t)
    sub.add_parser("lot4t2").set_defaults(func=cmd_lot4t2)
    sub.add_parser("lot4q").set_defaults(func=cmd_lot4q)
    sub.add_parser("lot4c").set_defaults(func=cmd_lot4c)
    sub.add_parser("lot12").set_defaults(func=cmd_lot12)
    sub.add_parser("lot4s").set_defaults(func=cmd_lot4s)
    sub.add_parser("lot14").set_defaults(func=cmd_lot14)
    album = sub.add_parser("lot15")
    album.add_argument("--log", help="la sortie du map-server, pour lire sa ligne de démarrage")
    album.set_defaults(func=cmd_lot15)
    sub.add_parser("lot19").set_defaults(func=cmd_lot19)
    sub.add_parser("lot21").set_defaults(func=cmd_lot21)
    sub.add_parser("lot26").set_defaults(func=cmd_lot26)
    sub.add_parser("lot28").set_defaults(func=cmd_lot28)
    sub.add_parser("lot27").set_defaults(func=cmd_lot27)
    wardrobe_boot = sub.add_parser("lot27-boot")
    wardrobe_boot.add_argument("stage", choices=("install", "break", "restore", "check", "break-gestures", "check-gestures"))
    wardrobe_boot.set_defaults(func=cmd_lot27_boot)
    schema_boot = sub.add_parser("lot26-boot")
    schema_boot.add_argument("stage", choices=("break", "restore", "check"))
    schema_boot.set_defaults(func=cmd_lot26_boot)
    style_boot = sub.add_parser("lot21-boot")
    style_boot.add_argument("stage", choices=("break", "restore", "check"))
    style_boot.set_defaults(func=cmd_lot21_boot)
    family_boot = sub.add_parser("lot14-boot")
    family_boot.add_argument("stage", choices=("break", "restore", "check"))
    family_boot.set_defaults(func=cmd_lot14_boot)
    broken =sub.add_parser("lot4c-boot")
    broken.add_argument("stage", choices=("break", "restore"))
    broken.set_defaults(func=cmd_lot4c_boot)
    boot = sub.add_parser("lot4t-boot")
    boot.add_argument("stage", choices=("pose", "check"))
    boot.set_defaults(func=cmd_lot4t_boot)
    capture = sub.add_parser("capture")
    capture.add_argument("path", help="le fichier où écrire la capture, hors des dépôts")
    capture.add_argument("--scenario", choices=("lot3", "lot19", "lot21"), default="lot3",
                         help="lot3 : ranger, retirer, jouer un set ; lot19 : l'étoile et la copie d'un set ; "
                              "lot21 : les gestes groupés, la marque, le verrou et l'ordre des sets, le journal")
    capture.set_defaults(func=cmd_capture)
    sub.add_parser("clean").set_defaults(func=cmd_clean)
    args = parser.parse_args()
    sys.exit(args.func(args) or 0)


if __name__ == "__main__":
    main()
