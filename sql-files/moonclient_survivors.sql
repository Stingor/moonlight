--
-- Le classement mondial du mode survivors de moonclient [Stingor]
--
-- Le mode se joue entierement dans le client. Une partie classee part d'un
-- jeton que le serveur de carte delivre (CZ 0x0F4C -> ZC 0x0F4D), et finit par
-- ses composantes (CZ 0x0F4E -> ZC 0x0F4F) : le serveur les borne, refait le
-- score, et range ici la partie acceptee. Le tableau se lit par CZ 0x0F50 ->
-- ZC 0x0F51. Voir src/map/survivors_ranking.cpp, et le cahier du lot 8 de
-- moonclient (docs/survivors/lot-8-classement.md).
--
-- Un TABLEAU se designe par (`ruleset`, `arena`, `class_id`, `board`, `week`) :
--   `ruleset`  : version des regles du client.
--   `arena`    : arene du catalogue du client.
--   `class_id` : classe du mode, pas le job d'apparence.
--   `board`    : 0 partie classee (graine tiree par le serveur), 1 defi de la
--                semaine (graine de la semaine ISO), 2 Nuit sans fin.
--   `week`     : annee ISO x 100 + semaine de l'heure du jeton en defi, 0 en
--                partie classee.
--
-- L'identite est le compte Moonlight (`user_id`, jamais 0) ; `name` est le nom
-- du personnage, fige a la soumission. Les heures sont des secondes UTC depuis
-- 1970, a l'horloge du serveur de carte.
--
-- LA NUIT SANS FIN (`board` 2, depuis le ruleset 17) est une ligne a elle, jointe a
-- aucune autre : la partie classee gagnee qu'elle prolonge a la sienne. Ses
-- composantes et son journal sont ceux de la partie ENTIERE, et son `score` est son
-- temps, en pas de 20 ms comptes depuis la victoire. Elle ne rapporte pas de points.
--
-- Le serveur ecrit les deux tables d'une seule transaction, et ne lit que
-- `survivors_best`.
--

--
-- Chaque partie acceptee. Rien ne la relit en jeu : elle garde de quoi
-- reprendre un tableau a la main, et de quoi la PROUVER. `journal` est le
-- journal de la partie tel que le client l'a envoye (CZ 0x0F52), NULL pour une
-- version de regles d'avant le journal. La file de verification
-- (tools/survivors_verify_queue.py) le fait rejouer hors du serveur de carte et
-- range son verdict :
--   `verified`    : 0 a verifier, 1 prouvee, 2 refutee, 3 illisible (la ligne
--                   ou l'outil a fait defaut : a reprendre a la main).
--   `verify_note` : ce qui refute, ou ce qui a fait defaut.
--   `verified_at` : secondes UTC du verdict, 0 sans verdict.
--
CREATE TABLE IF NOT EXISTS `survivors_run` (
  `run_id`         bigint(20) unsigned  NOT NULL AUTO_INCREMENT,
  `user_id`        int(11) unsigned     NOT NULL,
  `account_id`     int(11) unsigned     NOT NULL DEFAULT 0,
  `char_id`        int(11) unsigned     NOT NULL DEFAULT 0,
  `name`           varchar(23)          NOT NULL DEFAULT '',
  `ruleset`        smallint(5) unsigned NOT NULL,
  `arena`          smallint(5) unsigned NOT NULL,
  `class_id`       smallint(5) unsigned NOT NULL,
  `board`          tinyint(3) unsigned  NOT NULL,
  `week`           int(11) unsigned     NOT NULL DEFAULT 0,
  `seed`           bigint(20) unsigned  NOT NULL,
  `ticket`         int(11) unsigned     NOT NULL,
  `issued_at`      bigint(20)           NOT NULL,
  `submitted_at`   bigint(20)           NOT NULL,
  `survived_steps` int(11) unsigned     NOT NULL,
  `kill_points`    int(11) unsigned     NOT NULL,
  `kills`          int(11) unsigned     NOT NULL,
  `boss_kills`     smallint(5) unsigned NOT NULL,
  `level`          smallint(5) unsigned NOT NULL,
  `outcome`        tinyint(3) unsigned  NOT NULL,
  `journal_bytes`  int(11) unsigned     NOT NULL DEFAULT 0,
  `score`          bigint(20) unsigned  NOT NULL,
  `verified`       tinyint(1) unsigned  NOT NULL DEFAULT 0,
  `verify_note`    varchar(255)         NOT NULL DEFAULT '',
  `verified_at`    bigint(20)           NOT NULL DEFAULT 0,
  `journal`        mediumblob           NULL,
  PRIMARY KEY (`run_id`),
  KEY `user_id` (`user_id`),
  KEY `board` (`ruleset`, `arena`, `class_id`, `board`, `week`),
  KEY `verify_queue` (`verified`, `run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Une base creee avant la file de verification recoit ses colonnes et son
-- index ici : rejouer ce fichier la met a niveau, sans rien toucher d'autre.
--
ALTER TABLE `survivors_run`
  ADD COLUMN IF NOT EXISTS `verify_note` varchar(255) NOT NULL DEFAULT '' AFTER `verified`,
  ADD COLUMN IF NOT EXISTS `verified_at` bigint(20)   NOT NULL DEFAULT 0  AFTER `verify_note`,
  ADD INDEX IF NOT EXISTS `verify_queue` (`verified`, `run_id`);

--
-- Le meilleur de chaque compte sur chaque tableau : la partie `run_id` de
-- `survivors_run`. Le tableau se lit par
--   ORDER BY `score` DESC, `survived_steps` DESC, `run_id` ASC LIMIT 20
-- et le rang d'un compte est un de plus que les lignes devant lui dans cet
-- ordre. Une partie ne remplace la ligne que si son score est PLUS GRAND.
-- `verified` vaut 1 quand la partie de la ligne est prouvee, 0 sinon. Une
-- partie refutee quitte le tableau : la ligne revient a la meilleure partie non
-- refutee du compte, ou disparait.
--
CREATE TABLE IF NOT EXISTS `survivors_best` (
  `user_id`        int(11) unsigned     NOT NULL,
  `ruleset`        smallint(5) unsigned NOT NULL,
  `arena`          smallint(5) unsigned NOT NULL,
  `class_id`       smallint(5) unsigned NOT NULL,
  `board`          tinyint(3) unsigned  NOT NULL,
  `week`           int(11) unsigned     NOT NULL DEFAULT 0,
  `run_id`         bigint(20) unsigned  NOT NULL,
  `char_id`        int(11) unsigned     NOT NULL DEFAULT 0,
  `name`           varchar(23)          NOT NULL DEFAULT '',
  `score`          bigint(20) unsigned  NOT NULL,
  `survived_steps` int(11) unsigned     NOT NULL,
  `level`          smallint(5) unsigned NOT NULL,
  `verified`       tinyint(1) unsigned  NOT NULL DEFAULT 0,
  PRIMARY KEY (`user_id`, `ruleset`, `arena`, `class_id`, `board`, `week`),
  KEY `ranking` (`ruleset`, `arena`, `class_id`, `board`, `week`, `score`, `survived_steps`, `run_id`),
  KEY `run_id` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- La file de verification retrouve la ligne d'une partie par son `run_id`.
ALTER TABLE `survivors_best`
  ADD INDEX IF NOT EXISTS `run_id` (`run_id`);

--
-- Les points d'event que rapportent les parties prouvees (cahier des
-- recompenses de moonclient, docs/survivors/recompenses.md, section 8). La
-- file de verification CREE les lignes, et elle seule : c'est elle qui fixe les
-- montants et lit le plafond. Le serveur de carte VERSE une ligne au compte de
-- jeu en ligne (src/map/survivors_reward.cpp) et ne touche qu'a `granted_at` et
-- `granted_char_id`.
--   `kind`           : 1 partie classee prouvee, 2 rang au defi de la semaine,
--                      3 participation au defi.
--   `week`           : la semaine payee, annee ISO x 100 + semaine, en UTC,
--                      de l'heure du jeton de la partie.
--   `run_id`         : la partie payee, ou celle qui donne le rang ou la
--                      participation.
--   `ranked_run_id`  : `run_id` pour le genre 1, NULL sinon : une partie ne
--                      paie qu'une fois.
--   `challenge_week` : `week` pour les genres 2 et 3, NULL sinon : un compte
--                      Moonlight ne touche qu'une recompense de defi par semaine.
--   `place`          : le rang au defi, 0 hors rang.
--   `granted_at`     : secondes UTC du versement, 0 tant qu'il est a faire.
--
CREATE TABLE IF NOT EXISTS `survivors_reward` (
  `reward_id`       bigint(20) unsigned  NOT NULL AUTO_INCREMENT,
  `user_id`         int(11) unsigned     NOT NULL,
  `account_id`      int(11) unsigned     NOT NULL,
  `kind`            tinyint(3) unsigned  NOT NULL,
  `week`            int(11) unsigned     NOT NULL,
  `run_id`          bigint(20) unsigned  NOT NULL,
  `ranked_run_id`   bigint(20) unsigned  NULL DEFAULT NULL,
  `challenge_week`  int(11) unsigned     NULL DEFAULT NULL,
  `place`           smallint(5) unsigned NOT NULL DEFAULT 0,
  `points`          int(11) unsigned     NOT NULL,
  `created_at`      bigint(20)           NOT NULL,
  `granted_at`      bigint(20)           NOT NULL DEFAULT 0,
  `granted_char_id` int(11) unsigned     NOT NULL DEFAULT 0,
  PRIMARY KEY (`reward_id`),
  UNIQUE KEY `ranked_run_id` (`ranked_run_id`),
  UNIQUE KEY `challenge_once` (`challenge_week`, `user_id`),
  KEY `to_grant` (`granted_at`, `account_id`),
  KEY `weekly_cap` (`user_id`, `kind`, `week`),
  CONSTRAINT `points_positive` CHECK (`points` > 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Les semaines de defi closes : une semaine close l'est une fois pour toutes,
-- et sa cloture ecrit ses recompenses dans la meme transaction.
--
CREATE TABLE IF NOT EXISTS `survivors_challenge_close` (
  `week`      int(11) unsigned NOT NULL,
  `closed_at` bigint(20)       NOT NULL,
  PRIMARY KEY (`week`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- La presence en arene (lot 13 de moonclient, src/map/survivors_presence.cpp) :
-- une ligne par personnage en partie, ecrite a l'entree et a chaque changement
-- d'etat, effacee a la sortie, a la deconnexion, au changement de carte, et
-- toute la table au demarrage du serveur de carte. Le site la lit pour sa
-- banniere et ses fiches.
--   `state`      : 1 en partie, 2 en pause.
--   `flags`      : 0x01 partie classee, 0x02 defi de la semaine.
--   `entered_at` : secondes UTC de l'entree, a l'horloge du serveur de carte.
--
CREATE TABLE IF NOT EXISTS `survivors_presence` (
  `char_id`        int(11) unsigned     NOT NULL,
  `account_id`     int(11) unsigned     NOT NULL,
  `name`           varchar(23)          NOT NULL DEFAULT '',
  `arena`          smallint(5) unsigned NOT NULL,
  `class_id`       smallint(5) unsigned NOT NULL,
  `flags`          tinyint(3) unsigned  NOT NULL DEFAULT 0,
  `state`          tinyint(3) unsigned  NOT NULL,
  `entered_at`     bigint(20)           NOT NULL,
  PRIMARY KEY (`char_id`),
  KEY `account_id` (`account_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
