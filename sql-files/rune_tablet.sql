--
-- Tablettes de runes [Stingor]
--
-- La progression du systeme des runes (src/map/rune_tablet.cpp), au COMPTE
-- MOONLIGHT (login.user_id), comme l'album de cartes : payee une fois, elle
-- profite a tous les personnages et a tous les comptes de jeu de la personne.
--
-- La tablette ACTIVE n'est pas ici : elle est au personnage, dans sa variable
-- permanente RUNE_TABLET_SET (table char_reg_num).
--
-- Ecrites par le map-server, une requete conditionnelle par operation. Ne jamais
-- supprimer une ligne : ce serait reprendre au joueur ce qu'il a paye.
--
-- A jouer AVANT de demarrer un map-server qui porte les tablettes.
--

-- Une ligne = une rune activee.
CREATE TABLE IF NOT EXISTS `rune_tablet_rune` (
  `user_id`      int(11) unsigned NOT NULL,
  `rune_id`      int(10) unsigned NOT NULL,
  `activated_at` datetime         NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`user_id`, `rune_id`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Une ligne = un ensemble active.
-- `level`   : son raffinage, 0 a 10.
-- `pity`    : la chance ajoutee par les echecs a ce niveau, 100000 = 100 %.
-- `rewards` : un bit par recompense deja remise (bit = `Slot` de rune_set_db.yml).
CREATE TABLE IF NOT EXISTS `rune_tablet_set` (
  `user_id`      int(11) unsigned    NOT NULL,
  `set_id`       int(10) unsigned    NOT NULL,
  `level`        tinyint(3) unsigned NOT NULL DEFAULT 0,
  `pity`         int(10) unsigned    NOT NULL DEFAULT 0,
  `rewards`      int(10) unsigned    NOT NULL DEFAULT 0,
  `activated_at` datetime            NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`user_id`, `set_id`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
