CREATE TABLE IF NOT EXISTS `bot_heal_model` (
  `spec` int unsigned NOT NULL,
  `build_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '*',
  `x_kind` varchar(8) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'ilvl',
  `coef_a` double NOT NULL,
  `coef_b` double NOT NULL,
  `x_min` double NOT NULL,
  `x_max` double NOT NULL,
  `n` int unsigned NOT NULL,
  `pulls` int unsigned NOT NULL,
  `spread` double NOT NULL COMMENT 'residual standard deviation, hps',
  `overheal_share` double NOT NULL,
  `mana_spent_ps` double DEFAULT NULL,
  `mana_per_heal` double DEFAULT NULL,
  `mana_regen_ps` double DEFAULT NULL,
  `mana_start` double DEFAULT NULL,
  `mana_end` double DEFAULT NULL,
  PRIMARY KEY (`spec`,`build_key`,`x_kind`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
