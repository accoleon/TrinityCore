CREATE TABLE IF NOT EXISTS `bot_gather_healer` (
  `spec` int unsigned NOT NULL COMMENT 'ChrSpecialization',
  `key_level` int unsigned NOT NULL,
  `source` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `heal_health` float NOT NULL COMMENT 'most healing a second over 20 s, over the maximum health of the healer',
  `others_reach` float NOT NULL COMMENT 'health the members beside the tank lose over bot_gather_incoming.other_dps',
  `others_spread` float NOT NULL COMMENT 'bot_gather_tank.spread of a member beside the tank',
  `weight_s` float NOT NULL,
  PRIMARY KEY (`spec`,`key_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
