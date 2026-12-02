# Plan — le coffre de compte s'agrandit (MAX_STORAGE 600 → N)

État (2026-11-25) : **plan, rien d'engagé.** La branche `teststorage`
(ccfe4f590 puis 4bb191775, juillet 2026) sert de référence mais ne se fusionne
pas : 4 commits d'avance, 600 de retard, 37 fichiers touchés. On refait sur
`main`, par lots déployables un à un.

## Pourquoi c'est un chantier

Seul moonclient peut encore jouer : sans poignée de main, le serveur déconnecte
au bout de 15 s + 5 s (`clif_moonclient_check_handshake_timer`). La limite du
client natif ne compte donc plus. Ce qui reste bloque à quatre étages :

1. **La structure.** `s_storage` est une union : inventaire, chariot, coffre et
   coffre de guilde ont tous la taille du plus grand tableau. `map_session_data`
   en porte quatre (`storage`, `premiumStorage`, `inventory`, `cart`).
2. **L'échange entre le map-server et le char-server.** Le coffre passe en
   struct brute dans une trame dont la longueur tient sur 16 bits :
   600 × 79 = 47 400 octets aujourd'hui, et la limite se situe vers
   **829 cases**.
3. **La sauvegarde SQL.** `char_memitemdata_to_sql` compare chaque ligne de la
   base au tableau entier. Le coût est en O(lignes × cases) et tourne sur le
   char-server, qui n'a qu'un seul fil.
4. **La pile.** Deux `struct s_storage stor;` locaux (`int_storage.cpp`, lecture
   et sauvegarde) et un `map_session_data sd;` local (`map.cpp:4311`, la
   console) grossissent avec le plafond.

Ce qui tient déjà : l'index de case et le paquet `0x00f2` de compteur et de
capacité sont en `uint16` (plafond absolu **65 534**), `clif_storagelist`
découpe déjà la liste en trames, les tampons de trames sont `static`, et
moonclient dessine la liste avec un `ImGuiListClipper`.

## Décisions à prendre (lot 0)

| # | Question | Options | Proposition |
|---|---|---|---|
| D1 | Plafond de compilation `MAX_STORAGE` | 1 000 / 2 000 / 5 000 / 10 000 | **3 600, décidé (2026-11-25)** : 6 coffres de 600. Chaque ancien coffre est plafonné à 600 (y compris avec le VIP), donc le contenu fusionné tient toujours : aucun compte n'est refusé par construction. On pourra monter plus tard |
| D2 | Où vivent les cases | dans la struct, ce qui coûte le plafond en mémoire / sur le tas, à `max_amount` | **Dans la struct, décidé** : 3 600 × 79 = 284 Ko par coffre chargé |
| D3 | Favoris du coffre | F0 / F1 / F2 (voir scénarios) | **F1, décidé** : la marque est portée par la **case**, donc par l'exemplaire. Une armure favorite l'est seule, pas toutes les armures du même type. La marque suit l'objet du sac au coffre et retour (champ `favorite` des deux côtés). Elle ne dépend pas de `unique_id`, qui n'est pas toujours posé |
| D4 | Coffre de guilde | reste à 600 / s'agrandit aussi | **600, décidé** : hors du sujet pour l'instant. Il garde l'union |
| D5 | Ampleur de la séparation | minimale : on sort le coffre de compte de l'union / complète : 4 types, comme la branche | **Minimale, décidé (2026-11-25)** (voir lot 1). La complète reste possible plus tard, en lot à part (voir « Plus tard ») |
| D7 | Coffres virtuels | V1 règles / V2 par identifiant / V3 marque par case | **V3, décidé (2026-11-25)** : la plus libre, et la seule qui reprenne exactement les anciens coffres. Voir F, G et le lot 5 bis |
| D8 | Piles du coffre de compte au-delà de `MAX_AMOUNT` (99 999) | non / oui, plafond propre | **Oui, `MAX_STORAGE_AMOUNT` = 9 999 999, décidé (2026-12-01)**. Coffre de compte seulement : sac, chariot et coffre de guilde restent à 99 999. Voir le lot 7 bis |
| D6 | Combien de coffres à la fin | 1 seul / 2 (`storage` + `storagecard`) | **1 seul** (orientation du joueur, 2026-11-25), à confirmer par le plancher que mesure le lot 0. Les 6 tables (`storage`, `storagealt1-4`, `storagecard`) se fusionnent dans `storage` au lot 8 |

Pour D1 et D2 : avec des tableaux dans la struct, **c'est le plafond de
compilation qui coûte la mémoire, pas le `Max` configuré**. Un `Max` à 1 000
sous un plafond à 5 000 réserve quand même 5 000 cases par coffre chargé.

---

## Scénarios chiffrés

Bases : `struct item` compacté = **79 octets**. En trame client, un objet
empilable (`NORMALITEM_INFO`) fait **36 octets** et un équipement
(`EQUIPITEM_INFO`, à notre PACKETVER) **68 octets**. Une entrée de prix
`0x0F0F` fait 15 octets. Une trame client fait au plus 32 767 octets, soit
910 objets empilables ou 481 équipements.

### A. Mémoire du map-server par joueur connecté

Avec la séparation, seuls `storage` et `premiumStorage` suivent N ;
l'inventaire et le chariot gardent l'union à 600.

| N (plafond) | 2 coffres × N × 79 | 50 connectés | 200 connectés | Si l'union était gardée (4 × N × 79) |
|---|---|---|---|---|
| 600 (actuel) | 95 Ko | 4,7 Mo | 19 Mo | 190 Ko / joueur |
| 1 000 | 158 Ko | 7,9 Mo | 32 Mo | 316 Ko |
| 2 000 | 316 Ko | 16 Mo | 63 Mo | 632 Ko |
| 5 000 | 790 Ko | 40 Mo | 158 Mo | 1,58 Mo |
| 10 000 | 1,58 Mo | 79 Mo | 316 Mo | 3,16 Mo |

À ajouter : 4 paires de tampons `static` de trames (`MAX_ITEMLIST` suit
`MAX_STORAGE`), soit 4 × N × (36 + 68) octets en tout, c'est-à-dire 2 Mo à
5 000. C'est une dépense fixe, pas par joueur.

**Avec un seul coffre (D6, l'orientation retenue)**, `premiumStorage` n'a plus
de raison d'être une fois la fusion faite, et la colonne « 2 coffres » se
divise par deux : 395 Ko par joueur à 5 000 cases, 79 Mo pour 200 connectés.
Le chiffre utile est donc N × 79 par joueur. Jusqu'au lot 8, `premiumStorage`
reste, puisque les coffres alternatifs existent encore. Il ne se retire
qu'après la fusion, dans un lot de nettoyage, et ce retrait vaut sa propre
relecture : chaque `premiumStorage`, `stor_id != 0` et `openstorage2`.

Variante de D2 : allouer `premiumStorage` seulement quand le coffre est ouvert
divise la colonne par deux. C'est un refactor de plus (`ARRAYLENGTH`, copies de
struct), à ne faire que si le tableau A devient gênant.

### B. Échange map ↔ char, coffre plein

| N | Struct brute (branche) | Format par entrées (81 o/case occupée) | Trames de 64 Ko |
|---|---|---|---|
| 600 | 47 Ko | 49 Ko | 1 |
| 1 000 | 79 Ko | 81 Ko | 2 |
| 2 000 | 158 Ko | 162 Ko | 3 |
| 5 000 | 395 Ko | 405 Ko | 7 |
| 10 000 | 790 Ko | 810 Ko | 13 |

La différence apparaît sur un coffre **peu rempli**. La struct brute envoie
toujours N × 79 octets. Le format par entrées n'envoie que ce qui est occupé :
un coffre de 5 000 cases rempli à 10 % pèse 40 Ko au lieu de 395 Ko, à chaque
chargement (connexion, ouverture d'un coffre alternatif) et à chaque
sauvegarde.

### C. Ouverture du coffre côté client, coffre plein

| N | Tout empilable | Tout équipement | Prix 0x0F0F | Trames (empilable / équipement) |
|---|---|---|---|---|
| 600 | 22 Ko | 41 Ko | 9 Ko | 1 / 2 |
| 1 000 | 36 Ko | 68 Ko | 15 Ko | 2 / 3 |
| 2 000 | 72 Ko | 136 Ko | 30 Ko | 3 / 5 |
| 5 000 | 180 Ko | 340 Ko | 75 Ko | 6 / 11 |
| 10 000 | 360 Ko | 680 Ko | 150 Ko | 11 / 21 |

Avec un mélange réaliste (70 % empilable), un coffre plein de 5 000 cases fait
environ 300 Ko par ouverture. Ce n'est pas un problème de débit. Il faut
seulement mesurer le temps de tri et d'empreinte (`StorageRowsFingerprint`)
dans moonclient.

### D. Sauvegarde SQL : comparaisons, coffre plein et inchangé

| N | Aujourd'hui (≈ N²/2) | Estimation char-server bloqué* | Après le lot 3 (≈ N) |
|---|---|---|---|
| 600 | 180 k | < 2 ms | 600 |
| 1 000 | 500 k | ≈ 5 ms | 1 000 |
| 2 000 | 2 M | ≈ 20 ms | 2 000 |
| 5 000 | 12,5 M | ≈ 60–125 ms | 5 000 |
| 10 000 | 50 M | ≈ 0,25–0,5 s | 10 000 |

\* Estimation à 5–10 ns par comparaison, **à mesurer** au lot 0. Elle se
répète à chaque sauvegarde d'un coffre modifié, et le char-server ne sert
personne pendant ce temps.

Sur disque, une ligne InnoDB fait environ 120 à 150 octets avec l'index (à
mesurer). Un coffre plein de 5 000 cases fait donc environ 0,7 Mo par table,
et un compte qui remplirait ses 6 coffres (`storage`, `storagealt1-4`,
`storagecard`) environ 4,5 Mo.

### E. Favoris du coffre

Aujourd'hui (F0), moonclient tient les favoris **lui-même**, par
**identifiant d'objet**, dans `coffre_favoris.yml` à la racine du client. Ce
fichier vaut pour toute l'installation : il ne suit pas le compte, se perd sur
un autre PC et est partagé par tous les comptes du même PC. Le serveur
l'ignore.

| | F1 — un drapeau par case, comme l'inventaire | F2 — une liste par compte et par identifiant |
|---|---|---|
| Sens | Une **pile** est favorite | Un **objet** est favori, dans toutes ses piles, et le reste même s'il sort puis revient (le sens actuel de moonclient) |
| Mémoire du map-server | **0** : `struct item::favorite` existe déjà (1 octet, compté dans les 79) | Un `std::set` chargé à l'ouverture, ≈ 40–50 o/favori (200 favoris ≈ 10 Ko) |
| SQL | `ALTER TABLE` sur les tables qui restent après la fusion (1 ou 2 au lieu de 6) : colonne `favorite tinyint`, +1 o/ligne, tables reconstruites (durée selon le nombre de lignes) | Table neuve `storage_favorite(account_id, nameid, PK)`, ≈ 30–40 o/ligne avec l'index, indépendante de N |
| Code du char-server | `favorite` entre dans la lecture, la comparaison, l'`UPDATE` et l'`INSERT` pour `TABLE_STORAGE` (`char.cpp` : 594, 626, 671, 680, 714, 740, 821, 853 et le contrôle de schéma à 2874) | Lecture et écriture d'une petite table, sans toucher `char_memitemdata_*` |
| Vers le client | **Déjà transmis** : `clif_item_normal` / `clif_item_equip` posent `PlaceETCTab = favorite`, et moonclient le lit (`net/src/inventory.cpp:111`, `:135`) | Une trame ZC neuve (4 o/favori) à l'ouverture |
| Du client | Une CZ neuve « basculer la case i » + l'accusé | Une CZ neuve « basculer l'objet X » (4 o) + l'accusé |
| Reprise du `.yml` | Une seule fois : le client envoie ses identifiants, le serveur marque les piles qui correspondent | Triviale : le client envoie sa liste si celle du serveur est vide |
| Dépend de N | Non | Non |

**Le piège à trancher quel que soit le choix :** aujourd'hui, un objet favori
de l'inventaire déposé au coffre garde `favorite = 1` en mémoire (la struct est
copiée). Ce drapeau part au client par `PlaceETCTab`, puis disparaît au
rechargement, puisque la table `storage` n'a pas la colonne. Avec F1, il
persisterait : il faut décider s'il suit l'objet ou s'il s'efface au dépôt. Le
paramètre `favorite` de `storage_storageget` règle le sens retour et doit être
relu dans le même mouvement. `compare_item` ignore `favorite`, donc l'empilage
au dépôt n'est pas touché.

**Proposition : F2.** Elle garde le sens que le joueur connaît, ne touche pas
la sauvegarde partagée par l'inventaire et le chariot, et son coût ne dépend
pas de N. F1 se justifie si l'on veut la même règle que dans le sac.

---

## Principe : séparer d'abord, monter le plafond en dernier

Les lots 1 à 3 se font **à 600 cases**. Chacun se déploie et se valide seul,
sans aucun changement visible : s'ils cassent quelque chose, on le voit à
taille constante. Le plafond ne monte qu'au lot 4, puis le `Max` monte par
paliers.

### F. Coffres virtuels (D7)

Le coffre unique se découpe **à l'écran**, comme un disque en partitions. La
barre d'onglets de coffres de moonclient (renommage, icône, remise à zéro)
affiche les partitions au lieu des coffres du serveur. Ranger un objet ne le
déplace pas dans l'inventaire du serveur : aucun risque de perte ou de
duplication, et la capacité reste globale (N).

Rien ne repère un objet de façon stable pour l'instant : au chargement, le
serveur range les objets à la suite (`char.cpp`, boucle sur `NextRow`), donc
les numéros de case changent à chaque connexion, et `unique_id` ne part pas
dans la liste du coffre.

| | V1 — Règles (filtres) | V2 — Par identifiant d'objet | V3 — Marque par case, gardée par le serveur |
|---|---|---|---|
| Serveur | Rien | Rien | Colonne `partition tinyint` sur `storage`, `uint8 partition[N]` **à côté** des cases (et non dans `struct item`), CZ « ranger la case i », ZC des marques |
| Deux exemplaires du même objet dans deux partitions | Non | Non | Oui |
| Reprise des 6 anciens coffres (lot 8) | Non | Approximative | **Exacte** : `partition = ancien stor_id` |
| Favoris | — | F2 en est un cas particulier | F1 en est un cas particulier (une marque de plus) |

Règle à trancher pour V3 : un objet déposé alors que le même objet a déjà une
pile dans une autre partition rejoint-il cette pile, ou en ouvre-t-il une
nouvelle (marque ajoutée à la clé d'empilage) ?

### G. Lien avec la sauvegarde en ligne des réglages (projet plus large)

Le joueur prévoit de garder **côté serveur** les réglages, les profils de
réglage et les dispositions de fenêtres. C'est un chantier à part, mais il
fixe une frontière pour celui-ci :

- **La présentation va dans les réglages en ligne** : noms, icônes et ordre des
  partitions, règles V1, liste de favoris par identifiant (F2), correspondance
  identifiant → partition (V2). Avec ce stockage, F2 et V2 ne demandent plus de
  table à eux : ils deviennent des réglages comme les autres, et ne se perdent
  plus d'un PC à l'autre.
- **Le rattachement d'une case reste avec l'objet** (V3, F1) : dans la table
  `storage`, enregistré dans la même sauvegarde que la case. Une marque gardée
  dans un profil se désynchroniserait à la première coupure entre deux
  sauvegardes, et les numéros de case ne survivent pas au rechargement.
- **La clé commune est le numéro de partition.** Il n'est **jamais réattribué** :
  supprimer une partition dans le profil renvoie ses cases à 0 (« non
  classé ») côté client, et une partition créée plus tard reçoit un numéro
  neuf. Sans cette règle, des objets oubliés réapparaîtraient dans une
  partition sans rapport.
- **Portée** : le coffre est au compte, donc les partitions sont au compte. Les
  réglages poussés aujourd'hui (`clif_moonclient_settings`) sont par
  personnage, dans le registre, et en paires `{id, valeur}` numériques. Le
  stockage en ligne devra porter au moins les portées compte, personnage et
  profil nommé.

Conséquence sur l'ordre : **D3 et D7 se tranchent après le schéma du stockage
en ligne**, ou au moins après sa frontière. Le lot 5 en dépend. Le lot 8 n'en
dépend que si V3 est retenue (la colonne `partition` doit exister avant la
fusion pour reprendre les anciens coffres).

## Lot 0 — Mesures et décisions (aucun code)

- Répartition du remplissage des 6 tables :
  `SELECT account_id, COUNT(*) c FROM storage GROUP BY 1 ORDER BY c DESC LIMIT 20`
  (et pareil pour les cinq autres tables).
- **Ce que la fusion demandera (D6).** Pour chaque compte, le nombre de cases
  occupées des tables qui fusionnent (somme des `COUNT(*)`), puis ce nombre
  après empilage (`COUNT(DISTINCT nameid, card0..3, refine, attribute,
  identify, expire_time, bound, unique_id)` sur l'union des tables, pour les
  seuls objets empilables). Le maximum sur tous les comptes est le **plancher
  de N** : un plafond plus bas rendrait la fusion impossible pour ce compte.
- Pic de connectés, mémoire du map-server aujourd'hui.
- Temps de `char_memitemdata_to_sql` mesuré sur un coffre synthétique de
  600, 5 000 et 10 000 cases, pour remplacer l'estimation du tableau D.
- Trancher D1 à D5.

### Résultats (prod, 2026-12-01)

| Table | Lignes | Comptes | Max par compte | Comptes ≥ 590 | Disque | o/ligne |
|---|---|---|---|---|---|---|
| `storage` | 385 225 | 1 799 | 600 | 281 | 50,1 Mo | 137 |
| `storagealt1` | 39 235 | 284 | 598 | 1 | 6,0 Mo | 162 |
| `storagealt2` | 5 852 | 29 | 598 | 2 | 1,7 Mo | 294 |
| `storagealt3` | 4 895 | 32 | 589 | 0 | 1,6 Mo | 352 |
| `storagealt4` | 7 941 | 52 | 595 | 1 | 1,6 Mo | 214 |
| `storagecard` | 77 954 | 362 | 600 | 41 | 11,0 Mo | 149 |

Les 6 tables réunies, par compte (cases brutes, sans empilage) :

| Tranche | Comptes | Max de la tranche |
|---|---|---|
| ≤ 600 | 1 467 | 599 |
| 601 – 1 000 | 251 | 998 |
| 1 001 – 2 000 | 91 | 1 939 |
| 2 001 – 3 000 | 4 | 2 718 |
| > 3 000 | 0 | — |

- **Plancher de N : 2 718** (compte 2004655), sans compter l'empilage. Avec
  l'empilage, ce compte descend à 1 988 au plus bas (borne basse : la requête
  empile aussi les équipements de même clé). **D1 = 3 600 est confirmé**, avec
  880 cases de marge au plus serré.
- **5 piles** dépasseraient `MAX_AMOUNT` (99 999) une fois fusionnées : le
  script du lot 8 doit bien découper le surplus en seconde pile.
- 281 comptes sont à ≥ 590 dans `storage` : la demande est réelle.
- Au moment de la mesure : 16 connectés, map-server à 458 Mo de RSS, 5 Go de
  RAM disponibles. Le coût du tableau A (≈ 284 Ko par coffre chargé à 3 600)
  reste négligeable. ⚠ 440 Mo de swap utilisés sur la machine : à surveiller,
  sans lien direct avec ce chantier.
- Reste à mesurer : le temps de `char_memitemdata_to_sql` sur un coffre
  synthétique. Il se fera avec le banc du lot 3, qui en a besoin de toute
  façon.

## Lot 1 — Sortir le coffre de compte de l'union (plafond 600)

- Nouveau type `s_account_storage` : l'en-tête d'aujourd'hui plus
  `items[MAX_STORAGE]`. `items_storage` sort de l'union, qui garde inventaire,
  chariot et guilde (taille 600, comme aujourd'hui).
- `storage` et `premiumStorage` prennent ce type. Il faut suivre les
  44 `u.items_storage` et les signatures qui ne voient que le coffre de compte
  (`storage_delitem`, `storage_storageadd`, `storage_storageget`,
  `storage_storageaddfromcart`, `storage_storagegettocart`).
- Les fonctions **génériques** se dédoublent : `intif_storage_save`
  (inventaire, chariot et coffre), `char_memitemdata_from_sql`,
  `mapif_storage_data_loaded`, `storage_fromsql`.
- **Le compilateur sert de filet** : chaque confusion entre les deux types
  devient une erreur de compilation. Ce filet ne vaut que s'il n'y a pas de
  transtypage pour le contourner. Points de relecture : chaque
  `(struct s_storage*)`, `reinterpret_cast`, `memcpy` et `sizeof(struct s_storage)`,
  et toute lecture de `u.items_storage` à travers une union qui n'est pas un
  coffre de compte (accès par l'union, « punning »).
- Pas de `memset` sur les nouveaux agrégats : `x = T{}`, en gardant `stor_id`
  (la branche en ajoutait).
- `static_assert(sizeof(struct item) == 79)`, et un `static_assert` qui lie la
  taille de chaque trame à sa formule.

Ordre de grandeur : une centaine de lignes, contre plus de 800 pour la
séparation complète (781 `u.items_inventory/cart/guild` à renommer en plus).
Le lot est donc bien plus robuste aux conflits avec un `main` qui bouge.

### Fait (2026-12-01, branche `storage-unique`)

- `s_storage_header` (en-tête commun), `s_storage : s_storage_header` (union
  sac / chariot / guilde), `s_account_storage : s_storage_header`
  (`items[MAX_STORAGE]`). `storage` et `premiumStorage` prennent le nouveau
  type ; 56 `u.items_storage` deviennent `items`.
- Dédoublés : `char_memitemdata_from_sql` (cœur commun `_sub`),
  `storage_tosql` / `storage_fromsql`, `mapif_storage_data_loaded` (taille
  passée en paramètre), `mapif_parse_StorageLoad` / `Save`,
  `intif_storage_save` (deux surcharges), `intif_parse_StorageReceived`
  (taille attendue selon le type, copie dans l'objet concret).
- `mapif_parse_StorageSave` vérifie désormais la longueur reçue (elle ne le
  faisait pas) et répond `success = false` sur une taille fausse.
- `pc.cpp` : les `memset(..., sizeof(struct s_storage))` des quatre contenants
  passent au `sizeof` du membre, cas que le compilateur ne voit pas.
- ⚠ Les trames `TABLE_STORAGE` raccourcissent de 7 900 octets
  (`MAX_INVENTORY` = 700 dans `src/custom/defines_pre.hpp`, donc l'union faisait
  700 cases) : map-server et char-server se déploient **ensemble**. Les deux
  côtés rejettent une longueur inattendue.

### R1 (2026-12-01)

Agent indépendant, diff + liste ci-dessous. Aucun constat bloquant.

- **Corrigé** : `char_memitemdata_from_sql` ne mettait plus à zéro que la
  capacité du type ; pour la guilde (600), les cases 600 à 699 de l'union
  partaient avec des octets résiduels du tampon. La structure entière est de
  nouveau mise à zéro dans les deux surcharges.
- Remarque, gardée : les deux structures locales de `mapif_parse_StorageLoad` /
  `Save` peuvent cohabiter sur la pile (≈ 103 Ko). Le lot 4 les passe sur le
  tas de toute façon.
- Vérifié sans constat : transtypages restants (guilde seulement), cohérence
  des longueurs émetteur / récepteur pour les trois types, lectures de l'en-tête
  seul avant le choix de la destination, ordre des contrôles de
  `intif_parse_StorageReceived` inchangé, aucun autre émetteur de
  0x308a / 0x308b / 0x388a.

## Lot 2 — Échange map ↔ char par entrées (plafond 600)

- Le chargement et la sauvegarde du coffre de compte passent par des trames qui
  ne portent que les cases occupées : `(index uint16, item)` × n. Chaque trame
  porte des **entrées entières**, jamais un morceau d'objet. Opcodes à prendre
  libres sur le `main` du moment (la branche prenait 0x308c et 0x388d : à
  revérifier).
- L'en-tête porte : `account_id`, `stor_id`, un `transfer_id` (compteur sur
  32 bits), le total d'entrées, et un drapeau « dernière trame ».
- Le récepteur assemble par `(account_id, stor_id)` et **n'applique qu'à la
  fin**, après avoir vérifié que le nombre reçu égale le total annoncé, que
  chaque index est inférieur à `max_amount` et qu'aucun index n'apparaît deux
  fois. Un assemblage partiel ne touche ni la mémoire ni la base.
- L'accusé de sauvegarde part **après** l'écriture SQL, jamais à la réception
  de la première trame.
- Nettoyage des assemblages en cours : à la déconnexion du map-server (côté
  char), à la sortie du joueur (côté map), et après un délai.
- Une trame d'un autre `transfer_id` pendant un assemblage ne peut pas arriver
  (un seul fil, un seul flux TCP). Si elle arrive quand même, c'est un défaut :
  on l'écrit au journal et on jette les deux transferts, jamais un mélange des
  deux.
- L'inventaire et le chariot gardent `0x3019` / `0x388a` : ils tiennent dans
  une trame.

Bugs à écarter, en scénarios de test : perte ou duplication d'objet si un
assemblage partiel était appliqué ; sauvegarde automatique pendant que le
coffre est ouvert ; fermeture puis réouverture immédiate pendant que la
sauvegarde est en vol ; changement de map-server ; coupure du joueur au milieu
d'un transfert ; garde `storage_flag` (voir le correctif de `@searchid`).

### Fait (2026-12-01, branche `storage-unique`, f5d4389de)

- Opcodes libres sur `main` : **0x388d** (chargement, char → map) et
  **0x308c** (sauvegarde, map → char), à -1 dans les deux tables de longueurs.
- `src/common/storage_entries.hpp`, en-tête seul partagé par les deux
  serveurs : une seule mise en page dans les deux sens, `send()` et la classe
  `c_assembler`.
  `<cmd>.W <len>.W <aid>.L <cid>.L <transfer_id>.L <result>.B <last>.B
  <total>.L <offset>.L <s_storage_header> <count>.W { <index>.W <item> }*`.
  L'en-tête du coffre part dans chaque trame ; le récepteur garde celui de
  la première. `offset` (entrées déjà envoyées) remplace un numéro de trame :
  toute trame hors séquence est refusée. 808 entrées par trame (en-tête de
  52 octets, 81 octets par entrée) : un coffre de 600 cases tient en une
  trame, et un coffre de 3 600 en cinq.
- Contrôles avant application : longueur = en-tête + `count` entrées,
  `total` ≤ capacité, `offset` = entrées déjà reçues, même `transfer_id`,
  même session, index < capacité, aucun index deux fois, `received == total`
  à la trame `last`. Une trame qui ouvre un transfert (`offset == 0`) alors
  qu'un autre est inachevé jette les deux.
- **Écart voulu avec le plan** : l'index est borné par la capacité du tableau
  (`MAX_STORAGE`), pas par `max_amount`. Avec `VIP_ENABLE`, un compte non VIP
  voit `max_amount` ramené à `MIN_STORAGE` après le chargement, mais garde ses
  cases au-delà ; les refuser à la sauvegarde rendrait le coffre impossible à
  sauver.
- Le coffre reconstruit est alloué sur le tas des deux côtés
  (`std::make_unique<s_account_storage>`), ce qui prépare le lot 4.
- Char : `mapif_parse_StorageSaveEntries` n'écrit en base qu'à la dernière
  trame et répond 0x388b **après** `storage_tosql`. Une trame refusée répond
  `success = false` : le map-server garde le coffre `dirty`.
- Map : `intif_parse_StorageReceived` devient `intif_storage_received_apply`,
  appelé par 0x388a (sac, chariot) et 0x388d (coffre). Une trame 0x388d
  refusée est traitée comme un échec de chargement, ce qui libère
  `premium_storage_pending_id` et un `@storeall` en attente.
- 0x388a et 0x308b refusent désormais `TABLE_STORAGE`.
- Nettoyage : déconnexion du map-server (`chmapif_server_reset`), sortie du
  joueur (`map_quit`), perte du char-server (`chrif_on_disconnect`),
  expiration à 60 s, vérifiée à chaque trame reçue.
- Le `static_assert` « `s_account_storage` tient dans une trame » de
  `mmo.hpp` est retiré : la structure ne voyage plus entière.

## Lot 3 — Sauvegarde SQL linéaire

- `char_memitemdata_to_sql` indexe le tableau par la **clé qu'il compare déjà**
  (`nameid`, `card[0..3]`, `unique_id`) dans une table de listes d'indices
  rangées dans l'ordre du tableau. Chaque ligne de la base prend le premier
  indice libre de sa clé, comme aujourd'hui.
- ⚠ **Ne pas apparier par `item.id`.** Un objet venu de l'inventaire porte
  l'`id` de la ligne d'**inventaire**, qui ne désigne rien dans la table
  `storage`. Apparier par `id` mettrait à jour ou effacerait la mauvaise ligne.
- La fonction est partagée par l'inventaire, le chariot et la guilde : le gain
  vaut pour tous, et le risque aussi. D'où la preuve d'équivalence : on
  journalise les requêtes produites par l'ancienne et la nouvelle version sur
  un corpus de coffres aléatoires (doublons de même `nameid` et mêmes cartes,
  objets neufs à `id = 0`, objets retirés, quantités changées), puis on compare
  les **listes triées de requêtes** champ par champ, pas des empreintes.

### Fait (2026-12-01, branche `storage-unique`, f5d4389de)

- `src/char/char_itemmatch.hpp` : `itemmatch::c_matcher` range les cases non
  vides par clé (`nameid`, `card[0..3]`, `unique_id`), dans l'ordre du
  tableau, avec un curseur par clé. `take(ligne)` rend la première case libre
  de la clé de la ligne, ou -1 (ligne à effacer). Le reste de
  `char_memitemdata_to_sql` (comparaison des champs, UPDATE, DELETE, INSERT
  des cases non appariées) est inchangé.
- Preuve : `tools/storage_match_test.cpp` contient une copie fidèle de
  l'ancienne boucle et le `c_matcher` réel. Il compare les requêtes produites
  sur un corpus aléatoire : 1 à 700 cases, 1 à 13 `nameid` (beaucoup de
  doublons de même clé), cases vides, objets neufs, lignes retirées, quantités
  changées, cartes modifiées, `unique_id`, lignes à `nameid` 0, ordre de
  lecture mélangé.
  Résultat : 30 000 cas sur 3 graines, 4,9 millions de requêtes, identiques
  **dans le même ordre**, preuve plus forte que les listes triées.
  `cl /O2 /EHsc /std:c++17 /I src\char tools\storage_match_test.cpp`.

### R2 (2026-12-01)

Agent indépendant, relecture adversariale de f5d4389de : « peut-on perdre ou
dupliquer un objet ? ». **Aucun constat bloquant à 600 cases.** Un coffre plein
(48 652 octets) tient en une seule trame : aucun assemblage ne reste en
attente entre deux trames.

- Vérifié sans constat :
  - pas d'application partielle ;
  - accusé après `storage_tosql`, et accusé d'échec sur une trame refusée
    (`dirty` reste posé) ;
  - cases non envoyées effacées en base, `total == 0` compris ;
  - en-tête cohérent entre `send` et `feed` ;
  - tables de longueurs ;
  - échec de chargement sans copie (`data = nullptr` jamais lu) ;
  - plus aucun chemin du coffre de compte en 0x388a / 0x308b (`src/custom/`
    compris) ;
  - ordre « sauver l'ancien coffre alternatif, puis remplacer » inchangé ;
  - lot 3 strictement équivalent : types sans perte, flux de contrôle après le
    retrait du `for`, test probant (l'UPDATE porte `row.id` et des quantités
    distinctes).
- **Corrigé** (pour le lot 4, où un coffre prendra plusieurs trames) :
  l'assemblage était indexé par le seul compte. Après un changement de
  map-server, la sauvegarde de B aurait jeté celle encore en vol de A.
  L'index est désormais (session, compte).
- **Corrigé** : `drop_fd(-1)` voulait dire « tout jeter », alors que -1 est
  aussi le `fd` d'un emplacement de map-server vide (`chmapif_server_reset` sur
  un emplacement inutilisé). Un fd négatif ne désigne désormais rien, et
  `drop_all()` sert à la perte du char-server.
- Remarque, gardée : une sauvegarde abandonnée (expiration, déconnexion) ne
  reçoit pas d'accusé. Si le joueur est déjà parti, le coffre en base reste à
  l'état précédent, alors que l'inventaire sauvé contient ce qui en est sorti.
  C'est le comportement d'avant (la trame 0x308b perdue à la déconnexion
  faisait de même). C'est à tester au banc du lot 7, et c'est plus probable au
  lot 4 avec plusieurs trames.
- Build : MSVC (char, map, generator) et `g++ -std=c++17 -fsyntax-only -Wall`
  sous WSL Ubuntu 24.04 sur les cinq fichiers touchés : sans erreur ni
  avertissement.

## Lot 4 — Monter le plafond

- `MAX_STORAGE` → plafond de D1.
- Les locaux sur la pile passent sur le tas : `int_storage.cpp` (lecture et
  sauvegarde), `map.cpp:4311` (le `map_session_data` de la console), et tout
  autre local que révèle
  `grep -rn "s_storage [a-z_]*;\|map_session_data [a-z_]*;"`. À 5 000, un seul
  `s_storage` local fait 395 Ko, alors que la pile principale de Windows fait
  1 Mo.
- Relire chaque usage de `MAX_STORAGE` (28 aujourd'hui) : `vip_storage_increase`
  (`battle.cpp:8900`), `script.cpp:8501`, les plafonnements de
  `inter.cpp:949` et `intif.cpp:3698`, le passage VIP → non-VIP
  (`chrif.cpp:1629`, et `storage.cpp:283` pour les cases au-delà de la
  taille), `@searchid` / `storagecountitem`, « tout déposer »
  (`storage.cpp:1331`), le mail, la récupération des objets liés, et
  `storagecard`.
- Monter `Max` dans `conf/import/inter_server.yml` par paliers : 1 000, puis la
  cible.

### Fait (2026-12-01, branche `storage-lot4`, issue de `storage-unique`)

La branche est séparée pour que le déploiement à 600 (lots 1 à 3) puisse
partir de `storage-unique` sans embarquer ce lot.

- `MAX_STORAGE` = **3 600** (`src/common/mmo.hpp`).
- **Le piège évité : la capacité aurait suivi la constante.**
  - Aucun coffre n'avait de `Max` dans `inter_server.yml`, et un coffre sans
    `Max` prend `MAX_STORAGE` (`inter.cpp`).
  - Monter la constante aurait donc ouvert les 3 600 cases d'un coup, sur les
    six coffres.
  - `conf/import/inter_server.yml` pose désormais `Max: 600` sur les six
    coffres : 0 par l'import, 1 à 5 dans leur entrée.
  - **Les paliers se font en ne changeant que ce fichier**, puis en
    redémarrant char et map.
  - VIP est désactivé (`MIN_STORAGE` = `MAX_STORAGE`) : aucune autre source de
    capacité.
- **Corrigé**, un vrai débordement que le lot aurait déclenché :
  `getguildstoragelist` (`src/custom/script.inc`) parcourait le coffre de
  **guilde** jusqu'à `MAX_STORAGE`. À 3 600, la boucle aurait lu bien au-delà
  de `items_guild[600]`. Elle s'arrête désormais à `MAX_GUILD_STORAGE`.
- **Pile → tas** : le `map_session_data` de la console (`parse_console`,
  `map.cpp`), qui porte deux coffres de compte (≈ 570 Ko à 3 600). Les
  coffres reconstruits des lots 1-2 étaient déjà sur le tas. Il ne reste aucun
  autre local `s_account_storage` ni `map_session_data`.
- Relus sans changement :
  - `getstoragelist`, `countitem` sur le coffre et `script.cpp:8492` : ils
    parcourent le tableau du coffre de compte.
  - Le plafonnement de `inter.cpp` et `intif.cpp`.
  - `vip_storage_increase` et `chrif.cpp:1632` : VIP inactif.
  - `storage_canGetItem`, borné par `ARRAYLENGTH`, ce qui laisse une case
    au-delà de `max_amount` retirable.
  - L'empilage et la recherche de case libre, bornés par `max_amount`.
  - « Tout déposer », qui parcourt l'inventaire.
  - `clif_storagelist`, déjà découpé à 32 767 octets, et les prix 0x0F0F, déjà
    découpés.
  - Aucun script NPC ne lit `MAX_STORAGE`.
  - `storagecountitem` : 3 600 × 99 999 = 360 M < 2³¹. La somme sur 64 bits
    reste due au lot 7 bis.
- Commentaire de `card_album.hpp` mis à jour (il donnait 850 cases pour limite
  dure de l'ancien format).
- Coût mémoire : `MAX_ITEMLIST` passe à 3 600, soit environ 1 Mo de tampons
  `static` pour les listes. Par joueur connecté, environ 570 Ko pour les deux
  coffres, contre 95 Ko à 600.
- Build : MSVC (char, map, generator) ; `g++ -fsyntax-only -Wall` (WSL) sur
  int_storage, inter, intif, map, script, storage et clif, sans erreur.
- **Non testé en exécution** : c'est l'objet du lot 7 (banc), avant R3.

**À déployer ensemble** : map-server, char-server et
`conf/import/inter_server.yml`. Le binaire sans le fichier ouvrirait 3 600
cases d'un coup.

## Lot 5 — Favoris (selon D3, indépendant des lots 1 à 4)

Voir le tableau E. Côté moonclient : retirer `coffre_favoris.yml` **après** la
reprise (un fichier lu une dernière fois, envoyé, puis renommé en `.migre` et
non supprimé), et ajouter les chaînes dans `lang/*.txt`.

### Fait (2026-12-02, F1, branche `storage-lot5bis`, non commité)

- **SQL** : `storage`.`favorite` (`sql-files/upgrade_storage_favorite.sql`) ;
  le char-server refuse de démarrer sans elle. Lu, comparé, écrit (UPDATE et
  INSERT) avec `partition_id`, pour le coffre principal seulement.
  `storage_merge.py` l'exclut de la comparaison des tables (les annexes ne
  l'ont pas).
- **Le favori suit l'objet** : un dépôt copie celui du sac (memcpy), un retrait
  le rend au sac (`pc_additem(..., favorite || item.favorite)`). Un dépôt sur
  une case neuve redit le drapeau (`0x0B44` ne le porte pas). L'empilage ne le
  touche pas (`compare_item` l'ignore).
- **Trames** : CZ 0x0F77 (bascule d'une pile, coffre ouvert), ZC 0x0F78 (le
  drapeau d'une case), CZ 0x0F79 (reprise : chaque pile des identifiants reçus
  devient favorite ; coffre en mémoire, pas besoin qu'il soit ouvert). Règle 37.
  La liste du coffre portait déjà le drapeau (`PlaceETCTab`).
- **moonclient** : la règle 37 fait suivre le drapeau du serveur ; la liste
  locale part une fois en reprise puis devient `coffre_favoris.migre` ; elle se
  refait en mémoire de ce que le serveur montre (la vente au PNJ s'en sert).
  **Pastille rouge** sur l'onglet des favoris quand une pile devient favorite
  coffre ouvert (pas à l'ouverture), éteinte en ouvrant l'onglet.
- **Banc** : encart repliable « Comment ça marche ? ».
- Vocabulaire des textes visibles : storage / inventory / item (pas coffre, sac,
  objet), partition 0 = « Vrac ».

### R5 bis (2026-12-02) : gestionnaire (lot 5 ter) et favoris (F1)

Quatre relectures indépendantes : persistance, sécurité du map-server, client,
contrat serveur ↔ client. Aucun bloquant ; trames conformes octet par octet.
Corrigé (non commité) :

- **Définitions non lues** : `storage_partitions_loaded`. Si le SELECT échoue,
  la réconciliation n'écrit rien (elle recréait des définitions anonymes par
  REPLACE, sur les vraies) et le gestionnaire répond `UNAVAILABLE` (7).
- **Appariement des lignes** : la partition SORT de la clé de `c_matcher`.
  L'UPDATE réécrit `partition_id` : un rangement est une mise à jour en place,
  plus un DELETE puis un INSERT sans transaction.
- **Favori non initialisé** : `struct item item{}` dans `from_sql_sub` et
  `to_sql` (le chariot ne lie pas `favorite`), et le coffre n'écrit que 0 ou 1.
- **Empilage** : le favori se redit aussi quand un dépôt complète une pile
  (`storage_cell_redit`) ; moonclient garde favori et partition sur la pile
  complétée (`AddToHolder`). L'étoile, et la protection à la vente, tombaient.
- **Coffre de guilde** : liste locale des favoris (pas de miroir, pas de 0x0F77) ;
  0x0F74 et 0x0F78 ignorées quand il est ouvert.
- **Reprise des favoris** : envoyée à la première ouverture du coffre de compte
  rempli, pas au premier affichage. Côté serveur, une par session, `count`
  borné à MAX_STORAGE, ensemble au lieu d'une double boucle, et seules les cases
  changées repartent (plus `clif_refresh_storagewindow`).
- **Gestionnaire** : cadence `MOONLIGHT_THROTTLE_STORAGE_PARTITION` (250 ms,
  rafale 4), refus `BUSY` (8). Écriture SQL échouée = refus `UNAVAILABLE` et
  définitions remises. Supprimer écrit d'abord en base, sauve le coffre aussitôt
  si des marques ont changé (un numéro recréé ne reprend plus d'anciens objets),
  et redit la partition affichée même vide. Création de 0 case refusée ; icône
  inexistante → 0 ; nom sans caractère de contrôle ni `^`.
- **Refus dits** : déplacement vers une partition pleine (1886) ; sélection
  refusée (le client se recale) ; `@storage N` inexistante coffre ouvert ne le
  referme plus ; `@storeall` dit le premier refus au lieu de « All items stored ».
- **moonclient** : la place de dépôt respecte le quota ; une partition affichée
  supprimée ramène au Vrac ; définitions 0 / hors plage / en double ignorées ;
  onglets-partitions seulement définitions connues ; l'onglet Favoris montre
  tout le coffre ; le menu d'onglet d'une partition n'envoie qu'en fin de
  saisie et part du nom du serveur ; tampons de nom UTF-8 de 72 octets ; barre
  du banc bornée ; création ≥ 1 case, nom vidé après envoi ; textes traduits
  (en, es ; « Vrac » = « Unsorted » / « Sin clasificar »).
- **Le favori l'emporte** quand deux piles se rejoignent (choix du 2026-12-02) :
  dépôt sur une pile du coffre principal (storage_stack_favorite), retrait sur
  une pile du sac (pc_additem, l'accusé porte le drapeau). Le chariot ne garde
  aucun favori.
- **SQL / outils** : scripts d'ajout de colonne rejouables (`IF NOT EXISTS`) ;
  la preuve de `storage_merge.py` photographie `favorite`.

Restent ouverts, mineurs : le fichier local des favoris est commun à
l'installation, il ne part qu'au premier compte ; un objet à pile limitée
(`stack.storage`) n'est pas prévu par la place côté client ; `@storage N` avec
un coffre alternatif ouvert le referme sans rien dire (comportement d'origine).

## Lot 5 bis — Partitions V3 (D7), avant la fusion

- **Serveur, map.** `uint8 partition[MAX_STORAGE]` dans `s_account_storage`, à
  côté de `items` : `struct item` ne change pas, ni l'inventaire, ni le
  chariot, ni la guilde. 0 = non classé, 1 à 255 = partitions.
- **Invariant :** la marque suit la case. Chaque écriture ou effacement d'une
  case (`storage_additem`, `storage_delitem`, empilage, « tout déposer », tri,
  retrait vers le sac ou le chariot) écrit ou efface `partition[i]` dans la
  même fonction. Une case vidée retombe à 0, sinon l'objet suivant hériterait
  d'une partition qui n'est pas la sienne. C'est le premier point de la
  relecture.
- **Dépôt :** la CZ de dépôt porte la partition visée (celle de l'onglet
  ouvert). L'empilage ne fusionne qu'avec une pile de **la même partition**
  (la marque entre dans la clé, à côté de `compare_item`), comme pour la
  fusion du lot 8.
- **Ranger :** CZ « case i → partition p » et l'accusé. Pas de déplacement
  d'objet, seulement la marque et `dirty`.
- **Échange map ↔ char (lot 2) :** l'entrée devient `(index, partition, item)`,
  soit 82 o au lieu de 81. Sauvegarde SQL : `partition` entre dans la
  comparaison et l'`UPDATE` pour `TABLE_STORAGE` seulement.
- **Vers le client :** une ZC des marques (index et partition, 3 o par case
  occupée, soit 15 Ko à 5 000 cases), après la liste, sur le modèle de 0x0F0F.
  Sessions vérifiées seulement.
- **Favoris (D3) :** avec V3, F1 devient le choix cohérent. C'est une marque
  par case, indépendante de la partition (une case peut être favorite **et**
  rangée), portée par `struct item::favorite`, qui existe déjà.
- **Ce qui va dans le profil en ligne (G) :** le nom, l'icône et l'ordre de
  chaque partition, et le prochain numéro libre (jamais réattribué). Le
  serveur ne lit pas ces définitions.
- **Plafond : 255 partitions par compte.** Passer en `uint16` coûte 5 Ko de
  plus à 5 000 cases, si un jour il le faut.
- **Commandes (demande du joueur, 2026-12-01).** `@storage [p]` ouvre le coffre
  sur la partition `p` (sans argument : tout, ou la dernière ouverte) ;
  `@storeall [p]` range dans la partition `p`. Les numéros des anciens coffres
  sont ceux des partitions reprises au lot 8 (`partition_id` = ancien
  `stor_id`) : `@storagealtN` et ses alias deviennent `@storage N`, et les
  habitudes des joueurs restent justes. Le rangement différé vers un coffre
  premium (`pending_storeall*`) se nettoie dans le même mouvement.

### Fait (2026-12-01, branche `storage-lot5bis`, dérivée de `storage-lot8`)

- **Plafond : 10 partitions** (demande du joueur), `MAX_STORAGE_PARTITION`
  (`mmo.hpp`) : 1 à 10, 0 = non classé. Les anciens coffres 1 à 5 y tiennent.
- **Map** : `uint8 partition[MAX_STORAGE]` dans `s_account_storage`. Invariant
  tenu dans `storage.cpp` : dépôt (`storage_additem` reçoit la partition ; un
  objet ne s'empile qu'avec une pile de la **même** partition ; une case neuve
  la reçoit), retrait (une case vidée retombe à 0), tri à l'ouverture
  (`storage_sortitem(s_account_storage&)`, stable, partitions permutées avec
  les cases). `sd->storage_partition` : la partition affichée, où vont les
  dépôts du coffre principal (0 pour un coffre alternatif).
- **Char** : `partition_id` lu et écrit pour le coffre principal (stor_id 0)
  seulement ; la partition entre dans la clé d'appariement de la sauvegarde
  (`char_itemmatch.hpp`, constat de R4) et dans la comparaison / l'`UPDATE` /
  l'`INSERT`. Banc `storage_match_test` toujours identique (20 000 cas).
  Démarrage refusé si la colonne manque (`inter_storage_checkDB`) ;
  `sql-files/upgrade_storage_partition.sql` pour une base sans fusion.
- **Échange (lot 2)** : l'entrée devient `(index, partition, item)`, 82 octets.
- **Trames** (sessions vérifiées) : CZ 0x0F72 (partition affichée), CZ 0x0F73
  (ranger une case), ZC 0x0F74 (partition affichée + marques ; `FIRST` après la
  liste remet tout à 0 et donne les cases classées, découpé sous INT16_MAX ;
  sinon, les seules cases citées). Règle 36 `MOONCLIENT_RULE_STORAGE_PARTITION_MAX`.
  La marque d'une case se redit après chaque dépôt, empilage compris (le client
  réécrit la case et la remettrait à 0).
- **Commandes** : `@storage [p]` (coffre ouvert et `p` donné : bascule sans
  fermer), `@storeall [p]` (sans argument : la partition affichée),
  `@storagealtN` = `@storage N`. Message 1885 pour un numéro hors plage.
- **moonclient** : trames régénérées (`tools/packetgen`), `InventoryItem::partition`,
  `Inventory::SetPartition / ClearPartitions / SetActivePartition`,
  `ro/net/storage_partitions.h`. Quand le serveur sert les partitions et
  n'annonce plus qu'un coffre (pas celui de la guilde), les onglets du coffre
  sont les partitions 0 à 10, nommées et décorées par le joueur **par numéro**
  (les noms donnés aux anciens coffres 1 à 5 restent sur les partitions 1 à 5) ;
  un clic choisit la partition affichée, la table ne montre que ses cases, et un
  objet du coffre lâché sur un onglet s'y range.
- Tests : `net/storage_partitions_test.cpp`, `sim/inventory_partition_test.cpp`.

### R5 (2026-12-01)

Rien de grave ; invariant vérifié sur tous les chemins de `src/` qui touchent
une case (dépôt, retrait, tri, `pc_checkitem`, `delitem` de script,
`@clearstorage`, chargement), indices SQL, clé d'appariement, échange, trames
et vue client. Corrigé :

- **Versions désassorties** (moyen) : un coffre VIDE passait entre un char et un
  map de mises en page différentes (même longueur à `count = 0`), puis chaque
  sauvegarde était refusée et les dépôts se perdaient. Les trames d'entrées
  portent maintenant un octet `format` (`storage_entries::FORMAT` = 2), vérifié
  à chaque trame, vide comprise.
- **`Stack:` Storage contournable par les partitions** : un objet limité garde
  une seule pile pour tout le coffre, quelle que soit sa partition.
- **Place proposée côté client** : quand le coffre est plein, seules les piles
  de la partition affichée comptent (`StorageRoomIn`).
- **`@storagealt` sans chiffre** : la partition affichée, plus la 1.
- **`@clearstorage`** (préexistant) : parcourt tout le tableau, pas les
  `amount` premières cases.

## Lot 5 ter — Gestionnaire de partitions (le « banc »)

Décidé avec le joueur (2026-12-01) : les partitions ne paraissent plus toutes
d'emblée. Le joueur les CRÉE, SUPPRIME, DÉPLACE et REDIMENSIONNE, comme le
gestionnaire de disques de Windows. Le coffre est le disque.

- **Le raw (partition 0)** : l'espace non alloué. Il reçoit ce que rien ne
  classe, et sa capacité est `Max` moins la somme des tailles des partitions.
- **Une partition** : un numéro (1 à `MAX_STORAGE_PARTITION`, 10), un nom
  (24 octets), une icône (un identifiant d'objet), une **taille** (un quota de
  cases) et un rang d'affichage. Numéro réutilisable après suppression : les
  définitions vivent sur le serveur, rien ne garde un ancien numéro ailleurs.
- **Quotas appliqués par le serveur** : une case neuve n'entre dans une
  partition (raw compris) que si elle y a une place. S'empiler sur une pile de
  la même partition ne prend pas de case et reste permis.
- **Opérations** (coffre ouvert) :
  - créer : taille au plus la place libre du raw ;
  - supprimer : ses objets retournent au raw (qui gagne sa taille, donc ils y
    tiennent toujours) ;
  - redimensionner : pas sous ce qu'elle contient, pas au-delà de ce que le
    raw peut céder ;
  - renommer, changer l'icône, déplacer (rang d'affichage).
- **Stockage** : table `storage_partition` (`account_id`, `partition_id`,
  `name`, `icon_item_id`, `size`, `sort_order`), lue et écrite par le
  map-server (`mmysql_handle`, comme l'album de cartes), à la connexion et à
  chaque opération.
- **Réconciliation** : une case marquée d'une partition sans définition (la
  fusion du lot 8, une coupure entre une suppression et la sauvegarde du
  coffre) fait naître sa définition, taille = ce qu'elle contient, nom par
  défaut. Une marque hors plage retombe au raw.
- **Trames** : ZC 0x0F75 (les définitions et le résultat de la dernière
  opération), CZ 0x0F76 (une opération). Envoyées avant la liste du coffre et
  après chaque opération.
- **moonclient** : les onglets sont le raw puis les partitions définies, dans
  leur ordre ; une fenêtre « gestionnaire » (le banc) montre le coffre en
  barre, chaque partition à sa taille et à son remplissage, et porte les
  opérations.

Favoris par case (lot 5, F1) : juste après.

### Fait (2026-12-01, même branche `storage-lot5bis`, non commité)

- **Map** : `map_session_data::storage_partitions[]` (définitions), chargées à
  la connexion (`storage_partition_load`, après l'album), réconciliées à
  l'arrivée du coffre principal (`storage_partition_reconcile`, dans
  `intif_storage_received_apply`). Quotas : `storage_partition_used` /
  `storage_partition_capacity` (raw = `max_amount` − Σ tailles) ; un dépôt
  qui ouvrirait une case dans une partition pleine rend
  `STORAGE_ADD_PARTITIONFULL` (msg 1886) ; un rangement vers une partition
  pleine est refusé et la marque redite. `storage_partition_edit` : créer,
  supprimer (objets → raw), redimensionner, renommer, icône, rang ; SQL
  immédiat (`REPLACE` / `DELETE` dans `storage_partition`). Démarrage refusé
  sans la table (`do_init_storage`). `@storage N` / `@storeall N` sur une
  partition non définie : msg 1887.
- **SQL** : `sql-files/upgrade_storage_partition_defs.sql` ; `storage_merge.py`
  crée la table.
- **Trames** : ZC 0x0F75 (définitions + verdict), CZ 0x0F76 (opération),
  envoyées avant la liste et après chaque opération.
- **moonclient** : `StoragePartitionDef`, `Inventory::SetPartitionDefs`,
  `PartitionUsed`, `PartitionCapacity` ; onglets = raw puis partitions
  définies dans leur ordre (noms et icônes du serveur ; le raw garde les siens
  en local) ; renommer / décorer un onglet-partition passe par le serveur.
  **Le banc** (`libs/ui/src/storage_bench.cpp`), ouvert par le bouton
  « Partitions » du pied de la fenêtre : la barre-disque (un segment par
  partition à sa taille, rempli à son contenu, le raw en gris), la liste, le
  panneau de la partition choisie (nom, taille bornée à [contenu, contenu + ce
  que le raw cède], icône, monter / descendre, supprimer avec confirmation),
  la création, et le dernier refus du serveur.
- Tests : `net/storage_partitions_test.cpp` (définitions, verdict, encodage
  d'une opération), `sim/inventory_partition_test.cpp` (remplissage, raw).

## Lot 6 — moonclient

- Essai `tests/ui` : une liste synthétique de N cases (600, 5 000, 10 000) ;
  vérifier le compteur et la capacité (`tally.capacity`), la recherche, le tri,
  le cache de cellules (`storage_cells_cache`), et que l'empreinte ne recalcule
  pas tout à chaque image.
- Analyseur `storage_list` : aucune hypothèse de taille ; essai d'une liste
  répartie sur 11 trames.

### Fait (2026-12-01, moonclient branche `storage-unique`, 0303f5a4f)

Aucune correction de code : le client ne fige nulle part la taille du coffre.
Seuls des essais sont ajoutés.

- ⚠ Dans moonclient, `storage_list` est la liste des **coffres** (les
  onglets). Le contenu arrive par `ZcInventoryStart` (0x0B08), les listes
  0x0B09 / 0x0B0A, puis `ZcInventoryEnd` (0x0B0B) dans
  `libs/net/src/inventory.cpp`. `Inventory::Put` insère par recherche
  dichotomique (N log N au remplissage), et `BeginFill` vide la liste
  d'avant. La capacité (0x00F2) se lit en `uint16`. Les prix (0x0F0F) sont
  déjà découpés, avec le drapeau « première trame ».
- Côté serveur, `clif_storagelist` découpe déjà à 32 767 octets
  (`MAX_STORAGE_ITEM_PACKET_*`) : 910 piles ou 481 équipements par trame.
- `tests/net/storage_fill_test.cpp` couvre 600, 3 600, 5 000 et 10 000 cases.
  Les 5 000 équipements prennent 11 trames de liste, et les 10 000 cases
  17 trames au total.
  - Chaque place arrive une seule fois, avec la quantité que portait sa
    trame.
  - La capacité n'est pas tronquée.
  - Une réouverture remplace la liste.
- `tests/ui/storage_window_test.cpp` couvre 3 600 puis 10 000 lignes.
  - L'ascenseur mène à la dernière ligne.
  - Défiler ne change pas l'empreinte du tri.
  - L'essai entier, des dizaines d'images dont une par pixel balayé, prend
    56 ms en Release : l'empreinte recalculée à chaque image ne coûte rien de
    mesurable.
- Suite complète : 12 448 cas, tous verts, en Release.
  - En Debug, l'édition des liens de `ro_tests` bute sur `LNK1140` (PDB trop
    gros). Le problème existait avant ce lot et n'a pas de lien avec lui.
- Reste pour le lot 7 bis : `MOONCLIENT_RULE_STORAGE_AMOUNT_MAX` et la
  fenêtre de quantité (D8).

## Lot 7 — Banc de test (base de test)

- Script SQL qui remplit un coffre de N objets mélangés : empilables,
  équipements avec cartes et options, liés, à date d'expiration.
- Scénarios : ouvrir, fermer, se reconnecter, changer de map-server, sauvegarde
  automatique coffre ouvert, coffre plein qui refuse un dépôt, empilage au
  dépôt, « tout déposer », coffres alternatifs, VIP qui expire avec des cases
  au-delà, coupure pendant un transfert.
- Preuve : export **complet** des lignes avant et après, trié, puis comparé
  ligne à ligne. Pas d'empreinte.

### Outil (2026-12-01) : `tools/storage_bench.py`

- **`fill`** : remplit un coffre de N objets, sans quantité au-delà de 99 999.
  Il refuse `DB_HOST` = pc-serv et exige `--base-de-test`. Le mélange :
  - piles, dont 5 % pleines à 99 999 ;
  - équipements avec 0 à 3 cartes, raffinement et option aléatoire ;
  - environ 10 % de doublons de même clé (même équipement, mêmes cartes), le
    cas du lot 3 ;
  - objets liés au compte et objets loués ;
  - environ 2 % de `unique_id`.

  Les 30 objets employés sont vérifiés présents dans `db/pre-re/` et
  `db/import/` : un objet inconnu serait retiré au chargement.
- **`export`** : écrit toutes les lignes des six coffres d'un compte, toutes
  colonnes sauf `id`, dans une liste triée qui garde les doublons.
- **`compare`** : fusionne deux exports ligne à ligne et sort en code 1 au
  moindre écart, y compris un doublon perdu.
- Connexion par `DB_HOST` / `DB_PORT` / `DB_USER` / `DB_PASSWORD` / `DB_NAME`.

### Protocole

**Préalable.** Base de test, binaires de `storage-lot4`, et `Max: 3600` sur
`storage` dans le `conf/import/inter_server.yml` **de la base de test** : un
coffre plein doit prendre plusieurs trames (5 à 3 600 cases). Un compte de
test, serveur arrêté pendant `fill`.

Pour chaque scénario : `export` avant (serveur arrêté, ou coffre fermé et
sauvé), le geste, puis `export` après (même condition) et `compare`. Ce qui
est attendu :

| # | Scénario | Attendu |
|---|---|---|
| 1 | `fill --count 3600`, ouvrir, fermer sans rien toucher | **IDENTIQUES** |
| 2 | Se déconnecter puis se reconnecter, rouvrir | IDENTIQUES ; journal char : aucune erreur `storage entries` |
| 3 | Déposer 5 objets, en retirer 5 autres, fermer | Exactement ces 10 lignes changent |
| 4 | Coffre ouvert, attendre la sauvegarde automatique, puis fermer | La fermeture sauve de nouveau ; rien de perdu |
| 5 | Fermer et rouvrir aussitôt, plusieurs fois de suite | IDENTIQUES |
| 6 | Coffre plein (3 600/3 600) : déposer un objet neuf | Refusé ; rien ne change |
| 7 | Déposer une pile d'un objet déjà présent | La pile grossit, aucune ligne neuve |
| 8 | « Tout déposer » (`@storeall`) depuis un sac plein | Le sac se vide dans les cases libres ; le total d'objets est conservé |
| 9 | Coffres alternatifs : ouvrir alt 1, y déposer, ouvrir alt 2, revenir | Chaque coffre garde ses objets |
| 10 | Changer de map-server, coffre modifié et non encore sauvé | Rien de perdu ni de dupliqué |
| 11 | Couper le map-server (arrêt brutal) juste après un dépôt | Au plus le dernier geste perdu, jamais dupliqué (comparer aussi l'inventaire) |
| 12 | Descendre `Max` à 600 avec 3 600 objets (**test seulement**) | Les cases au-delà restent retirables, aucune n'est effacée |

Pour 10 et 11, exporter aussi `inventory` du personnage : un objet sorti du
coffre doit se trouver dans l'un des deux, jamais dans les deux ni dans aucun.
L'outil n'exporte que les coffres ; l'inventaire se compare à la main.

### Banc joué (2026-12-01, base `rathena-test`, `Max: 3600`)

Scénarios 1 à 9, 11 et 12 : résultat attendu. Le 10 (changement de
map-server) n'est pas joué, faute d'un second map-server. Vu en passant : le
dépôt ne cherche que la première pile de même clé, et un refus est muet (voir
le lot 7 bis).

### R3 (2026-12-01)

Trois lectures indépendantes : perte ou duplication ; pile et usages de
`MAX_STORAGE` dans tout `src/` ; dialogue avec moonclient et favoris. Aucun
débordement de mémoire, de pile ni de trame. Corrigé :

- **Purge à la déconnexion d'un map-server.** `chmapif_parse` mettait
  `map_server[id].fd = -1` avant `chmapif_server_reset`, qui purgeait par ce
  fd : rien n'était purgé, les assemblages traînaient 60 s, et un map-server
  reconnecté sur le même fd voyait sa première sauvegarde refusée. La purge
  se fait maintenant avant.
- **`WFIFO_MAX` à 4 Mo** (1 Mo dans rAthena). Une ouverture de coffre plein
  pèse ~300 Ko ; quelques bascules empilées sur un client lent déconnectaient
  le joueur.
- **Bascule d'onglet (0x0F1D)** ignorée tant que plus de 512 Ko attendent
  d'être envoyés au client.
- **`storage_bench.py fill`** refuse plus de `MAX_STORAGE` objets : au-delà, le
  char-server ignore le surplus au chargement et l'efface à la sauvegarde.

Noté, sans correctif ici :
- Accusé de sauvegarde sans numéro de transfert (préexistant) : voir le lot
  7 bis.
- Plusieurs map-servers : un chargement sur B peut précéder la fin d'une
  sauvegarde partie de A (préexistant, fenêtre élargie). Sans objet avec un
  seul map-server.
- Mémoire : ~664 Ko par session (190 Ko avant), même à `Max: 600`.
- Préexistants rendus plus visibles par la taille : `@clearstorage` borne sa
  boucle à `amount` (laisse les objets après un trou) ; `getstoragelist` pose
  ~25 variables `@` par case et `ClearVars` (`moon/atcommands.npc`) en oublie ;
  `@storeall` est quadratique ; `@storagelist` envoie une ligne par case.
- moonclient : le test de remplissage envoie les cases dans l'ordre (il
  passerait sans le tri par `lower_bound`) ; `Max` inférieur au nombre
  d'objets n'est pas testé ; le remplissage est en O(N²) déplacements (insertion
  dans un `std::vector`), pas en N log N comme dit au lot 6.

## Lot 7 bis — Piles du coffre au-delà de 99 999 (D8)

Rien à élargir : `struct item::amount`, les colonnes SQL (`int(11)`) et les
trames vers moonclient sont déjà en 32 bits (`plan-item-amount-int32.md`). Il
ne reste que des règles.

- **Constante.** `MAX_STORAGE_AMOUNT` (9 999 999) dans `mmo.hpp`, à côté de
  `MAX_AMOUNT`, avec `static_assert( MAX_STORAGE_AMOUNT >= MAX_AMOUNT )` et
  `static_assert( MAX_STORAGE_AMOUNT <= INT32_MAX )`.
- **Dépôt.** L'empilage au coffre de compte (`storage_additem`,
  `storage.cpp:334`) borne à `MAX_STORAGE_AMOUNT` au lieu de `MAX_AMOUNT`. La
  limite `stack.storage` de l'item_db reste appliquée telle quelle.
- **Plusieurs piles du même objet.** Le dépôt (`storage.cpp:332`) s'arrête à
  la **première** pile de même clé : si elle n'a pas la place, tout le dépôt
  est refusé, même quand une autre pile en a (vu au banc, scénario 7,
  2026-12-01 : piles créées par `fill`). Des doublons légitimes existeront
  après le lot 8. Le dépôt choisit donc une pile de même clé qui a la place,
  puis à défaut une case libre.
- **Refus muet.** Coffre plein (`STORAGE_ADD_NOROOM`) ou pile pleine : le
  serveur renvoie l'objet au sac sans rien dire (comportement rAthena). Un
  message au joueur, au dépôt depuis le sac et depuis le chariot.
- **Accusé de sauvegarde (R3).** 0x388b ne dit pas quel envoi il confirme :
  deux sauvegardes rapprochées, la première réussie et la seconde échouée,
  remettent `dirty` à faux et la seconde n'est jamais rejouée. Renvoyer le
  `transfer_id` et ne blanchir que le dernier envoi.
- **Retrait partiel.** Une pile plus grande que ce que le sac peut recevoir ne
  sort jamais d'un coup : `storage_storageget` et `storage_storagegettocart`
  ramènent la quantité demandée à ce que la destination accepte
  (`MAX_AMOUNT` moins la pile déjà présente), et le reste demeure au coffre.
  Aujourd'hui, `pc_additem` refuserait tout le retrait au-delà de 99 999.
- **Sommes.** Relire chaque addition de quantités du coffre : `storagecountitem`
  (`script_countitem_sub`, `int32`), `@searchid`, le total des prix
  `clif_moonclient_storage_prices` / 0x0F0F côté moonclient (quantité × prix,
  à faire en 64 bits). Sur un même objet, 3 600 piles pleines dépasseraient
  `INT32_MAX` : le compteur passe en `int64`, ou se plafonne à `INT32_MAX`
  avec un journal.
- **Coffre de guilde.** ⚠ `storage_guild_additem2` (`storage.cpp:889`)
  **tronque** à 99 999 ce qui entre au coffre de guilde, et le surplus disparaît.
  Le cas touche la récupération des objets liés à la guilde (`BOUND_ITEMS`)
  quand un membre part : une telle pile venue du coffre de compte serait
  découpée en plusieurs cases, ou refusée et laissée en place, jamais tronquée.
- **moonclient.** Règle neuve `MOONCLIENT_RULE_STORAGE_AMOUNT_MAX` à côté de
  `MOONCLIENT_RULE_ITEM_AMOUNT_MAX` (`clif.cpp:9367`), lue dans la session.
  La fenêtre de quantité au retrait propose au plus `item_amount_max` moins la
  pile du sac ; au dépôt, au plus `storage_amount_max` moins la pile du coffre.
  Vérifier que 7 chiffres tiennent dans les cases et les infobulles.
- **Lot 8.** Avec D8, une pile fusionnée ne se découpe qu'au-delà de
  9 999 999 : les 5 piles mesurées au lot 0 restent entières.
- **Tests (banc du lot 7).** Dépôt qui franchit 99 999 ; retrait d'une pile de
  500 000 vers un sac vide, puis vers un sac qui en a déjà 60 000 ; vers le
  chariot ; « tout déposer » ; départ de guilde avec une pile liée de plus de
  99 999 ; `storagecountitem` sur plusieurs grosses piles.

Indépendant des lots 1 à 6 ; à faire avant le lot 8.

### Fait (2026-12-01, branche `storage-lot7bis`, dérivée de `storage-lot4`)

- `MAX_STORAGE_AMOUNT` 9 999 999 et ses deux `static_assert` (`mmo.hpp`).
- **Dépôt** (`storage_additem`) : un objet sans limite `Stack:` va dans une pile
  du même objet qui a la place, cherchée dans tout le tableau (au-delà de
  `Max` compris), sinon dans une case libre ; plafond `MAX_STORAGE_AMOUNT`. Un
  objet limité par `Stack:` garde l'empilage d'origine (première pile, refus
  si pleine). Codes de retour : 2 coffre plein, 3 pile pleine.
- **Refus dit au joueur** : `storage_storageadd` et `storage_storageaddfromcart`
  renvoient un `e_storage_add` (nouveau : `STORAGE_ADD_STACKFULL`) ; seuls les
  dépôts faits à la main (handlers clif) affichent
  `storage_add_refused_message` — `@storeall` et `@storecard` restent muets
  objet par objet. Messages 1883 et 1884 (`map_msg.conf`,
  `import/map_msg_eng_conf.txt`).
- **Retrait partiel** : `storage_storageget` et `storage_storagegettocart`
  ramènent la quantité à la place de la destination (`storage_bag_room`, mêmes
  critères que `pc_additem` / `pc_cart_additem`) ; le reste demeure.
- **Sommes** : `script_countitem_sub` compte en `int64` et plafonne à
  `INT32_MAX`. La valeur d'une case côté moonclient était déjà en 64 bits
  (`storage_view.cpp`). `@deepsearchid` passe par `getstoragelist` (entiers de
  script, 64 bits).
- **Accusé de sauvegarde** : 0x388b passe à 13 octets et porte le
  `transfer_id` ; `s_account_storage::save_transfer_id` (hors en-tête, ne
  voyage pas) retient le dernier envoi, et seul son accusé blanchit `dirty`.
  ⚠ Change la longueur d'une trame : char et map ensemble.
- **Coffre de guilde** : sans objet ici. `BOUND_ITEMS` n'est pas défini
  (`config/core.hpp`), et la récupération ne lit que l'inventaire (≤ 99 999).
- **moonclient** : règle 35 `MOONCLIENT_RULE_STORAGE_AMOUNT_MAX`
  (`SessionSettings::storage_amount_max`, `StorageAmountMax()` retombe sur
  `item_amount_max`). La place proposée au dépôt (`StorageRoomIn`) suit
  l'empilage du serveur : plafond entier s'il reste une case, sinon la plus
  grande place sous une pile du même objet. Le coffre de guilde, reconnu à son
  nom fixe « Guild Storage », garde l'ancien calcul. Au retrait, la place du
  sac était déjà bornée à `item_amount_max`.
- Reste ouvert : un coffre alternatif « sale » remplacé par un autre (R3) ; la
  largeur des colonnes « Qté » et « Prix » à 7 chiffres, à voir en jeu.

## Lot 8 — Fusionner les coffres (D6 : 6 → 2, ou 6 → 1)

Ce lot est le seul **irréversible** du chantier : il déplace des objets
réels. Il se fait serveur **arrêté**, par un script SQL rejouable, après une
sauvegarde complète.

- **Destination.** Les cinq tables `storagealt1-4` et `storagecard` entrent dans
  `storage` (D6 : un seul coffre). La commande qui envoie toutes les cartes
  vers `storagecard` est retirée ou redirigée vers le coffre unique, à décider.
  Les cartes y retrouvent leur onglet de type d'objet dans moonclient.
- **Empilage.** Deux piles du même objet fusionnent selon la règle de
  `compare_item` (`nameid`, `identify`, `refine`, `attribute`, `expire_time`,
  `bound`, `unique_id`, cartes), et **seulement pour un objet empilable**. Un
  équipement garde sa case. Une pile fusionnée ne dépasse pas
  `MAX_STORAGE_AMOUNT` (9 999 999, D8) : le surplus reste dans une seconde pile.
- **Capacité.** À 3 600 (D1), la somme des 6 coffres tient par construction.
  Le contrôle reste quand même dans le script, comme garde-fou : un compte dont
  le contenu fusionné dépasserait `Max` **ne se fusionne pas**, le script le
  liste et le laisse intact. On ne tronque jamais.
- **Preuve.** Avant et après, par compte, la somme des quantités par clé
  d'empilage doit être identique, et le nombre d'équipements aussi. On compare
  deux exports triés ligne à ligne, pas des empreintes.
- **Favoris.** Avec F1, une pile fusionnée est favorite si l'une des piles
  d'origine l'était. Avec F2, rien à faire : la liste ne dépend pas du coffre.
- **Partitions (V3).** Chaque case reçoit `partition = ancien stor_id`, et deux
  piles de partitions différentes ne fusionnent pas. Le profil en ligne du
  compte reçoit une partition par ancien coffre, avec son nom (le `Name` de
  `inter_server.yml`, ou celui que le joueur lui avait donné dans moonclient)
  et son icône.
- **Ce qui disparaît** une fois les tables vidées :
  - les commandes `storagealt1-4` (`conf/import/atcommands.yml`) et leurs droits
    (`conf/import/groups.yml:88`) ;
  - avec un seul coffre, aussi `storagealt5` / `storagecard` et l'envoi de
    toutes les cartes vers `storagecard` ;
  - les entrées de `conf/import/inter_server.yml` ;
  - les `openstorage2` des scripts qui visent ces numéros (à relever) ;
  - les tables elles-mêmes, renommées en `_ancien` et pas supprimées tant que
    R3 n'est pas passée.
- **moonclient.** Les onglets de coffre viennent du serveur (`StorageShelf`),
  donc ils disparaissent d'eux-mêmes. En revanche, les noms et icônes que le
  joueur a posés sur un onglet sont rangés par numéro de coffre côté client :
  les entrées des numéros disparus se nettoient, et ne se recollent pas sur un
  autre onglet. Avec un seul coffre, la barre d'onglets peut aussi
  disparaître.

Ce lot vient **après** le lot 4 et après la montée de `Max`. On ne fusionne
que dans un coffre qui peut déjà tout recevoir.

### Fait (2026-12-01, branche `storage-lot8`, dérivée de `storage-lot7bis`)

Ordre changé à la demande du joueur : le lot 8 passe **avant** le lot 5 bis.
La reprise exacte des anciens coffres est gardée quand même : chaque ligne
déplacée garde son ancien `stor_id` dans une colonne `partition_id` de
`storage` (et non `partition`, mot réservé de MariaDB), et les piles de deux
coffres différents ne fusionnent **pas** (le serveur sait porter plusieurs
piles du même objet depuis le lot 7 bis). Le serveur ignore la colonne jusqu'au
lot 5 bis : un `UPDATE` la garde, un `INSERT` la met à 0. C'est un souvenir au
mieux, pas encore un invariant.

- **Outil** `tools/storage_merge.py` (essai à blanc par défaut, `--appliquer`,
  base confirmée par `--base <nom>`) : copie des six tables en `*_ancien` (une
  fois, rejouable), `ALTER TABLE storage ADD partition_id`, puis compte par
  compte, dans une transaction (tables InnoDB), copie des lignes annexes dans
  `storage` et effacement de leur table. Un compte qui dépasserait `Max` est
  listé et laissé intact. Preuve : les six coffres avant et après, sans `id`,
  triés, une ligne de `storage` lue sous le nom de la table de sa
  `partition_id` ; les deux fichiers doivent être identiques.
- **Essai à blanc sur `rathena-test`** (copie de la prod) : 514 comptes,
  135 886 lignes à déplacer, plus gros coffre après fusion 2 718 cases, aucun
  compte refusé à `Max: 3600`.
- **Conf** : `conf/import/inter_server.yml` ne garde que l'ID 0, `Max: 3600`.
- **Commandes** : `@storagealt1-5` et leurs alias ouvrent le coffre et disent
  que les annexes l'ont rejoint (msg 1850), en attendant le lot 5 bis ;
  `@storecard` et ses alias deviennent des alias de `@storealbum` (les cartes
  vont dans l'album) ; `@storeall N` (N > 0) affiche son aide. Le code des
  coffres premium reste, générique. Reste mort jusqu'au lot 5 bis : le
  rangement différé des cartes (`pending_storeall_cards_only`,
  `storage_premiumStorage_storecards`), que plus rien n'arme.
- **Login** : le préchargement du coffre 5 (`pc.cpp`) ne part plus que si ce
  coffre est déclaré ; il valait un « Invalid storage » à chaque connexion.
- **Scripts** : `@deepsearchid` ne cherche plus dans les annexes
  (`moon/atcommands.npc`) ; la quête de `quests_13_2.npc` ne lit plus les
  tables annexes en SQL.
- **moonclient** : rien. Avec un seul coffre annoncé, la barre d'onglets se
  masque déjà (`storage_shelves.cpp`, moins de deux coffres).
- ⚠ **Hors dépôt** : tout ce qui lit `storagealt1-4` / `storagecard` ailleurs
  (site web, outils d'administration) est à relever avant la fusion en
  production.
- **Appliqué sur `rathena-test`** (2026-12-01) : preuve identique, 522 728
  lignes. Il a fallu `CREATE` et `ALTER` pour l'utilisateur de la base.

### R4 (2026-12-01)

Lecture adversariale de `tools/storage_merge.py`. Sur le chemin nominal, rien
de perdu ni de créé ; hors de lui, plusieurs trous, tous corrigés :

- **Sauvegarde partielle acceptée à la relance** (`CREATE TABLE … LIKE` valide
  de lui-même ; une copie interrompue laissait une table vide, prise pour une
  sauvegarde). Corrigé par la **photo invariante** : la photo des six coffres,
  une ligne de `storage` lue sous la table de sa `partition_id`, ne change pas
  avec la fusion. Elle doit être identique à celle des `*_ancien` avant de
  commencer (sinon : arrêt, rien fusionné) et après avoir fini. Une relance
  après coupure est ainsi prouvée contre l'original, pas contre l'état à demi
  fusionné.
- **Capacité lue sur le poste** : `--capacite` (le `Max` de la prod) est exigé
  et comparé à la conf locale ; l'outil rappelle les prérequis de redémarrage.
  Règle de retour en arrière du plan corrigée (Déploiement, point 4).
- **Moteur** : refus si une des six tables n'est pas en InnoDB (un
  `upgrade_*.sql` du dépôt les dit MyISAM : sans transaction, une coupure
  entre INSERT et DELETE dupliquerait).
- **Serveurs allumés** : refus si `PROCESSLIST` montre une autre connexion à la
  base ; sans le droit `PROCESS` (qui seul les rend visibles), refus sauf
  `--serveurs-arretes`.
- **Comptes refusés** : leurs annexes ne seraient plus lues en jeu ; s'il y en
  a, la fusion ne part pas.
- **Hôte** : `--hote` exigé en plus de `--base`, connexion affichée.
- **Par compte** : lignes copiées = effacées = attendues, sinon annulation.
- **Preuves** horodatées, jamais écrasées.
- Noté pour le lot 5 bis : `partition_id` dérive dès qu'une pile de même clé
  existe dans deux partitions (la clé d'appariement de la sauvegarde ne la
  contient pas) ; à ajouter à la clé et à l'`UPDATE`.

---

## Relectures

Chaque relecture est faite par un agent **indépendant** qui reçoit le diff et
la liste ci-dessous, pas les conclusions de l'auteur. Ses constats sont
vérifiés, corrigés, puis consignés ici, comme dans `plan-zeny-int64.md`.

| # | Quand | Ce qu'elle cherche |
|---|---|---|
| R1 | Après le lot 1 | Transtypages qui contournent les types, lectures par l'union, `sizeof` et `ARRAYLENGTH` du mauvais type, `memset`, fonctions génériques oubliées |
| R2 | Après les lots 2 et 3 | Lecture adversariale « peut-on perdre ou dupliquer un objet ? » : assemblage partiel, ordre accusé / SQL, nettoyage, appariement de la sauvegarde, équivalence des requêtes |
| R3 | Avant de monter `Max` en production | Le chantier entier et les résultats du banc ; locaux sur la pile ; usages de `MAX_STORAGE` ; favoris |
| R5 | Après le lot 5 bis | Chaque écriture ou effacement de case met-il sa marque à jour ? Une case vidée retombe-t-elle à 0 ? L'empilage respecte-t-il la partition ? La marque passe-t-elle partout dans l'échange et la sauvegarde ? |
| R4 | Avant de lancer la fusion en production | Le script du lot 8 et sa preuve, rejoués sur une copie de la base de production : empilage, comptes refusés, aucun objet perdu ni créé |

## Déploiement

1. Sauvegarde SQL des 6 tables avant chaque étape.
2. Lots 1 à 3 à 600 cases, en production pendant au moins une semaine.
3. Lot 4 avec `Max` à 1 000, puis à la cible.
4. **Retour en arrière** : on ne descend jamais `Max` sous le remplissage le
   plus élevé (requête du lot 0). Au-delà, des cases deviendraient
   inaccessibles. Le rollback du code reste possible tant que **aucun coffre
   ne dépasse 600 lignes** : c'est vrai tant que `Max` n'a pas dépassé 600 **et
   que la fusion du lot 8 n'a pas eu lieu**. Après la fusion, environ 350 comptes
   dépassent 600 lignes : un char-server bâti avec `MAX_STORAGE` 600 n'en lirait
   que 600 et effacerait le reste à la première sauvegarde. Le retour en arrière
   passe alors par la restauration des tables `*_ancien`, pas par le code seul.
5. **Fusion (lot 8)** : serveurs arrêtés, `tools/storage_merge.py` lancé depuis
   la branche déployée, puis redémarrage avec ce binaire (MAX_STORAGE ≥ 3 600)
   et `Max` ≥ le plus gros coffre annoncé par l'outil.

## Plus tard (hors de ce chantier)

- **Séparation complète** (inventaire, chariot et guilde en trois types
  distincts). C'est un pur renommage (~780 `u.items_*`) que le compilateur
  vérifie, sans changement de comportement. À faire quand `main` est calme, ou
  quand le coffre de guilde (D4) devient le sujet. Gains : environ 63 Ko par
  joueur (inventaire et chariot dimensionnés à 200 au lieu de 600), des
  échanges d'inventaire et de chariot trois fois plus légers entre serveurs,
  et des confusions entre ces trois types impossibles à compiler. La branche
  `teststorage` (ccfe4f590) en donne un modèle.
- **Liste du coffre envoyée une fois par session**, puis seulement ce qui
  change : c'est le poste qui pèse sur la connexion internet d'un serveur
  hébergé à la maison (environ 200 Ko par ouverture d'un coffre plein de
  3 600 cases).

## Ordre conseillé

Lot 0 → lot 1 → R1 → lots 2 et 3 → R2 → déploiement à 600 → lot 6 → lot 4 →
lot 7 → R3 → montée par paliers → lot 7 bis (piles > 99 999) → lot 5 bis
(partitions) → R5 → lot 8 → R4 → fusion. La colonne `partition` existe donc **avant** la fusion, qui s'en sert
pour reprendre les anciens coffres. Le lot 5 (favoris F1) se fait avec le
lot 5 bis, sur la seule table `storage` : inutile d'ajouter la colonne à des
tables qui vont disparaître. Les définitions de partitions attendent le
stockage en ligne. D'ici là, moonclient les garde dans un fichier local qui
sera repris tel quel.
