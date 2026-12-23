-- bot_hazard_spell_area.launch_ms: how long after the end of a cast_spots cast its missile is launched. The areas strike this much
-- plus the missile's own delay after the cast.
SET @add := (SELECT IF(COUNT(*) = 0, 'ALTER TABLE `bot_hazard_spell_area` ADD COLUMN `launch_ms` smallint unsigned NOT NULL DEFAULT 0 AFTER `by_centre`', 'SELECT 1')
    FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_spell_area' AND COLUMN_NAME = 'launch_ms');
PREPARE stmt FROM @add;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- Poison Spear Volley 1246986 (Grizzled Warbringer): in the logs of 30 retail keys the spears (1247030) strike 0.99-1.06 s after the
-- cast ends, 0.5 s of it the delay of the missile 1247028.
UPDATE `bot_hazard_spell_area` SET `launch_ms` = 500 WHERE `trigger_spell_id` = 1246986 AND `trigger_kind` = 'cast_spots';
