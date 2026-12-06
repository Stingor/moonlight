--
-- Le plafond des costumes de l'armurerie [Stingor] -- base du JEU (map_server_db)
--
-- MARIADB SEULEMENT : `ADD COLUMN IF NOT EXISTS` et `ADD KEY IF NOT EXISTS`
-- n'existent pas sous MySQL. La production tourne sous MariaDB.
--
-- docs/armurerie/plan.md (depot moonclient), lot 14 a, decision D32 : une ligne
-- de `armory_piece` compte sous `armory_max_costumes` si son objet se porte a
-- un emplacement de costume, sous `armory_max_pieces` sinon. La colonne
-- `costume` porte cette famille ; l'index `family` sert les deux comptes.
--
-- Les lignes deja la recoivent 0 ; le map-server les classe d'apres sa base
-- d'objets a son demarrage suivant, et REFUSE de demarrer sans la colonne.
--
-- Rejouable : IF NOT EXISTS (MariaDB) laisse une colonne ou un index deja la.
--

ALTER TABLE `armory_piece`
  ADD COLUMN IF NOT EXISTS `costume` tinyint(3) unsigned NOT NULL DEFAULT 0 AFTER `nameid`,
  ADD KEY IF NOT EXISTS `family` (`user_id`,`costume`);
