--
-- Armurerie : la collection de looks [Stingor]
--
-- Un LOOK est une apparence de costume : une coiffe ou une cape, et son sprite.
-- Il s'ouvre la premiere fois qu'un de ses costumes est RANGE dans l'armurerie
-- (src/map/armory.hpp), et reste acquis au COMPTE MOONLIGHT (login.user_id) :
-- la piece peut repartir, le look reste.
--
-- La table est a la maille de l'OBJET, pas du look : une ligne par costume
-- range une fois. Le map-server regroupe au demarrage les costumes qui
-- partagent un sprite, et tient un look pour acquis des qu'un de ses costumes a
-- sa ligne. Regrouper ici figerait dans la base un choix que la base d'objets
-- peut changer.
--
-- L'EXISTENCE DE LA LIGNE EST LE LOOK ACQUIS. Elle ne se supprime jamais, et un
-- costume sorti de la base d'objets garde la sienne : il n'est simplement plus
-- ni montre ni compte.
--
-- `account_id` et `char_id` disent qui l'a ouverte ; 0 pour une ligne posee par
-- le rattrapage du staff (`@armoryadmin looks`).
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
  PRIMARY KEY (`user_id`,`nameid`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
