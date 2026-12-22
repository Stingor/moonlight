#!/usr/bin/env python3
"""
gen_rune_db.py - les tablettes de runes [Stingor]

Génère les trois bases du système des runes (src/map/rune_tablet.cpp) :

  db/import/rune_db.yml            les runes et leur coût d'activation
  db/import/rune_set_db.yml        les ensembles : runes, coûts, chances, bonus, récompenses
  db/import/rune_decompose_db.yml  les cartes décomposables et ce qu'elles rendent

Les coûts, les chances, les récompenses et la décomposition viennent des tables du
client kR (System/Rune/*.lub). Les BONUS n'y sont qu'en texte coréen : ils sont saisis
ici, dans ENSEMBLES, aux valeurs de kRO. Les règles de Moonlight s'y appliquent :

  - niveau 10 au plus (kRO : 15) ;
  - bonus divisés par deux, l'arrondi de la moitié vers le haut ;
  - chance de raffinage et gain de chance par échec triplés ;
  - P.ATK, S.MATK et C.RATE convertis (docs/episodes/README.md, « Traits »).

Les fichiers produits sont en cp1252 : le serveur envoie leurs textes tels quels.

Usage : python tools/gen/gen_rune_db.py [--client E:/2025-07-16] [--moonclient G:/GitHub/moonclient] [--dry-run]
"""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

MAX_LEVEL = 10
RATE_BASE = 100000          # l'unité des tables du client : 100 000 = 100 %
CHANCE_FACTOR = 3
REWARD_SLOTS = 7            # 0 : activation, 1 à 5 : n + 1 runes, 6 : ensemble complet

# Une ligne de bonus : (texte, script, base, gain, tous les n niveaux), valeurs de kRO.
# {} reçoit la valeur du niveau, dans le texte comme dans le script : l'un ne peut pas
# dire autre chose que l'autre.
RUNES = {
    'Rp_Ep21_GaebolgA': 'Gaebolg A',
    'Rp_Ep21_GaebolgB': 'Gaebolg B',
    'Rp_Ep21_Shellfish': 'Coquillages de la mer de glace',
    'Rp_Ep21_Beast': 'Bêtes de la mer de glace',
    'Rp_Ep21_Soft': 'Douceur duveteuse',
    'Rp_Ep21_Yorker': 'Yorker',
    'Rp_Ep21_Yoster': 'Escouade Yoster',
    'Rp_Ep21_Yormi': 'Duo Yormi',
    'Rp_Ep21_Yordos': 'Trio Yordos',
    'Rp_Ep21_Yoscopus': 'Yoscopus',
    'Rp_Ep21_Bishop': 'Évêque',
    'Rp_Ep21_Horn': 'Corne de glace',
    'Rp_Ep21_Arbiter': 'Arbitre',
    'Rp_Ep21_Cap': 'Capitaine fantôme',
    'Rp_Ep21_Tan': 'Tan',
}

ENSEMBLES = {
    'Rt_Ep21_Gaebolg': ('Gaebolg', {
        2: [('Dégâts physiques et magiques contre les monstres de l\'épisode 21 +{} %',
             'bonus2 bAddRace2,RC2_EP21,{}; bonus2 bMagicAddRace2,RC2_EP21,{};', 7, 1, 3)],
    }),
    'Rt_Ep21_Icy': ('Rivage de glace', {
        2: [('Dégâts physiques et magiques contre les morts-vivants et les insectes +{} %',
             'bonus2 bAddRace,RC_Undead,{}; bonus2 bAddRace,RC_Insect,{}; '
             'bonus2 bMagicAddRace,RC_Undead,{}; bonus2 bMagicAddRace,RC_Insect,{};', 10, 0, 1)],
        3: [('Dégâts physiques et magiques contre les petites cibles +{} %',
             'bonus2 bAddSize,Size_Small,{}; bonus2 bMagicAddSize,Size_Small,{};', 3, 1, 3)],
    }),
    'Rt_Ep21_Yorker': ('Yosker Yorker', {
        2: [('Dégâts physiques de mêlée +{} %', 'bonus bShortAtkRate,{};', 4, 1, 3)],
    }),
    'Rt_Ep21_Working': ('Groupe de travail', {
        2: [('PV max +{} %', 'bonus bMaxHPrate,{};', 3, 3, 5)],
    }),
    'Rt_Ep21_Admin': ('Administrateurs', {
        2: [('Dégâts magiques contre les cibles moyennes et grandes +{} %',
             'bonus2 bMagicAddSize,Size_Medium,{}; bonus2 bMagicAddSize,Size_Large,{};', 2, 1, 3)],
        3: [('Dégâts magiques contre les cibles moyennes et grandes +{} %',
             'bonus2 bMagicAddSize,Size_Medium,{}; bonus2 bMagicAddSize,Size_Large,{};', 3, 0, 1)],
    }),
    'Rt_Ep21_Purify': ('Purification', {
        2: [('Dégâts physiques à distance +{} %', 'bonus bLongAtkRate,{};', 4, 1, 3)],
        3: [('Dégâts critiques +{} %', 'bonus bCritAtkRate,{};', 15, 0, 1)],  # C.RATE 3 et 12 %
        5: [('Incantation variable -{} %', 'bonus bVariableCastrate,-{};', 6, 1, 3)],
    }),
    'Rt_Ep21_Aid': ('Aide civile', {
        2: [('SP max +{} %', 'bonus bMaxSPrate,{};', 5, 2, 3)],
        4: [('Délai après compétence -{} %', 'bonus bDelayrate,-{};', 5, 1, 5)],
    }),
    'Rt_Ep21_Company': ('Compagnie', {
        2: [('Dégâts physiques de mêlée et à distance +{} %',
             'bonus bShortAtkRate,{}; bonus bLongAtkRate,{};', 6, 1, 3)],
        4: [('Dégâts physiques +{} %', 'bonus2 bAddClass,Class_All,{};', 20, 0, 1),  # P.ATK 20
            ('Dégâts physiques de mêlée et à distance +{} %',
             'bonus bShortAtkRate,{}; bonus bLongAtkRate,{};', 4, 0, 1)],
        6: [('Critique +{}', 'bonus bCritical,{};', 15, 0, 1),
            ('Dégâts critiques +{} %', 'bonus bCritAtkRate,{};', 35, 5, 3)],
    }),
    'Rt_Ep21_Horn': ('Corne gelée', {
        2: [('Dégâts magiques +{} %', 'bonus2 bMagicAddClass,Class_All,{};', 20, 4, 3)],  # S.MATK
        5: [('Dégâts magiques de poison, terre, vent et eau +{} %',
             'bonus2 bMagicAtkEle,Ele_Poison,{}; bonus2 bMagicAtkEle,Ele_Earth,{}; '
             'bonus2 bMagicAtkEle,Ele_Wind,{}; bonus2 bMagicAtkEle,Ele_Water,{};', 25, 3, 3)],
    }),
    'Rt_Ep21_Tan': ('Emprise', {
        2: [('Dégâts physiques contre les boss +{} %', 'bonus2 bAddClass,Class_Boss,{};', 20, 1, 1),
            ('Dégâts physiques contre les monstres normaux +{} %',
             'bonus2 bAddClass,Class_Normal,{};', 5, 1, 1)],
    }),
}


def bonus_values(base: int, gain: int, every: int) -> list[int]:
    """La moitié de la valeur de kRO à chaque niveau, 0 à MAX_LEVEL, arrondie vers le haut."""
    return [(base + gain * (level // every) + 1) // 2 for level in range(MAX_LEVEL + 1)]


def item_names(kinds: list[str]) -> dict[int, tuple[str, str]]:
    """Id -> (AegisName, Name) des objets de db/import/items/."""
    names = {}
    for kind in kinds:
        text = (ROOT / 'db/import/items' / f'item_db_{kind}.yml').read_text(encoding='latin-1')
        for m in re.finditer(r'^  - Id: (\d+)[^\n]*\n    AegisName: (\S+)[^\n]*\n    Name: ([^\n]+)', text, re.M):
            names[int(m.group(1))] = (m.group(2), m.group(3))
    return names


def header(kind: str, what: str) -> list[str]:
    return [
        f'# {what} [Stingor]',
        '#',
        '# GÉNÉRÉ par tools/gen/gen_rune_db.py : ne pas éditer à la main, relancer le script.',
        '# Coûts, chances et récompenses : tables System/Rune du client kR. Bonus : saisis dans',
        '# le script. Encodage cp1252. Voir docs/plan-tablettes-de-runes.md.',
        '',
        'Header:',
        f'  Type: {kind}',
        '  Version: 1',
        '',
        'Body:',
    ]


def quoted(text: str) -> str:
    return '"' + text.replace('"', '\\"') + '"'


def main() -> int:
    parser = argparse.ArgumentParser(description='Génère les bases des tablettes de runes')
    parser.add_argument('--client', default='E:/2025-07-16')
    parser.add_argument('--moonclient', default='G:/GitHub/moonclient')
    parser.add_argument('--dry-run', action='store_true')
    args = parser.parse_args()

    sys.path.insert(0, str(Path(args.moonclient) / 'scripts/yaml_tables'))
    import client_lua

    folder = Path(args.client) / 'System/Rune'

    def table(name: str) -> dict:
        return client_lua.chained_lua_globals([
            (f'system/rune/{part}.lub', (folder / f'{part}.lub').read_bytes())
            for part in ('runesystemid', name)])

    set_info = table('runeset_info')
    costs = table('runeSystem_table')['RuneTable_itemList']
    rune_info = table('rune_info')['Runetbl_info']
    rewards = table('runeset_reward')['RuneSettbl_Reward']
    decompose = table('itemDecom')
    set_ids = set_info['RUNESETIDTBL']
    rune_ids = set_info['RUNEIDTBL']

    items = item_names(['etc', 'usable', 'card', 'armor', 'weapon'])
    missing = set()

    def aegis(item_id: int) -> str:
        if item_id not in items:
            missing.add(item_id)
            return f'?{item_id}'
        return items[item_id][0]

    def cost_lines(row: int, indent: str) -> list[str]:
        out = []
        for item_id, amount in costs[row - 1]:
            out += [f'{indent}- Item: {aegis(item_id)}', f'{indent}  Amount: {amount}']
        return out

    # --- les runes
    runes = header('RUNE_DB', 'Les runes et leur coût d\'activation')
    info_by_id = {int(k): v for by_tag in rune_info.values() for k, v in by_tag.items()}
    for res, name in RUNES.items():
        rune_id = rune_ids[res]
        runes += [f'  - Id: {rune_id}', f'    Name: {quoted(name)}', '    Cost:']
        runes += cost_lines(info_by_id[rune_id]['Rune_ActiveList'], '      ')

    # --- les ensembles
    sets = header('RUNE_SET_DB', 'Les ensembles de runes')
    set_by_id = {int(k): (int(tag), v) for tag, by_tag in set_info['RuneSettbl_info'].items()
                 for k, v in by_tag.items()}
    reward_by_id = {int(k): v for by_tag in rewards.values() for k, v in by_tag.items()}
    grades, grades_fail = set_info['GradeTable'], set_info['GradeTable_Fail']
    for res, (name, steps) in ENSEMBLES.items():
        set_id = set_ids[res]
        episode, info = set_by_id[set_id]
        members = [r for r in info['RuneSet_SlotList'] if r]
        unknown = [r for r in members if r not in {rune_ids[k] for k in RUNES}]
        if unknown:
            raise SystemExit(f'{res} : runes non décrites dans RUNES : {unknown}')
        if max(steps) > len(members):
            raise SystemExit(f'{res} : un bonus à {max(steps)} runes pour {len(members)} runes')
        sets += [f'  - Id: {set_id}', f'    Name: {quoted(name)}', f'    Episode: {episode}', '    Runes:']
        sets += [f'      - Id: {r}' for r in members]
        sets += ['    Cost:'] + cost_lines(info['RuneSetActiveList'], '      ')
        chance = grades[info['RuneSet_UpGrade_Percentage_table'] - 1]
        gain = grades_fail[info['RuneSet_UpGrade_Percentage_table_Fail'] - 1]
        sets.append('    Levels:')
        for level in range(1, MAX_LEVEL + 1):
            sets += [f'      - Level: {level}',
                     f'        Rate: {min(chance[level - 1] * CHANCE_FACTOR, RATE_BASE)}',
                     f'        RateGain: {min(gain[level - 1] * CHANCE_FACTOR, RATE_BASE)}',
                     '        Cost:']
            sets += cost_lines(info['RuneSet_UpGradeList'][level - 1], '          ')
        sets.append('    Bonuses:')
        for pieces, lines in steps.items():
            for text, script, base, per, every in lines:
                values = ', '.join(str(v) for v in bonus_values(base, per, every))
                sets += [f'      - Runes: {pieces}', f'        Text: {quoted(text)}',
                         f'        Values: [{values}]', f'        Script: {quoted(script)}']
        sets.append('    Rewards:')
        row = reward_by_id[set_id]
        for slot in range(REWARD_SLOTS):
            if row[slot]:
                sets += [f'      - Slot: {slot}', f'        Item: {aegis(row[slot])}']

    # --- la décomposition
    cards = item_names(['card'])
    decom = header('RUNE_DECOMPOSE_DB', 'Les cartes qui se décomposent en runes')
    kinds = decompose['itemDecomType_tbl']
    recipes: dict[tuple, list[int]] = {}
    for item_id, pair in decompose['itemDecom_tbl'].items():
        if int(item_id) in cards:
            recipes.setdefault(tuple(pair), []).append(int(item_id))

    def yields(kind: int, indent: str) -> list[str]:
        out = []
        for item_id, low, high, rate in kinds[str(kind)]:
            out += [f'{indent}- Item: {aegis(item_id)}', f'{indent}  Min: {low}', f'{indent}  Max: {high}',
                    f'{indent}  Rate: {rate}']
        return out

    for number, (pair, members) in enumerate(sorted(recipes.items()), start=1):
        decom += [f'  - Id: {number}', '    Single:'] + yields(pair[0], '      ')
        decom += ['    Bulk:'] + yields(pair[1], '      ') + ['    Cards:']
        decom += [f'      {cards[i][0]}: true' for i in sorted(members)]

    if missing:
        raise SystemExit(f'Objets absents de db/import/items : {sorted(missing)}')

    for name, lines in (('rune_db', runes), ('rune_set_db', sets), ('rune_decompose_db', decom)):
        path = ROOT / 'db/import' / f'{name}.yml'
        print(f'{path.relative_to(ROOT)} : {len(lines)} lignes')
        if not args.dry_run:
            path.write_bytes(('\n'.join(lines) + '\n').encode('cp1252'))
    print(f'{len(RUNES)} runes, {len(ENSEMBLES)} ensembles, '
          f'{sum(len(m) for m in recipes.values())} cartes décomposables')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
