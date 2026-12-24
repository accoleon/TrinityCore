CREATE TABLE IF NOT EXISTS `bot_hazard_creature_charge` (
  `entry` int unsigned NOT NULL,
  `target_entry` int unsigned NOT NULL,
  `summoner_aura_id` int unsigned NOT NULL DEFAULT '0',
  `intercept_range` float NOT NULL,
  `target_reach` float NOT NULL,
  `prepare_power_pct` tinyint unsigned NOT NULL DEFAULT '0',
  `hit_spell_id` int unsigned NOT NULL DEFAULT '0' COMMENT 'the hit on the player it stops on (0: not known)',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_creature_charge' AND COLUMN_NAME = 'hit_spell_id') = 0,
  'ALTER TABLE `bot_hazard_creature_charge` ADD COLUMN `hit_spell_id` int unsigned NOT NULL DEFAULT ''0'' COMMENT ''the hit on the player it stops on (0: not known)'' AFTER `prepare_power_pct`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
