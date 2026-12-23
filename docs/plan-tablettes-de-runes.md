# Plan — les tablettes de runes (*Rune Tablet System*)

État (2026-12-23) : **les épisodes 17 à 21 sont écrits.** L'épisode 21 (10 ensembles) a été
essayé en jeu ; les épisodes 17 à 20 (40 ensembles, 80 runes) ne l'ont pas encore été.

## Pourquoi c'est un chantier

kRO a ajouté aux épisodes 17 à 21 (puis au chapitre 1) une progression de
personnage hors équipement : on active des **runes** en payant des matériaux de
l'épisode, chaque **ensemble** de runes complet à 2 pièces ou plus donne un bonus,
et chaque ensemble se **raffine** sur 15 niveaux. Le personnage choisit **une**
tablette active. Les boîtes `Rt_Ep17_*` à `Rt_Ep21_*` que lâchent nos épisodes
portés sont les récompenses de ce système : sans lui, elles n'ont pas de sens,
d'où leur absence à chaque portage (épisodes 19, 20, 21).

Il faut à la fois des données (tables, objets), du C++ (état persistant, calcul
des statistiques), des PNJ et, à terme, une fenêtre de moonclient.

## Ce que décrit le système

Source : les tables du client kR (`E:\2025-07-16\System\Rune\*.lub`, bytecode
Lua 5.1, lisibles par `roc-cli lua json` via `scripts/yaml_tables/client_lua.py`
de moonclient) et les textes anglais de ROenglishRE (`SystemEN\Rune\desc.lub`,
`set_desc.lub`, en clair).

| Table | Contenu |
|---|---|
| `runesystemid` | identifiants : 133 runes, 65 ensembles, 7 étiquettes (EP17 à EP21, `CHAPTER01`, `EVT`) |
| `rune_info` | chaque rune → sa ligne de coût d'activation |
| `runeset_info` | chaque ensemble → ses runes (jusqu'à 6), ses 15 lignes de coût de raffinage, sa table de chances |
| `runeSystem_table` | 438 lignes de coût `[objet, quantité]` |
| `runeset_info.GradeTable` / `GradeTable_Fail` | chances de réussite par niveau et gain de chance après un échec, sur 100 000 : le niveau 1 vaut 15 % |
| `runeset_reward` | par ensemble, 7 boîtes : récompenses d'activation (`Rt_*_A`) et d'achèvement (`Rt_*_C`) |
| `itemDecom` | 1 163 objets décomposables (cartes), par lot de 1 ou de 30, en runes imparfaites et parfaites |
| `set_desc` (ROenglishRE) | le texte des bonus par nombre de pièces, la seule description des effets |

Règles relevées :

- **Activer une rune** coûte, pour l'épisode 21 : 250 à 850 tickets Wigner,
  1 à 3 exemplaires de deux à cinq cartes de mobs de l'épisode, 100 à 250 de ses
  matériaux de mobs. Certaines runes demandent à la place des pièces
  d'équipement **gravées**.
- **Graver** une pièce (`R_Gaebolg_Armor`…) est une réforme de `db/re/item_reform.yml`
  (263 lignes) : la pièce et 10 runes imparfaites donnent l'objet gravé, raffinage,
  cartes, options et enchantements perdus.
- **Activer un ensemble** (2 runes au moins) coûte aussi : 250 à 850 tickets, 150 à
  300 runes imparfaites et une parfaite.
- **Raffiner un ensemble** coûte des runes imparfaites, une rune parfaite aux
  niveaux au-dessus de +10 et quelques tickets de l'épisode ; un échec ne fait rien perdre
  d'autre que les matériaux et augmente la chance suivante (page officielle).
- **Décomposer** une carte : 1 à 3 runes imparfaites, ou 33 à 99 et 25 % d'une
  parfaite par lot de 30 ; une carte de boss ou de MVP donne davantage.
- **Une seule tablette active** (MuhRO) ; en changer est libre. La page officielle
  ne dit pas ce point.
- **Portée** : par personnage selon la page officielle, par compte selon MuhRO.

Bonus (65 ensembles) : en grande majorité des effets pré-renewal (dégâts contre
une race, une taille, un élément : 32 lignes ; ATK et MATK ; PV et PM max ;
critique ; incantation variable ; vitesse d'attaque ; délai après compétence).
Une vingtaine de lignes portent des statistiques renewal (P.ATK, S.MATK, POW,
SPL, CON, C.RATE, RES, MRES), que les règles déjà appliquées aux équipements
convertissent. Plusieurs ensembles visent « les monstres de l'épisode N ».

Exemple, épisode 21, ensemble *Company* (6 runes) : à 2 pièces dégâts physiques
+6 % (+1 % par 3 niveaux), à 4 P.ATK +20 et dégâts physiques +4 %, à 6 critique
+15 et dégâts critiques +35 % (+5 % par 3 niveaux).

### Périmètre chiffré (épisodes 17 à 21)

| | Nombre | Chez nous |
|---|---|---|
| Ensembles | 50 (13, 9, 10, 8, 10) | — |
| Runes | 95 | — |
| Matériaux distincts | 420 | 259 ; absents : **158 objets gravés** `R_*`, les deux runes, une carte |
| Boîtes de récompense | 146 | 2 ; les 144 autres sont dans `db/re` avec leurs groupes |
| Objets décomposables | 1 163 (toutes étiquettes) | 1 053 |

Le chapitre 1 (11 ensembles) et les événements (4) restent hors du périmètre :
le chapitre 1 n'est pas porté, et ses cartes (300633 à 300667) n'existent pas ici.

## Décisions prises (lot 0)

| # | Décision du joueur |
|---|---|
| D1 | progression au **compte Moonlight** ; tablette active au personnage (variable `RUNE_TABLET_SET`) |
| D2 | **une** tablette active |
| D3 | bonus de kRO **divisés par deux** (arrondis au supérieur), raffinage **plafonné à +10** : rien ne dépasse +10 sur Moonlight |
| D4 | cartes du **sac et de la réserve de l'album** ; un emplacement débloqué de l'album n'est jamais touché. Les cartes liées, louées ou favorites non plus |
| D5 | mêmes matériaux que kRO, **chances triplées** (chance de base et gain par échec) |
| D6 | gravure **portée** (`item_reform`) |
| D7 | groupe de race `RC2_EP21`, posé sur 48 mobs de `ep21.yml` (les PNJ exclus) |
| D8 | PNJ d'abord, puis **la fenêtre seule** : le PNJ est retiré le 2026-12-22 |

Coût moyen d'un ensemble de +0 à +10, échecs compris, hors activation :

| Ensemble | Essais | Runes imparfaites | Tickets Wigner |
|---|---|---|---|
| Compagnie (table ordinaire) | 21 | 333 (647 aux chances de kRO) | 116 (224) |
| Emprise (Tan) | 26 | 539 (1 027) | 257 |

## Questions d'origine (lot 0)

| # | Question | Options | Proposition |
|---|---|---|---|
| D1 | Portée de la progression | personnage / compte de jeu / compte Moonlight | **compte Moonlight**, comme l'album de cartes : la progression est longue et chère, la refaire par personnage la rend rebutante ; la tablette *active* reste choisie par personnage |
| D2 | Combien de tablettes actives | une / une par épisode / toutes | **une**, comme kRO : c'est ce qui borne la puissance |
| D3 | Valeurs des bonus | celles de kRO / réduites d'un facteur / barème par catégorie | **barème par catégorie** : pourcentages de dégâts tels quels (même ordre que nos cartes), statistiques renewal par nos règles d'équipement, à valider sur l'épisode 21 avant les autres |
| D4 | Quelles cartes se décomposent | toutes celles de kRO / sauf MVP / liste à nous | les 1 053 présentes ; à trancher : les cartes **de l'album de cartes** peuvent-elles être décomposées depuis lui, ou seulement depuis le sac |
| D5 | Coûts d'activation | ceux de kRO / réduits | ceux de kRO, avec nos ajustements de monnaie déjà faits (fragments, tickets) ; les cartes demandées restent des cartes |
| D6 | Gravure | portée par `item_reform` / supprimée (runes sans pièces) | **portée** : les 158 réformes existent dans `db/re`, et la gravure donne enfin un usage aux pièces de transition |
| D7 | « Monstres de l'épisode N » | nouveaux groupes de race / liste de cartes / bonus retiré | **groupes de race** `RC2_EP18` à `RC2_EP21` (et `EP17`), posés par le générateur des mobs de chaque épisode ; seul `RC2_EP172*` existe aujourd'hui |
| D8 | Interface | PNJ seul / PNJ puis fenêtre moonclient | **PNJ d'abord**, fenêtre ensuite (lot 6), comme l'album de cartes |

## Lots

### Lot 0 — Relevé et décisions (aucun code)

- Générer les relevés complets : ensembles, runes, coûts, bonus par pièce, chances
  (`GradeTable` : lire l'unité de chaque ligne, dont certaines sont sur 10 000 et
  d'autres sur 100 000).
- Trancher D1 à D8 avec le joueur.
- Fixer le barème de conversion des bonus (D3) sur les dix ensembles du 21.

### Lot 1 — Données (épisode 21 : fait)

Écrit en trois fichiers et non un seul : `rune_db.yml` (15 runes), `rune_set_db.yml`
(10 ensembles) et `rune_decompose_db.yml` (1 053 cartes). Les bonus sont saisis dans
`gen_rune_db.py`, une valeur par niveau. `R_EP1921_BOSS` n'a pas de groupe dans
`db/re` : il est composé ici, 12 cartes de boss des épisodes 19 à 21 à parts égales.

| Fichier | Contenu |
|---|---|
| `tools/gen/gen_rune_db.py` (nouveau) | lit les `.lub` par `roc-cli lua json`, écrit `db/import/rune_db.yml` : runes (coût), ensembles (runes, coûts et chances des 15 niveaux, bonus par nombre de pièces en script), récompenses, décomposition |
| `db/import/rune_db.yml` (nouveau) | la table générée, avec en tête sa mention d'origine et sa commande |
| `item_db_etc.yml`, `item_db_usable.yml` | les deux runes, les 158 objets gravés, les 144 boîtes `Rt_*` |
| `item_group_db/rune.yml` (nouveau) | les groupes `RT_*` de `db/re` |
| `item_reform.yml` | les gravures (D6) |
| `mobs/*.yml` | les groupes de race d'épisode (D7) |

Les bonus s'écrivent comme les scripts d'objets (`bonus bAddRace,…`), le niveau de
raffinage de l'ensemble lu par une fonction de script (`getrunesetlevel()`).

### Lot 1 bis — Épisodes 17 à 20 (fait le 2026-12-23)

Mêmes règles que le 21 : bonus divisés par deux, +10 au plus, chances triplées. En plus :

- **Conversions.** DEF 100 et MDEF 25 de l'Armure automatique valent 8 et 4 (l'écart de nos
  armures à celles de kRO) avant la division ; RES et MRES passent par la formule des
  équipements ; ATK en pourcentage devient des dégâts physiques.
- **Paliers +15.** Les deux drains (*Symptômes d'intoxication*, *Les plus forts*) viennent à +10.
- **Matières retirées des coûts** (`HORS_JEU` dans `gen_rune_db.py`) : les pièces gravées des
  cinq armes Doram et `Beta_Baths_A_Card`, dont le monstre n'est posé nulle part.
- **Casquettes Iwin.** `Ep20_Iwin_Private_C` et `Ep20_Iwin_Corporal_C` n'avaient aucune
  source : les faux Iwin de ces deux grades les lâchent (13,88 %, comme le première classe).
- **Groupes de race** `RC2_EP18` (34 monstres), `RC2_EP19` (32) et `RC2_EP20` (35), PNJ et
  coffres exclus. L'épisode 17 n'a pas de bonus « monstres de l'épisode ».
- **Autobonus.** Le SP rendu par *Croc ardent* est un `autobonus2` : `status.cpp` le rattache
  à tout l'équipement porté, et un personnage sans équipement ne le reçoit pas.
- Les pièces gravées *Entwined* et *Dimension* (chapitre 1) restent hors du périmètre.

### Lot 2 — Serveur (fait)

| Élément | Détail |
|---|---|
| Base | `RuneDatabase` (YAML typé, comme `ComboDatabase`) dans un nouveau `src/map/rune_tablet.cpp/.hpp` |
| SQL | `sql-files/rune_tablet.sql` : runes activées, niveau, chance accumulée et récompenses reçues par ensemble ; tablette active par personnage. Écrit directement par le map-server, comme `card_album.cpp` |
| Chargement | à la connexion (`pc.cpp`, à côté de `card_album_load`) |
| Statistiques | `status_calc_pc_sub` exécute le script de la tablette active, juste après les combos, avec la même garde de recalcul |
| Groupes de race | `RC2_EP17` à `RC2_EP21` dans `map.hpp` et `script_constants.hpp` |
| Commandes de script | activer une rune, raffiner un ensemble, choisir la tablette active, lire l'état, décomposer (contrôles côté serveur : coûts, chances, récompenses) |

### Lot 3 — PNJ (fait, puis retiré)

Retiré avec ses commandes de script quand la fenêtre a su tout faire, gravure comprise.
Ce qui suit décrit ce qu'il était.

Posé à Gonryun, où sont le refiner et l'enchanter : `gon_in,89,20`.

`moon/rune_stone.npc` (cp1252, déclaré dans `moon/scripts_moon.conf`), à Prontera, à côté d'`enchanter.npc` et de `refiner.npc` : décomposition (par 1 ou par 30),
gravure (`item_reform`), activation, raffinage, choix de la tablette, état.
Un raccourci au Warp Agent, s'il le faut.

### Lot 4 — Client (tables ; épisode 21 : fait)

42 fiches ajoutées ; `item_db`, `item_groups`, `item_reform` et `mob_db` n'ont que des
ajouts. `navigation` ne montre aucun PNJ de runes.

Régénérer `item_db`, `item_info`, `item_groups`, `item_reform` de moonclient ;
fiches des runes, objets gravés et boîtes alignées sur le serveur.

### Lot 5 — Essais et audits

- `audit_status.py`, `audit_refine_tiers.py` sur les scripts de bonus ;
- un banc de base de test : activer, raffiner jusqu'à 10, changer de tablette,
  se déconnecter et revenir ;
- en jeu, une tablette du 21 de bout en bout.

### Lot 6 — Fenêtre moonclient (écrit)

La fenêtre du jeu, reprise dans moonclient avec ses images et ses effets (icône du
menu, `/runes`, touche à choisir). Elle remplace le PNJ : on y grave aussi les pièces, on y
affine jusqu'à la réussite, et une aide dit les étapes.

- Règle serveur 44 (`MOONCLIENT_RULE_RUNE_TABLET`) : 1 quand les tables SQL sont là.
- `CZ 0x0F93`, 14 octets : commande, sujet (rune, ensemble ou carte), nombre, album.
  Commandes : relire, activer une rune, activer un ensemble, affiner, prendre une
  récompense, équiper (0 : retirer), décomposer, graver (ouvre la fenêtre de réforme sur
  `R_Ep17_Box`).
- `ZC 0x0F94` : le verdict, puis l'état entier du compte (runes, ensembles, cartes à
  décomposer, gains). Une réponse par commande.
- Table affichée par le client : `rune_tablets.yml`, exportée de `db/import` par
  `scripts/yaml_tables/rune_tablets.py` de moonclient. **À régénérer après tout
  changement de `rune_*.yml`.**

## Risques

- **Équilibre** : un ensemble complet et raffiné vaut plusieurs cartes ; D2 et D3
  en sont la borne. À mesurer sur l'épisode 21 avant d'ouvrir les autres.
- **Économie des cartes** : la décomposition est un puits de cartes, qui concurrence
  l'album et les échanges.
- **Recalcul** : un script de plus par recalcul de statistiques, borné à une
  tablette active ; négligeable devant les équipements.
- **Licence** : les tables viennent du client kR que les joueurs possèdent déjà et
  les textes de ROenglishRE (redistribution permise) ; rien de Gravity n'est
  versionné tel quel, seulement la table générée.

## Ordre conseillé

Lot 0, puis les lots 1 et 2 sur l'épisode 21 seul (10 ensembles, 15 runes), le
lot 3, la fenêtre (lot 6), un essai en jeu, et seulement ensuite les épisodes 17 à 20.
