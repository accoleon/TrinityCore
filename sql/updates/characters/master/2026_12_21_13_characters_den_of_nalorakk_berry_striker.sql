-- The creature that stands at, or comes to, a gate's spawn by itself (`BotGateOrders`): a member puts it under a long crowd control
-- (`BotHoldOrders`) before the use, and with nobody to do that the projection of the party's fight is asked with it. 0: none.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_dungeon_gate_stage' AND COLUMN_NAME = 'guard_entry');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_dungeon_gate_stage` ADD COLUMN `guard_entry` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''the creature held under a crowd control before the use'' AFTER `calls_entry`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- Den of Nalorakk: no bush calls a creature. The Keen-Eyed Striker 245752 comes to Berry Bush 244941 by itself; Berry Bush 245750 has none.
UPDATE `bot_dungeon_gate_stage` SET `calls_entry` = 0, `guard_entry` = 245752, `comment` = 'Berry Bush: a Keen-Eyed Striker comes for the berries by itself'
    WHERE `map_id` = 2825 AND `boss_entry` = 241812 AND `use_type` = 'creature' AND `use_entry` = 244941;
UPDATE `bot_dungeon_gate_stage` SET `calls_entry` = 0, `guard_entry` = 0, `wakes` = 0, `comment` = 'Berry Bush'
    WHERE `map_id` = 2825 AND `boss_entry` = 241812 AND `use_type` = 'creature' AND `use_entry` = 245750;
