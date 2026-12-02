--
-- Partitions du coffre de compte [Stingor] -- base du JEU (char_server_db)
--
-- docs/plan-storage-etendu.md, lot 5 bis : chaque case du coffre porte une
-- partition (0 = non classe, 1 a MAX_STORAGE_PARTITION). Le char-server la lit
-- et l'ecrit, et refuse de demarrer sans elle.
--
-- La fusion du lot 8 (tools/storage_merge.py) ajoute deja cette colonne, et
-- y range l'ancien numero des coffres alternatifs. Ce script ne sert qu'a une
-- base ou la fusion n'a pas tourne (base neuve, base de developpement).
--
-- Rejouable : IF NOT EXISTS (MariaDB) laisse une colonne deja la.
--
-- La table `storage_partition` (upgrade_storage_partition_defs.sql) est lue par
-- le map-server dans map_server_db : les deux bases doivent etre la meme.
--

ALTER TABLE `storage` ADD COLUMN IF NOT EXISTS `partition_id` tinyint(3) unsigned NOT NULL DEFAULT 0;
