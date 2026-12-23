-- Echoes and Memories: the trial giver, the first visionstone and the berry bushes.
-- The trial giver offers his gossip option while the quest is incomplete; picking it gives the talk credit. The
-- visionstone's spawn carries the script that credits its use, so the template's other spawns keep the plain object.
-- The bush's personal loot table holds the berries: each player loots every bush for himself, and a looted bush is back
-- after the template's restock time.
-- The option shows while the quest is in the log and incomplete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=37955 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 37955, 0, 0, 0, 47, 0, 86911, 8, 0, '', 'Zur\'ashar Kassameh - show trials option while Echoes and Memories is incomplete');

DELETE FROM `creature` WHERE `guid`=99897210;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99897210, 237837, 2694, 120.236, 740.08, 1161.22, 0.61, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=237837;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=237837;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(237837, 37955, 66709);

DELETE FROM `gameobject` WHERE `guid` IN (99898010, 99898011, 99898012, 99898013, 99898014, 99898015, 99898016, 99898017, 99898018, 99898019, 99898020, 99898021, 99898022);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`) VALUES
(99898010, 542334, 2694, 119.227, 734.022, 1161.42, 1, 120, 255, 1, 'go_harandar_visionstone', 'VisionstoneFirstTrial'),
(99898011, 527117, 2694, 285.8, 921.1, 1176.05, 1, 120, 255, 1, '', NULL),
(99898012, 527117, 2694, 250.5, 913.5, 1172.71, 1, 120, 255, 1, '', NULL),
(99898013, 527117, 2694, 220.2, 898.4, 1161.68, 1, 120, 255, 1, '', NULL),
(99898014, 527117, 2694, 143, 836.6, 1150.43, 1, 120, 255, 1, '', NULL),
(99898015, 527117, 2694, 283.3, 830.2, 1166.41, 1, 120, 255, 1, '', NULL),
(99898016, 527117, 2694, 225.2, 830.2, 1150.33, 1, 120, 255, 1, '', NULL),
(99898017, 527117, 2694, 129.3, 822.6, 1151.2, 1, 120, 255, 1, '', NULL),
(99898018, 527117, 2694, 215.1, 815.1, 1151.6, 1, 120, 255, 1, '', NULL),
(99898019, 527117, 2694, 245.4, 784.8, 1159.49, 1, 120, 255, 1, '', NULL),
(99898020, 527117, 2694, 154.6, 784.8, 1150.11, 1, 120, 255, 1, '', NULL),
(99898021, 527117, 2694, 109.1, 769.6, 1161.09, 1, 120, 255, 1, '', NULL),
(99898022, 527117, 2694, 189.9, 739.3, 1160.47, 1, 120, 255, 1, '', NULL);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=132417;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(132417, 0, 239014, 1, 'Iceberries');

DELETE FROM `gossip_menu` WHERE `MenuID`=37955;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(37955, 237837, 66709);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=37955;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `VerifiedBuild`) VALUES
(37955, 131932, 0, 'I am ready to begin the trials.', 1, 66709);

DELETE FROM `npc_text` WHERE `ID`=237837;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(237837, 1, 286077, 66709);

DELETE FROM `smart_scripts` WHERE `entryorguid`=237837 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(237837, 0, 0, 1, 62, 37955, 72, 0, 7, 'Zur\'ashar Kassameh - On gossip option select - Close gossip'),
(237837, 0, 1, 0, 61, 0, 33, 237837, 7, 'Zur\'ashar Kassameh - On link - Talk credit to invoker');
