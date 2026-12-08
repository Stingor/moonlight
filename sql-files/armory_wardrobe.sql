--
-- Armurerie : la garde-robe [Stingor] -- base du JEU (map_server_db)
--
-- MARIADB SEULEMENT : `ADD COLUMN IF NOT EXISTS` n'existe pas sous MySQL. La
-- production tourne sous MariaDB.
--
-- docs/armurerie/plan.md (depot moonclient), lot 27 :
--
-- `armory_look_worn` : les looks qu'un PERSONNAGE porte, une ligne par place.
--   `place`  : 0 coiffe basse, 2 cape, 8 coiffe haute, 9 coiffe du milieu ;
--   `nameid` : le costume qui represente le look (src/map/armory.hpp).
--   Le map-server la relit au chargement du personnage. Une ligne dont le look
--   a quitte l'album reste, sans se montrer.
--
-- `armory_look.bound_unique_id` : l'exemplaire que le deblocage a lie au
--   compte pour ouvrir le look ; 0 pour une ligne d'avant le deblocage (D36),
--   ou posee par une operation sur la base.
--
-- A deployer APRES armory.sql et armory_look.sql. Sans la table, sans la
-- colonne ou sans le droit d'y ecrire, le map-server le dit au demarrage et
-- tient la garde-robe fermee, deblocage compris : la collection et
-- l'armurerie servent comme avant.
--
-- Droits du compte du map-server que les sondes du demarrage exigent, en plus
-- de ceux de l'armurerie et de la collection :
--   `armory_look_worn` : SELECT, INSERT, UPDATE (ON DUPLICATE KEY), DELETE ;
--   `armory_look`      : SELECT, INSERT ;
--   `armory_piece`     : UPDATE, et SELECT (deja exige par l'armurerie).
--
-- Rejouable : IF NOT EXISTS (MariaDB) laisse une table ou une colonne deja la.
--

CREATE TABLE IF NOT EXISTS `armory_look_worn` (
  `char_id` int(11) unsigned    NOT NULL,
  `place`   tinyint(3) unsigned NOT NULL,
  `nameid`  int(10) unsigned    NOT NULL,
  PRIMARY KEY (`char_id`,`place`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

ALTER TABLE `armory_look`
  ADD COLUMN IF NOT EXISTS `bound_unique_id` bigint(20) unsigned NOT NULL DEFAULT 0 AFTER `char_id`;
