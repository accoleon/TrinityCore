-- The gather capacity lane's spike (BotGatherCapacity, `other_spike`) is what ONE creature of the entry alone takes from one
-- member other than the tank within 5 seconds; the projection counts the creatures. `spike_fights`: the fights behind it (a row
-- moves by 1 / (fights + 1) of the difference a fight; under 3 it counts as not measured). `spike_stack`: the part of a spike each
-- further creature of the entry adds to the worst 5 seconds of one member (0.18 over all entries).
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'spike_fights');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_gather_incoming` ADD COLUMN `spike_fights` double NOT NULL DEFAULT 0 AFTER `spike_from_s`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'spike_stack');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_gather_incoming` ADD COLUMN `spike_stack` double NOT NULL DEFAULT 0.18 AFTER `spike_fights`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
-- Every learned row starts again from its seed: one written before this file holds the sum of all creatures of the entry.
DELETE FROM `bot_gather_incoming` WHERE `source` = 'learned';
-- Seeds at +24: per fight the worst five seconds of one creature on one member until the tank's death (0 when none landed), the mean
-- over the fights of two recordings of +24 parties.
UPDATE `bot_gather_incoming` SET `other_spike` = 418000 WHERE `entry` = 241813 AND `key_level` = 24 AND `source` <> 'learned'; -- Thornclaw Gatherer, 262 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 313000 WHERE `entry` = 241814 AND `key_level` = 24 AND `source` <> 'learned'; -- Earthwhisper Tender, 225 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 1071000 WHERE `entry` = 241816 AND `key_level` = 24 AND `source` <> 'learned'; -- Keen-Eyed Striker, 140 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 999000 WHERE `entry` = 245752 AND `key_level` = 24 AND `source` <> 'learned'; -- Keen-Eyed Striker, 22 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 1268000 WHERE `entry` = 245855 AND `key_level` = 24 AND `source` <> 'learned'; -- Spirit of Hunger, 188 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 96000 WHERE `entry` = 241874 AND `key_level` = 24 AND `source` <> 'learned'; -- Frostfang, 14 fights
-- The other seeds with a spike stay as they are. A seed stands for 10 fights.
UPDATE `bot_gather_incoming` SET `spike_fights` = 10 WHERE `source` <> 'learned' AND `other_spike` > 0;
-- The least squares of the worst sum over the creatures standing, the same fights.
UPDATE `bot_gather_incoming` SET `spike_stack` = 0.19 WHERE `entry` = 241813 AND `source` <> 'learned';
UPDATE `bot_gather_incoming` SET `spike_stack` = 0.10 WHERE `entry` = 241814 AND `source` <> 'learned';
UPDATE `bot_gather_incoming` SET `spike_stack` = 0 WHERE `entry` IN (241816, 245752) AND `source` <> 'learned';
UPDATE `bot_gather_incoming` SET `spike_stack` = 0.11 WHERE `entry` = 245855 AND `source` <> 'learned';
