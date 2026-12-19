--
-- Fiche de compte du staff [Stingor]
--
-- Le nom et l'e-mail de chaque membre du forum (phpbb_users), recopies par le
-- site a chaque connexion au jeu (GameLogin::rememberMember). Le map-server les
-- lit pour la fiche de compte de la fenetre du staff de moonclient
-- (CZ 0x0F8C -> ZC 0x0F8D) : il ne connait pas la base du forum.
--
-- `user_id`    : le compte Moonlight, celui de login.user_id
-- `username`   : le nom du membre, tel que le forum l'affiche
-- `email`      : son e-mail ; seul le niveau de groupe 99 le recoit en jeu
-- `updated_at` : la derniere recopie
--
-- utf8mb4 : un nom du forum peut sortir de latin1. Le map-server le relit dans
-- le jeu de caracteres de sa connexion, comme les autres noms.
--

CREATE TABLE IF NOT EXISTS `moonlight_account` (
  `user_id`    int(11) unsigned NOT NULL,
  `username`   varchar(255)     NOT NULL DEFAULT '',
  `email`      varchar(100)     NOT NULL DEFAULT '',
  `updated_at` datetime         DEFAULT NULL,
  PRIMARY KEY (`user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
