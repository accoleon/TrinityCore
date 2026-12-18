--
-- Player bots: the daring learner is removed. Drops its per-bot line table and the bot_fight column that
-- recorded the line a fight used, where a database still carries them; idempotent.
--
DROP TABLE IF EXISTS `bot_daring`;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_fight' AND COLUMN_NAME = 'daring_line');
SET @s := IF(@c > 0, 'ALTER TABLE `bot_fight` DROP COLUMN `daring_line`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
