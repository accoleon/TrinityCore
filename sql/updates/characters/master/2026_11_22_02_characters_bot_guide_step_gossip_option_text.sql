-- Roadmap item 1167: Zygor's `Select _"<text>"_` (`Select _"I challenge you, death knight!"_`). The guide compiler writes
-- the option's text on the rows of the step that carries it; the bot picks the offered gossip option whose OptionText
-- equals it when no option carries the step's GossipOptionID (this world DB's gossip_menu_option rows mostly hold
-- negative placeholder GossipOptionIDs, not the retail ids Zygor's `|gossip N` names). NULL = the step names no text.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'gossip_option_text');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `gossip_option_text` VARCHAR(255) NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
