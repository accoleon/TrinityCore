-- The creature a gate's use calls (`BotGateOrders`): the projection of the party's fight asks whether the party lives with it before
-- the use is given. 0: not known, the use is given at the guide's timing.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_dungeon_gate_stage' AND COLUMN_NAME = 'calls_entry');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_dungeon_gate_stage` ADD COLUMN `calls_entry` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''the creature the use calls'' AFTER `wakes`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
UPDATE `bot_dungeon_gate_stage` SET `calls_entry` = 245752 WHERE `map_id` = 2825 AND `boss_entry` = 241812 AND `use_entry` IN (244941, 245750);

-- Keen-Eyed Striker 245752, the one a Berry Bush calls, has the health modifier and the spells of the Keen-Eyed Striker 241816.
INSERT IGNORE INTO `bot_gather_incoming` (`entry`,`key_level`,`source`,`tank_dps`,`other_dps`,`other_spike`,`spike_from_s`,`weight_s`)
SELECT 245752, `key_level`, `source`, `tank_dps`, `other_dps`, `other_spike`, `spike_from_s`, `weight_s` FROM `bot_gather_incoming` AS `like_it` WHERE `entry` = 241816 AND `source` <> 'learned';
