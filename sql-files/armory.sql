--
-- Armurerie [Stingor]
--
-- Un conteneur reserve a l'equipement et aux costumes, commun a tous les
-- personnages de tous les comptes de jeu d'un meme COMPTE MOONLIGHT
-- (login.user_id). Comme l'album de cartes (card_album.sql), il vit hors du
-- systeme de storage : le map-server l'ecrit lui-meme, une requete par geste,
-- sans passer par le char-server.
--
-- ── UNE PIECE EST UN EXEMPLAIRE ─────────────────────────────────────────────
--
-- Une ligne de `armory_piece` porte tout ce qu'un objet d'equipement porte :
-- raffinement, cartes, options, grade, lien au compte, `unique_id`. La
-- quantite n'y est pas : elle vaut toujours 1. `expire_time` non plus : une
-- location est refusee a la porte, comme une piece liee a une guilde, a un
-- groupe ou a un personnage.
--
-- ── L'IDENTITE ──────────────────────────────────────────────────────────────
--
-- `piece_no` est le numero LOCAL de la piece dans l'armurerie de ce compte
-- Moonlight : c'est lui que le fil designera. Il sort du compteur
-- `armory_account.last_piece_no` et n'est JAMAIS reattribue : un numero garde
-- en memoire par un client ne peut pas designer une autre piece plus tard.
--
-- `unique_id` est l'identite de l'exemplaire au serveur. La cle unique
-- (`user_id`, `unique_id`) fait de l'armurerie un endroit ou le meme exemplaire
-- n'existe qu'une fois : un second depot du meme identifiant est le signe d'une
-- duplication, la requete le refuse et le map-server le journalise.
--
-- ── L'ETAT ──────────────────────────────────────────────────────────────────
--
-- `state` = 0 : la piece est RANGEE, la ligne est son seul exemplaire.
-- `state` = 1 : la piece est SORTIE. Elle est dans un sac, et la ligne ne
--               tient plus que sa place : son numero et ses sets.
--               `holder_account` et `holder_char` disent qui l'a prise.
--
-- Une piece sortie qui n'appartient a aucun set n'a pas de ligne : sa ligne est
-- supprimee au retrait, ou des que le dernier set qui la citait la lache. Une piece sortie qui revient retrouve la sienne par
-- (`user_id`, `unique_id`), et la ligne reprend alors TOUS les champs de
-- l'objet tel qu'il revient (il a pu etre raffine ou serti entre-temps).
--
-- 🔴 Une ligne a l'etat 1 ne prouve PAS que la piece existe encore : son
-- porteur a pu la vendre, l'echanger ou la detruire. Seul l'etat 0 vaut objet.
--
-- ── LE TRANSIT ──────────────────────────────────────────────────────────────
--
-- La table est ecrite tout de suite ; le sac du personnage n'est sur qu'une
-- fois ecrit par le char-server. Entre les deux, la ligne est EN TRANSIT :
-- `state` = 2 : reprise. La piece est au sac de `holder_char` des que la
--               sauvegarde de ce sac est accusee ; la ligne passe alors a 1,
--               ou part si aucun set ne la cite.
-- `state` = 3 : rangee. La piece a quitte le sac de `holder_char` des que la
--               sauvegarde de ce sac est accusee ; la ligne passe alors a 0.
-- Dans les deux cas `holder_account` et `holder_char` nomment le personnage
-- dont le SAC SAUVEGARDE tranche : la piece y est, elle est sortie ; elle n'y
-- est pas, elle est rangee. Le map-server leve le transit a l'accuse, ou le
-- resout au chargement de ce personnage s'il s'est arrete avant.
--
-- `state` = 4, 5 : reprise ou rangee A TRANCHER. Son transit n'a pas pu se
-- resoudre au chargement (l'identifiant est au sac sur un autre objet), son
-- personnage a joue depuis : aucun sac ne tranche plus, rien ne la rejuge.
--
-- Une ligne a 4 ou 5, ou restee a 2 ou 3 alors que son personnage n'existe
-- plus, ne se resout pas seule : `@armoryadmin transit <personnage>` la montre,
-- et le staff la tranche (`@armoryadmin tobag|toarmory`), journal a l'appui.
--
-- `stored_by_account`, `stored_by_char` : qui l'a rangee la derniere fois.
-- `holder_account`, `holder_char`       : qui la tient, 0 quand elle est rangee.
-- `created_at`                          : la creation de la ligne.
-- `moved_at`                            : le dernier changement d'etat.
--
-- ── LES DEUX PLAFONDS ───────────────────────────────────────────────────────
--
-- `costume` = 1 : l'objet se porte a un emplacement de costume. La ligne compte
-- sous `armory_max_costumes`, les autres sous `armory_max_pieces` (sorties
-- comprises dans les deux cas). Le map-server l'ecrit avec l'objet, la reecrit
-- quand une piece revient sous un autre objet, et la relit au demarrage contre
-- sa base d'objets. L'index `family` sert les deux comptes.
--
-- ── LES SETS ────────────────────────────────────────────────────────────────
--
-- Un set est un nom et des places ; chaque place cite une piece par son
-- `piece_no`. Une piece peut servir plusieurs sets, et un set ne possede rien :
-- le supprimer ne supprime aucune piece.
--
-- `set_no` sort du compteur `armory_account.last_set_no`. Il n'est pas
-- reattribue tant que le compteur tient dans les 16 bits du fil ; au-dela, le
-- plus petit numero libre resert.
-- `name`       : 24 octets d'UTF-8 au plus, gardes tels quels (VARBINARY : la
--                table est en latin1, le nom n'y est pas converti).
-- `kind`       : 0 General, 1 Costume.
-- `sort_order` : le rang dans la grille ; le numero departage.
-- `job`        : la classe du personnage qui a photographie le set a l'etage
--                General, 65535 si le set n'est fait pour aucun job.
-- `color`      : la marque du set dans la palette du client, 0 : aucune. Le
--                serveur la garde sans l'interpreter.
-- `locked`     : 1, le set est verrouille : ni ses places, ni son nom, ni sa
--                suppression ne changent. Une copie nait deverrouillee.
--
-- Un set neuf prend son numero pour rang ; deplacer un set renumerote les
-- rangs du compte de 1 a n, d'une requete.
--
-- `armory_set_slot.slot` = etage * 10 + place : etage 0 General, 1 Costume ;
-- la place est le rang du bit d'emplacement (0 coiffe basse, 1 arme, 2 cape,
-- 3 accessoire, 4 armure, 5 bouclier, 6 chaussures, 7 accessoire, 8 coiffe
-- haute, 9 coiffe du milieu).
--
-- 🔴 Une place peut citer une ligne SORTIE dont la piece n'existe plus, ou un
-- numero dont la ligne a ete supprimee a la main : le set reste entier, ses
-- gestes traitent ce qu'ils trouvent.
--
-- Deploiement : creer les tables AVANT de lancer un map-server qui les lit.
-- Une base qui porte deja `armory_account` du lot 1 recoit sa colonne par :
--   ALTER TABLE `armory_account` ADD COLUMN
--     `last_set_no` int(11) unsigned NOT NULL DEFAULT 0;
-- La requete echoue sans rien changer (erreur 1060) si la colonne existe : la
-- forme `ADD COLUMN IF NOT EXISTS` n'existe que sous MariaDB, pas sous MySQL.
-- Une base qui porte deja `armory_set` sans `color` ni `locked` les recoit par
-- sql-files/upgrade_armory_set_style.sql, rejouable (MariaDB) ; le map-server
-- REFUSE de demarrer sans elles.
-- Une base qui porte deja `armory_piece` sans les deux plafonds recoit sa
-- colonne par sql-files/upgrade_armory_costume.sql, rejouable, ou par la
-- requete qui suit ; le map-server classe les lignes en place a son demarrage
-- suivant, et REFUSE de demarrer sans elle :
--   ALTER TABLE `armory_piece`
--     ADD COLUMN `costume` tinyint(3) unsigned NOT NULL DEFAULT 0 AFTER `nameid`,
--     ADD KEY `family` (`user_id`,`costume`);
--

CREATE TABLE IF NOT EXISTS `armory_account` (
  `user_id`       int(11) unsigned NOT NULL,
  `last_piece_no` int(11) unsigned NOT NULL DEFAULT 0,
  `last_set_no`   int(11) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS `armory_piece` (
  `user_id`           int(11) unsigned     NOT NULL,
  `piece_no`          int(11) unsigned     NOT NULL,
  `state`             tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `nameid`            int(10) unsigned     NOT NULL DEFAULT 0,
  `costume`           tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `identify`          smallint(6)          NOT NULL DEFAULT 0,
  `refine`            tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `attribute`         tinyint(4) unsigned  NOT NULL DEFAULT 0,
  `card0`             int(10) unsigned     NOT NULL DEFAULT 0,
  `card1`             int(10) unsigned     NOT NULL DEFAULT 0,
  `card2`             int(10) unsigned     NOT NULL DEFAULT 0,
  `card3`             int(10) unsigned     NOT NULL DEFAULT 0,
  `option_id0`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val0`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm0`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id1`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val1`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm1`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id2`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val2`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm2`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id3`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val3`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm3`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id4`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val4`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm4`      tinyint(3)           NOT NULL DEFAULT 0,
  `favorite`          tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `bound`             tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `unique_id`         bigint(20) unsigned  NOT NULL,
  `enchantgrade`      tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `stored_by_account` int(11) unsigned     NOT NULL DEFAULT 0,
  `stored_by_char`    int(11) unsigned     NOT NULL DEFAULT 0,
  `holder_account`    int(11) unsigned     NOT NULL DEFAULT 0,
  `holder_char`       int(11) unsigned     NOT NULL DEFAULT 0,
  `created_at`        datetime             NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `moved_at`          datetime             NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`user_id`,`piece_no`),
  UNIQUE KEY `user_unique_id` (`user_id`,`unique_id`),
  KEY `unique_id` (`unique_id`),
  KEY `family` (`user_id`,`costume`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS `armory_set` (
  `user_id`    int(11) unsigned     NOT NULL,
  `set_no`     smallint(5) unsigned NOT NULL,
  `name`       varbinary(24)        NOT NULL,
  `kind`       tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `sort_order` smallint(5) unsigned NOT NULL DEFAULT 0,
  `job`        smallint(5) unsigned NOT NULL DEFAULT 65535,
  `color`      tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `locked`     tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `created_at` datetime             NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`user_id`,`set_no`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS `armory_set_slot` (
  `user_id`  int(11) unsigned     NOT NULL,
  `set_no`   smallint(5) unsigned NOT NULL,
  `slot`     tinyint(3) unsigned  NOT NULL,
  `piece_no` int(11) unsigned     NOT NULL,
  PRIMARY KEY (`user_id`,`set_no`,`slot`),
  KEY `piece` (`user_id`,`piece_no`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- ── LE JOURNAL ──────────────────────────────────────────────────────────────
--
-- `armory_log` garde une ligne par mouvement : une piece rangee, reprise,
-- inscrite, une ligne retiree, un set cree, renomme, supprime, une place posee
-- ou otee, chaque geste du staff et chaque anomalie. Un geste d'ensemble
-- (prendre un set, ranger tout ce qui n'est pas porte) y laisse une ligne
-- d'en-tete, et une ligne par piece deplacee qui porte ce geste dans `cause`.
--
-- La table vit dans la base PRINCIPALE, avec ce qu'elle decrit : elle est
-- ecrite sur la connexion du mouvement, sauvegardee avec lui, et lue par la
-- commande du staff. Le map-server envoie toutes les lignes d'un geste en UNE
-- requete, apres le geste ; un echec du journal ne defait rien et ne se voit
-- qu'a la console.
--
-- `action` et `cause` valent un e_armory_log_action (src/map/armory.hpp).
-- `account_id`, `char_id` et `char_name` disent QUI a fait le geste ; pour un
-- geste du staff, `user_id` et `target_*` disent CHEZ QUI. La piece est decrite
-- en entier : le journal reste lisible quand sa ligne a quitte `armory_piece`.
-- `slot` vaut 255 quand la ligne ne concerne pas une place. `detail` depend de
-- l'action : 1 si la ligne d'une piece reprise est restee, l'endroit ou une
-- anomalie a trouve l'exemplaire, le code d'un refus du sac.
-- `amount` est le nombre de pieces d'un geste d'ensemble, `amount_left` ce
-- qu'il a laisse.

CREATE TABLE IF NOT EXISTS `armory_log` (
  `id`                bigint(20) unsigned  NOT NULL AUTO_INCREMENT,
  `time`              datetime             NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `action`            tinyint(3) unsigned  NOT NULL,
  `cause`             tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `user_id`           int(11) unsigned     NOT NULL,
  `account_id`        int(11) unsigned     NOT NULL DEFAULT 0,
  `char_id`           int(11) unsigned     NOT NULL DEFAULT 0,
  `char_name`         varchar(30)          NOT NULL DEFAULT '',
  `target_account_id` int(11) unsigned     NOT NULL DEFAULT 0,
  `target_char_id`    int(11) unsigned     NOT NULL DEFAULT 0,
  `piece_no`          int(11) unsigned     NOT NULL DEFAULT 0,
  `unique_id`         bigint(20) unsigned  NOT NULL DEFAULT 0,
  `nameid`            int(10) unsigned     NOT NULL DEFAULT 0,
  `refine`            tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `enchantgrade`      tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `card0`             int(10) unsigned     NOT NULL DEFAULT 0,
  `card1`             int(10) unsigned     NOT NULL DEFAULT 0,
  `card2`             int(10) unsigned     NOT NULL DEFAULT 0,
  `card3`             int(10) unsigned     NOT NULL DEFAULT 0,
  `option_id0`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val0`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm0`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id1`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val1`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm1`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id2`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val2`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm2`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id3`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val3`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm3`      tinyint(3)           NOT NULL DEFAULT 0,
  `option_id4`        smallint(5)          NOT NULL DEFAULT 0,
  `option_val4`       smallint(5)          NOT NULL DEFAULT 0,
  `option_parm4`      tinyint(3)           NOT NULL DEFAULT 0,
  `set_no`            smallint(5) unsigned NOT NULL DEFAULT 0,
  `set_name`          varbinary(24)        NOT NULL DEFAULT '',
  `set_name_was`      varbinary(24)        NOT NULL DEFAULT '',
  `slot`              tinyint(3) unsigned  NOT NULL DEFAULT 255,
  `detail`            int(11)              NOT NULL DEFAULT 0,
  `amount`            int(11) unsigned     NOT NULL DEFAULT 0,
  `amount_left`       int(11) unsigned     NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `user` (`user_id`,`id`),
  KEY `actor` (`char_id`,`id`),
  KEY `unique_id` (`unique_id`,`id`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
