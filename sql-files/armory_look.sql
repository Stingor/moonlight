--
-- Armurerie : la collection de looks [Stingor]
--
-- Un LOOK est une apparence de costume : une coiffe ou une cape, et son sprite.
-- Un look acquis le reste au COMPTE MOONLIGHT (login.user_id). Ranger un
-- costume dans l'armurerie n'en ouvre aucun (src/map/armory.hpp) : les lignes
-- qui existent restent acquises.
--
-- La table est a la maille de l'OBJET, pas du look : une ligne par costume
-- acquis. Le map-server regroupe au demarrage les costumes qui
-- partagent un sprite, et tient un look pour acquis des qu'un de ses costumes a
-- sa ligne. Regrouper ici figerait dans la base un choix que la base d'objets
-- peut changer.
--
-- L'EXISTENCE DE LA LIGNE EST LE LOOK ACQUIS. Elle ne se supprime jamais, et un
-- costume sorti de la base d'objets garde la sienne : il n'est simplement plus
-- ni montre ni compte.
--
-- `account_id` et `char_id` disent qui l'a acquise ; 0 pour une ligne sans
-- auteur connu.
--
-- `bound_unique_id` : l'exemplaire que le deblocage (LOOK_UNLOCK) a lie au
-- compte pour ouvrir le look ; 0 pour une ligne d'avant le deblocage, ou posee
-- par une operation sur la base. Une base qui porte deja la table sans elle la
-- recoit par sql-files/armory_wardrobe.sql, qui cree aussi la garde-robe.
--
-- A deployer APRES armory.sql et AVANT de lancer un map-server qui porte la
-- collection. Sans elle, le map-server le dit au demarrage et tient la
-- collection fermee : l'armurerie sert comme avant.
--
CREATE TABLE IF NOT EXISTS `armory_look` (
  `user_id`     int(11) unsigned NOT NULL,
  `nameid`      int(10) unsigned NOT NULL,
  `unlocked_at` datetime         NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `account_id`  int(11) unsigned NOT NULL DEFAULT 0,
  `char_id`     int(11) unsigned NOT NULL DEFAULT 0,
  `bound_unique_id` bigint(20) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`user_id`,`nameid`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
