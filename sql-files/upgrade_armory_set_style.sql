--
-- La marque et le verrou des sets de l'armurerie [Stingor] -- base du JEU (map_server_db)
--
-- MARIADB SEULEMENT : `ADD COLUMN IF NOT EXISTS` n'existe pas sous MySQL. La
-- production tourne sous MariaDB.
--
-- docs/armurerie/plan.md (depot moonclient), lot 21 a :
--   `color`  : la marque du set dans la palette du client, 0 : aucune ;
--   `locked` : 1, le set refuse SET_PLACE, SET_CLEAR, SET_RENAME et SET_DELETE.
--
-- Les sets deja la recoivent 0 et 0 : sans marque, deverrouilles. Le
-- map-server REFUSE de demarrer sans ces colonnes.
--
-- Rejouable : IF NOT EXISTS (MariaDB) laisse une colonne deja la.
--

ALTER TABLE `armory_set`
  ADD COLUMN IF NOT EXISTS `color`  tinyint(3) unsigned NOT NULL DEFAULT 0 AFTER `job`,
  ADD COLUMN IF NOT EXISTS `locked` tinyint(3) unsigned NOT NULL DEFAULT 0 AFTER `color`;
