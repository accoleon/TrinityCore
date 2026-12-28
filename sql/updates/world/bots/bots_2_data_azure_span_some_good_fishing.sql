-- The Azure Span, Some Good Fishing 66227 (Khuri 185608): three Blue-Tailed Minnows 191646 from Khuri's Fishing Spot (area
-- 14039, the place the quest names). Khuri teaches Fishing 271617 (trainer 900011 in bots_2_data_port_lorewalker_trainers.sql),
-- whose skill brings the spell 131474 the quest counts.
-- Estimate: the chance (no sniff): every catch there while the quest needs the fish.

DELETE FROM `fishing_loot_template` WHERE `Entry`=14039;
INSERT INTO `fishing_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(14039, 0, 191646, 100, 1, 1, 0, 1, 1, 'Khuri''s Fishing Spot - Blue-Tailed Minnow');
