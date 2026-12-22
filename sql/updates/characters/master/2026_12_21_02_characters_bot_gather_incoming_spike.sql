-- The gather capacity lane's spike per creature entry and key level (BotGatherCapacity): the most health one member other than
-- the tank loses to the entry within 5 seconds, the mean over the fights with it. 0: not measured (the lane counts 10 seconds
-- of `other_dps`). Seeds at +24: the mean over the fights of the archived +24 parties, the worst member of each fight.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'other_spike');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_gather_incoming` ADD COLUMN `other_spike` double NOT NULL DEFAULT 0 AFTER `other_dps`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
UPDATE `bot_gather_incoming` SET `other_spike` = 1337000 WHERE `entry` = 245855 AND `key_level` = 24 AND `other_spike` = 0; -- Spirit of Hunger, 215 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 996000 WHERE `entry` = 241816 AND `key_level` = 24 AND `other_spike` = 0; -- Keen-Eyed Striker, 136 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 618000 WHERE `entry` = 241814 AND `key_level` = 24 AND `other_spike` = 0; -- Earthwhisper Tender, 177 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 517000 WHERE `entry` = 241813 AND `key_level` = 24 AND `other_spike` = 0; -- Thornclaw Gatherer, 468 fights
