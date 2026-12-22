-- The gather capacity lane's first spike per creature entry and key level (BotGatherCapacity): the seconds a creature fights
-- before the spike of `other_spike` can land. 0: from its first second. The server lowers it to what it sees.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'spike_from_s');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_gather_incoming` ADD COLUMN `spike_from_s` double NOT NULL DEFAULT 0 AFTER `other_spike`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
UPDATE `bot_gather_incoming` SET `spike_from_s` = 9.8 WHERE `entry` = 245855 AND `spike_from_s` = 0; -- Spirit of Hunger: Feast of Misery, 311 fights, the earliest tenth
