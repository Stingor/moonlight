# Épisodes de contenu kRO depuis la fin du pré-renewal

Index des fiches. Un fichier par épisode, de la bascule Renewal (2009) à l'épisode 20
(2023). Objectif : savoir, épisode par épisode, **ce que kRO a livré**, **ce que
rAthena implémente**, et **ce que Moonlight a déjà porté ou pas**.

Relevé initial le **2026-08-25**, synthèse remise à jour le **2026-10-07** (16.2 : **2026-11-06** ; 17.1 : **2026-11-11** ; 16.2 à 18 en production le **2026-11-15**), sur les dépôts locaux
`d:\Mes documents\GitHub\rathena` et `d:\Mes documents\GitHub\moonlight`.

## Les fiches

| Fiche | Épisode | Date kRO | État Moonlight |
|---|---|---|---|
| [00_transition_renewal.md](00_transition_renewal.md) | La bascule Renewal (frontière `pre-re` / `re`) | 2009‑06‑17 → 2010 | frontière assumée : Moonlight reste `PRERE` |
| [13-3_el_dicastes.md](13-3_el_dicastes.md) | 13.3 — El Dicastes | 2009‑12‑23 | **porté** |
| [14-1_bifrost.md](14-1_bifrost.md) | 14.1 — Bifrost (Mora, Dewata, Malangdo, Port Malaya) | 2010‑06‑30 | **porté** |
| [14-2_eclage.md](14-2_eclage.md) | 14.2 — Eclage | 2011‑12‑21 | **porté** (sauf le mode Vague) |
| [14-3_bataille_decisive.md](14-3_bataille_decisive.md) | 14.3 — Decisive Battle | 2012‑12‑26 / 2013‑03‑19 | **porté** (Temple du Dieu Démon compris) |
| [15-1_phantasmagorika.md](15-1_phantasmagorika.md) | 15.1 — Phantasmagorika (Verus) | 2013‑07 | **porté** |
| [15-2_memory_record.md](15-2_memory_record.md) | 15.2 — Memory Record | 2013‑12‑23 | **porté** (Infinite Space compris) |
| [16-1_banquet_des_heros.md](16-1_banquet_des_heros.md) | 16.1 — Banquet of Heroes | 2015‑02‑25 | **porté** (Forteresse Céleste et EDDA comprises) |
| [16-2_terra_gloria.md](16-2_terra_gloria.md) | 16.2 — Terra Gloria (Rock Ridge, Illusions) | 2016‑03‑09 | **en production** |
| [17-1_illusion.md](17-1_illusion.md) | 17.1 — Illusion (Cor, Rudus, OS) | 2018‑07‑18 | **en production** (contenu de l'intervalle et mode défi d'OGH compris) |
| [17-2_heritage_du_sage.md](17-2_heritage_du_sage.md) | 17.2 — Sage's Legacy (Varmundt) | 2020‑10‑30 | **en production** (Niflheim renewal, Rudus 4F, Amicitia, chaîne de quêtes, quatre instances, économie du manoir) |
| [18_direction_de_la_priere.md](18_direction_de_la_priere.md) | 18 — Direction of Prayer | 2021‑02‑01 | **en production** (terrain, chaîne, réputation, instances, économie, réforme Adulter → Vivatus) |
| [19_issgard.md](19_issgard.md) | 19 — Issgard, Land of Snow Flowers | 2022‑01‑19 | **porté** (mobs et leurs compétences, terrain, quêtes, économie, instances, enchantements Snowflower et Glacier, coffret d'Ultra Limacina) ; tests en jeu à faire |
| [20_the_undying.md](20_the_undying.md) | 20 — The Undying | 2023‑03‑02 | **en cours** depuis brHades (Capuche) : mobs, C++, terrain, objets, quêtes, instances et tables client portés (lots A à G, D2 et zone de terrain du Hall of Life, non validés en jeu) ; instances Lake of Fire et Hall of Life non portées |
| [21_age_of_heroes.md](21_age_of_heroes.md) | 21 — Age of Heroes (Lunaforma, Gaebolg, Yorscalp) | 2024‑04‑03 | **non porté** (relevé du 2026‑11‑22) : cartes déclarées ; ni mobs ni scripts en amont, sources hayakawakaki, brHades, patnawa |

## Synthèse : ce qui reste à migrer, par coût croissant

Récapitulé depuis les fiches. Les chiffres sont mesurés, pas estimés.

### Niveau 1 — une ligne de configuration

Une seule instance a encore son entrée dans `db/import/instance_db.yml` — la base
réellement chargée — et son script sur le disque sans être branchée. Il ne manque que
la ligne `npc:` dans `moon/scripts_moon.conf` (et le renommage en `.npc`).

| Contenu | Épisode | Entrée existante | Script |
|---|---|---|---|
| Mode Vague — Forêt et Ciel (`1@def01`, `1@def02`) | 14.2 | ids 22 et 23 | `moon/instances/WaveMode.npc` |

**Portés depuis le relevé du 2026‑08‑25** — ils figuraient ici ou au niveau 2 :

| Contenu | Épisode | Entrée `instance_db` | Script actif | Commit |
|---|---|---|---|---|
| Temple du Dieu Démon (`1@eom`) | 14.3 | id 27 | `moon/instances/TempleofDemonGod.npc` | `aad78faa0`, `cb1239043`, `965fd53e6` |
| Espace Infini (`1@infi`) | 15.2 | id 38 | `moon/instances/InfiniteSpace.npc` | `793d8d952`, `8552f26a1` |
| Forteresse Céleste (`1@sthb`) | 16.1 | id 33 | `moon/instances/SkyFortress.npc` | `59ed6f066` |
| EDDA — Demi-lune en plein jour (`1@pop1`) | 16.1 | id 44 | `moon/instances/EddaHalfMoonInTheDaylight.npc` | `d22a214d0` |
| Donjons du week-end et du vendredi (`1@md_pay`, `1@md_gef`) | 16.2 | ids 45 et 46 | `moon/instances/WeekendDungeon.npc`, `FridayDungeon.npc` | `8aca3a646` |
| Village Poring (`1@begi`) | 16.2 | id 47 | `moon/instances/PoringVillage.npc` | `8aca3a646` |

Le branchement n'a jamais été le vrai travail : chacun de ces portages a demandé
d'extraire des mobs, quêtes ou objets restés dans `db/re`, et de porter les mapflags
qui ne vivaient que dans `npc/re/mapflag/`.

### Niveau 2 — brancher un script et créer son entrée `instance_db`

| Contenu | Épisode | Carte |
|---|---|---|
| Jardin du Crépuscule / Hey! Sweety | 17.2 | `1@bamn`, `1@bamq` |
| Jardin d'Eau (normal + difficile) | 17.2 | `1@ghg` |
| Jardin de Fleurs Caché / Zones de Sécurité | 17.2 | `1@herbs` |
| Ferme Perdue dans le Temps | 17.2 | `1@lost` |
| Niflheim renewal (spawns) | 17.2 | `nif_dun01/02` |

Soit **sept contenus de groupe** dont les scripts sont déjà sur le disque et dont les
cartes sont déjà dans le mapcache — il manque la déclaration dans
`db/import/instance_db.yml` et la ligne de conf, mais l'expérience des quatre
portages ci-dessus montre qu'il faut s'attendre aussi à des mobs, quêtes et mapflags
restés côté `re`.

### Niveau 3 — ajouter des mobs puis décommenter

| Contenu | Épisode | Mobs à écrire | Script |
|---|---|---:|---|
| Instances Lake of Fire et Hall of Life | 20 | **7** (`MD_PRI_DRAGON_1` à `_4`, `MD_PRI_RIGEL`, `_AC`, `_ACS`) | à porter depuis patnawa/rathena_pn, rien en amont |

Le Hall of Life de terrain ne figure plus ici : ses 48 `SPIRIT_*` ont été écrits et
`for_dun.npc` décommenté le 2026‑11‑18. Il reste ses deux instances, avec 7 boss à
convertir et deux entrées `instance_db` à créer. Les donjons Illusion
de l'épisode 16.2 ne figurent plus ici : 72 mobs portés, huit donjons activés, en production depuis le 2026‑11‑15.
Rudus et OS (17.1) non plus : portés le 2026‑11‑08 ; ni le terrain du 18 (Loup Gris, Oz) : porté le 2026‑11‑14.

### Niveau 4 — écrire la chaîne narrative

`quests_17_2.txt`, `quests_18.txt`. Ce sont des portages lourds, avec les économies associées
(Fragments d'Améthyste) à convertir. `quests_17_1.txt` est porté (69 quêtes, le 2026‑11‑08),
avec l'économie de Cor.

### Hors périmètre

Aucun épisode n'est plus hors périmètre depuis le 2026‑11‑17. L'épisode **19** est porté depuis la PR
[rathena/rathena#8527](https://github.com/rathena/rathena/pull/8527). L'épisode **20** a
une conversion complète du même auteur (Capuche) dans le dépôt
[glitzhXEC/brHades](https://github.com/glitzhXEC/brHades/commit/c2196f9be) ; son plan de
portage est dans [20_the_undying.md](20_the_undying.md), zone de terrain du **Hall of Life**
comprise (portée le 2026‑11‑18 avec le Jardin du Temps). Ses deux instances, Lake of Fire
et Hall of Life, ne sont pas portées (§ 5 de la fiche).

Classes **3ᵉ et 4ᵉ**, **Doram/Summoner**, **Kagerou/Oboro**, **Rebellion**,
**Homunculus S**, plafonds 150 → 260 : structurellement incompatibles avec un build
`PRERE`.

## Les trois contraintes qui pèsent sur toute migration

Elles reviennent dans chaque fiche ; elles sont posées ici une fois pour toutes.

### 1. Moonlight est un build pré-renewal, sans 3ᵉ classe

`src/config/renewal.hpp` ne définit que `PRERE` : aucune option Renewal n'est activée.
`moon/job_master.npc:23` refuse explicitement `class >= Job_Rune_Knight && class <= Job_Mechanic`.
Les classes jouables restent les 2‑1/2‑2 et transcendantes.

Le niveau de base, lui, **n'est pas plafonné à 99** : le vrai plafond est
`MaxBaseLevel: 999` dans `db/import/job_exp.yml`. Le `max_lv: 99` de
`conf/import/battle_conf.txt` ne sert qu'au clamp d'affichage côté client
(`clif.cpp:1049`) — un `BaseLevel < 100` ou `< 160` dans un PNJ d'entrée est donc
atteignable et n'est pas un motif de blocage.

Conséquence : ce n'est pas le niveau qui empêche de reprendre un contenu kRO conçu
pour les paliers 100 / 130 / 150 / 175 / 185 / 200, ce sont les **classes** et les
**formules**. Le contenu doit être **rééchelonné**, pas seulement recopié : prérequis
de quête, récompenses d'EXP et surtout difficulté des mobs (cf. contrainte 2).

### 2. Les statistiques renewal ne se transposent pas telles quelles

`db/re/mob_db.yml` est calibré pour les formules ATK/DEF/MATK renewal et pour des
personnages de niveau 100+. Repris sans retouche en pré-renewal, un mob d'épisode 16+
devient soit intuable, soit trivial. Idem pour les équipements : la séparation
ATK/MATK, le niveau d'équipement et la table de raffinage renewal n'existent pas ici.

Ampleur du fossé **chez rAthena amont** (`db/pre-re` vs `db/re`) :

| Base | pre-re | re | écart brut |
|---|---:|---:|---:|
| `mob_db.yml` | 1 004 | 2 675 | 1 671 |
| `item_db_equip.yml` | 2 017 | 12 982 | 10 965 |
| `item_db_usable.yml` | 1 905 | 6 415 | 4 510 |
| `item_db_etc.yml` | 2 247 | 9 959 | 7 712 |
| `instance_db.yml` | 37 | 78 | 41 |

**Ces chiffres ne décrivent pas Moonlight** : `db/pre-re/` y est débranché — voir
l'encadré ci-dessous.

**Traits des 4ᵉ classes** (règle du 2026‑11‑16, appliquée à tout le contenu porté) : en
pré-re, POW, P.ATK, RES… se chargent sans erreur mais ne font rien (`battle.cpp` et
`status.cpp` ne les lisent que sous `#ifdef RENEWAL`). Ils sont convertis dans les scripts
et dans les fiches client :

| Trait | Devient |
|---|---|
| `bPow`, `bSta`, `bSpl`, `bWis`, `bCon`, `bCrt` | `bStr`, `bVit`, `bInt`, `bInt`, `bDex`, `bLuk`, même valeur ; `bAllTraitStats` → `bAllStats`. Vaut aussi pour une condition : `readparam(bSta)` devient `readparam(bVit)`, et la fiche dit « base VIT » |
| `bPAtk n` | `bonus2 bAddClass,Class_All,n` (1 P.ATK = +1 % de dégâts) |
| `bSMatk n` | `bonus2 bMagicAddClass,Class_All,n` |
| `bRes n` | `bonus3 bSubRace,RC_All,d,BF_WEAPON`, d = round(80n/(n+400)), au moins 1 (formule de RES) |
| `bMRes n` | `bonus3 bSubRace,RC_All,d,BF_MAGIC`, même formule |
| `bIgnoreResRaceRate`, `bIgnoreMResRaceRate` | retirés : les monstres n'ont plus de RES ni de MRES à ignorer |
| `bCRate n`, `bHPlus n` | `bCritAtkRate n`, `bHealPower n` |

La RES ne passe pas par `bNearAtkDef`/`bLongAtkDef` : en pré-re, ces deux bonus réduisent
AUSSI les dégâts magiques (`battle_calc_cardfix`, sous `#ifndef RENEWAL`), alors que la RES
ne réduit que le coup physique. `bonus3 bSubRace,…,BF_WEAPON` (ou `BF_MAGIC`) borne la
réduction à la nature du coup.

Les fiches disent « Physical damage +n% », « Decreases physical damage taken from enemies
of every race by n% »… La règle
précédente (épisodes 18 et 19 : « les traits restent ») est abandonnée.

### 2 bis. Où vivent réellement les données de Moonlight

Le chargement d'une base rAthena suit la chaîne `Footer: Imports:` depuis le fichier
racine `db/<nom>.yml` (`YamlDatabase::parseImports`, `src/common/database.cpp:176`) —
il n'y a **aucun** import implicite.

Or Moonlight a mis en commentaire la ligne `- Path: db/pre-re/…` dans dix fichiers
racine : `mob_db`, `item_db`, `item_group_db`, `instance_db`, `item_combos`, `skill_tree`,
`statpoint`, `job_stats`, `mob_summon`, `achievement_db`. **Tout passe par `db/import/`.**

| Base | Ce qui est réellement chargé (mesuré le 2026‑10‑07) | Entrées |
|---|---|---:|
| mobs | `db/import/mob_db.yml` (1 452) + 48 fichiers de `db/import/mobs/` | **2 208** |
| objets | `db/import/items/*.yml` (11 fichiers) | **14 330** |
| instances | `db/import/instance_db.yml` | **41** |
| quêtes | `db/pre-re/quest_db.yml` (3 691) + `db/import/quest_db.yml` (178) | **3 787** |

Deux conséquences pratiques :

- `db/pre-re/mob_db.yml`, `db/pre-re/item_db_*.yml` et `db/pre-re/instance_db.yml` sont
  des **fichiers morts** : les éditer n'a aucun effet. Les 1 004 ids du premier sont un
  sous-ensemble strict du roster réel, ce qui explique que rien ne manque à l'usage ;
- **`quest_db` fait exception** : `db/pre-re/quest_db.yml` est bien chargé, c'est donc là
  qu'une entrée de quête manquante doit être ajoutée.

Toute la suite de ce dossier raisonne sur les bases `db/import/`.

### 3. Le client n'est pas le facteur limitant

Le mapcache suit lui aussi la logique d'import, mais par un autre mécanisme :
`map_readallmaps` (`src/map/map.cpp:4018`) empile **trois** fichiers dans l'ordre
`db/import/map_cache.dat`, `db/pre-re/map_cache.dat`, `db/map_cache.dat`, et pour
chaque carte la **première occurrence trouvée gagne**.

| Fichier | Cartes |
|---|---:|
| `db/import/map_cache.dat` | **1 309** |
| `db/pre-re/map_cache.dat` | 1 103 — sous-ensemble strict du précédent |
| `db/map_cache.dat` | 0 (fichier de 8 octets) |
| **union effective** | **1 309** |

`db/map_index.txt` déclare 1 322 cartes, et il n'y a pas d'`import/map_index.txt`.

Contrôle exhaustif : les **196 cartes** citées dans ce dossier — villes, champs,
donjons et cartes d'entrée d'instance des épisodes 13.3 à 20, Issgard et le
labyrinthe du serpent compris — sont **toutes** présentes, dans le cache comme dans
l'index. **Zéro manquante.**

Autrement dit : **le blocage est entièrement côté serveur**. Aucune fiche de ce
dossier ne peut invoquer « le client ne sait pas afficher la carte » comme motif de
blocage.

## Convention de lecture de l'état Moonlight

Moonlight distingue par l'extension :

- `.npc` — script adopté, référencé dans `moon/scripts_moon.conf`, **actif** ;
- `.txt` — copie brute de rAthena déposée dans l'arborescence mais **non référencée**,
  donc inerte ;
- ligne `// npc: …` dans `scripts_moon.conf` — script présent mais **volontairement
  désactivé**.

Cette convention est ce qui permet de dire, dans chaque fiche, si le travail restant
est « écrire » ou seulement « brancher et rééquilibrer ».

## Sources

- [Episodes — Ragnarok Online Encyclopedia](https://ragnarok-online-encyclopedia.fandom.com/wiki/Episodes)
  (une page par épisode, contenu principal et contenu intercalaire)
- [Ragnarok Episode Timeline — Hercules Board](https://board.herc.ws/threads/ragnarok-episode-timeline.3554/)
  (chronologie datée des patchs kRO serveur principal, tenue par des développeurs d'émulateur)
- [Episodes — Hazy Forest](https://hazyforest.com/episodes:list)
- [iRO Wiki](https://irowiki.org/) — pages d'épisode et de donjon
- [ROGGH Library](https://roggh.com/roggh-content/) — guides détaillés à partir de l'épisode 14.2
- Journal git de [rathena/rathena](https://github.com/rathena/rathena) pour l'état d'implémentation
