-- Player bots (local/out-of-tree): `character_bot_roster.avg_item_level` - the bot's average equipped item level
-- (Player::GetAverageItemLevel) written at its logout, so the finder's offline-member fill can hold a member to a
-- dungeon's item level requirement without logging it in. 0: not known yet (the bot has not logged out since).
-- Idempotent: the column is added only when missing.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_bot_roster' AND COLUMN_NAME = 'avg_item_level');
SET @s := IF(@c = 0, 'ALTER TABLE `character_bot_roster` ADD COLUMN `avg_item_level` FLOAT NOT NULL DEFAULT 0', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
