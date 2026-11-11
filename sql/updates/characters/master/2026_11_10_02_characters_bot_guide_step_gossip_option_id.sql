-- Roadmap item 761: Zygor's `|gossip <GossipOptionID>` (`Select _"I'm ready."_ |gossip 122851`). The guide
-- compiler writes the id on the rows of the step that carries the tag; the bot picks the offered gossip option with
-- that GossipOptionID before its SmartAI match. NULL = the step names no gossip option.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'gossip_option_id');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `gossip_option_id` INT NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
