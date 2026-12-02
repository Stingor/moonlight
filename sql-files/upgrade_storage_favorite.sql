--
-- Favoris du coffre de compte, par pile [Stingor] -- base du JEU (char_server_db)
--
-- docs/plan-storage-etendu.md, lot 5 (favoris F1) : chaque pile du coffre
-- principal porte un drapeau favori, comme celles du sac (`inventory`.`favorite`).
-- Le char-server le lit et l'ecrit, et refuse de demarrer sans la colonne.
--
-- Rejouable : IF NOT EXISTS (MariaDB) laisse une colonne deja la.
--

ALTER TABLE `storage` ADD COLUMN IF NOT EXISTS `favorite` tinyint(3) unsigned NOT NULL DEFAULT 0;
