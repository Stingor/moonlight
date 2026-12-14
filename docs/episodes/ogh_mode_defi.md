# Old Glast Heim : mode défi — fiche de conception

| | |
|---|---|
| Nom officiel | *Old Glast Heim: Challenge Mode* (OGH:CM), « Contaminated Dimension » |
| Sortie | kRO puis serveurs Gravity occidentaux, annonce du **2023‑12‑05** |
| Carte | `1@gl_he` (« Contaminated Dimension », déjà dans le mapcache et le client) ; le wiki iRO cite `4@ghc0`, absent ici |
| Côté rAthena | `instance_db` 49, gabarits de mobs commentés (`MD_C_*`, 20572‑20585), objets et cartes présents, **aucun script** |
| Côté Moonlight | écrit pour Moonlight (`moon/instances/OldGlastHeimChallenge.npc`, instance 57), **ouvert aux joueurs le 2026‑11‑11** |
| État | décisions prises le 2026‑11‑09 (section 8) ; **lot C1 fait le 2026‑11‑09** (section 9), **C2 et C3 écrits le 2026‑11‑10** (sections 10 et 11), réglés sur vidéo et testés par le staff sur `ggpro` du 2026‑11‑10 au 2026‑11‑11, **ouverts le 2026‑11‑11** (section 12) ; **C5 et C4 écrits le 2026‑11‑16** (sections 13 et 14), validés en jeu le 2026‑11‑17 |

Le script n'existe nulle part : ni chez rAthena, ni chez hayakawakaki, ni chez AsurielRO. Ce
qui suit est une **reconstitution**. Les sections 1 à 5 relèvent ce que les sources disent ;
les sections 6 et 7 disent ce que Moonlight en ferait ; la section 8 liste ce qu'il reste à
trancher.

## Sources

| Source | Ce qu'elle apporte | Fiabilité |
|---|---|---|
| Annonce officielle, [renewal.playragnarok.com id=355](https://renewal.playragnarok.com/news/updatedetail.aspx?id=355) (deux images, lues le 2026‑11‑09) | entrée, niveau, cooldown, déroulé en trois temps, tables de coffre, échanges, enchantements, effets des Circlet et des Temporal Jewel | **fait foi** |
| [Divine Pride](https://www.divine-pride.net/database/monster/20574), fiches 20572 à 20585 | stats, compétences (niveaux, déclencheurs, taux) et drops des 14 mobs | données client, fiables |
| [iRO Wiki](https://irowiki.org/wiki/Old_Glast_Heim:_Challenge_Mode) | niveaux de contamination, PV des boss, chances de Himmelmez, mécaniques | communautaire, « needs to be updated » |
| [ROGGH](https://roggh.com/old-glast-heim-challenge-mode/) | mécaniques du combat de boss, conditions de récompense | communautaire, diverge du wiki sur plusieurs points |
| `db/re` (rAthena) | Id, AegisName, objets, cartes | fiable |

## 1. Entrée et cadre (annonce officielle)

- **Oscar** à `glast_01` **143,288** (le wiki dit 139,285). Niveau **170**. Cooldown **3 jours**.
  Récompenses selon le niveau de difficulté.
- ROGGH ajoute un prérequis : avoir fini une fois Old Glast Heim Advanced (porté le
  2026‑11‑09, instance 55).
- Groupe d'un joueur ou plus. Limite de temps 1 h 30 (wiki).
- Quête de cooldown « Aftermath of the challenge » (wiki).

## 2. Niveaux de contamination

L'annonce : « un système de difficulté sélectionnable où l'on débloque des versions plus
fortes après avoir fini une version plus facile ». Le chef de groupe choisit le niveau auprès
d'Oscar. Le compteur de victoires est **par personnage**, quel que soit le niveau joué, et
s'affiche dans l'achievement **129021 « Glastheim Challenge Mode »** (100 victoires, titre
1045), déjà présent dans `db/import/achievement_db.yml` sans cible.

| Niveau | Victoires requises | PV du fantôme (renewal) | Chance de Himmelmez (wiki) |
|---|---|---|---|
| 1 | 0 | 600 M | 4,59 % |
| 2 | 5 | 750 M | 4,72 % |
| 3 | 11 | 900 M | 4,95 % |
| 4 | 18 | 1,05 Md | 5,32 % |
| 5 | 26 | 1,2 Md | 5,88 % |
| 6 | 35 | 1,35 Md | 6,76 % |
| 7 | 45 | 1,5 Md | 8,20 % |
| 8 | 60 | 1,65 Md | 10,87 % |
| 9 | 80 | 1,8 Md | 17,24 % |
| 10 | 100 | 2 Md | 50 % |

Ce qui monte avec le niveau (ROGGH) : les dégâts de tous les monstres, les PV du boss, sa
régénération (300 000 × niveau toutes les 2 s), les PV des épines, le nombre de Prime
Corruption Root, les mécaniques supplémentaires (niveau 3+ : Max Pain, Grim Reaper ;
niveau 9+ : Gradual Gravity, Circle Arena), et les récompenses.

**Écart Moonlight (décision du 2026‑12‑14, demande d'un joueur)** : le compteur qui débloque
les niveaux est **par compte** (`#OGHCM_CLEARS`) : toutes les victoires des personnages du
compte s'additionnent, chacun gardant son propre cooldown de 23 h. Les victoires gagnées avant
ce changement sont reportées à la première connexion de chaque personnage (`#oghcm_clears`).
L'achievement 129021 reste par personnage.

## 3. Déroulé (annonce officielle, complété par les wikis)

1. **Entrée.** Le chef choisit le niveau auprès d'Oscar.
2. **Deux ailes.** Le groupe est réparti au hasard entre l'aile ouest et l'aile est,
   **50 monstres** chacune. L'annonce : « nettoyer les monstres des deux côtés ». Une aile
   nettoyée (moins de 5 restants selon le wiki, 47 tués sur 50 selon ROGGH) ouvre un portail.
3. **Prime Corruption Root.** Quand une aile s'ouvre, des racines apparaissent dans le couloir
   central pour **30 secondes** (1 au niveau 1, jusqu'à 4 ou 5 au niveau 10). Non tuées, elles
   explosent (zone 15×15) et Oscar les détruit lui-même. Elles lâchent des Temporal Gemstone.
4. **Couloir central.** Le chef parle à Oscar au bout du couloir, qui ouvre la salle du boss.
5. **Boss.** Oscar invoque le **Fantôme d'Amdarais**, ou le **Fantôme de Himmelmez** selon la
   chance du niveau. L'annonce : « si vous avez de la chance, ce sera Amdarais ; sinon,
   Himmelmez. Suivez les instructions d'Oscar pour vous placer. »
6. **Coffre.** Le boss tué, un coffre apparaît au centre. Oscar donne ensuite des **Sealed
   Temporal Circlet** à chaque membre, selon la performance du groupe.

**Règles du combat (ROGGH, à reprendre en partie, voir section 6) :** dégâts ramenés à 1 tant
qu'un membre est mort, absent ou trop loin ; boss qui disparaît après 5 minutes de groupe
hors combat ; arène dont il ne doit pas sortir (30 s) ; soin différé de 60 % des dégâts ;
téléportations aléatoires ; grille d'épines suivie d'un Grand Darkness (sous 90 % de PV) ;
immunité d'élément 30 s ; invocation de mutants (Khalitzburg sous 70 %, White Knight sous
50 %, Raydric Archer sous 30 %).

## 4. Monstres (Divine Pride, stats renewal avant conversion)

| Id | AegisName | Nom | Niv. | PV | Race / élément | Rôle |
|---|---|---|---|---|---|---|
| 20572 | `MD_C_HEMEL` | Phantom of Himmelmez | 195 | 2 Md | Angel / Holy 3 | boss (rare) |
| 20573 | `MD_C_AMDARAIS` | Phantom of Amdarais | 192 | 2 Md | Demon / Dark 3 | boss |
| 20574 | `MD_C_WHITEKNIGHT` | Mutating White Knight | 188 | 2 450 483 | Undead / Dark 3 | ailes |
| 20575 | `MD_C_CORRUPTION_ROOT` | Prime Corruption Root | 190 | 36 760 359 | Demon / Earth 3 | couloir, minuté |
| 20576 | `MD_C_KHALITZBURG` | Mutating Khalitzburg | 185 | 2 401 358 | Undead / Dark 3 | ailes |
| 20577 | `MD_C_RAYDRIC` | Cursed Raydric | 182 | 2 362 114 | Human / Dark 2 | ailes |
| 20578 | `MD_C_RAYDRIC_ARCHER` | Cursed Raydric Archer | 186 | 2 394 654 | Human / Dark 2 | ailes |
| 20579 | `MD_C_ZOMBIE` | Cursed Butler | 180 | 2 306 607 | Undead / Undead 2 | ailes |
| 20580 | `MD_C_GHOUL` | Cursed Servant | 184 | 2 360 625 | Undead / Undead 2 | ailes |
| 20581 | `MD_C_THORN` | Thorn | 185 | 50 | Formless / Fire 3 | piège (1 dégât par coup) |
| 20582 | `MD_MANHOLE4` | Manhole | 175 | 10 000 | Formless | piège au sol, invisible |
| 20583 | `MD_C_WHITEKNIGHT_G` | Mutated White Knight | 188 | 2 450 483 | | invoqué par le boss, sans drop |
| 20584 | `MD_C_KHALITZBURG_G` | Mutated Khalitzburg | 185 | 2 401 358 | | invoqué, sans drop |
| 20585 | `MD_C_RAY_ARCHER_G` | Cursed Raydric Archer | 186 | 2 394 654 | | invoqué, sans drop |

Les 14 ont leur sprite dans le client (`c_himel`, `c_amdarais`, `c_whiteknight`…). Les fiches
complètes (caractéristiques, compétences avec niveau, déclencheur et taux, drops) sont sur
Divine Pride, `https://www.divine-pride.net/database/monster/<Id>` pour 20572 à 20585 : le
lot C1 les relève, les met au format `mob_db` et `mob_skill_db`, puis les passe au
convertisseur `tools/util/re_to_prere_mob.py`. Deux points relevés le 2026‑11‑09 : Cursed
Butler et Cursed Servant lâchent la même carte (27388), et les trois invoqués (`_G`) n'ont ni
EXP ni drop.

## 5. Récompenses et monnaies (annonce officielle)

**Coffre du boss**, quantité tirée selon le niveau :

| Niveau | Temporal Fragment | Sealed Temporal Circlet | Temporal Gemstone | Temporal Spell |
|---|---|---|---|---|
| 1 | 1‑15 | 1‑5 | — | — |
| 2 | 1‑20 | 1‑6 | — | — |
| 3 | 1‑25 | 2‑7 | 1‑3 | — |
| 4 | 1‑30 | 2‑8 | 1‑4 | — |
| 5 | 2‑30 | 3‑9 | 1‑4 | 1‑3 |
| 6 | 2‑30 | 3‑10 | 1‑5 | 3‑7 |
| 7 | 3‑30 | 4‑10 | 2‑5 | 5‑11 |
| 8 | 3‑30 | 4‑10 | 2‑6 | 8‑16 |
| 9 | 4‑30 | 5‑10 | 2‑6 | 11‑22 |
| 10 | 4‑30 | 5‑10 | 2‑7 | 14‑28 |

**Les quatre monnaies**, toutes dans `db/re` : Sealed Temporal Circlet (25864), Temporal
Gemstone (25865), Temporal Spell (25866), Temporal Fragment (25867).

**PNJ près d'Oscar :**
- **HUGINN2001** (distributeur) : 5 Sealed Temporal Circlet → un **Circlet of Time** de sa
  classe ; démontage d'un Sealed Circlet → Fragments, Gemstone ou Spell au hasard ; cartes
  **Mutated Khalitzburg** et **Mutated White Knight** à **50 Temporal Spell** chacune (le
  wiki dit 70 pour la Khalitzburg ; l'annonce fait foi).
- **OSC0005** (machine) : enchante le Circlet of Time en trois étapes, plus une remise à zéro
  (500 000 zeny à 70 %, sinon l'objet est détruit ; ou un Nyangvine Fruit à 100 %).
  - 4ᵉ emplacement, 10 Fragments : INT/STR/VIT/LUK +1 à +4.
  - 3ᵉ emplacement, 20 Fragments (mêmes stats et Temporal Jewel) ou 20 Gemstone (Temporal
    Jewel seuls) : Temporal Jewel STR/AGI/VIT/INT/DEX/LUK Lv1 à Lv3.
  - 2ᵉ emplacement, 2 Temporal Spell : Sharp, Expert Archer, ASPD, Spell 1 à 4, ou Mettle,
    Magic Essence, Acute, Master Archer, Adamantine, Affection, Unyielding Lv1 ; ces derniers
    montent jusqu'au niveau 10 contre 4 à 40 Temporal Spell (échec : −1 niveau, jamais de
    destruction).
- **MUNNIN2003** (ROGGH seulement) : échange d'armes Royal / Guardian Knight contre des
  Temporal Spell. À vérifier avant d'en tenir compte.

**Circlet of Time** : 19 versions de classe (`S_Circlet_Of_Time_*`, `db/re/item_db_equip.yml`),
DEF 10, niveau 170, un emplacement, bonus par raffinement et bonus de compétences de 3ᵉ
classe.

## 6. Ce que Moonlight en ferait

**Repris tel quel, une fois converti en pré-renewal :**
- les 14 mobs, par le convertisseur, avec leurs compétences et leurs drops ;
- les 4 monnaies, les 8 cartes (27381‑27388), les tables de coffre ;
- Oscar, HUGINN2001 et OSC0005 à `glast_01` ;
- le compteur de victoires par personnage, branché sur l'achievement 129021 (cible à ajouter).

**Adapté :**
- **Les Circlet of Time** : comme les armures Grace, on retire le bloc `Classes` (`All_Third`
  + `Fourth` les rend inéquipables ici) et la classe de base (`Jobs: Knight`) les porte ; les
  compétences de 3ᵉ classe passent par la table des classes fermées
  (`docs/episodes/skills_classes_fermees.md`), les paliers au‑delà de +10 par
  `getallrefine() >= 2N`. Les versions Kagerou, Oboro, Rebellion et Summoner tombent avec
  leurs classes.
- **Les PV des fantômes** : 600 M à 2 Md n'ont pas de sens en pré-renewal. Proposition :
  prendre le PV converti du niveau 1 comme base et appliquer le rapport officiel
  (×1,25 par palier de 150 M, soit ×3,33 au niveau 10). Même logique pour les dégâts des
  mobs, que l'officiel augmente sans chiffre publié.
- **Les mécaniques du boss** : ne garder que celles qu'on peut écrire proprement avec les
  compétences NPC du fork (grille d'épines + Grand Darkness, immunité d'élément, invocation
  des mutants, arène, dégâts à 1 si un membre est mort ou absent). Max Pain, Grim Reaper,
  Gradual Gravity et Circle Arena seraient une seconde passe.

**Écrit pour Moonlight (rien n'existe) :**
- tout le script d'instance : placement des 50 mobs par aile, compteurs, portails, minuterie
  des racines, couloir, invocation du boss, coffre, distribution des Circlet ;
- les dialogues d'Oscar, à partir du « Dimensional Guard Report » de l'annonce.

## 7. Lots proposés

| Lot | Contenu |
|---|---|
| **C1** | mobs, compétences, monnaies, cartes, instance (Id libre suivant), mapflags de `1@gl_he`, quête de cooldown, achievement 129021 avec sa cible |
| **C2** | script d'instance : niveaux 1 à 10, deux ailes, racines, boss et ses mécaniques de base, coffre, Sealed Circlet |
| **C3** | HUGINN2001 (Circlet, démontage, cartes) et les 19 Circlet convertis |
| **C4** | OSC0005 et les enchantements : 18 Temporal Jewel, les familles Mettle / Magic Essence / Acute / Master Archer / Adamantine / Affection / Unyielding (Lv1‑10), Nyangvine Fruit — rien de tout cela n'est en local |
| **C5** | mécaniques avancées du boss (Max Pain, Grim Reaper, Gradual Gravity, Circle Arena) |

## 8. Décisions (utilisateur, 2026‑11‑09)

1. **Prérequis** : avoir fini Old Glast Heim Advanced, en plus du niveau 170.
2. **Échelle des PV et dégâts** : celle de la section 6 (PV converti du niveau 1, puis le
   rapport officiel, ×3,33 au niveau 10).
3. **HM maison** : la contamination le **remplace** pour cette instance ; pas de cumul.
4. **Cooldown** : **23 h**, comme l'OGH Advanced, et non les 3 jours officiels.
5. **Divergences des sources** : le wiki iRO tranche (ailes ouvertes à moins de 5 restants,
   table des chances de Himmelmez, nombre de racines).
6. **Circlet** : les 14 Circlet de 3ᵉ classe vont à leur classe de base ; Rebellion va au
   Gunslinger, Super Novice au Novice et Super Novice, Kagerou **et** Oboro au Ninja (deux
   variantes au choix, par défaut, à revoir si l'utilisateur préfère n'en garder qu'une) ;
   **pas de Circlet pour l'Invocateur** : il n'y a pas de Doram jouable.
7. **Périmètre** : lots **C1 à C3** d'abord ; les enchantements (C4) et les mécaniques
   avancées (C5) plus tard.

## 9. Lot C1 (fait le 2026‑11‑09)

- **Mobs** : `db/import/mobs/ogh_challenge.yml`, 14 entrées reconstituées depuis Divine Pride.
  Étalonnage vérifié sur quatre mobs présents à la fois dans `db/re` et sur Divine Pride
  (20367, 20368, 20420, 20543), à une unité près : `Attack` = 2,5 × (ATK max − ATK min),
  `Attack2` = (MATK max − MATK min) / 0,6, `AttackMotion` = 1000 / Aspd, `WalkSpeed` =
  1000 / cases par seconde (plafonné à 1000 pour le Manhole). AttackDelay, DamageMotion, Ai et
  modes viennent d'un mob analogue (`MG_AMDARAIS`, `MG_KNIGHT_OF_ABYSS`, `MG_KHALITZBURG`,
  `RAYDRIC_H`, `RAYDRIC_ARCHER_H`, `MG_ZOMBIE`, `MG_GHOUL`, `MG_CORRUPTION_ROOT`,
  `MD_MANHOLE2`) ; le Fantôme de Himmelmez emprunte ceux d'Amdarais, faute d'analogue.
- **PV après conversion** : mobs des ailes environ 460 000, Prime Corruption Root 2,1 M,
  fantômes 9,2 M au niveau 1 (base de 600 M renewal ; le script C2 appliquera ×1,25 par palier,
  jusqu'à ×3,33 au niveau 10).
- **Compétences** : 90 lignes dans `db/import/mob_skill_db.txt`, cible (`self` ou `target`)
  reprise de l'usage le plus fréquent de chaque compétence ; les `NPC_EMOTION` sont omis
  (Divine Pride ne donne pas l'émotion), la condition « Skilluse » d'Amdarais devient `always`.
- **Objets** : les 4 monnaies (25864‑25867) et les 8 cartes (27381‑27388) ; cartes dans `oca`,
  `mca` (Prime Corruption Root au taux 30) et `mvpenchant` (les deux fantômes).
- **Instance 57** « Old Glast Heim Challenge Mode » sur `1@gl_he` (1 h 30), constante
  `INST_OLD_GLAST_HEIM_CHALLENGE_MODE` ; mapflags calqués sur `1@gl_k2`.
- **Quête de cooldown 12494** « Aftermath of the challenge », +23h, ajoutée aussi au journal du
  client (`quests.yml`).
- **Achievement 129021** : objectif de 100 victoires, côté serveur et client ; le script C2 le
  fera avancer par `achievementupdate`.

## 10. Lot C2 (script écrit le 2026‑11‑10, non testé en jeu)

`moon/instances/OldGlastHeimChallenge.npc`, chargé après `OldGlastHeimHard.npc`. Le générateur
le charge sans erreur ni avertissement.

**Géométrie de `1@gl_he`**, relevée dans `db/import/map_cache.dat` (grille des cases praticables et parcours en largeur) : le hall d'entrée (1 218 cases, arrivée à 150,28) ne communique qu'avec le
couloir central (x 145‑154, y 70‑162) ; les ailes ouest (14 334 cases) et est (13 609 cases)
sont **closes**, sans lien entre elles ni avec le hall — d'où l'arrivée par téléportation,
comme le « groupe réparti » de l'officiel. La moitié nord (x 30‑277, y 166‑294, pentagramme
compris) est une seule région, séparée du couloir : on y entre par le warp d'Oscar (vérifié le
2026‑11‑10).

| Étape | Mise en œuvre |
|---|---|
| Entrée | Oscar à `glast_01` 143,288 : niveau 170, quête 12339 (Old Glast Heim Advanced fini), cooldown 12494, création par le chef de groupe, qui choisit ensuite d'entrer tout de suite ou d'attendre son groupe ; le staff (groupe 99) saute ces conditions et a les 10 niveaux |
| Niveau | Oscar dans le hall (150,40) : le chef choisit entre 1 et le niveau que ses victoires (`OGHCM_CLEARS`) débloquent |
| Ailes | l'une après l'autre (vidéo) : tout le groupe part à l'ouest (131,82, relevé sur vidéo), l'est s'atteint par le portail de l'ouest (arrivée 169,102, vidéo) ; 50 monstres par aile (les 6 types, à parts égales), mis à l'échelle par `F_OGHCM_Scale` |
| Aile nettoyée | moins de 5 restants (wiki) : portail (ouest 131,105, vidéo, vers l'aile est ; est 167,122, vers le centre) et vague de racines |
| Compteur | bulle `showscript` au-dessus de chaque joueur, à chaque mort : « ouest <- Unpurified Illusions -> est », « [Purification Complete] » pour une aile terminée (l'officiel l'annonce toutes les ~10 s : écart voulu) |
| Racines | 1 à 4 selon le niveau, dans l'aile qui vient d'être nettoyée (près du portail), 30 s ; non détruites, elles tuent les joueurs dans un carré 15×15 puis disparaissent (un PNJ par aile, pour que deux vagues ne s'écrasent pas) |
| Couloir | mur invisible en bas (y 70) levé quand les deux ailes sont nettoyées, annonces « The cleanup of the left and right sections is over. » puis « Move to the central area! » (vidéo) |
| Vers le centre | les deux ailes nettoyées, l'Oscar du hall devient Acidus doré, dit « Please follow me » et marche jusqu'à la grille ; l'Oscar du centre ne paraît qu'à son arrivée, sur sa case : il n'y a jamais deux Oscar à la fois |
| Centre | Oscar (150,158), dialogue de la vidéo : « Warp » lance une barre de 10 s sur lui (« This will take only a minute. »), puis un warp 149,162 → 150,170 ; Oscar devient Acidus doré (1713), dit « Please follow me », prend le warp et marche jusqu'à 157,230, où il reprend sa forme |
| Silhouette | dès qu'Oscar atteint 157,230, le fantôme est tiré au sort (Himmelmez selon la table du wiki, sinon Amdarais) et sa silhouette paraît au centre du pentagramme (157,240, déduit) : son sprite, presque transparent (effet 744), entouré des spectres d'Amdarais (`EF_C_AMDARAIS_EFFECT`, 1419) |
| Boss | Oscar (157,230), dialogue de la vidéo ; « Let's go! » lance une barre de 10 s (« The contamination is level N… ») avec, sous la silhouette, le cercle `EF_MAP_MAGICZONE3` (687), l'aura `EF_GREEN99_3` (678, deux instances), le corps qui alterne rouge et couleur (`EF_DOUBLECASTBODY`, 521) et le son `md_oscar.wav` ; à la fin, la silhouette s'efface et le fantôme tiré apparaît à sa place, PV et dégâts × multiplicateur |
| Combat | toutes les 2 s : régénération (4 600 × niveau, l'officiel ramené à l'échelle), **dégâts à 1** (modes `Ignore*`) tant qu'un membre est mort ou absent, mutants à 70/50/30 % de PV, grille de 9 épines toutes les 30 s sous 90 % (survivantes au bout de 5 s : Grand Darkness du boss), disparition après 5 minutes sans survivant (Oscar le réinvoque) |
| Coffre | à la mort du boss, un coffre apparaît au centre du pentagramme (vidéo) ; l'ouvrir pose au sol, autour, les quantités de l'annonce officielle par niveau ; Oscar annonce en chat que le nombre varie selon la contamination (vidéo) |
| Récompense | Oscar (157,246, vidéo), une fois par personnage : Sealed Circlet entre `1 + 2(N−1)/9` et `N` (+1 pour Himmelmez), +1 sans racine explosée, +1 sans disparition du boss, +1 Temporal Spell au niveau 8 et plus ; `OGHCM_CLEARS` +1 et achievement 129021 +1 |

**Différences avec l'officiel, à confirmer par les vidéos :**
- le centre du pentagramme (157,240) est déduit des captures ;
- la silhouette garde la même transparence jusqu'à l'apparition : l'officiel la rend de plus en
  plus visible pendant la barre, et aucun effet trouvé ne remonte l'alpha. 120 et 744 posent
  l'alpha à 50/255 en gardant les couleurs (120 s'éteint au bout de 4 s, 744 jamais), 809 fait
  une ombre noire ; tous relevés dans les tables de moonclient et l'exe décompilé du 2026‑02‑19 ;
- Himmelmez a les spectres d'Amdarais : l'exe ne connaît pas d'effet qui lui soit propre ;
- `md_oscar.wav` n'est porté par aucun effet du client : c'est le script qui le joue ;
- les huit Dark Cross en carré autour des fantômes, vus en vidéo, ne correspondent à aucune
  compétence NPC de rAthena ni du client : non repris ;
- la destination du portail de l'aile est (167,122) reste le hall d'entrée (150,45), à confirmer ;
- Oscar ne répond qu'à 5 cases ou moins (`F_OGHCM_Near`) : l'`area_size` de moonclient permettrait
  de lui parler depuis une aile close ;
- les répliques d'Oscar dans l'instance (hall, centre, pentagramme, fin) et ses annonces sont
  reprises des vidéos ; celles d'Oscar à `glast_01` sont écrites pour Moonlight ;
- non repris (lot C5) : téléportations aléatoires, soin différé, Max Pain, Grim Reaper,
  Gradual Gravity, Circle Arena, sortie d'arène (la tour est close).

## 11. Lot C3 (écrit le 2026‑11‑10, non testé en jeu)

- **HUGINN2001** (`moon/rathena/merchants/oghcm_huginn.npc`), distributeur à `glast_01`
  146,289, à côté d'Oscar :
  - 5 Sealed Temporal Circlet → un Circlet of Time au choix parmi les 18 ;
  - démontage d'un Sealed Circlet, par lots : 1 à 4 tirages (61,1 / 37,3 / 1,5 / 0,1 %),
    chacun donnant 4 à 16 Temporal Fragment, 1 à 4 Temporal Gemstone ou 1 à 4 Temporal
    Spell, selon les taux relevés par ROGGH ;
  - cartes Mutated Khalitzburg et Mutated White Knight à 50 Temporal Spell (annonce
    officielle).
- **18 Circlet of Time** (19474‑19491) dans `item_db_armor.yml` : bloc `Classes` retiré, DEF 8
  (coiffe), palier +11 en `getallrefine() >= 22`, `bAtkRate` en `bAddClass`, compétences de
  3ᵉ classe remplacées par la table (`docs/episodes/skills_classes_fermees.md`, avec cinq
  ajouts du 2026‑11‑10, validés). Rebellion va au Gunslinger, Kagerou et Oboro au Ninja,
  Super Novice aux Novice et Super Novice ; pas de Circlet pour l'Invocateur (19492).
- **Fiches client** des 18 Circlet alignées sur les scripts serveur : noms de compétences,
  « Refine Total Stuff +22 », délai de compétence du Ranger en « After Skill Delay 5 % »,
  lignes fusionnées par la règle des doublons (Mechanic, Wanderer, Rebellion).

## 12. Réglages en jeu et ouverture (2026‑11‑10 au 2026‑11‑11)

Testé par le staff sur `ggpro`, Oscar et HUGINN2001 y étant déplacés le temps des essais,
puis rendus à `glast_01` (143,288 et 146,289, retour de fin d'instance à 143,286) à
l'ouverture du 2026‑11‑11. Ce que les essais ont corrigé :

- **Téléportations** : `unitwarp` refuse en silence de déplacer un joueur sur une carte
  `noteleport` ; les joueurs partent par `warp`, sous `attachrid`.
- **Marche des PNJ** : `npcwalkto` refuse en silence un chemin de plus de 32 cases
  (`MAX_WALKPATH`) ; `F_OGHCM_Walk` fait marcher Oscar par étapes de 12 cases au plus, en
  décalant une étape bloquée sur une case voisine, et le pose sur sa case s'il reste coincé.
- **Effets en boucle** : 1419, 687 et 678 ne s'éteignent pas d'eux-mêmes et s'empilent si on
  les relance ; ils se jouent une fois par apparition et partent avec leur porteur. 521 ne
  vit que 2 s : il se relance toutes les 1,9 s depuis un événement à part, car
  `progressbar_npc` bloque le script qui l'appelle.
- **Amdarais** lançait Vampire Gift à chaque tour (taux 100 %, sans délai) au lieu de frapper :
  10 % toutes les 30 s sous 70 % de PV ; Dark Strike en poursuite passe de 50 % par seconde à
  20 % toutes les 5 s. Le mob n'existe pas en amont : pas de valeur officielle à reprendre.
- **Client** : moonclient affiche désormais les effets annoncés par le serveur qui ont une
  recette de sprite (1419 était invisible), le texte de `showscript` en bulle à part, empilée
  au-dessus de la parole et du nom de sort, et les murs posés par `setwall`.

**Accès** : le warp agent, menu Instance > Old Glast Heim, propose « Mode Défi (près
d'Oscar) », qui envoie à `glast_01` 143,286.

## 13. Lot C5 : mécaniques avancées du fantôme (2026‑11‑16, non testé en jeu)

Écrites dans la boucle de 2 s du fantôme (`#oghcm_boss`), d'après ROGGH et la comparaison
avec la version de `mikkotandoc/PRO-rathena` (`OldGlastHeim_Challenge.txt`), dont seules les
idées vérifiables sont reprises :

| Mécanique | Niveaux | Mise en œuvre |
|---|---|---|
| Arène | tous | à plus de 12 cases du centre du pentagramme (157,240), annonce et 30 s pour l'y ramener ; sinon le fantôme est reposé au centre, PV pleins, mutants et épines retirés, et le combat compte comme une reprise (le +1 Circlet « sans disparition » est perdu) |
| Immunité d'élément | tous | toutes les 45 s, 30 s d'immunité à un élément tiré au sort parmi 8 (statuts `Immune_Property_*`, déjà dans `db/import/status.yml`), annoncée |
| Max Pain | 3+ | sous 70 % de PV puis toutes les 30 s, `NPC_MAXPAIN` de niveau min(niveau, 10) : pendant 10 s, chaque coup reçu est renvoyé à niveau × 10 % (`battle.cpp`), annoncé |
| Gradual Gravity | 9+ | toutes les 40 s sur un joueur vivant tiré au sort, `NPC_GRADUAL_GRAVITY` niveau 1 (contamination 9) ou 2 (10) : 10 % ou 20 % des PV max par seconde pendant 3 s (`status.cpp`), annoncé |

**Non repris** : Grim Reaper et Circle Arena (aucune description fiable ; la version
PRO-rathena les invente : un compteur sans effet visible, un point tiré au hasard invisible
pour les joueurs), les téléportations aléatoires et le soin différé de 60 %.

**Corrigé au passage (bug du lot C2)** : le fantôme qui repart après 5 minutes de wipe était
retiré par `unitkill`, qui déclenche son label de mort `OnBossDead` — coffre et récompense
comme une victoire. Il passe désormais par `killmonster` sur ce label, qui le retire sans
l'événement (`state.npc_killmonster`, `mob.cpp`). La remise à zéro de l'arène fait de même et
le repose : `unitwarp` refuse en silence de déplacer un mob sur une carte `monster_noteleport`.

## 14. Lot C4 : OSC0005 et l'enchantement des Circlet of Time (2026‑11‑16, non testé en jeu)

`moon/rathena/merchants/oghcm_osc0005.npc`, à `glast_01` 137,291 (position kRO), à côté
d'Oscar et de HUGINN2001. Les taux viennent de Hazy Forest (`instances:ogh_cm`, « Temporal
Circlet Enchantment », relevés par les joueurs sur un grand échantillon), les coûts et l'ordre
des cases de l'annonce officielle.

| Groupe | Case | Coût | Tirage |
|---|---|---|---|
| 34 | 4ᵉ | 10 Temporal Fragment | INT, STR, VIT, LUK +1 (13 %), +2 (7 %), +3 (4 %), +4 (1 %) |
| 34 | 3ᵉ | 20 Temporal Fragment | mêmes stats (11,01 / 6,88 / 3,85 / 1,10 %) et Temporal Jewel STR à LUK Lv1 (1,10 %), Lv2 (0,22 %), Lv3 (0,02 %) |
| 35 | 3ᵉ, spécial | 2 Temporal Gemstone | Temporal Jewel seuls : Lv1 8,85 %, Lv2 4,87 %, Lv3 2,95 % |
| 34 | 2ᵉ | 2 Temporal Spell | Sharp, Expert Archer, ASPD, Spell 1 à 4 (2,06 / 1,03 / 0,52 / 0,26 %) ; Unyielding, Mettle, Magic Essence, Acute, Master Archer, Adamantine, Affection Lv1 (12,37 % chacun) |
| 34 | montée | 4, 6, 8, 10, 12, 16, 20, 28, 40 Temporal Spell | les sept familles, Lv1 → Lv10 |
| 34 | remise à zéro | 500 000 z | 70 % |

**Objets** : 18 Temporal Jewel (`Time_Jewely_*`) et Unyielding Lv1‑10 (`Tenacity1`‑`10`) portés
de `db/re` ; les six autres familles existaient déjà sous leurs anciens noms kRO, aux mêmes Id
(`Ambition*Lv` = Mettle, `Tab*Lv` = Magic Essence, `Expect*Lv` = Acute, `ArchLine*Lv` = Master
Archer, `Steel*Lv` = Adamantine, `Mercy*Lv` = Affection).

**Écarts imposés par le serveur** (`item_enchant`) :
- une case n'a qu'un tirage : la 3ᵉ case spéciale est un second groupe (35), que la machine
  propose à part ; il ne vérifie pas que la 4ᵉ case est prise ;
- la montée de niveau réussit toujours : l'officiel échoue parfois (−1 niveau au‑delà du Lv1,
  sans destruction), le serveur n'a ni taux ni recul pour une montée ;
- un échec de remise à zéro ne détruit pas la coiffe (l'officiel la détruit) ;
- pas de remise au Nyangvine Fruit (2 fruits, 100 %) : un groupe n'a qu'une remise.
