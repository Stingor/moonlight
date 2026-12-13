-- [Stingor] Releve du DPS des joueurs, pour comparer les classes entre elles.
-- A jouer dans la base des LOGS (log_db_db de inter_athena.conf), celle de
-- picklog et de zenylog. Le map-server y ecrit quand log_dps est active dans
-- conf/log_athena.conf (ou son import) et que sql_logs l'est aussi.
--
-- UNE LIGNE PAR COMBAT, pas par coup. Un combat s'ouvre au premier coup qu'un
-- personnage porte a un monstre et se ferme apres 5 s sans en porter, ou quand
-- le personnage change de carte ou de classe. Les coups de ses compagnons
-- (homoncule, mercenaire, elementaire, invocations) lui sont credites.
--
-- Le DPS d'une ligne : `damage` * 1000 / `duration_ms`. La duree va du premier
-- au DERNIER coup : un combat d'un seul coup a une duree nulle, et se filtre.
--
-- Deux montants de degats :
--   `damage`     ce que le coup annoncait, surplus compris : la PUISSANCE ;
--   `hp_removed` les PV vraiment otes, plafonnes aux PV restants de la cible :
--                ce qu'un monstre qui meurt en un coup laisse vraiment.
--
-- Exemple : DPS median et 90e centile par classe, combats de plus de 10 s.
--   SELECT class, COUNT(*) AS n,
--          ROUND(AVG(damage * 1000 / duration_ms)) AS dps_moyen
--   FROM dpslog WHERE duration_ms >= 10000 GROUP BY class ORDER BY dps_moyen DESC;

CREATE TABLE IF NOT EXISTS `dpslog` (
  `id`               bigint(20) unsigned   NOT NULL AUTO_INCREMENT,
  `start_time`       datetime              NOT NULL,
  `duration_ms`      int(10) unsigned      NOT NULL DEFAULT 0,
  `char_id`          int(10) unsigned      NOT NULL DEFAULT 0,
  `account_id`       int(10) unsigned      NOT NULL DEFAULT 0,
  `class`            smallint(5) unsigned  NOT NULL DEFAULT 0,
  `base_level`       smallint(5) unsigned  NOT NULL DEFAULT 0,
  `job_level`        smallint(5) unsigned  NOT NULL DEFAULT 0,
  `map`              varchar(16)           NOT NULL DEFAULT '',
  -- Le personnage etait en groupe a l'ouverture du combat.
  `party`            tinyint(1) unsigned   NOT NULL DEFAULT 0,
  `damage`           bigint(20) unsigned   NOT NULL DEFAULT 0,
  `hp_removed`       bigint(20) unsigned   NOT NULL DEFAULT 0,
  -- La part de `damage` portee par ses compagnons.
  `companion_damage` bigint(20) unsigned   NOT NULL DEFAULT 0,
  `hits`             int(10) unsigned      NOT NULL DEFAULT 0,
  -- Les monstres distincts touches : plus d'un, c'est de la zone.
  `targets`          int(10) unsigned      NOT NULL DEFAULT 0,
  -- Le monstre a qui le combat a ote le plus de PV, et si un MVP a ete touche.
  `main_mob_id`      int(10) unsigned      NOT NULL DEFAULT 0,
  `mvp`              tinyint(1) unsigned   NOT NULL DEFAULT 0,
  -- La competence qui a porte le plus de degats ; 0 pour l'attaque normale.
  `top_skill_id`     smallint(5) unsigned  NOT NULL DEFAULT 0,
  `top_skill_damage` bigint(20) unsigned   NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `k_start_time` (`start_time`),
  KEY `k_class` (`class`, `base_level`),
  KEY `k_char` (`char_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
