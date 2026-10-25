--
-- Player bots (local/out-of-tree), roadmap item 860: the daring learner is removed.
-- Drops its per-bot line table and the bot_fight column that recorded the line a fight used.
--
DROP TABLE IF EXISTS `bot_daring`;

ALTER TABLE `bot_fight` DROP COLUMN `daring_line`;
