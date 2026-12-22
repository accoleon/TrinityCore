-- What of a gather's projected damage depends on who fights it, keyed by specialization and key level: BotGatherCapacity starts a party's
-- model from the rows of its own tank and healer, and a fight writes back only those.
CREATE TABLE IF NOT EXISTS `bot_gather_tank` (
  `spec` INT UNSIGNED NOT NULL COMMENT 'ChrSpecialization',
  `key_level` INT UNSIGNED NOT NULL,
  `source` VARCHAR(64) NOT NULL COMMENT 'measured: recorded gathers; spells: read from the class abilities; learned: written back by the server',
  `raw_share` FLOAT NOT NULL COMMENT 'damage after armor and avoidance, before absorbs, over bot_gather_incoming.tank_dps',
  `reach` FLOAT NOT NULL COMMENT 'health lost over bot_gather_incoming.tank_dps',
  `heal_taken` FLOAT NOT NULL COMMENT 'own healing over bot_gather_incoming.tank_dps',
  `heal_dealt` FLOAT NOT NULL COMMENT 'own healing over the damage of the party',
  `heal_health` FLOAT NOT NULL COMMENT 'own healing a second over the maximum health',
  `spread` FLOAT NOT NULL COMMENT 'deviation over 5 s of the loss by one creature less the healing, over its mean',
  `weight_s` FLOAT NOT NULL COMMENT 'seconds of fighting behind the row',
  PRIMARY KEY (`spec`, `key_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
CREATE TABLE IF NOT EXISTS `bot_gather_healer` (
  `spec` INT UNSIGNED NOT NULL COMMENT 'ChrSpecialization',
  `key_level` INT UNSIGNED NOT NULL,
  `source` VARCHAR(64) NOT NULL,
  `heal_health` FLOAT NOT NULL COMMENT 'most healing a second over 20 s, over the maximum health of the healer',
  `others_reach` FLOAT NOT NULL COMMENT 'health the members beside the tank lose over bot_gather_incoming.other_dps',
  `others_spread` FLOAT NOT NULL COMMENT 'bot_gather_tank.spread of a member beside the tank',
  `weight_s` FLOAT NOT NULL,
  PRIMARY KEY (`spec`, `key_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
-- Blood and Brewmaster from recorded gathers. The others from their abilities, light so that the first fights move them: raw_share is that of
-- a tank in armor without deferral; Ignore Pain 190456 takes half of a hit; Frenzied Regeneration 22842 gives 8 percent of the health a
-- second for 3 s every 36 s; the rest heals nothing until it is measured. Spread of a tank without deferral.
INSERT IGNORE INTO `bot_gather_tank` (`spec`, `key_level`, `source`, `raw_share`, `reach`, `heal_taken`, `heal_dealt`, `heal_health`, `spread`, `weight_s`) VALUES
(250, 24, 'measured', 0.66, 0.30, 0.31, 0.052, 0, 0.90, 467),
(268, 24, 'measured', 1.60, 0.33, 0.30, 0.041, 0, 0.58, 3600),
(66, 24, 'spells', 0.66, 0.66, 0, 0, 0, 0.90, 60),
(73, 24, 'spells', 0.66, 0.33, 0, 0, 0, 0.90, 60),
(104, 24, 'spells', 0.66, 0.66, 0, 0, 0.0067, 0.90, 60),
(581, 24, 'spells', 0.66, 0.66, 0, 0, 0, 0.90, 60);
INSERT IGNORE INTO `bot_gather_healer` (`spec`, `key_level`, `source`, `heal_health`, `others_reach`, `others_spread`, `weight_s`) VALUES
(65, 24, 'measured', 0.25, 0.64, 1.59, 467),
(264, 24, 'measured', 0.27, 0.70, 1.00, 3600);
-- A learned tank rate held the share of the tank that learned it: the entry rows are learned again from the seeds.
DELETE FROM `bot_gather_incoming` WHERE `source` = 'learned' AND `updated_at` < '2026-12-25';
