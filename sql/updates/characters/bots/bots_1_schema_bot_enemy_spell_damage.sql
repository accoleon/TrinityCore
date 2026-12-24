CREATE TABLE IF NOT EXISTS `bot_enemy_spell_damage` (
  `entry` int unsigned NOT NULL,
  `spell_id` int unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL,
  `avg_damage` double NOT NULL DEFAULT '0',
  `hits` int unsigned NOT NULL DEFAULT '0',
  `avg_cast_damage` double NOT NULL DEFAULT '0',
  `avg_cast_hits` double NOT NULL DEFAULT '0',
  `avg_cast_ms` double NOT NULL DEFAULT '0',
  `casts` int unsigned NOT NULL DEFAULT '0',
  `avg_scaled` double NOT NULL DEFAULT '0',
  `avg_cast_scaled` double NOT NULL DEFAULT '0',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`entry`,`spell_id`,`difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'avg_scaled') = 0,
  'ALTER TABLE `bot_enemy_spell_damage` ADD COLUMN `avg_scaled` double NOT NULL DEFAULT ''0'' AFTER `casts`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'avg_cast_scaled') = 0,
  'ALTER TABLE `bot_enemy_spell_damage` ADD COLUMN `avg_cast_scaled` double NOT NULL DEFAULT ''0'' AFTER `avg_scaled`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
