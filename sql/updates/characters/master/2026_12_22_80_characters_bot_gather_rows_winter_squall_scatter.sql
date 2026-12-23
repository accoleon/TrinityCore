-- `other_scatter`: how much the entry's damage on the members beside the tank varies over 5 seconds, over what the healer's row
-- (`bot_gather_healer`.`others_spread`) gives every creature. 1 = as any other.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'other_scatter');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_gather_incoming` ADD COLUMN `other_scatter` double NOT NULL DEFAULT 1 AFTER `other_dps`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
-- The Winter Squall 250478: Harsh Winter 1309964 strikes every member in its ring every 2 s with the same blow. From the first tick to its
-- death the others take 384k a second at +24 (retail parties 342k); the rows stand 1.2 times over such recordings, which the party's reach
-- takes out. The deviation of its 5 s windows is 0.43 of their mean (retail 0.41) against the 1.22 of the healers' rows.
UPDATE `bot_gather_incoming` SET `other_dps` = 480000 WHERE `entry` = 250478 AND `key_level` = 24 AND `source` <> 'learned';
-- Nothing learns the scatter: it holds for the learned rows of every key level too.
UPDATE `bot_gather_incoming` SET `other_scatter` = 0.35 WHERE `entry` = 250478;
