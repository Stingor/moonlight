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
  - P.ATK, S.MATK, C.RATE, RES, MRES et les statistiques de 4e classe convertis
    (docs/episodes/README.md, « Traits ») ; DEF et MDEF ramenées à l'échelle pré-renewal ;
  - un effet que kRO donne à +15 vient à +10, notre plafond ;
  - les matières que Moonlight n'a pas sortent des coûts (HORS_JEU).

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

# Les matières retirées des coûts : les pièces gravées des armes Doram, race absente de
# Moonlight, et la carte d'un monstre qui n'est posé nulle part.
HORS_JEU = {
    300102,   # Beta_Baths_A_Card
    1001361,  # R_ElectricFox_OS
    1001405,  # R_Ep172_1h_Foxtail
    1001537,  # R_Adulter_F_F_Wand
    1001538,  # R_Adulter_F_F_model
    1001719,  # R_Glacier_Foxtail
}

RUNES = {
    # Épisode 17
    'Rp_Ep17_Melee': 'Composants douteux (mêlée)',
    'Rp_Ep17_Range': 'Composants douteux (distance)',
    'Rp_Ep17_Magic': 'Composants douteux (magie)',
    'Rp_Ep17_Razor': 'Composants douteux (armes secrètes)',
    'Rp_Ep17_Autoa': 'Armure automatique A',
    'Rp_Ep17_Autob': 'Armure automatique B',
    'Rp_Ep17_Bellare': 'Heart Hunter Bellare',
    'Rp_Ep17_Sanare': 'Heart Hunter Sanare',
    'Rp_Ep17_Plaga': 'Plaga',
    'Rp_Ep17_Bestia': 'Bestia',
    'Rp_Ep17_Venenum': 'Venenum',
    'Rp_Ep17_Dolor': 'Dolor',
    'Rp_Ep17_Iron': 'Tas de ferraille',
    'Rp_Ep17_Redpepper': 'Red Pepper brûlant',
    'Rp_Ep17_Addict': 'Accro à la magie',
    'Rp_Ep17_Caution': 'Sphère de magie',
    'Rp_Ep17_Withdraw': 'Surcharge de magie',
    'Rp_Ep17_Bath': 'Gestion des bains',
    'Rp_Ep17_Papila': 'Triplés Papila',
    'Rp_Ep17_Book': 'Rat de bibliothèque',
    'Rp_Ep17_Garden': 'Jardinier',
    'Rp_Ep17_Sewage': 'Vedettes des égouts',
    'Rp_Ep17_Allergy': 'Gare aux allergies',
    'Rp_Ep17_Fish': 'Soupe de poisson épicée',
    'Rp_Ep17_Pitaya': 'Fête langoureuse des Pitaya',
    'Rp_Ep17_Tree': 'Embellissement du jardin',
    'Rp_Ep17_Aries': 'Aries',
    'Rp_Ep17_Machine': 'Robot en panne',
    'Rp_Ep17_Sweety': 'Sweety',
    'Rp_Ep17_Cat': 'Miaou',
    'Rp_Ep17_Tiger': 'Énergie du tigre',
    # Épisode 18
    'Rp_Ep18_Armor_A': 'Équipement Grey Wolf A',
    'Rp_Ep18_Armor_B': 'Équipement Grey Wolf B',
    'Rp_Ep18_Sword': 'Adulter Fides Blaze',
    'Rp_Ep18_Spear': 'Adulter Fides Heavy Weapon',
    'Rp_Ep18_Range': 'Adulter Fides Ranger',
    'Rp_Ep18_Book': 'Adulter Fides Book',
    'Rp_Ep18_Magic': 'Adulter Fides Magical',
    'Rp_Ep18_Fuuma': 'Adulter Fides Cutter',
    'Rp_Ep18_Gun': 'Adulter Fides Gun',
    'Rp_Ep18_Katar': 'Adulter Fides Fist',
    'Rp_Ep18_Instrum': 'Adulter Fides Rhythm',
    'Rp_Ep18_Rakehand': 'Rakehand',
    'Rp_Ep18_Ashhopper': 'Recette de l\'Ashring',
    'Rp_Ep18_Phantom': 'Milan fantôme',
    'Rp_Ep18_Greywolf': 'Loup gris',
    'Rp_Ep18_Toad': 'Lave et cendre',
    'Rp_Ep18_Hot': 'Volcaring brûlant',
    'Rp_Ep18_Burning': 'Croc ardent',
    'Rp_Ep18_Demi': 'Demi-dieu',
    # Épisode 19
    'Rp_Ep19_Armor_A': 'Équipement Snow Flower A',
    'Rp_Ep19_Armor_B': 'Équipement Snow Flower B',
    'Rp_Ep19_Sword': 'Glacier Blade',
    'Rp_Ep19_Heavy': 'Glacier Crusher',
    'Rp_Ep19_Edge': 'Glacier Graver',
    'Rp_Ep19_Range': 'Glacier Piercer',
    'Rp_Ep19_Magic': 'Glacier Caster',
    'Rp_Ep19_Gun': 'Glacier Marksman',
    'Rp_Ep19_Limacina': 'Limacina',
    'Rp_Ep19_Juncea': 'Fusion',
    'Rp_Ep19_Snow': 'Fleur de neige',
    'Rp_Ep19_Frozen': 'Lac gelé',
    'Rp_Ep19_Dollo': 'Observateur',
    'Rp_Ep19_Hallu': 'Famille',
    'Rp_Ep19_Lesser': 'Échec',
    'Rp_Ep19_Middle': 'Infiltration',
    'Rp_Ep19_Upper': 'Altération',
    # Épisode 20
    'Rp_Ep20_Armor_A': 'Équipement Glacier A',
    'Rp_Ep20_Armor_B': 'Équipement Glacier B',
    'Rp_Ep20_Guard': 'Bouclier Glacier',
    'Rp_Ep20_Daily': 'Quotidien glacial',
    'Rp_Ep20_Nest': 'Nid',
    'Rp_Ep20_Snail': 'Escargots',
    'Rp_Ep20_Noob': 'Les nouvelles recrues',
    'Rp_Ep20_Hide': 'Cache-cache',
    'Rp_Ep20_Mess': 'Pagaille',
    'Rp_Ep20_Heal': 'Guérison',
    'Rp_Ep20_Ranger': 'Escouade Jormun',
    'Rp_Ep20_Sweeper': 'Nettoyeur',
    'Rp_Ep20_Ult': 'Ultime',
    # Épisode 21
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


def against(who: str, targets: list[str], *steps: int) -> tuple:
    """Dégâts physiques et magiques contre des cibles : races, éléments, tailles, classes ou groupes."""
    kinds = {'RC_': 'Race', 'RC2_': 'Race2', 'Ele_': 'Ele', 'Size_': 'Size', 'Class_': 'Class'}
    script = []
    for target in targets:
        kind = kinds[target[:target.index('_') + 1]]
        script += [f'bonus2 bAdd{kind},{target},{{}};', f'bonus2 bMagicAdd{kind},{target},{{}};']
    return (f'Dégâts physiques et magiques contre {who} +{{}} %', ' '.join(script), *steps)


def magic(elements: str, targets: list[str], *steps: int) -> tuple:
    """Dégâts des sorts de ces éléments."""
    return (f'Dégâts magiques {elements} +{{}} %',
            ' '.join(f'bonus2 bMagicAtkEle,{target},{{}};' for target in targets), *steps)


# Une ligne de bonus : (texte, script, base, gain, tous les n niveaux), valeurs de kRO.
# {} reçoit la valeur du niveau, dans le texte comme dans le script : l'un ne peut pas
# dire autre chose que l'autre.
MELEE = ('Dégâts physiques de mêlée +{} %', 'bonus bShortAtkRate,{};')
RANGED = ('Dégâts physiques à distance +{} %', 'bonus bLongAtkRate,{};')
BOTH_REACHES = ('Dégâts physiques de mêlée et à distance +{} %', 'bonus bShortAtkRate,{}; bonus bLongAtkRate,{};')
ALL_MAGIC = ('Dégâts magiques +{} %', 'bonus2 bMagicAtkEle,Ele_All,{};')
CRITICAL = ('Critique +{}', 'bonus bCritical,{};')
CRITICAL_DAMAGE = ('Dégâts critiques +{} %', 'bonus bCritAtkRate,{};')
MAX_HP = ('PV max +{} %', 'bonus bMaxHPrate,{};')
MAX_HP_SP = ('PV max et SP max +{} %', 'bonus bMaxHPrate,{}; bonus bMaxSPrate,{};')
ATK_MATK = ('ATK et MATK +{}', 'bonus bBaseAtk,{}; bonus bMatk,{};')
VARIABLE_CAST = ('Incantation variable -{} %', 'bonus bVariableCastrate,-{};')
ATTACK_SPEED = ('Vitesse d\'attaque +{} %', 'bonus bAspdRate,{};')
SP_COST_MORE = ('Coût en SP des compétences +{} %', 'bonus bUseSPrate,{};')
SP_COST_LESS = ('Coût en SP des compétences -{} %', 'bonus bUseSPrate,-{};')
PATK = ('Dégâts physiques +{} %', 'bonus2 bAddClass,Class_All,{};')
SMATK = ('Dégâts magiques +{} %', 'bonus2 bMagicAddClass,Class_All,{};')
PATK_SMATK = ('Dégâts physiques et magiques +{} %',
              'bonus2 bAddClass,Class_All,{}; bonus2 bMagicAddClass,Class_All,{};')
# RES et MRES : la réduction de la formule round(80n / (n + 400)).
RES_MRES = ('Dégâts physiques et magiques subis -{} %',
            'bonus3 bSubRace,RC_All,{},BF_WEAPON; bonus3 bSubRace,RC_All,{},BF_MAGIC;')
ALL_RESISTANCE = ('Résistance à tous les éléments {} %', 'bonus2 bSubEle,Ele_All,{};')
DARK_GHOST = ['Ele_Water', 'Ele_Poison', 'Ele_Dark', 'Ele_Ghost']

ENSEMBLES = {
    # Épisode 17
    'Rt_Ep17_Doubt': ('Composants douteux', {
        2: [(*ATK_MATK, 0, 2, 3)],
        4: [against('toutes les tailles', ['Size_All'], 1, 0, 1), (*ATK_MATK, 10, 0, 1)],
    }),
    'Rt_Ep17_Auto': ('Armure automatique', {
        # DEF 100 et MDEF 25 de kRO valent 8 et 4 ici : l'écart de nos armures aux siennes.
        2: [('DEF +{}', 'bonus bDef,{};', 8, 0, 1), ('MDEF +{}', 'bonus bMdef,{};', 4, 0, 1),
            (*MAX_HP, 0, 1, 3)],
    }),
    'Rt_Ep17_Secret': ('Installation secrète', {
        2: [against('les cibles de poison', ['Ele_Poison'], 0, 2, 3)],
        3: [(*ATTACK_SPEED, 4, 0, 1)],
    }),
    'Rt_Ep17_Mutant': ('Mutants', {
        2: [(*VARIABLE_CAST, 0, 1, 5)],
        3: [magic('neutres', ['Ele_Neutral'], 3, 0, 1)],
    }),
    'Rt_Ep17_Miguel': ('Secret', {
        2: [(*CRITICAL_DAMAGE, 3, 2, 5)],
        3: [(*CRITICAL_DAMAGE, 8, 0, 1)],
    }),
    'Rt_Ep17_Overload': ('Intoxication magique', {
        2: [('MATK +{}', 'bonus bMatk,{};', 15, 3, 3)],
        3: [(*ALL_MAGIC, 1, 0, 1)],
        4: [(*ALL_MAGIC, 4, 0, 1)],
    }),
    'Rt_Ep17_Bath': ('Administration des bains', {
        2: [against('les bêtes et les poissons', ['RC_Brute', 'RC_Fish'], 0, 1, 5)],
        3: [against('les bêtes et les poissons', ['RC_Brute', 'RC_Fish'], 2, 0, 1)],
    }),
    'Rt_Ep17_Garden': ('Administration du jardin', {
        2: [against('les plantes et les insectes', ['RC_Plant', 'RC_Insect'], 0, 1, 5)],
        4: [against('les plantes', ['RC_Plant'], 2, 0, 1), against('les insectes', ['RC_Insect'], 3, 0, 1)],
        6: [('Dégâts subis des ennemis de tous les éléments -{} %', 'bonus2 bSubDefEle,Ele_All,{};', 3, 0, 1)],
    }),
    'Rt_Ep17_Green': ('Administration de la serre', {
        2: [against('les informes et les demi-humains', ['RC_Formless', 'RC_DemiHuman'], 0, 1, 5)],
        3: [against('les informes', ['RC_Formless'], 2, 0, 1),
            against('les demi-humains', ['RC_DemiHuman'], 3, 0, 1)],
        5: [(*PATK, 7, 0, 1), ('MATK +{} %', 'bonus bMatkRate,{};', 7, 0, 1)],  # ATK +7 %, MATK +7 %
    }),
    'Rt_Ep17_Malfun': ('Cause de la panne', {
        2: [('Dégâts physiques contre les grandes cibles +{} %', 'bonus2 bAddSize,Size_Large,{};', 0, 1, 3)],
        3: [(*RANGED, 2, 0, 1)],
        4: [(*RANGED, 5, 0, 1)],
    }),
    'Rt_Ep17_Wing': ('Ailes', {
        2: [(*ATK_MATK, 0, 3, 3), (*MAX_HP_SP, 0, 1, 5)],
        4: [(*MAX_HP_SP, 1, 0, 1), (*ATK_MATK, 15, 0, 1)],
        5: [(*MAX_HP_SP, 3, 0, 1), (*ATK_MATK, 45, 0, 1)],
    }),
    'Rt_Ep17_Harmful': ('Symptômes d\'intoxication', {
        2: [against('les cibles d\'ombre', ['Ele_Dark'], 0, 1, 5)],
        4: [against('les cibles d\'ombre', ['Ele_Dark'], 3, 0, 1)],
        5: [('À +10, une attaque physique a 2 % de chances de rendre 1 % de ses dégâts en PV',
             'if ({}) bonus2 bHPDrainRate,20,{};', 0, 2, 10)],
    }),
    'Rt_Ep17_Boss': ('Les plus forts', {
        2: [against('les demi-humains', ['RC_DemiHuman'], 0, 1, 3)],
        4: [against('les demi-humains', ['RC_DemiHuman'], 2, 0, 1)],
        6: [('À +10, une attaque physique a 1 % de chances de rendre 1 % de ses dégâts en SP',
             'if ({}) bonus2 bSPDrainRate,10,{};', 0, 1, 10)],
    }),
    # Épisode 18
    'Rt_Ep18_Armor': ('Grey Wolf', {
        2: [against('les monstres de l\'épisode 18', ['RC2_EP18'], 10, 1, 3)],
    }),
    'Rt_Ep18_Melee': ('Faux guerrier', {2: [(*MELEE, 0, 1, 5)], 3: [(*MELEE, 3, 0, 1)]}),
    'Rt_Ep18_Magic': ('Faux mage', {2: [(*ALL_MAGIC, 0, 1, 5)], 3: [(*ALL_MAGIC, 2, 0, 1)]}),
    'Rt_Ep18_Range': ('Faux tireur', {2: [(*RANGED, 0, 1, 5)], 3: [(*RANGED, 3, 0, 1)]}),
    'Rt_Ep18_Field': ('Forêt grise', {
        2: [(*CRITICAL_DAMAGE, 2, 0, 1)],
        3: [(*CRITICAL, 3, 1, 3)],
        4: [(*CRITICAL_DAMAGE, 3, 0, 1)],
    }),
    'Rt_Ep18_Lava': ('Zone de lave', {
        2: [magic('d\'ombre', ['Ele_Dark'], 3, 0, 1)],
        3: [magic('de terre', ['Ele_Earth'], 3, 0, 1), magic('de feu', ['Ele_Fire'], 0, 2, 3)],
    }),
    'Rt_Ep18_Total': ('Lande cendrée', {
        2: [(*ATK_MATK, 10, 3, 3)],
        4: [(*VARIABLE_CAST, 0, 1, 3), (*ATTACK_SPEED, 0, 1, 3)],
        6: [(*MAX_HP_SP, 2, 1, 3)],
    }),
    'Rt_Ep18_Fang': ('Croc ardent', {
        2: [('Un coup reçu a 2 % de chances de rendre {} SP par seconde pendant 4 secondes',
             'autobonus2 "{ bonus2 bSPRegenRate,{},1000; }",20,4000,BF_WEAPON|BF_MAGIC;', 200, 0, 1)],
        3: [(*SP_COST_LESS, 5, 2, 3)],
    }),
    'Rt_Ep18_Demi': ('Demi-dieu', {
        2: [against('les boss', ['Class_Boss'], 10, 0, 1)],
        3: [against('les boss', ['Class_Boss'], 15, 3, 3)],
    }),
    # Épisode 19
    'Rt_Ep19_SnowFlower': ('Équipement Snow Flower', {
        2: [against('les monstres de l\'épisode 19', ['RC2_EP19'], 10, 1, 3)],
    }),
    'Rt_Ep19_Glacier': ('Armes Glacier', {
        2: [(*ATK_MATK, 35, 0, 1)],
        4: [(*PATK_SMATK, 2, 1, 5)],
        6: [(*BOTH_REACHES, 4, 0, 1), (*ALL_MAGIC, 3, 0, 1)],
    }),
    'Rt_Ep19_Ulrali': ('Ultra Limacina', {
        2: [(*RES_MRES, 10, 1, 5), ('INT et VIT +{}', 'bonus bInt,{}; bonus bVit,{};', 0, 2, 3)],
    }),
    'Rt_Ep19_Juncea': ('Syncytium', {
        2: [(*SMATK, 15, 0, 1), (*ALL_RESISTANCE, -15, 3, 3),
            magic('de poison et de fantôme', ['Ele_Poison', 'Ele_Ghost'], 0, 4, 3)],
    }),
    'Rt_Ep19_snowfield': ('Champ de neige', {
        2: [(*PATK, 2, 0, 1), (*SP_COST_MORE, 5, 0, 1), (*RANGED, 0, 1, 3)],
        3: [(*RANGED, 4, 0, 1), (*SP_COST_LESS, 5, 0, 1)],
    }),
    'Rt_Ep19_Family': ('Famille', {2: [(*MAX_HP_SP, 0, 1, 5)], 3: [(*MAX_HP_SP, 4, 0, 1)]}),
    'Rt_Ep19_Irritation': ('Corps étranger', {
        2: [('Critique {}', 'bonus bCritical,{};', -3, 0, 1),
            ('Dégâts critiques {} %', 'bonus bCritAtkRate,{};', -4, 0, 1)],
        3: [(*CRITICAL, 0, 2, 3), (*CRITICAL_DAMAGE, 1, 2, 3)],  # C.RATE 1
    }),
    'Rt_Ep19_Basement': ('Demi-sous-sol', {
        2: [(*SMATK, 3, 0, 1), (*SP_COST_MORE, 5, 0, 1),
            magic('d\'eau, de poison, d\'ombre et de fantôme', DARK_GHOST, 0, 1, 5)],
        3: [magic('d\'eau, de poison, d\'ombre et de fantôme', DARK_GHOST, 5, 0, 1), (*SP_COST_LESS, 5, 0, 1)],
    }),
    'Rt_Ep19_Rgan': ('Rgan', {
        2: [(*PATK, 2, 0, 1), (*SP_COST_MORE, 5, 0, 1), (*MELEE, 0, 1, 3)],
        3: [(*MELEE, 4, 0, 1), (*SP_COST_LESS, 5, 0, 1)],
    }),
    'Rt_Ep19_Rabre': ('Collecteur de Rabre', {
        2: [against('les plantes', ['RC_Plant'], 6, 3, 5)],
        3: [against('les poissons', ['RC_Fish'], 6, 3, 5)],
        4: [against('les insectes', ['RC_Insect'], 6, 3, 5)],
    }),
    # Épisode 20
    'Rt_Ep20_Glacier': ('Glacier', {
        2: [against('les monstres de l\'épisode 20', ['RC2_EP20'], 0, 1, 3)],
        3: [against('les monstres de l\'épisode 20', ['RC2_EP20'], 7, 0, 1)],
    }),
    'Rt_Ep20_Sanctuary': ('Nettoyage du sanctuaire', {
        2: [(*MAX_HP, 2, 0, 1), ('STR et DEX +{}', 'bonus bStr,{}; bonus bDex,{};', 3, 0, 1),
            (*MAX_HP_SP, 0, 1, 5)],
        3: [(*MAX_HP, 5, 1, 3), ('STR et DEX +{}', 'bonus bStr,{}; bonus bDex,{};', 5, 1, 3)],
    }),
    'Rt_Ep20_Predator': ('Prédateur', {
        2: [(*PATK, 20, 0, 1), (*ALL_RESISTANCE, -15, 2, 3), (*BOTH_REACHES, 0, 4, 3)],
    }),
    'Rt_Ep20_Guardian': ('Gardiens', {
        2: [(*VARIABLE_CAST, 7, 1, 5), (*PATK, 2, 0, 1)],
        3: [(*BOTH_REACHES, 4, 0, 1), (*SP_COST_LESS, 4, 0, 1)],
    }),
    'Rt_Ep20_Sangel': ('Escargot angélique', {
        2: [(*MAX_HP, 2, 0, 1), ('INT et DEX +{}', 'bonus bInt,{}; bonus bDex,{};', 3, 0, 1),
            (*MAX_HP_SP, 0, 1, 5)],
        3: [(*MAX_HP, 5, 1, 3), ('INT et DEX +{}', 'bonus bInt,{}; bonus bDex,{};', 5, 1, 3)],
    }),
    'Rt_Ep20_Day': ('Quotidien du glacier', {
        2: [(*VARIABLE_CAST, 7, 1, 5), (*SMATK, 2, 0, 1)],
        3: [magic('de feu, vent, sacré et neutres', ['Ele_Fire', 'Ele_Wind', 'Ele_Holy', 'Ele_Neutral'], 5, 0, 1),
            (*SP_COST_LESS, 4, 0, 1)],
    }),
    'Rt_Ep20_Retire': ('Quille', {
        2: [(*CRITICAL, 3, 0, 1), (*CRITICAL_DAMAGE, 3, 0, 1)],
        4: [(*CRITICAL, 5, 0, 1), (*CRITICAL_DAMAGE, 13, 0, 1)],  # C.RATE 3 et 10 %
    }),
    'Rt_Ep20_Roots': ('Racines', {
        2: [(*BOTH_REACHES, 4, 0, 1), (*ALL_MAGIC, 3, 0, 1)],
        4: [(*RES_MRES, 3, 1, 5)],
        5: [('Délai après compétence -{} %', 'bonus bDelayrate,-{};', 5, 1, 3)],
    }),
    # Épisode 21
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

    items = item_names(['etc', 'usable', 'healing', 'card', 'armor', 'weapon'])
    missing = set()

    def aegis(item_id: int) -> str:
        if item_id not in items:
            missing.add(item_id)
            return f'?{item_id}'
        return items[item_id][0]

    def cost_lines(row: int, indent: str) -> list[str]:
        out = []
        for item_id, amount in costs[row - 1]:
            if item_id in HORS_JEU:
                continue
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
