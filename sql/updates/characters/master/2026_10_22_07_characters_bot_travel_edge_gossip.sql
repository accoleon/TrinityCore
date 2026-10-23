-- Items 748/751: the gossip option columns the regenerated travel edges carry (kind 4 = gossip teleport): the
-- (MenuID, OptionID) the bot selects on the edge's NPC, resolved by the travel compiler.
ALTER TABLE `bot_travel_edge`
  ADD COLUMN `gossip_menu_id` INT UNSIGNED NULL AFTER `walk_extra`,
  ADD COLUMN `gossip_option_id` INT UNSIGNED NULL AFTER `gossip_menu_id`;
