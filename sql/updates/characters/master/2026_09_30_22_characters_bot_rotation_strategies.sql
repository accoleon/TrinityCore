CREATE TABLE IF NOT EXISTS `bot_rotation_strategies` (
  `name`                  varchar(32)      NOT NULL,
  `spec_id`               int unsigned     NOT NULL DEFAULT 0,
  `comment`               varchar(255)     NOT NULL,
  `threat_ceiling`        float            DEFAULT NULL,
  `threat_ceiling_aoe`    float            DEFAULT NULL,
  `hold_tank_swing`       tinyint unsigned NOT NULL DEFAULT 0,
  `wait_for_attack_ms`    int              DEFAULT NULL,
  `out_of_melee_rotation` tinyint unsigned NOT NULL DEFAULT 0,
  `posture`               varchar(8)       DEFAULT NULL,
  `rotation`              mediumtext       NOT NULL,
  PRIMARY KEY (`name`, `spec_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

SET @bot_rotation_rename := IF(
  (SELECT COUNT(*) FROM information_schema.columns
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_rotation_strategies' AND COLUMN_NAME = 'out_of_melee_ladder') > 0,
  'ALTER TABLE `bot_rotation_strategies` RENAME COLUMN `out_of_melee_ladder` TO `out_of_melee_rotation`',
  'DO 0');
PREPARE bot_rotation_rename_stmt FROM @bot_rotation_rename;
EXECUTE bot_rotation_rename_stmt;
DEALLOCATE PREPARE bot_rotation_rename_stmt;

SET @bot_rotation_rename := IF(
  (SELECT COUNT(*) FROM information_schema.columns
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_rotation_strategies' AND COLUMN_NAME = 'ladder') > 0,
  'ALTER TABLE `bot_rotation_strategies` RENAME COLUMN `ladder` TO `rotation`',
  'DO 0');
PREPARE bot_rotation_rename_stmt FROM @bot_rotation_rename;
EXECUTE bot_rotation_rename_stmt;
DEALLOCATE PREPARE bot_rotation_rename_stmt;

-- A table created before the `posture` column existed (its own ALTER migration is folded into the CREATE above)
-- gets it here, after `out_of_melee_rotation`.
SET @bot_rotation_posture := IF(
  (SELECT COUNT(*) FROM information_schema.columns
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_rotation_strategies' AND COLUMN_NAME = 'posture') = 0,
  'ALTER TABLE `bot_rotation_strategies` ADD COLUMN `posture` varchar(8) DEFAULT NULL AFTER `out_of_melee_rotation`',
  'DO 0');
PREPARE bot_rotation_posture_stmt FROM @bot_rotation_posture;
EXECUTE bot_rotation_posture_stmt;
DEALLOCATE PREPARE bot_rotation_posture_stmt;
