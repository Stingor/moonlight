--
-- Definitions des partitions du coffre de compte [Stingor] -- base du JEU (char_server_db)
--
-- docs/plan-storage-etendu.md, lot 5 ter (le gestionnaire de partitions) : le
-- joueur cree, supprime, redimensionne et ordonne ses partitions. Le map-server
-- lit cette table a la connexion et l'ecrit a chaque operation. Les marques des
-- cases restent dans `storage`.`partition_id` (lot 5 bis).
--
-- `size` est un quota de cases applique par le serveur ; la partition 0 (le
-- raw) n'a pas de ligne : sa capacite est Max moins la somme des tailles.
--
-- Rejouable.
--

CREATE TABLE IF NOT EXISTS `storage_partition` (
  `account_id` int(11) unsigned NOT NULL,
  `partition_id` tinyint(3) unsigned NOT NULL,
  `name` varchar(24) NOT NULL DEFAULT '',
  `icon_item_id` int(10) unsigned NOT NULL DEFAULT 0,
  `size` smallint(5) unsigned NOT NULL DEFAULT 0,
  `sort_order` tinyint(3) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`account_id`, `partition_id`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
