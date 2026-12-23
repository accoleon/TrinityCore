CREATE TABLE IF NOT EXISTS `spell_well_fed` (
  `EatSpell` int unsigned NOT NULL COMMENT 'the dish''s eating aura (triggers 1219179)',
  `Stat` varchar(16) NOT NULL COMMENT 'crit, haste, mastery, versatility, primary, stamina',
  `BuffSpell` int unsigned NOT NULL COMMENT 'the Well Fed aura (effect 8 rating, 9 stamina, 10 primary stat)',
  `SourceEffect` tinyint unsigned NOT NULL COMMENT 'the 1219179 effect index whose value is scaled',
  `Coefficient` float NOT NULL,
  `Choice` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1: one of the rows, the eater''s highest secondary stat',
  PRIMARY KEY (`EatSpell`,`Stat`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
