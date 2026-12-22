-- The gather capacity lane's drop (BotGatherCapacity, `other_drop`): how far ONE creature of the entry brings one member other than
-- the tank below the health it had before the creature's hit, within 5 seconds, shields and every healing received counted: the
-- health a member must have for it. -1: not measured (the lane takes 0.8 of `other_spike`). `other_spike` stays what the hits take
-- without healing: it decides whom the party strikes first. `spike_stack` is the part of a drop each further creature adds.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'other_drop');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_gather_incoming` ADD COLUMN `other_drop` double NOT NULL DEFAULT -1 AFTER `spike_stack`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
-- Seeds at +24: per fight the worst drop until the first death (0 when none landed), weighed as the server learns it: a fight worse
-- than the value counts four times. The recordings of +24 parties and those of +20 parties scaled by the key level.
UPDATE `bot_gather_incoming` SET `other_drop` = 924000 WHERE `entry` = 245855 AND `key_level` = 24 AND `source` <> 'learned'; -- Spirit of Hunger, 336 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 488000 WHERE `entry` = 241813 AND `key_level` = 24 AND `source` <> 'learned'; -- Thornclaw Gatherer, 779 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 484000 WHERE `entry` = 241814 AND `key_level` = 24 AND `source` <> 'learned'; -- Earthwhisper Tender, 524 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 518000 WHERE `entry` IN (241816, 245752) AND `key_level` = 24 AND `source` <> 'learned'; -- Keen-Eyed Striker, 237 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 210000 WHERE `entry` = 241808 AND `key_level` = 24 AND `source` <> 'learned'; -- Territorial Matriarch, 391 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 156000 WHERE `entry` = 241809 AND `key_level` = 24 AND `source` <> 'learned'; -- Curious Yearling, 439 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 22000 WHERE `entry` = 245567 AND `key_level` = 24 AND `source` <> 'learned'; -- Starvation Effigy, 291 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 217000 WHERE `entry` = 241874 AND `key_level` = 24 AND `source` <> 'learned'; -- Frostfang, 28 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 480000 WHERE `entry` = 241911 AND `key_level` = 24 AND `source` <> 'learned'; -- Terra Rumbler, 20 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 422000 WHERE `entry` = 250478 AND `key_level` = 24 AND `source` <> 'learned'; -- The Winter Squall, 20 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 611000 WHERE `entry` = 241876 AND `key_level` = 24 AND `source` <> 'learned'; -- Glacial Revenant, 11 fights
UPDATE `bot_gather_incoming` SET `other_drop` = 0 WHERE `entry` = 241872 AND `key_level` = 24 AND `source` <> 'learned'; -- Frigid Mauler, 13 fights
-- A measured entry stands for 10 fights.
UPDATE `bot_gather_incoming` SET `spike_fights` = 10 WHERE `source` <> 'learned' AND `other_drop` >= 0 AND `spike_fights` < 10;
-- The least squares of the worst joint drop over the creatures standing (Gatherer 0.16 of 653 windows, Striker 0.17 of 81): one
-- value for every row, in place of the per-entry parts 2026_12_21_14 sets. The updater applies that file again when it changes, so
-- this statement stands in the later file.
UPDATE `bot_gather_incoming` SET `spike_stack` = 0.17;
-- A learned row without a drop takes its seed's, scaled to its key level as ChallengeModeRun::GetLevelMultiplier does (7% a level to
-- +10, 10% above), and learns on from it. Its other values stay.
UPDATE `bot_gather_incoming` l JOIN `bot_gather_incoming` s ON s.`entry` = l.`entry` AND s.`key_level` = 24 AND s.`source` <> 'learned' AND s.`other_drop` >= 0
SET l.`other_drop` = s.`other_drop` * POW(1.07, LEAST(l.`key_level`, 10) - 10) * POW(1.10, GREATEST(l.`key_level`, 10) - 24)
WHERE l.`source` = 'learned' AND l.`other_drop` < 0;
