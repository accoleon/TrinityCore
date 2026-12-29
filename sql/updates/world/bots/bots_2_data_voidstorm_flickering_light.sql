-- Flickering Light (91146): Callum's Shield, Tinder Box and Necklace lie at the three points of the quest's area, each holds its quest
-- item, and every item found counts one trace of Light. Their heights are the floor of the map.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99936022 AND 99936024;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936022, 551773, 2771, 3173, -360, -195.9, 0, 0, 1, 10, 255, 1),
(99936023, 551817, 2771, 3032, -322, -198.7, 0, 0, 1, 10, 255, 1),
(99936024, 551815, 2771, 3124, -169, -205.2, 0, 0, 1, 10, 255, 1);

UPDATE `gameobject_template` SET `Data1` = `entry` WHERE `entry` IN (551773, 551815, 551817);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (551773, 551815, 551817);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(551773, 0, 255159, 1, 'Callum\'s Shield'),
(551815, 0, 255160, 1, 'Callum\'s Necklace'),
(551817, 0, 255158, 1, 'Callum\'s Tinder Box');

DELETE FROM `quest_template_addon` WHERE `ID` = 91146;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(91146, 'SmartQuest');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 91146 AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(91146, 5, 0, 0, 48, 465773, 33, 253432, 7, 'Flickering Light - Tinder Box Found - Credit a Trace of Light'),
(91146, 5, 1, 0, 48, 465807, 33, 253432, 7, 'Flickering Light - Shield Found - Credit a Trace of Light'),
(91146, 5, 2, 0, 48, 465808, 33, 253432, 7, 'Flickering Light - Necklace Found - Credit a Trace of Light');
