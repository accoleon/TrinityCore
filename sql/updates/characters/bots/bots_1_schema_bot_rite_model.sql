CREATE TABLE IF NOT EXISTS `bot_rite_model` (
  `spell` int unsigned NOT NULL,
  `per_stack_dps` double NOT NULL COMMENT 'raid damage per second added by one Rite stack',
  `burst` double NOT NULL COMMENT 'raid burst damage of one Rite',
  `dot_s` double NOT NULL,
  `players` double NOT NULL,
  `pulls` int unsigned NOT NULL,
  PRIMARY KEY (`spell`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
