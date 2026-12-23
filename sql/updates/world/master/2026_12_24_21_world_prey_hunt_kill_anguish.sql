-- An enemy killed in the zone of an active hunt can leave a Minor Coalescing Anguish (257203); the creature it calls gives
-- the hunt's progress. The chance is percent per kill, an estimate; 0 leaves the zone's kills without one.
SET @add := (SELECT IF(COUNT(*) = 0,
  'ALTER TABLE `prey_hunt_zone` ADD COLUMN `KillAnguishChance` float NOT NULL DEFAULT 0 COMMENT ''percent per kill'' AFTER `AreaID`', 'DO 0')
  FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'prey_hunt_zone' AND COLUMN_NAME = 'KillAnguishChance');
PREPARE stmt FROM @add;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
UPDATE `prey_hunt_zone` SET `KillAnguishChance` = 15 WHERE `Zone` = 5;
