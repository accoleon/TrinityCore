-- How a tank's reach grows with the damage that comes to it (`BotGatherProjection::TankKit::ReachAt`): its shields are of a size of their own, so more
-- of a heavy fight reaches its health than of a light one. Blood: the share of the damage lost is .2 at 2 percent of its maximum health a
-- second, .4 at 17 percent and .5 from 25 percent on. Brewmaster: its deferral takes the same share at any damage.
SET @missing = (SELECT COUNT(*) = 0 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_tank' AND COLUMN_NAME = 'reach_slope');
SET @change = IF(@missing, 'ALTER TABLE `bot_gather_tank` ADD COLUMN `reach_slope` FLOAT NOT NULL DEFAULT 0 COMMENT ''growth of reach over the damage a second after armor, of the maximum health; 0: none'' AFTER `spread`', 'DO 0');
PREPARE change_table FROM @change;
EXECUTE change_table;
DEALLOCATE PREPARE change_table;
UPDATE `bot_gather_tank` SET `reach_slope` = 3 WHERE `spec` = 250;
