--
-- Les documents que moonclient garde pour le joueur [Stingor]
--
-- Le carnet du mode survivors et les reglages du client : une copie par compte
-- Moonlight, que le client reprend apres une reinstallation ou sur une autre
-- machine (CZ 0x0F8F et 0x0F91, ZC 0x0F90 et 0x0F92). Voir
-- src/map/account_save.cpp, et le cahier du lot 26 de moonclient
-- (docs/survivors/lot-26-carnet-serveur.md) et son ADR 0175.
--
-- Elles remplacent `survivors_save` et `survivors_save_history`, qui n'ont servi
-- aucun client publie : apres avoir compte leurs lignes, les retirer A LA MAIN.
--
-- !! UN DOCUMENT NE PROUVE RIEN : c'est le client qui l'ecrit, et un joueur peut
-- le falsifier. Le serveur ne lit jamais `data`. Aucun objet, point, succes,
-- titre ni rang ne doit se decider d'apres cette table, ici ou sur le site.
--
--   `document`   : 0 le carnet survivors, 1 les reglages (e_account_save_document,
--                  src/map/account_save_rules.hpp).
--   `revision`   : avance de 1 a chaque ecriture ; le client doit partir de
--                  celle en place, sinon son envoi est refuse.
--   `format`     : version du contenu, dite par le client.
--   `updated_at` : secondes UTC de l'ecriture, a l'horloge du serveur.
--   `sha256`     : somme de `data`, en hexadecimal minuscule.
--
CREATE TABLE IF NOT EXISTS `account_save` (
  `user_id`    int(11) unsigned     NOT NULL,
  `document`   tinyint(3) unsigned  NOT NULL,
  `revision`   int(11) unsigned     NOT NULL,
  `format`     smallint(5) unsigned NOT NULL,
  `updated_at` bigint(20)           NOT NULL,
  `sha256`     char(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `data`       mediumblob           NOT NULL,
  PRIMARY KEY (`user_id`, `document`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- La premiere version remplacee de chaque jour (`day` : jours UTC depuis 1970),
-- gardee quatorze jours.
--
-- RENDRE UNE ANCIENNE VERSION a un joueur, a la main. La revision doit AVANCER :
-- son client voit alors un carnet moins avance que le sien, et demande lequel
-- garder. Le joueur doit repondre « Garder celui du serveur » : l'autre choix
-- renverrait son carnet et annulerait la restauration.
--   UPDATE `account_save` s JOIN `account_save_history` h
--     ON h.`user_id` = s.`user_id` AND h.`document` = s.`document`
--     SET s.`revision` = s.`revision` + 1, s.`format` = h.`format`,
--         s.`updated_at` = UNIX_TIMESTAMP(), s.`sha256` = h.`sha256`, s.`data` = h.`data`
--     WHERE h.`user_id` = <compte Moonlight> AND h.`document` = <document>
--       AND h.`day` = <jour>;
--
CREATE TABLE IF NOT EXISTS `account_save_history` (
  `user_id`    int(11) unsigned     NOT NULL,
  `document`   tinyint(3) unsigned  NOT NULL,
  `day`        int(11) unsigned     NOT NULL,
  `revision`   int(11) unsigned     NOT NULL,
  `format`     smallint(5) unsigned NOT NULL,
  `updated_at` bigint(20)           NOT NULL,
  `sha256`     char(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `data`       mediumblob           NOT NULL,
  PRIMARY KEY (`user_id`, `document`, `day`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
