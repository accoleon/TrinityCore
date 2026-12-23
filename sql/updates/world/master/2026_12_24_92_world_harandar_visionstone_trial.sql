-- Echoes and Memories: the trial giver, the first visionstone and the berry bushes.
-- The trial giver offers his gossip option while the quest is incomplete; picking it gives the talk credit. The
-- visionstone's spawn carries the script that credits its use, so the template's other spawns keep the plain object.
-- The bush's personal loot table holds the berries: each player loots every bush for himself, and a looted bush is back
-- after the template's restock time.

SET @QUEST := 86911;
SET @TRIALGIVER := 237837;
SET @VISIONSTONE := 542334;
SET @BUSH := 527117;
SET @BUSHLOOT := 132417;
SET @BERRY := 239014;
SET @MENU := 37955;
SET @GOSSIPOPTION := 131932;
SET @OPTION := 0;
SET @NPCTEXT := 237837;
SET @BROADCASTTEXT := 286077;
SET @CGUID := 99897210;
SET @OGUID := 99898010;

UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` = @TRIALGIVER;

DELETE FROM `creature` WHERE `guid` = @CGUID;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID, @TRIALGIVER, 2694, '0', 0, 0, -1, 0, 0, 120.236, 740.08, 1161.22, 0.61, 300, 0, 0, 0, 0);

DELETE FROM `npc_text` WHERE `ID` = @NPCTEXT;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(@NPCTEXT, 1, @BROADCASTTEXT, 66709);

DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, @NPCTEXT, 66709);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = @TRIALGIVER;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@TRIALGIVER, @MENU, 66709);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, @GOSSIPOPTION, @OPTION, 0, 'I am ready to begin the trials.', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66709);

-- The option shows while the quest is in the log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Zur''ashar Kassameh - show trials option while Echoes and Memories is incomplete');

DELETE FROM `smart_scripts` WHERE `entryorguid` = @TRIALGIVER AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@TRIALGIVER, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zur''ashar Kassameh - On gossip option select - Close gossip'),
(@TRIALGIVER, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @TRIALGIVER, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zur''ashar Kassameh - On link - Talk credit to invoker');

DELETE FROM `gameobject_loot_template` WHERE `Entry` = @BUSHLOOT;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(@BUSHLOOT, 0, @BERRY, 100, 1, 1, 0, 1, 1, 'Iceberries');

DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID + 12;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID,      @VISIONSTONE, 2694, '0', 0, 0, -1, 119.227, 734.022, 1161.42, 0, 0, 0, 0, 1, 120, 255, 1, 'go_harandar_visionstone', 'VisionstoneFirstTrial', 0),
(@OGUID + 1,  @BUSH, 2694, '0', 0, 0, -1, 285.8, 921.1, 1176.05, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 2,  @BUSH, 2694, '0', 0, 0, -1, 250.5, 913.5, 1172.71, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 3,  @BUSH, 2694, '0', 0, 0, -1, 220.2, 898.4, 1161.68, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 4,  @BUSH, 2694, '0', 0, 0, -1, 143, 836.6, 1150.43, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 5,  @BUSH, 2694, '0', 0, 0, -1, 283.3, 830.2, 1166.41, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 6,  @BUSH, 2694, '0', 0, 0, -1, 225.2, 830.2, 1150.33, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 7,  @BUSH, 2694, '0', 0, 0, -1, 129.3, 822.6, 1151.2, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 8,  @BUSH, 2694, '0', 0, 0, -1, 215.1, 815.1, 1151.6, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 9,  @BUSH, 2694, '0', 0, 0, -1, 245.4, 784.8, 1159.49, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 10, @BUSH, 2694, '0', 0, 0, -1, 154.6, 784.8, 1150.11, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 11, @BUSH, 2694, '0', 0, 0, -1, 109.1, 769.6, 1161.09, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),
(@OGUID + 12, @BUSH, 2694, '0', 0, 0, -1, 189.9, 739.3, 1160.47, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0);
