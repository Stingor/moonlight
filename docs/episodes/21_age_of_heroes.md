# Épisode 21 — L'Âge des héros (*Age of Heroes*)

| | |
|---|---|
| Nom kRO | *Age of Heroes* (영웅의 시대), extension **Yorscalp** |
| Date kRO | **2024‑04‑03** (presse coréenne ; aucune annonce kRO retrouvée, année déduite) |
| Arc | dans le passé, avant Rune-Midgard : la Résistance Gaebolg face au Serpent et à Tan |
| Niveau kRO visé | **230+**, MVP de terrain au niveau 265 |
| État Moonlight | **porté** depuis hayakawakaki (2026‑12‑14 et 15), serveur et client, **non validé en jeu** ; ce qui manque est au § 4 |

Suite directe du 20 : après la quête 18233 de *The Undying*, Diver Fapa (`jor_tail`
233,41) envoie le joueur dans le passé. Lunaforma, la base de la Résistance Gaebolg,
sert de ville ; Alberta, village de pêcheurs, de port.

## 1. Contenu

### Cartes

| Carte | Nom |
|---|---|
| `jor_mbase`, `mbase_in` | **Lunaforma** et son intérieur (base de la Résistance Gaebolg) |
| `jor_albe`, `jalbe_in` | **Alberta, village de pêcheurs**, et son intérieur |
| `jor_base` | Jornville |
| `jor_raise1`, `jor_raise2` | Rising Land nord et sud |
| `jor_crk`, `jor_crk_p` | Scale Island |
| `jor_tmple1`, `jor_tmple2` | Église de Jormungand, 1er et 2e étages |
| `luna_sf1`, `luna_sf2` | abords de Lunaforma (entrée de Final Battle sur `luna_sf2`) |
| `1@mdtem`, `2@mdtem`, `1@wtgs`, `1@ep21a`, `1@ep21b`, `1@ep21c`, `1@twbs2` | instances |

`jor_sklf1` et `jor_sklf2` sont les deux étages de **Yorscalp**, ouverts à la fin de l'histoire (quête 18360).

### Instances

| Instance | Carte | Nature |
|---|---|---|
| **Gimli Infiltration** | `1@mdtem`, `2@mdtem` | infiltration, la plus longue (≈ 2 400 lignes chez brHades) |
| **Mysterious Ghost Ship** | `1@wtgs` | navire fantôme, aussi en quotidienne ; boss : le capitaine |
| **Secret Altar** | `1@ep21a` | boss : Lasgand |
| **Silent Sanctuary** | `1@twbs2` | courte |
| **Final Battle** | `1@ep21b`, `1@ep21c` | Facile, Normale, Difficile ; Tan possédé puis dévorant, et le Serpent |

### Mécaniques

| Élément | Détail |
|---|---|
| MVP de terrain | Ice Horn (22362, `jor_raise2`), Yortus Arbiter (22363, `jor_tmple1`), Yortus Bailiff (22364, `jor_tmple2`), niveau 265, réapparition d'une heure |
| Équipement Gaebolg | 10 pièces niveau 245 (armure/robe, bottes/souliers, manteau/cache-col, anneau/gant/boucle/collier), payées en bons Wigner ; marteaux de raffinage +9 → +12 liés à la réputation |
| Yorscalp | 12 pièces (les mêmes emplacements et deux diadèmes), transformation chez le forgeron Sansan (`Yorscalp_Scroll_A`) |
| Enchantements | mage Lobelia : orbes de forêt `Ep21_*` (POW, SPL, RES et autres stats renewal) payées en pierres magiques |
| Réputation | 7 familles, plafond 1000 ; quotidiennes de Mandel |
| Familier | Ice Seahorse (`EP21_ICESEAHORSE`, bonus RES/MRES) |
| Statut | `NPC_GROGGY_ON` / `SC_GROGGY_ON` (étourdissement des boss de Final Battle) |
| Cartes | 29 (300505 `Sea_Wind_Card` à 300533 `Encroached_Tan_Card`) |

## 2. Sources

### rAthena amont (master `dd073ca47`, 2026‑11‑15)

Aucune PR ni issue sur l'épisode. Seuls liens : [#9524](https://github.com/rathena/rathena/issues/9524)
(`NPC_LOCKON_LASER` de Tan dévorant), [#9631](https://github.com/rathena/rathena/pull/9631)
(groupes du navire fantôme et des antiquités de Tan), #10111 (clés de raffinage du cache-col Gaebolg).

| Présent dans `db/re` | Absent |
|---|---|
| 62 objets `Ep21_*` dans `item_db_etc` (orbes, pierres, cartes), 1 dans `item_db_usable` | les mobs : 59 entrées **commentées**, Id et AegisName seuls, sans stats (les mêmes 63 noms en commentaire dans notre `hall_of_life.yml`) |
| les 22 pièces Gaebolg et Yorscalp | `mob_skill_db` : aucune ligne |
| enchantements **143 à 146** (Gaebolg) et **152 à 155** (Yorscalp) | `instance_db`, `quest_db` : aucune entrée |
| 4 réformes : `Gaebolg_A_Hammer_1` à `_3`, `Yorscalp_Scroll_A` | `npc/re` : aucun script |
| groupes `EP21_COSTUME_BOX1/2`, `YOR_CARD_P_BOX`, 30 `RT_EP21_*` (tablettes de runes) | `IG_YOR_CARD`, `IG_TAN_BOX`, `SC_GROGGY_ON` |
| sprites `JT_4_EP21_*`, `EFST_GROGGY`, les 20 cartes dans `map_index` / `maps_athena` | familier : `EP21_ICESEAHORSE` commenté |

### hayakawakaki — l'original

`hayakawakaki/rathena-script-collection`, dossier `Episode 21/`, commit `04b95b29e`
(2026‑06‑23), signé **crazyarashi**. La source la plus complète, avec les dialogues
officiels :

| Élément | Contenu |
|---|---|
| Quêtes | `21_Heroes_Age.c` (681 Ko) |
| Instances | `Gimli_Infiltration.c` (109 Ko), `Mysterious_Ghostship.c` (77 Ko), `Final_Battle.c` (63 Ko), `Secret_Altar.c` (32 Ko), `Silent_Sanctuary.c` |
| Terrain, économie | `Mapflags.c`, `Shops.yml`, `YORSCALP_SHOP.yml`, `21_MAP_DROP` (7 cartes) |
| Données | 50 mobs, `mob_skill_db` (27 Ko), 24 objets, familier, `21_INSTANCE` (Id 147 à 152, **151 en double**), `21_QUEST`, `21_REPUTATION` (Id 13, « Gaebolg Resistance »), `21_SKILL` (`NPC_GROGGY_ON`, 792), `21_STATUS` |
| Yorscalp | `DB_Yorscalp/` : objets, groupes, quêtes, réforme, drops, mobs et compétences |
| C++ | `ItemGroup.patch` : `IG_YOR_CARD`, `IG_TAN_BOX` |

Dépend de `Function.c`, déjà chez nous depuis l'EDDA
(`moon/rathena/other/hayakawakaki_functions.npc`). Licence : GPL-3.0 affichée, mais le
README dit « don't redistribute » — même réserve que pour l'EDDA.

### brHades — copie de hayakawakaki

[glitzhXEC/brHades](https://github.com/glitzhXEC/brHades) (GPL-3.0) : `a9ebedab8`
« initial release ep21 » (2025‑12‑09), puis `eae85d074`, `c0b848dca`, `c60d2bdf7`,
`d3d23fd5f`, `7ae526852` (+26 201 lignes), `316c33f91` et `a5f8240f7` (2026‑03‑24).

- `21_Heroes_Age.txt` est celui de hayakawakaki à ≈ 200 lignes près, **crédit de
  crazyarashi retiré** : attribution douteuse, à ne pas prendre comme source.
- Les premières versions de Final Battle et du navire fantôme (signées Capuche et
  AoShinHo) sont des scripts simplifiés, aux dialogues traduits automatiquement.
- Mobs : 39 puis 64 entrées, stats estimées (Seawind niveau 236, 28,8 M PV).
- Cartes renommées (`Seawind_Card` au lieu de l'amont `Sea_Wind_Card`) ; deux combos
  cassés en doublons, en partie réparés par `c60d2bdf7`.
- C++ : `IG_YOR_CARD`, `IG_TAN_BOX`, `SC_GROGGY_ON` (identiques au patch de hayakawakaki).
- `instance_db` aux Id 100 à 106 ; ≈ 212 quêtes.

Copies sans apport : AoShinRO/brHades, WillianErthal/brHades4th-version,
sammeepay/serverTHClassic22.

### patnawa/rathena_pn — reconstruction libre

`npc/custom/episode21/` (2026‑09‑03 au 09‑13), GPL-3.0-or-later, chaque fichier en
« clean-room reconstruction » avec ses sources citées (le même dépôt nous avait servi pour
une première version du Crash d'aéronef).
14 fichiers (≈ 150 Ko) : progression, mobs de terrain, les 5 instances (Final Battle en
trois difficultés), Black Haired Beast, services d'équipement, réputation et
bénédictions des familles, quotidiennes, raccordement de la navigation, barters ; 64 mobs,
`mob_skill`, `instance_db`, groupe de réputation. Plus compact : les systèmes et les
verrous, pas les dialogues officiels. Redistribution sans réserve.

### Web

- [Episode 21: Age of Heroes — MuhRO wiki](https://wiki.muhro.eu/21_Age_of_Heroes)
- [Yorscalp — Rate My Ragnarok](https://ratemyragnarok.com/episodes/21/yorscalp/)
- [Episode 21 — Rate My Ragnarok](https://ratemyragnarok.com/episodes/21/) (contredit les autres, peu fiable)
- [Article coréen de la sortie](https://m.hungryapp.co.kr/news_en/news_view.php?bcode=news&pid=121484)

## 3. Portage

Le tableau qui suit est l'état **d'avant** le portage (2026‑11‑22), gardé pour mémoire ; les lots disent ce qui a été fait.

| Élément | État |
|---|---|
| Cartes | les 20 dans `conf/maps_athena.conf` et dans `db/pre-re/map_cache.dat` / `db/import/map_cache.dat` |
| Client | ROenglishRE a 108 objets EP21 dans `ItemDBNameTbl.lub`, les musiques des cartes et les intérieurs. Relevé du 2026‑12‑14 (`roc-cli map reads` sur l'installation) : **les 22 cartes se chargent entières**, 1 713 fichiers (sol, modèles, textures, eau, sons) tous trouvés, 286 sprites EP21, nom et musique pour chacune. Les fichiers qui semblent manquer sont des clones de `resnametable` : `jor_tmple2.gat` et `jor_sklf2.gat` → `1@mdtem.gat`, `1@twbs2.gat` → `1@twbs.gat`, `1@ep21c` → `1@ep21b` (gat et rsw, dont le sol est `1@ep21b.gnd`). Pas de minimap pour 11 cartes (intérieurs, `luna_sf1`/`luna_sf2`, instances), comme pour plusieurs instances du 20 |
| Mobs | **lot A fait** (2026‑12‑14), voir ci-dessous |
| Objets, quêtes, instances, scripts | aucun, sauf les 26 matériaux du lot A ; `hall_of_life.yml` garde les 63 noms commentés de l'amont |
| Déjà en place | `EP17_2_EP21` (objet de transition du 17.2), `Function.c` de hayakawakaki ; en C++, `NPC_GROGGY_ON` et son statut, `IG_YOR_CARD_P_BOX` (portés avec le Hall of Life), l'énumération de `NPC_LOCKON_LASER` sans son entrée `skill_db` |
| `jor_sklf1`, `jor_sklf2` | le **Yorscalp difficile** : hayakawakaki y pose les mobs `*_H` (22412 à 22422) et un MVP, `EP21_B_YORTUS_A_H` |

**Source choisie** (2026‑12‑14) : hayakawakaki, commit `b76eb85` du 2026‑10‑22.

### Lot A — mobs et compétences (porté le 2026‑12‑14, non validé en jeu)

| Élément | Détail |
|---|---|
| Fichier | `db/import/mobs/ep21.yml`, **61 mobs** (22300 à 22374 et 22412 à 22422), dans le Footer de `db/import/mob_db.yml` |
| Base | `21_MOB.yml` (50) et `mob_db_yorscalp.yml` (12) ; `EP21_YOR_TAN_B`, défini dans les deux, pris dans sa version Yorscalp (plus de butin) |
| Conversion | `re_to_prere_mob.py` sans retouche, ATK inchangée ; `Resistance` et `MagicResistance` retirés. Mobs normaux 564 000 à 601 000 PV, MVP de terrain 9,0 à 9,6 M, boss d'instance 4,7 à 12,1 M |
| `DamageTaken` | retiré partout : il frustre le joueur, qui voit ses coups réduits. Les 11 `*_H` de Yorscalp ne différaient des mobs normaux que par lui (10 %) : ils prennent à la place **1,2 M de PV, 15 M pour les deux MVP** `EP21_B_YORTUS_*_H`, et l'EXP qui en découle (choix du joueur du 2026‑12‑15 ; d'abord dix fois leurs PV convertis, 5,8 M et 95,8 M, hors d'échelle avec le serveur). Les boss d'instance (capitaine, Tan) le reçoivent aussi du script de Final Battle par `setunitdata` : à traduire en PV au lot F |
| EXP | la source n'en donne qu'à 8 mobs : dérivée des PV finaux pour les 36 autres qui combattent (1,6 × PV, métier 0,65 ×), comme le fait le convertisseur. Sans EXP : PNJ `EP21_NPC_*`, invocations `G_*`, `EP21_MD_BOX1` |
| Complément | PV de `EP21_YOSTER_E` (Joster Cook), absents de la source : 30 105 830 (Divine Pride, dpRO), soit 565 809 après conversion |
| Butin | cartes EP21 (300506 à 300532) retirées jusqu'au lot D, `Tan_Antiquity` jusqu'au lot D (l'antiquité 103537 de l'amont, voir lot B). Deux objets que la source nomme par leur Id rendus à leur nom : `Ep20_Fluor_Cell_Sour` (1001231), `Brown_Dia` (1001480) |
| Matériaux | 26 objets en fin de `item_db_etc.yml` (1001628 à 1001664) : 22 `Ep21_*` de `21_ITEM.yml` et les 4 pierres magiques `Ep21_*_E_Stone3` de `db/re` que lâchent les MVP |
| Compétences | 437 lignes en fin de `db/import/mob_skill_db.txt`. Trois lignes à 18 colonnes complétées, une à 20 ramenée à 19, un doublon d'Icehorn retiré. `NPC_LOCKON_LASER` (773) de `EP21_YOR_TAN_B` commentée : aucune entrée `skill_db`, ni chez nous ni en amont (rathena#9524) |
| Audits | `audit_mob_skills.py` et `audit_status.py` : 0 problème ; chargement : les 61 mobs, aucune erreur nouvelle |
| Absents de la source | `EP21_YOR_TAN_H` et `EP21_MD_BOX2`, que l'amont nomme : à revoir avec les instances |

### Lot B — C++ (clos le 2026‑12‑14 sans code)

Les deux groupes du patch de hayakawakaki ont leur équivalent dans l'amont, énumération et
constante de script comprises, déjà présentes dans notre `itemdb.hpp` et
`script_constants.hpp` :

| hayakawakaki | Amont (`upstream/master` du 2026‑12‑02) | Objet qui l'ouvre |
|---|---|---|
| `IG_YOR_CARD` | `IG_YOR_CARD_P_BOX` : les 18 fragments de cartes de héros (1001837 à 1001854) à taux égaux, ≈ 5,6 % | `Yor_Card_P_Box` (103512) |
| `IG_TAN_BOX` | `IG_AEGIS_103537` : diamants dorés, fruits, monnaies Yorscalp, avec des quantités que la source n'a pas | l'antiquité de Tan dévorant difficile (103537), `Tan_Antiquity` chez hayakawakaki |

Le patch n'est donc pas porté. Restent pour le lot D : les définitions de ces deux groupes
dans nos bases (`db/re/item_group_db.yml`, aux `aegis_*` à renommer), les objets qui les
ouvrent et ceux qu'ils tirent. `NPC_LOCKON_LASER` (son entrée `skill_db`) reste du C++ à
écrire, avec Final Battle (lot F).

### Lot C — terrain (porté le 2026‑12‑14, non validé en jeu)

| Élément | Détail |
|---|---|
| Spawns | `moon/mobs/ep21.npc`, chargé après `ep20.npc` : les 46 lignes de hayakawakaki sur `jor_raise1`, `jor_raise2`, `jor_tmple1`, `jor_tmple2`, `jor_base`, `jor_sklf1`, `jor_sklf2` ; densités et délai de 5 s de la source |
| MVP | `moon/mobs/mvps.npc`, 6 h (Divine Pride, dpRO, pour Ice Horn et les Yortus ; leurs versions éveillées prennent le même). Ice Horn (`jor_raise2`), Jortus Judge (`jor_tmple1`), Jortus Executioner (`jor_tmple2`) : 8 points de classement ; Awakened Jortus Judge (`jor_sklf1`) et Awakened Jortus Executioner (`jor_sklf2`), à dix fois les PV : 15 |
| Noms des MVP éveillés | la source donnait aux deux `EP21_B_YORTUS_*_H` le nom des normaux : « Awakened » ajouté, comme les autres `*_H` et comme Divine Pride (« 각성 ») |
| Portails | fin de `moon/mobs/ep21.npc` : les 72 portails statiques de la source (Lunaforma et Alberta avec leurs intérieurs, Rising Land, Jornville, les étages de l'église et de Yorscalp, les abords de Lunaforma) ; 9 doublons exacts écartés (même case, même destination) |
| Passages scriptés | non portés : ils lisent la chaîne et arrivent avec les quêtes (lot E). Diver Fapa (`jor_tail`) → Scale Island → barque vers Lunaforma ; Rising Land → église (quête 17752), → Yorscalp (quête 18360, défini deux fois dans la source), → abords de Lunaforma ; barques Lunaforma ↔ Alberta |
| Mapflags | `nomemo` sur `jor_crk`, `jor_crk_p`, `mbase_in`, `jalbe_in`, `luna_sf1`, `luna_sf2`, `jor_raise1`, `jor_raise2`, `jor_tmple1`, `jor_tmple2`, `jor_sklf1`, `jor_sklf2` ; `noteleport` sur l'île, les intérieurs, les abords de Lunaforma et Yorscalp |
| Écartés | `nobranch` (inversé sur ce fork) ; le `nowarp` provisoire de la source sur `jor_sklf1`/`jor_sklf2` (« à changer après le changement de zone d'aleos »), comme le `nowarp` de `jor_sanct` au 20 ; mapflags des instances, au lot F |
| Noms de carte | 15 noms dans `db/import/map_index.yml`, repris de `map_names.yml` de moonclient (coquille « Jormgand » du client gardée) |
| Warp Agent | menu des donjons, entrée **Lunaforma** (`QuestDunMenu(5)`) : `jor_raise1`, `jor_raise2`, `jor_base`, `jor_tmple1`, `jor_tmple2`, `jor_sklf1`, `jor_sklf2`, ouverts **dès le niveau 230 sans quête**, choix du joueur du 2026‑12‑14. Lunaforma et Alberta n'y sont pas : on n'en sort encore que par la chaîne. Les sept cases déclarées à la navigation (`.@navm$[479]`) |
| Contrôle | 151 coordonnées (positions et destinations des portails, arrivées du Warp Agent) toutes sur une cellule praticable du `map_cache` ; chargement : 22 754 PNJ (+72), aucune erreur ni aucun avertissement nouveau |
| Branches | `db/import/mob_summon.yml`, validé par le joueur le 2026‑12‑15 : les **24 mobs de terrain normaux** dans `Branch_Of_Dead_Tree` (32000) et les **3 MVP normaux** (Ice Horn, Jortus Judge, Jortus Executioner) dans `Bloody_Dead_Branch` (25000). Écartées : les versions éveillées de Yorscalp (`*_H`, dix fois les PV), les invocations `G_*`, les PNJ, les mobs d'instance et le coffre |

### Sous-lot D1 — équipements et enchantements (porté le 2026‑12‑14, non validé en jeu)

| Élément | Fichier | Détail |
|---|---|---|
| Pièces | `item_db_armor.yml` | les 20 pièces Gaebolg (niveau 245) et Yorscalp (250) de `db/re`. DEF **Gaebolg 15/8, Yorscalp 16/8** (armure-robe / cape-bottes, choix du joueur ; Glacier 12/6, Dim Glacier 14/7) ; accessoires sans DEF ; `ArmorLevel` 1 ; grade retiré, blocs de grade compris (code mort sans grade) ; traits convertis (README §2) ; DEF par raffinage retirée (règle Glacier) ; `bDef,100` littéral des bottes en 10 (règle des équipements, ÷10) ; paliers +12 en `getallrefine() >= 24` ; `bFixedCast` et `bIgnoreRes*RaceRate` retirés (inertes en pré-re) ; `[1]` au nom |
| Couronnes Yorscalp | `item_db_armor.yml` | déjà portées le 2026‑12‑13 (`7b0013331`) avec un palier `.@r >= 11`, `ArmorLevel` 2 et leurs blocs de grade : mises au même régime (`getallrefine() >= 22`), deux erreurs de chargement en moins |
| Marteaux | `item_db_usable.yml`, `item_reform.yml` | ce sont des réformes d'un cran : le marteau Gaebolg « +9 » garde son effet, +9 → +10 ; le marteau Yorscalp, +10 → +11 en kRO, est **ramené à +9 → +10** pour les pièces Yorscalp (couronnes comprises) ; le marteau Gaebolg « +10 » n'est pas porté, sa pièce de départ ne pouvant pas monter ; le « +11 » (`Gaebolg_A_Hammer_3`) devient un « +8 », **+8 → +10**, matériaux d'origine (choix du joueur, 2026‑12‑15) (choix du joueur : « le +11 pose +10 ») |
| Transformation | `item_db_usable.yml`, `item_reform.yml` | `Yorscalp_Scroll_A` : chaque pièce Gaebolg devient la pièce Yorscalp correspondante (ticket Wigner, monnaies Yorscalp) |
| Matériaux | `item_db_etc.yml` | `Ep21_Wigner_Ticket`, `Yorscalp_Serpent`, `_Symbol`, `_Spirit`, pierres magiques `Ep21_*_E_Stone1` et `2` (8) ; les `_Stone3` sont venues au lot A |
| Enchantements | `item_enchant.yml` | **143 à 146** (Gaebolg) et **152 à 155** (Yorscalp) de `db/re`, Id libres chez nous : Lobelia, enchantements parfaits, coûts de l'amont (1 M de zeny, pierres magiques, extraits des épisodes 19 et 20, tous chargés) |
| Butin de Yorscalp | `map_drops.yml` | `map_drop_yorscalp.yml` de la source, oublié au portage et ajouté le 2026‑12‑15. Taux du joueur : Spirit of Yorscalp 3 % et 4 %, Symbol of Curse 1,5 % et 2,25 % (étages 1 et 2 ; 0,1 et 0,125 %, 0,05 et 0,075 % dans la source) ; Shape of Fallen Serpent garanti sur chaque MVP éveillé et dans le cristal de Final Battle (normal et difficile) ; boîte Past Heroes garantie dans ce cristal (20 % dans la source) |
| Objets sans source | `moon/barters.yml`, `item_reform.yml` | la source ne donne nulle part le marteau Yorscalp ni les boîtes de costumes I et II : le marteau rejoint celui de Gaebolg chez Brave Dog (200 tickets, 7 M de zeny), les boîtes vont chez Popo (100 tickets chacune). Transformation Gaebolg → Yorscalp, chez Sansan : 100 Spirit par pièce au lieu de 200 (choix du joueur, 2026‑12‑15) |
| Enchantement des couronnes | `item_enchant.yml`, `item_db_enchant.yml` | **156**, chez Sansan, oublié au portage et ajouté le 2026‑12‑15 avec ses 22 enchantements (313406 à 313427) : statistiques, puis Strength, Intelligence, Smart, Speed ou Defense of Yorscalp 1 à 4, puis Warrant of Arbiter ou of Bailiff au choix. Coûts et taux de l'amont, au seul grade 0 ; P.ATK et S.MATK en dégâts, RES et MRES en 1 à 4 % par cran de 2 raffinages |
| Orbes | `item_db_enchant.yml` | les 40 orbes de forêt `Ep21_*` : traits convertis, +11 en `getallrefine() >= 22`, `bFixedCast` retiré ; orbe de DEF ÷50 et de MDEF ÷5 (règle des orbes du 19) ; aucune compétence de classe |

### Sous-lot D2 — cartes et combos (porté le 2026‑12‑14, non validé en jeu)

| Élément | Fichier | Détail |
|---|---|---|
| Cartes | `item_db_card.yml` | les 29 cartes des mobs (300505 à 300533) : traits convertis, +11 en `getallrefine() >= 22`, arme de niveau 5 en niveau 4 (Scalleg, Velelling, Yormi, Yormi Missionary, Ghost Ship Captain) |
| Drops | `mobs/ep21.yml` | 0,01 %, protégés du vol, sur 29 mobs et les 11 versions éveillées de Yorscalp (carte de leur modèle, comme la source). Chaque carte suit le nom de son mob : la source donnait à Seawind la carte Yoster Fixer, à Jordos Judge celle de Yortus Bailiff, et aucune à Jordos Inquisitor |
| Combos | `item_combos.yml` | 39 combos amont en 25 blocs (sets Gaebolg et Yorscalp, couronnes, paires de cartes), par les conversions de `port_combos.py` ; aucun cas manuel |
| Albums | `item_group_db/oca.yml`, `mca.yml`, `mvpenchant.yml` | validés par le joueur le 2026‑12‑14 : les 24 cartes de mobs normaux à l'album commun (`Rate: 1`, 830 → 854), les 5 de boss et de MVP (Icehorn, Yortus Arbiter, Yortus Bailiff, Ghost Ship Captain, Devouring Tan) à l'album magique (269 → 274) et à l'enchanteur MVP (`Rate: 1`, 145 → 150) |
| Contrôle | | 75 objets ajoutés au D1, 29 au D2, aucune collision d'Id ; `audit_refine_tiers.py` : plus aucun palier du 21 hors d'atteinte ; chargement : 748 erreurs (752 avant, toutes de niveaux d'arme et d'armure antérieurs) |

### Sous-lot D3 — objets divers, familier, réputation, échanges (porté le 2026‑12‑14, non validé en jeu)

| Élément | Fichier | Détail |
|---|---|---|
| Objets | `item_db_usable.yml` | aile de Lunaforma (`Teleport_Ep21`, vers `jor_mbase` 338,148, l'arrivée de la barque d'Alberta), crevette d'apprivoisement, ailes des deux étages de Yorscalp (`Jorscalp_Fly_Wing_1`/`2`, utilisables seulement sur leur étage), `Corruped_Fruit` (soin complet), antiquité de Tan dévorant (`Tan_Antiquity`, 103537), boîtes de costumes I et II. Les `aegis_*` de `db/re` y prennent les noms de hayakawakaki ; les scripts absents de `db/re` viennent de la source, celui des ailes corrigé (un `if` sans accolades suivi d'un `else` ne se chargeait pas) |
| Familier | `pet_db.yml`, `item_db_pet.yml` | Ice Seahorse, bloc commenté de `db/re` (valeurs « unknown » gardées, capture 2000) ; RES et MRES 10/5 en `bSubRace` 2/1 `BF_WEAPON` et `BF_MAGIC` ; œuf `Ice_Seahorse_Egg` (9157) |
| Groupes | `item_group_db/ep21.yml` (nouveau) | `AEGIS_103537` (antiquité : diamants dorés, fruits, ailes, monnaies Yorscalp, quantités de l'amont) et `EP21_COSTUME_BOX1`/`2` (costumes déjà chez nous), de `db/re` |
| Butin | `mobs/ep21.yml` | Tan dévorant (`EP21_YOR_TAN_B`) lâche l'antiquité à 15 % et 50 %, comme la source |
| Réputation | `reputation.yml`, `reputation_group.yml` | les sept factions de la source, **Id 13 à 19** (libres, et cités en dur par ses scripts), -1000 à 1000 : Résistance Gaebolg, Nerius, Heine, frères Lugenburg, flotte Walter, marchands Wigner, mercenaires Richard ; groupe 4 « Lunaforma » |
| Drops de carte | `map_drops.yml` | minerais de `21_MAP_DROP` sur `jor_raise1`, `jor_raise2`, `jor_tmple1`, `jor_tmple2`, `jor_base` (Shadowdecon, Zelunium et leurs minerais, poussière d'Etel) ; ceux des instances au lot F |
| Échanges | `moon/barters.yml` | `EP21_Store` (aile, marteau, pièces Gaebolg contre tickets Wigner), `EP21_Exchange` (pierres magiques), `EP21_Store2` (pierres de fleur de neige, cristaux, crevette), `EP21_STORE6` (couronnes Yorscalp). Noms de la source, ses PNJ arrivent au lot E. Marteau +10 retiré ; `EP21_Store3`, chez Brave Dog (1 000 points auprès des sept familles), vend le marteau +8 → +10 contre 200 tickets et 7 M de zeny. `EP21_STORE4` (ailes de Yorscalp) est une `marketshop` de script, lot E |
| Cartes de héros | `item_db_card.yml`, `item_db_etc.yml`, `item_db_usable.yml`, `item_group_db/ep21.yml`, `moon/barters.yml` | 17 cartes (300585 à 300601) aux noms de la source : leurs compétences de 4ᵉ classe passent par la table de `skills_classes_fermees.md`, étendue et validée le 2026‑12‑14 (une paire par carte dans la classe de base, **chaque remplacement acceptant l'arme de la compétence d'origine**, consigne du joueur : `LK_HEADCRUSH`, `ASC_METEORASSAULT`, `GS_TRACKING`, Rose Blossom en luth et fouet). 17 fragments (**5** contre une carte, échange `EP21_STORE5` ; 30 dans la source), noms de `db/re` corrigés ; boîte Past Heroes (`Yor_Card_P_Box`, `IG_YOR_CARD_P_BOX` de l'amont, taux égaux). Nadoyo (Spirit Handler, Doram) écartée avec son fragment et son échange |
| Écartées | | récompenses des tablettes de runes `Rt_Ep21_*` (système absent ; celles du 19 et du 20 non plus) |
| Contrôle | | chargement : 748 erreurs et 6 avertissements, comme avant |

### Lot E — quêtes (porté le 2026‑12‑14, non validé en jeu)

| Élément | Fichier | Détail |
|---|---|---|
| Quêtes | `db/import/quest_db.yml` | les **207** de `21_QUEST.yml` (195) et `Quest_DB_yorscalp.yml` (12), Id 8882 à 24049, aucune collision avec `db/pre-re` ni l'import ; trois titres « Wait: … » mis entre guillemets (YAML invalide) ; champs tous lus par notre serveur (`Targets`, `Location`, `MapName`, `TimeLimit`) |
| Script | `moon/rathena/quests/quests_21.npc` | `21_Heroes_Age.c` de hayakawakaki (18 800 lignes, 575 PNJ), en cp1252 et CRLF, chargé après les quêtes du 20. Retiré : le terrain statique déjà porté au lot C (81 portails, 51 spawns et MVP, 2 mapflags) et le second `#ep21_raise1_to_sklf1` (en double). Corrigé : `Vellelopy` → `Ep21_Vellelopy` (objet 1001643), `ET_PROFUSELY_SWAT` → `ET_PROFUSELY_SWEAT` (sinon lu comme une variable à 0), symboles hors cp1252 (☆ ★ ※ ♬) en `*` et `~` |
| Fonctions | `moon/rathena/other/hayakawakaki_functions.npc` | `pctalk`, `pcblock` et `npc_resize`, de la version actuelle de `Function.c`, que la chaîne, Final Battle et Gimli Infiltration appellent |
| Objets de quête | `item_db_etc.yml` | les neuf de `db/re` (1001619 à 1001627) : produits de Lunaforma, herbes, papier froissé, tablette de Heine |
| Entrée | | Diver Fapa (`jor_tail`) ouvre la chaîne à la fin du 20 (quête 18233) et au niveau 230. Notre chaîne du 20 termine bien 18233, et l'Episode Clear Ticket du 20 la marque aussi (`.q200_done`) |
| Navigation | `quests_21.npc` | 25 téléportations de script déclarées au générateur (`naviregisterwarp` dans l'`OnInit`, sans effet en jeu) sur 24 PNJ : portails de l'église et de Yorscalp, barques Lunaforma ↔ Alberta, Rising Land, Scale Island, Diver Fapa, portes vers les abords de Lunaforma. Les PNJ masqués (`CLOAKED`, scènes d'un seul passage) n'en reçoivent pas |
| Warp Agent | `moon/warp_agent.npc` | **Lunaforma** au menu des villes, verrouillée comme Diver Fapa (fin du 20, niveau 230 ; fermée, elle renvoie vers lui), agent sur place (`jor_mbase` 213,192), arrivée 210,190, case déclarée à la navigation (`.@navm$[486]`). Le menu des donjons garde ses sept cartes ouvertes dès 230 sans quête |
| Ville | `moon/mapflag/town.npc` | drapeau `town` sur `jor_mbase`, comme Issgard |
| Combos carte de héros + couronne Yorscalp | `db/import/item_combos.yml` | les 17 combos amont (grade A, (raffinage − 10) × 12 %) convertis le 2026‑12‑15, après avoir été écartés à tort comme inertes : couronne à +10, **+12 % à 22 de raffinage total, +24 % à 30** (choix du joueur), sur les compétences converties de chaque carte. La formule amont poussée au bout donnerait 120 % dès 40. Exceptions retirées de `audit_episode.py` |
| Contrôle | | chargement : 23 330 PNJ (+576 avec l'agent de Lunaforma), 748 erreurs et 6 avertissements, comme avant ; aucune constante inconnue (relevé de tous les identifiants en majuscules face aux constantes, objets, mobs et compétences). `audit_episode.py --carte` sur les 15 cartes du 21, après une génération complète de la navigation : plus aucune carte injoignable (Lunaforma, Alberta, Scale Island et les abords l'étaient avant les déclarations) ; restent 19 combos amont antérieurs au 21 |
| Commit | | le script, les quêtes, les objets et les fonctions ont été commités en cours de route par une autre session (`ce823ee46`, 2026‑12‑14 21 h 42), dans leur état final ; son message dit les quêtes « reprises de db/re », elles viennent de hayakawakaki |
| Bénédictions | `db/import/status.yml` | Mandel donne, à 1 000 de réputation, la bénédiction de chaque faction (`SC_CONTENTS_4` à `10`), statuts que seul `db/re` définissait : chaque `sc_start` aurait échoué en jeu. Portés, `bAtkRate` en `bAddClass` (relevé par `audit_status.py` au lot F) |

### Lot F — instances (porté le 2026‑12‑15, non validé en jeu)

| Instance | Id | Cartes | Entrée | Délai | Au Warp Agent |
|---|---|---|---|---|---|
| Gimli Infiltration | 93 | `1@mdtem`, `2@mdtem` | chaîne | — | non |
| Mysterious Ghost Ship | 94 | `1@wtgs` | Maristella (histoire, `jor_albe`), Nillem (quotidienne, `jor_albe` 195,179) | 16823 | oui |
| Final Battle | 95 | `1@ep21b` (`1@ep21c`) | Heine (`luna_sf2`, histoire) | 12646 | non |
| Secret Altar | 96 | `1@ep21a` | chaîne | — | non |
| Silent Sanctuary | 97 | `1@twbs2` | chaîne | — | non |
| Final Battle (Normal), (Hard) | 98, 99 | `1@ep21b` | Heine (`luna_sf2` 260,46) | 12648 | oui (une entrée) |

La source les numérotait 147 à 152, avec 151 en double. Noms inchangés : le script de quêtes les crée par leur nom. Constantes `INST_*` régénérées (`tools/gen/gen_instance_constants.py`).

| Élément | Détail |
|---|---|
| Scripts | `moon/instances/GimliInfiltration.npc`, `MysteriousGhostShip.npc`, `FinalBattle.npc`, `SecretAltar.npc`, `SilentSanctuary.npc` : copies de hayakawakaki en cp1252 et CRLF (le navire fantôme est en cp949 dans la source) ; symboles hors cp1252 et restes coréens mal encodés en `*`. Chargés après `Immortal.npc` |
| Tan dévorant (Final Battle) | choix du joueur du 2026‑12‑15. En kRO : 1 % des dégâts, sauf pendant les fenêtres d'étourdissement de 5 s après chaque vague de bombes (10 % en facile, 5 % en normal, aucune fenêtre en difficile), et PV relevés par la difficulté (570 M, 1,07 G, 2 G). Ici : **invulnérable hors fenêtres** (modes `Ignore*`, 1 dégât par coup, sans le +100 % d'ATK que donnerait `SC_INVINCIBLE`), **pleins dégâts dans les fenêtres, dans les trois modes**, PV à l'échelle des boss du serveur : **3 M en facile, 5 M en normal, 10 M en difficile** (d'abord 89,5 M, 336 M et 672 M, les PV de kRO ÷ la part de dégâts en fenêtre ; pour mesure, Lasgand a 21,6 M et Buwaya 1,8 M). `UMOB_RES` et `UMOB_MRES` retirés |
| Tan de l'histoire (Final Battle) | invulnérable hors fenêtres (au lieu de `DamageTaken` 1), pleins dégâts dedans ; le script lui retire toujours 20 % de ses PV à chaque cycle |
| Capitaine du navire | `EP21_MD_CAPTAIN` et `_B` : **5 M et 8 M de PV**, EXP à l'avenant, sans `DamageTaken` (choix du joueur ; d'abord 46,6 M et 120,8 M) |
| Délai | `Memory Chaos - Wait` (12648, Final Battle normal et difficile) : `3d 4h` ramené à `4h`, règle du reset quotidien des instances |
| Mapflags | le jeu standard des instances du 20 sur les sept cartes : `nomemo`, `noicewall`, `noteleport`, `monster_noteleport`, `nosave`, `nowarp`, `nowarpto`, `partylock`, `restricted 6` ; `nodrop` sur `1@ep21a` (source). Sans `nobranch` |
| Drops | `map_drops.yml` : butin du capitaine (`1@wtgs`) et du coffre de Final Battle (`1@ep21b`) : pierres magiques 1 à 3, diamants dorés (`aegis_1001480` → `Brown_Dia`), extraits du 19, pierres de fleur de neige |
| Warp Agent | menu des instances : **Mysterious Ghost Ship** (vers Nillem) et **Final Battle (Normal, Hard)** (vers Heine), derrière le verrou de Lunaforma (fin du 20, niveau 230), avec leur délai pour la couleur ; destinations déclarées à la navigation et rangées parmi celles du seul menu des instances |
| `NPC_LOCKON_LASER` | toujours commentée : aucune implémentation, ni chez nous ni en amont, qui la commente aussi sur ses propres mobs (rathena#9524). Tan dévorant garde ses autres compétences |
| Contrôle | chargement : 96 instances, 23 589 PNJ (+259), 748 erreurs et 6 avertissements, comme avant ; aucune constante inconnue dans les cinq scripts ; les 8 compétences lancées par script existent ; `audit_mob_skills.py` et `audit_status.py` : 0 problème. `audit_instance.py`, passé le 2026‑12‑19 avec `--name` (les noms sont posés par `quests_21.npc`) sur les six instances : chargement, `instance_db`, cartes (9 mapflags chacune), quêtes et objets OK ; seul relevé, l'absence au Warp Agent de Gimli, Secret Altar, Silent Sanctuary et Final Battle d'histoire (passages de la chaîne, voulu) et de Final Battle (Hard) (qui partage la ligne du normal). Son parseur ne lit pas les mobs posés par `mobhm` ou par tableau de chaînes : relevé à part, les 20 identifiants distincts des cinq scripts sont tous des mobs chargés |
| Hard mode | Final Battle et Mysterious Ghost Ship (2026‑12‑15, non validé en jeu), comme Immortal et Sticky Sea. Le chef de groupe choisit la difficulté Moonlight à la création, par `hardmode_menu`, chez Nillem (première remontée à bord et quotidienne) et chez Heine, où elle s'ajoute au mode normal ou difficile. Les passages d'histoire (Maristella, première bataille) n'en ont pas. Équipage, capitaine 22372 et Tan 22373 apparaissent par `mobhm` ; expérience de base × N. Dès 2, la remise donne en plus N millions de zeny, de quoi porter ses tickets Wigner à N fois et, dès 7, un Mystical Card Album, une seule fois puisqu'elle efface la quête. **PV de Tan** : × 3N par‑dessus ceux du mode, soit 300 M au plus (difficile, 10). **Renovatio** : retiré à Tan à toutes les difficultés (choix du joueur), car il rend 9 % des PV max toutes les 5 s, soit environ 80 % de la barre entre deux fenêtres. Les serpents explosifs et le cristal restent hors difficulté : en tuer assez à temps ouvre la fenêtre |
| Reste | `EP21_YOR_TAN_H` et `EP21_MD_BOX2`, que l'amont nomme, n'apparaissent dans aucun script. |

### Lot G — client (porté le 2026‑12‑15)

Tables de `G:\GitHub\moonclient\dist\data\yaml_files`, régénérées depuis le serveur après les
lots A à F (procédure du §11 de la feuille de route).

| Table | Changement |
|---|---|
| `item_db`, `mob_db`, `mob_db_context`, `map_drops`, `status` | `server_db.py` : objets, mobs, drops de carte et d'instance, bénédictions des factions |
| `monster_list`, `item_groups`, `craft_recipes`, `laphine`, `item_reform`, `item_enchant` | régénérées ; les conteneurs du 21 (boîte Past Heroes, antiquité de Tan, boîtes de costumes) y sont avec leur contenu ; marteaux, transformation Yorscalp et enchantements de Lobelia dans les fenêtres de réforme et d'enchantement |
| `reputation` | les sept factions de Lunaforma (13 à 19) et leur groupe |
| `item_properties` | uniquement des ajouts (527 non empilables, 128 en boutique d'achat, 489 poids) : la table rattrape le serveur, 21 compris |
| `warp_agents`, `pets` | l'agent de Lunaforma (et ceux d'Issgard et du Loup Gris, oubliés jusqu'ici) ; l'Ice Seahorse |
| `quests` | les 207 quêtes du 21 y étaient déjà (table native) ; 21 quêtes d'attente marquées `cooldown: true`, restreint à l'épisode comme au 20 |
| `item_info` | **faits** : `--retirer-faits`, 1 302 faits redits par le serveur retirés dans 286 fiches (dont la DEF renewal des pièces du 21). **Texte** : 101 des 109 fiches du 21 changent (faits et texte), alignées sur les scripts convertis : traits en statistiques classiques, P.ATK et S.MATK en « Physical/Magical damage », RES et MRES en réduction de dégâts, C.RATE en dégâts critiques, DEF par raffinage retirée, paliers +11/+12 en « Refine Level +N and Refine Total Stuff +2N », sections de grade et incantation fixe retirées, DEF des orbes ÷50 et MDEF ÷5, `DEF +100` des bottes en 10, niveau d'arme 4 ; cartes de héros réécrites avec leurs compétences de remplacement, sans leur combo inerte avec la couronne |
| `navigation` | génération complète après le lot F (avec `--generate-navi`, « no SQL connection is opened ») : Lunaforma, Alberta, Scale Island et les abords raccordés ; `--fraicheur` ne relève que des écarts antérieurs |
| `quest_atlas` | régénéré le 2026‑12‑15 (moonclient `1a3f947a7`), une fois le garde `npc_guard` ouvert par le joueur aux générateurs de `scripts/yaml_tables/` : **126 quêtes** du 21 ajoutées, aucune autre ne bouge. 111 sous une région neuve, « Geoborg Base Lunaforma » (`jor_mbase`, déclarée pivot de région dans le générateur avec `icas_in`, pour que le 19 et le 20 gardent la leur), 8 en instances, 7 sous Issgard (celles qui se prennent dans le présent) |
| `quest_wiki` | régénéré (moonclient `b06f6b2b5`) : aucun lien pour le 21, iRO Wiki n'en a aucune page ; son script est au périmètre du générateur pour le jour où une page paraîtra |
| Textes | 34 lignes d'`item_info` et de `quests` montraient une ponctuation Windows‑1252 lue en CP949 (« It뭩 » pour « It's »), dont neuf objets du 21 : réparées (moonclient `845ec59bd`) |
| `recommended_quests` | l'affiche **70** de l'onglet « Recommandées » (table native : `reco_70.bmp`, départ chez le plongeur Fapa) et son parcours : **34 étapes sur sept lignes**, 19 d'histoire et 15 annexes (5 histoires, 8 tâches quotidiennes, 2 instances à refaire). L'épisode n'a pas de variable : chaque étape se juge sur ses quêtes et finit avec la dernière. Relevé sur `quests_21.npc` et les cinq instances, recoupé avec la page de MuhRO (218 pas, annexes, quotidiennes) ; iRO Wiki n'a aucune page du 21. Les emplacements propres à MuhRO (Mandel, par exemple) cèdent à ceux du serveur |
| `quests` | 19200 : la fiche native disait « RPS with Troy » ; le serveur en fait la pêche de Vallen Wok, « Food Procurement(Fishing) » |
| Commit | moonclient `2a9a8e2e7` |

Le relevé du parcours a fait corriger trois défauts de la source, tous dans
`quests_21.npc` et `quest_db.yml` :

| Défaut | Correction |
|---|---|
| Routes d'évasion de Wilhelm (17777, 17778) | les deux `Location` étaient croisées : la chasse « Northern Raised Land » comptait sur `jor_raise2`, la terre du sud. `jor_raise1` est bien celle du nord (on y entre par le haut de `jor_raise2`, et la table des cartes du client la nomme ainsi) |
| Délai de Final Battle normal | `erasequest 12674`, deux chiffres inversés, au lieu de `12647` : le délai échu n'était jamais effacé, donc jamais reposé (`setquest` refuse une quête déjà au journal), et le mode normal se rejouait sans limite dès le lendemain de la première entrée |
| Entrée de Final Battle (Hard) | elle exigeait la quête 12650 achevée, que l'instance ne fait qu'effacer : le mode difficile ne s'ouvrait à personne. Choix du joueur, le 2026‑12‑15 : chaque joueur qui entre doit avoir la réputation (`hasUnlockedHard`, 1 000 points auprès des sept familles), comme le chef qui crée l'instance |

### Tablettes de runes (écrites le 2026‑12‑22, non essayées en jeu)

Les dix ensembles et quinze runes de l'épisode, au compte Moonlight, dans la
fenêtre de moonclient (icône du menu ou `/runes`) ; aucun PNJ. Décisions, données et reste à faire :
`docs/plan-tablettes-de-runes.md`. `sql-files/rune_tablet.sql` se joue avant le démarrage.

### Episode Clear Ticket (ajouté le 2026‑12‑15)

`moon/episode_clear.npc` s'arrêtait à l'épisode 20, faute d'histoire pour le 21. Il reçoit la
partie **210** :

| Élément | Choix |
|---|---|
| Ticket | `EpisodClear21` (1001215), repris de `db/re` dans `db/import/items/item_db_etc.yml`, nommé « Episode 21 Clear Ticket » comme les autres ; **9 000 000 z**, dans la suite d'un million par épisode (validé par le joueur) |
| Conditions | niveau de base 230 et épisode 20 fini ou reçu (`.order` : 200 puis 210), comme chez le plongeur Fapa |
| Histoire finie | `isbegin_quest(18360) == 2` : l'épisode n'a pas de variable, sa dernière quête achevée le dit |
| Ce que le ticket pose | les **113 quêtes** de la chaîne principale, toutes achevées (`.q210_done`), attente de dix minutes (18357) et quête de l'instance Final Battle (12656) comprises. Aucune n'est effacée : l'histoire les laisse toutes achevées, et ce qui la suit se teste sur elles (23247, 17768, 16819, 18360) |
| Non touché | histoires secondaires, quotidiennes et délais, qui s'ouvrent d'eux-mêmes ; ni EXP, ni tickets Wigner, ni réputation, ni costume de la tablette. La tablette de Heine (`Ep21_Tab`), objet de l'histoire, est reprise |
| Client | fiche 1001215 dans `item_info.yml`, `item_db.yml` régénéré |

Aucun déblocage de compte n'est à poser : celui de Lunaforma (`##dun_open_lunaforma`) tient
à la fin du 20 (quête 18233), que le ticket du 20 pose déjà.

### Petits écarts corrigés (2026‑12‑15)

| Écart | Correction |
|---|---|
| Silent Sanctuary | le contrôle de groupe lisait `getcharid(0)`, le personnage, toujours vrai : un joueur seul n'avait aucun message et l'instance ne s'ouvrait pas. `getcharid(1)` |
| Délai du mode difficile | la fiche 12648 du client annonçait trois jours, le serveur le remet chaque jour |
| Warp Agent | la ligne de Final Battle lit ses deux délais, comme Glastheim Purification : orange quand l'un court, rouge quand les deux courent ; sans la réputation du mode difficile, le normal décide seul |
| Titres serveur | les commandes de Mandel (17784 à 17787) étaient décalées d'un cran, et 24048 disait le premier étage de Yorscalp |
| Noms | une seule graphie pour l'épisode : Lunaforma, Gaebolg, Gimli, Yorscalp, Jormungand (cartes, quêtes, dialogues) ; `jor_sklf1` et `2` s'appellent « Yorscalp F1 » et « F2 ». La famille royale « Geoborg » du 16.1 garde la sienne |

## 4. Ce qui manque

- **Validation en jeu**, de bout en bout : histoire, instances, hard mode, ticket de rattrapage.
- **`NPC_LOCKON_LASER`** : Tan se bat sans, aucune implémentation en amont (rathena#9524).
- **`EP21_YOR_TAN_H` et `EP21_MD_BOX2`**, que l'amont nomme : absents de la source, donc d'ici.
- **Tablettes de runes** (`Rt_Ep21_*`) : le système n'existe pas chez nous ; son portage est planifié dans `docs/plan-tablettes-de-runes.md`.
- **iRO Wiki** n'a aucune page de l'épisode : aucun lien depuis l'atlas.
- **Licence** : la source demande « don't redistribute », comme pour l'EDDA.
- **Stats des mobs** de la source non confrontées à kRO ; les PV des boss sont les nôtres.
