--
-- Les mini-jeux Rojeweled et Roggle, communs a moonclient et au site [Stingor]
--
-- Le map-server ET le site (moonlight-web) lisent et ecrivent ces tables : un
-- seul classement et un seul carnet, par COMPTE MOONLIGHT (login.user_id, le
-- compte du forum). ADR 0178 de moonclient.
--
-- Qui ecrit quoi :
--   - une partie s'ouvre et se rend par le site (navigateur) ou par le
--     map-server (CZ 0x0F96 et 0x0F98, src/map/minigame_ranking.cpp), sous les
--     memes regles : une seule partie ouverte par compte et par jeu, rendue
--     dans les 24 h, et pas plus vite qu'elle ne se joue ;
--   - LE SITE SEUL la rejoue (`minigames:verify`, chaque minute), ecrit le
--     score, classe la partie et tient le carnet. Un score annonce par un
--     client ou un navigateur ne se lit jamais ;
--   - le site seul tire le defi du jour et dresse la liste des objets.
--
-- !! LE REJEU PROUVE QUE LES COUPS SONT VALABLES, pas qu'un humain les a joues.
-- Aucune recompense de jeu ne doit se decider d'apres ces tables.
--
-- Les heures sont des secondes UTC depuis 1970, et `day` des jours UTC depuis
-- 1970. Droits du site et reprise de ses anciennes tables :
-- deploy/server/minigames.sql de moonlight-web, a passer APRES ce fichier.
--

--
-- Les parties.
--   `game`        : 'rojeweled' ou 'roggle'.
--   `ruleset`     : version des regles (MOONLIGHT_MINIGAME_RULESET), 0 avant leur partage.
--   `source`      : 'site' ou 'client'.
--   `item_id`     : l'objet dont l'image trace le plateau, NULL s'il est dessine.
--   `day`         : le jour du defi, NULL pour une partie libre.
--   `replayed`    : 1 pour un dessin libre deja joue ; il ne se classe pas.
--   `status`      : open, pending (rendue, a rejouer), ranked ou refused.
--   `moves`       : les coups, des entiers separes par des virgules.
--   `player_name` : le pseudo du forum, ecrit au classement.
--
CREATE TABLE IF NOT EXISTS `minigame_game` (
  `id`          char(26) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `user_id`     int(11) unsigned     NOT NULL,
  `game`        varchar(10) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `ruleset`     smallint(5) unsigned NOT NULL,
  `source`      varchar(6) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `seed`        int(10) unsigned     NOT NULL,
  `item_id`     int(10) unsigned              DEFAULT NULL,
  `day`         int(10) unsigned              DEFAULT NULL,
  `replayed`    tinyint(1) unsigned  NOT NULL DEFAULT 0,
  `status`      varchar(10) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'open',
  `moves`       text CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `score`       int(10) unsigned              DEFAULT NULL,
  `player_name` varchar(255)         NOT NULL DEFAULT '',
  `started_at`  bigint(20)           NOT NULL,
  `finished_at` bigint(20)                    DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `owner` (`user_id`, `game`, `status`),
  KEY `board` (`game`, `status`, `day`, `score`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Le plateau de chaque defi de Roggle, tire une fois pour toutes. Celui du
-- lendemain est ecrit peu avant minuit UTC : le map-server ne sert que le jour
-- courant.
--
CREATE TABLE IF NOT EXISTS `minigame_day` (
  `day`     int(10) unsigned NOT NULL,
  `seed`    int(10) unsigned NOT NULL,
  `item_id` int(10) unsigned DEFAULT NULL,
  PRIMARY KEY (`day`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Les objets dont l'image de collection fait un plateau de Roggle.
--   `image_sha256` : somme du fichier BMP de cette image, en hexadecimal
--                    minuscule. Un client qui n'a pas la meme image aurait un
--                    autre plateau : il compare avant de jouer.
--
CREATE TABLE IF NOT EXISTS `minigame_item` (
  `item_id`      int(10) unsigned NOT NULL,
  `image_sha256` char(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  PRIMARY KEY (`item_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Le carnet de Roggle : les objets que chaque compte a devoiles.
--
CREATE TABLE IF NOT EXISTS `minigame_revealed` (
  `user_id`     int(11) unsigned NOT NULL,
  `item_id`     int(10) unsigned NOT NULL,
  `revealed_at` bigint(20)       NOT NULL,
  PRIMARY KEY (`user_id`, `item_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Les comptes qui ont verse le carnet de leur PC (CZ 0x0F9E), une seule fois.
-- Avant ces tables, chaque client tenait seul son carnet : ces objets ne sont
-- pas prouves. Effacer la ligne d'un compte lui rouvre le versement.
--
CREATE TABLE IF NOT EXISTS `minigame_import` (
  `user_id`     int(11) unsigned NOT NULL,
  `imported_at` bigint(20)       NOT NULL,
  PRIMARY KEY (`user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
