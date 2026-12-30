-- The giver of quest 91349 stands on the floor of the terrace, where the creatures beside it stand, not in the rock 9 yd below.
-- The Dark Part of the Woods (91349): the Mysterious Bloom at the guide's point, with the quest's item under its personal loot id.

-- Magister Aradis's Wardbreaker (89200, 89205, 89206, 89207): Jaeth and Aradis stand on the house's floors at the quests' own points
-- (quest_poi_points), not on its roof: Jaeth upstairs with Zanien, both in the entrance room, and Jaeth in the cellar behind the ward.

DELETE FROM `creature` WHERE `guid` IN (99482462, 99482463, 99482464, 99482467, 99482691);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482462, 241401, 8630.08, -4761.5, 27.4, 3.33709, 300),
(99482463, 241402, 9142, -4857, 6.3, 1.23861, 300),
(99482464, 241403, 9139, -4860, -7.1, 1.23861, 300),
(99482467, 241405, 9139, -4854, 6.3, 4.016, 300),
(99482691, 247500, 5456.77, -3942.18, 64.1, 5.22713, 300);

DELETE FROM `gameobject` WHERE `guid`=99543340;
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99543340, 568515, 5190.63, -3890.4, 68.99, 1, 60, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=134724;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(134724, 0, 249492, 1);
