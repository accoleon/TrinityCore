-- The giver of quest 91349 stands on the floor of the terrace, where the creatures beside it stand, not in the rock 9 yd below.
UPDATE `creature` SET `position_z` = 64.1 WHERE `guid` = 99482691 AND `id` = 247500 AND `position_z` < 60;

-- The Dark Part of the Woods (91349): the Mysterious Bloom at the guide's point, with the quest's item under its personal loot id.
DELETE FROM `gameobject` WHERE `guid` = 99543340;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99543340, 568515, 0, '0', 5190.63, -3890.4, 68.99, 0, 1, 60, 255, 1);
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 134724 AND `ItemType` = 0 AND `Item` = 249492;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`) VALUES
(134724, 0, 249492, 100, 1, 1, 0, 1, 1);
