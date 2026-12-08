#!/usr/bin/env python3
"""Refuse un costume qui pourrait donner quoi que ce soit au jeu (D37 : un costume est esthétique).

Lit la base d'objets comme le map-server la charge : db/item_db.yml puis ses imports, dans l'ordre. Les fiches
d'un même objet se fusionnent comme chez lui : une fiche plus tardive ajoute ou ôte des emplacements, et
remplace les autres champs. Un objet est un costume dès qu'un de ses emplacements en est un.

Un costume est refusé :
  - s'il porte un champ d'avantage : Attack, MagicAttack, Defense, Range, Slots, Refineable, Gradable ;
  - s'il n'est pas une armure (Type: Armor) ;
  - s'il mêle un emplacement de costume et un emplacement qui n'en est pas un ;
  - si un de ses scripts (Script, EquipScript, UnEquipScript) emploie un mot hors de cette liste :
      hateffect ;
      sc_start, sc_start2, sc_start4, sc_end d'un effet d'affichage, ceux de COSTUME_EFFECTS ;
      autobonus, autobonus2, autobonus3 dont la part de bonus est vide (« {} »), écrite en chaîne comme le
        déclenchement, et dont le déclenchement n'emploie que active_transform ou transform sans statut,
        specialeffect2, et les sc_start et sc_end d'un effet d'affichage ;
  - si un argument appelle une commande ou lit une variable : seuls y passent les nombres, les chaînes, les
    constantes (qui commencent par une capitale), true et false ;
  - s'il est nommé, par son AegisName, dans une table qui donne quelque chose à un objet, lue elle aussi avec
    ses imports : pièce d'un ensemble (db/item_combos.yml), cible d'un groupe d'enchantement
    (db/item_enchant.yml), objet de départ ou résultat d'une réforme (db/item_reform.yml), cible d'une
    amélioration (db/laphine_upgrade.yml).

Le map-server joue un costume comme toute autre pièce : ses champs, ses scripts, ses ensembles. C'est la base
qui tient la règle, et cet outil qui la vérifie ; il ne lit rien d'autre que db/.

Code de sortie 1 si un costume est refusé, avec l'objet, son fichier, sa ligne et la raison. N'écrit rien.
"""

import argparse
import re
import sys
from pathlib import Path

import yaml

# Le serveur lit les emplacements sans égard à la casse : ils se comparent en minuscules.
COSTUME_PLACES = {"costume_head_top", "costume_head_mid", "costume_head_low", "costume_garment"}
PLACE_GROUPS = {"costume_head": {"costume_head_top", "costume_head_mid", "costume_head_low"}}
ADVANTAGE_FIELDS = ("Attack", "MagicAttack", "Defense", "Range", "Slots", "Refineable", "Gradable")
SCRIPT_FIELDS = ("Script", "EquipScript", "UnEquipScript")
APPEARANCE_COMMANDS = {"hateffect"}
STATUS_COMMANDS = {"sc_start", "sc_start2", "sc_start4", "sc_end"}
AUTOBONUS_COMMANDS = {"autobonus", "autobonus2", "autobonus3"}
TRANSFORM_COMMANDS = {"active_transform", "transform"}
TRIGGER_COMMANDS = {"specialeffect2"}
# Les statuts qu'un costume peut poser ou ôter : des effets d'affichage, que rien ne lit au combat ni au calcul.
# Un costume neuf qui veut un autre effet l'ajoute ici, après avoir vérifié qu'il n'est qu'affichage.
COSTUME_EFFECTS = {
    "STRANGELIGHTS", "MOONSTAR", "SUPER_STAR", "DECORATION_OF_MUSIC", "HAT_EFFECT",
    "LJOSALFAR", "MAPLE_FALLS", "MERMAID_LONGING", "TIME_ACCESSORY", "FSTONE",
}
# Le rang de la chaîne de déclenchement parmi les arguments d'un autobonus, le même pour les trois.
TRIGGER_ARGUMENT = 4
ARGUMENT_WORDS = {"true", "false"}
# Le serveur est pré-renouveau (src/config/renewal.hpp) : un import réservé au renouveau est sauté.
SERVER_MODE = "Prerenewal"


class LineLoader(yaml.SafeLoader):
    """Garde la ligne de chaque fiche, pour la citer."""


def _mapping_with_line(loader, node, deep=False):
    mapping = yaml.SafeLoader.construct_mapping(loader, node, deep=deep)
    mapping["__line__"] = node.start_mark.line + 1
    return mapping


LineLoader.add_constructor(yaml.resolver.BaseResolver.DEFAULT_MAPPING_TAG, _mapping_with_line)


def load_chain(root, path):
    """Les corps d'une table YAML du serveur et de ses imports, dans l'ordre où il les lit : [(chemin, Body)]."""
    doc = yaml.load((root / path).read_text(encoding="utf-8", errors="replace"), Loader=LineLoader) or {}
    found = [(path, doc.get("Body") or [])]
    for imported in (doc.get("Footer") or {}).get("Imports") or []:
        if imported.get("Mode", SERVER_MODE) == SERVER_MODE and (root / imported["Path"]).exists():
            found += load_chain(root, imported["Path"])
    return found


def merged_items(root):
    """{id: fiche fusionnée}, chaque champ avec le fichier et la ligne de la fiche qui l'a posé."""
    items = {}
    for path, body in load_chain(root, "db/item_db.yml"):
        for entry in body:
            item = items.setdefault(entry["Id"], {"places": set(), "fields": {}, "origin": {}})
            for key, value in entry.items():
                if key == "__line__":
                    continue
                item["origin"][key] = (path, entry["__line__"])
                if key != "Locations":
                    item["fields"][key] = value
                    continue
                for place, worn in (value or {}).items():
                    if place == "__line__":
                        continue
                    place = str(place).lower()
                    places = PLACE_GROUPS.get(place, {place})
                    item["places"] = item["places"] | places if worn else item["places"] - places
    return items


def statements(script):
    """Les instructions d'un script, sans commentaires : coupées aux `;` et aux accolades hors des chaînes.
    Un `//` ou un `/*` dans une chaîne n'ouvre pas de commentaire."""
    parts, current, quoted, escaped = [], "", False, False
    at = 0
    while at < len(script):
        char = script[at]
        at += 1
        if not quoted and script.startswith("//", at - 1):
            end = script.find("\n", at)
            at = len(script) if end < 0 else end
            continue
        if not quoted and script.startswith("/*", at - 1):
            end = script.find("*/", at + 1)
            at = len(script) if end < 0 else end + 2
            continue
        if quoted:
            current += char
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                quoted = False
        elif char == '"':
            current += char
            quoted = True
        elif char in ";{}":
            parts.append(current)
            current = ""
        else:
            current += char
    parts.append(current)
    return [part.strip() for part in parts if part.strip()]


def strings(statement):
    """Les chaînes littérales d'une instruction, déséchappées."""
    return [re.sub(r"\\(.)", r"\1", found) for found in re.findall(r'"((?:[^"\\]|\\.)*)"', statement)]


def arguments(statement):
    """Les arguments d'une instruction hors chaînes, après son mot."""
    rest = re.sub(r'"(?:[^"\\]|\\.)*"', '""', statement)
    rest = rest.split(None, 1)[1] if len(rest.split(None, 1)) > 1 else ""
    return [part.strip() for part in rest.split(",") if part.strip()]


def foreign_word(statement):
    """Le premier mot d'un argument qui appelle une commande ou lit une variable ; None s'il n'y en a pas.
    Une constante commence par une capitale ; une commande, par une minuscule ; une variable, par un sigil."""
    given = " ".join(arguments(statement))
    if "(" in given:
        return "("
    for word in re.findall(r"[A-Za-z_.@$'#][A-Za-z0-9_.@$'#]*", given):
        if word not in ARGUMENT_WORDS and not re.fullmatch(r"[A-Z][A-Za-z0-9_]*", word):
            return word
    return None


def refusal(statement, trigger=False):
    """Pourquoi l'instruction est refusée sur un costume ; None si elle n'est qu'apparence."""
    command = re.match(r"[A-Za-z_][A-Za-z0-9_]*", statement)
    command = command.group(0).lower() if command else ""
    word = foreign_word(statement)
    if word is not None:
        return "argument qui n'est ni un nombre, ni une chaîne, ni une constante : %s" % word
    if command in APPEARANCE_COMMANDS:
        return None
    if command in STATUS_COMMANDS:
        status = re.match(r"[A-Za-z_0-9]+\s+SC_([A-Za-z0-9_]+)", statement)
        if status and status.group(1).upper() in COSTUME_EFFECTS:
            return None
        return "statut qui n'est pas un effet de costume"
    if trigger and command in TRANSFORM_COMMANDS:
        return None if len(arguments(statement)) <= 2 else "transformation qui pose un statut"
    if trigger and command in TRIGGER_COMMANDS:
        return None
    if not trigger and command in AUTOBONUS_COMMANDS:
        given = arguments(statement)
        found = strings(statement)
        if not given or given[0] != '""' or re.sub(r"\s", "", found[0]) not in ("", "{}"):
            return "autobonus dont la part de bonus n'est pas une chaîne vide"
        if len(given) <= TRIGGER_ARGUMENT:
            return None
        if given[TRIGGER_ARGUMENT] != '""' or len(found) != 2:
            return "autobonus dont le déclenchement n'est pas une chaîne"
        for inner in statements(found[1]):
            why = refusal(inner, trigger=True)
            if why:
                return "déclenchement d'autobonus : %s (%s)" % (inner, why)
        return None
    return "mot qui n'est pas d'apparence"


def references(root):
    """Les objets que nomment les tables qui donnent quelque chose à un objet : [(chemin, ligne, nom, rôle)].
    Un ensemble joue son script dès que ses pièces sont portées ; un enchantement, une réforme ou une amélioration
    pose sur sa cible des cards, des options ou un raffinage. Le serveur cherche ces noms sans égard à la casse."""
    found = []
    # Un ensemble est la liste de ses pièces, quel qu'en soit l'ordre ; `Clear: true` l'efface.
    combos = {}
    for path, body in load_chain(root, "db/item_combos.yml"):
        for entry in body:
            for combo in entry.get("Combos") or []:
                names = [str(name) for name in combo.get("Combo") or []]
                key = tuple(sorted(name.lower() for name in names))
                if entry.get("Clear"):
                    combos.pop(key, None)
                else:
                    combos[key] = [(path, combo["__line__"], name, "pièce d'un ensemble") for name in names]
    found += [piece for pieces in combos.values() for piece in pieces]
    # Un groupe d'enchantement se reprend par son Id : `nom: false` ôte une cible qu'une fiche antérieure posait.
    targets = {}
    for path, body in load_chain(root, "db/item_enchant.yml"):
        for entry in body:
            group = targets.setdefault(entry.get("Id"), {})
            for name, enabled in (entry.get("TargetItems") or {}).items():
                if name == "__line__":
                    continue
                if enabled:
                    group[str(name).lower()] = (path, entry["__line__"], str(name), "cible d'un groupe d'enchantement")
                else:
                    group.pop(str(name).lower(), None)
    found += [target for group in targets.values() for target in group.values()]
    for path, body in load_chain(root, "db/item_reform.yml"):
        for entry in body:
            for base in entry.get("BaseItems") or []:
                found.append((path, base["__line__"], str(base.get("BaseItem")), "objet de départ d'une réforme"))
                if base.get("ResultItem"):
                    # La réforme garde les cards et le raffinage de l'objet de départ.
                    found.append((path, base["__line__"], str(base["ResultItem"]), "résultat d'une réforme"))
    for path, body in load_chain(root, "db/laphine_upgrade.yml"):
        for entry in body:
            for target in entry.get("TargetItems") or []:
                found.append((path, target["__line__"], str(target.get("Item")), "cible d'une amélioration"))
    return found


def check(root):
    """Les refus, une ligne chacun."""
    refused = []
    items = merged_items(root)
    costumes = {str(item["fields"].get("AegisName", "")).lower(): item_id for item_id, item in items.items()
                if item["places"] & COSTUME_PLACES}
    for path, line, name, role in references(root):
        if name.lower() in costumes:
            refused.append("%s:%d  %d %s  %s (un costume ne reçoit rien d'une autre table)" % (path, line, costumes[name.lower()], name, role))
    for item_id, item in sorted(items.items()):
        if not item["places"] & COSTUME_PLACES:
            continue
        fields = item["fields"]

        def say(field, why):
            path, line = item["origin"].get(field, ("?", 0))
            refused.append("%s:%d  %d %s  %s" % (path, line, item_id, fields.get("AegisName"), why))

        for field in ADVANTAGE_FIELDS:
            if fields.get(field):
                say(field, "%s: %s (champ d'avantage)" % (field, fields[field]))
        if str(fields.get("Type", "Etc")).lower() != "armor":
            say("Type", "Type: %s (un costume est une armure)" % fields.get("Type", "Etc"))
        if item["places"] - COSTUME_PLACES:
            say("Locations", "emplacements mêlés : %s" % ", ".join(sorted(item["places"])))
        for field in SCRIPT_FIELDS:
            for statement in statements(str(fields.get(field) or "")):
                why = refusal(statement)
                if why:
                    say(field, "%s : %s (%s)" % (field, statement, why))
    return refused


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parent.parent,
                        help="la racine d'un arbre du serveur (par défaut, celle de ce dépôt)")
    args = parser.parse_args()
    refused = check(args.root)
    for line in refused:
        print(line)
    print("%d refus sur des costumes." % len(refused))
    return 1 if refused else 0


if __name__ == "__main__":
    sys.exit(main())
