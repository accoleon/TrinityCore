-- The Chieftain's Beads (128340), which start quest 38146, drop from Chieftain Graw (91318). The chance is a reconstruction.

DELETE FROM `creature_loot_template` WHERE `Entry`=91318 AND `ItemType`=0 AND `Item`=128340;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(91318, 0, 128340, 100, 0, 0, 1, 1, 'The Chieftain\'s Beads - starts quest 38146');
