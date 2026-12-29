-- Undermine: Evacuation Plan (85450) and Get Our People Out (83128).
-- 83128: each of the three hostages is freed by a click, once per player (the hidden objective of each hostage records it), and is back
-- 20 s later. The Ethereal Heartseekers (228221) stand on the quest's map points.
-- Estimates: number, places and damage of the Heartseekers and the hostages' floor.

DELETE FROM `creature_template` WHERE `entry` IN (228205, 228219, 229479, 229502, 229503, 233375);
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `unit_class`, `type`) VALUES
(228205, 'Quest talk credit', 35, 1, 10),
(228219, 'Quest talk credit', 35, 1, 10),
(229479, 'Quest talk credit', 35, 1, 10),
(229502, 'Quest talk credit', 35, 1, 10),
(229503, 'Quest talk credit', 35, 1, 10),
(233375, 'Quest talk credit', 35, 1, 10);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (228205, 228219, 229479, 229502, 229503, 233375);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(228205, 0, 52318, 1, 1),
(228219, 0, 52318, 1, 1),
(229479, 0, 52318, 1, 1),
(229502, 0, 52318, 1, 1),
(229503, 0, 52318, 1, 1),
(233375, 0, 52318, 1, 1);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (225958, 225959, 225960, 228219, 228221, 229261);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry` IN (225958, 225959, 225960);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry`=229261;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=228221;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2888, `HealthModifier`=1, `DamageModifier`=0.25 WHERE `Entry`=228221;

DELETE FROM `creature` WHERE `guid` BETWEEN 99640400 AND 99640419;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99640400, 225958, 2706, 0, 0, '0', 0, -49.6, 235.1, 18.3, 0, 20, 0, 0),
(99640401, 225959, 2706, 0, 0, '0', 0, -84, 242, 21.0, 0, 20, 0, 0),
(99640402, 225960, 2706, 0, 0, '0', 0, -104, 283, 11.7, 0, 20, 0, 0),
(99640403, 228219, 2706, 0, 0, '0', 0, -116, 214, 9.0, 0, 60, 0, 0),
(99640404, 228221, 2706, 0, 0, '0', 0, -53.0, 223.0, 11.7, 0.0, 60, 3, 1),
(99640405, 228221, 2706, 0, 0, '0', 0, -46.0, 227.0, 11.7, 2.4, 60, 3, 1),
(99640406, 228221, 2706, 0, 0, '0', 0, -61.0, 260.0, 4.7, 4.8, 60, 3, 1),
(99640407, 228221, 2706, 0, 0, '0', 0, -118.0, 272.0, 11.2, 0.92, 60, 3, 1),
(99640408, 228221, 2706, 0, 0, '0', 0, -116.0, 263.0, 10.6, 3.32, 60, 3, 1),
(99640409, 228221, 2706, 0, 0, '0', 0, -103.0, 250.0, 9.8, 5.72, 60, 3, 1),
(99640410, 228221, 2706, 0, 0, '0', 0, -90.0, 240.0, 9.0, 1.84, 60, 3, 1),
(99640411, 228221, 2706, 0, 0, '0', 0, -66.0, 227.0, 10.8, 4.24, 60, 3, 1),
(99640412, 228221, 2706, 0, 0, '0', 0, -74.0, 201.0, 10.3, 0.36, 60, 3, 1),
(99640413, 228221, 2706, 0, 0, '0', 0, -130.0, 250.0, 9.4, 2.76, 60, 3, 1),
(99640414, 228221, 2706, 0, 0, '0', 0, -140.0, 240.0, 7.6, 5.16, 60, 3, 1),
(99640415, 228221, 2706, 0, 0, '0', 0, -150.0, 250.0, 6.1, 1.28, 60, 3, 1),
(99640416, 228221, 2706, 0, 0, '0', 0, -176.0, 230.0, 6.7, 3.68, 60, 3, 1),
(99640417, 228221, 2706, 0, 0, '0', 0, -117.0, 278.0, 11.1, 6.08, 60, 3, 1),
(99640418, 228221, 2706, 0, 0, '0', 0, -56.5, 227.9, 11.6, 2.2, 60, 3, 1),
(99640419, 228221, 2706, 0, 0, '0', 0, -56.4, 263.9, 1.1, 4.6, 60, 3, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (229261);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(229261, 10229261);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10229261);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10229261, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10229261);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10229261, 125342, 0, 'The ethereals are going after the Dark Heart.', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (228219, 228221) AND `id` BETWEEN 0 AND 0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (229261) AND `id` BETWEEN 0 AND 1;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (225958, 225959, 225960) AND `id` BETWEEN 0 AND 3;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(229261, 0, 0, 1, 62, 10229261, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Monte Gazlowe - On option selected - Close Gossip'),
(229261, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 233375, 0, 7, 0, 0, 0, 0, 'Monte Gazlowe - On option selected - Quest Credit'),
(225958, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Sprinkle Noggenfogger - On gossip hello - Close Gossip'),
(225958, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 228205, 0, 7, 0, 0, 0, 0, 'Sprinkle Noggenfogger - On gossip hello - Quest Credit'),
(225958, 0, 2, 3, 61, 0, 0, 0, 0, 0, 33, 229479, 0, 7, 0, 0, 0, 0, 'Sprinkle Noggenfogger - On gossip hello - Quest Credit'),
(225958, 0, 3, 0, 61, 0, 0, 0, 0, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Sprinkle Noggenfogger - On gossip hello - Despawn'),
(225959, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Fleet Master Seahorn - On gossip hello - Close Gossip'),
(225959, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 228205, 0, 7, 0, 0, 0, 0, 'Fleet Master Seahorn - On gossip hello - Quest Credit'),
(225959, 0, 2, 3, 61, 0, 0, 0, 0, 0, 33, 229502, 0, 7, 0, 0, 0, 0, 'Fleet Master Seahorn - On gossip hello - Quest Credit'),
(225959, 0, 3, 0, 61, 0, 0, 0, 0, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Fleet Master Seahorn - On gossip hello - Despawn'),
(225960, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Hobart Grapplehammer - On gossip hello - Close Gossip'),
(225960, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 228205, 0, 7, 0, 0, 0, 0, 'Hobart Grapplehammer - On gossip hello - Quest Credit'),
(225960, 0, 2, 3, 61, 0, 0, 0, 0, 0, 33, 229503, 0, 7, 0, 0, 0, 0, 'Hobart Grapplehammer - On gossip hello - Quest Credit'),
(225960, 0, 3, 0, 61, 0, 0, 0, 0, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Hobart Grapplehammer - On gossip hello - Despawn'),
(228219, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 228219, 0, 7, 0, 0, 0, 0, 'Cave entrance - OOC LOS player 15 yd - Quest Credit'),
(228221, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10229261 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (225958, 225959, 225960, 228219);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 10229261, 0, 0, 0, 9, 0, 85450, 0, 0, '', 0, 'Monte Gazlowe - only while Evacuation Plan is taken'),
(22, 1, 225958, 0, 0, 9, 0, 83128, 0, 0, '', 0, 'Sprinkle Noggenfogger - only while Get Our People Out is taken'),
(22, 1, 225958, 0, 0, 48, 0, 450684, 0, 0, '', 0, 'Sprinkle Noggenfogger - once per player'),
(22, 1, 225959, 0, 0, 9, 0, 83128, 0, 0, '', 0, 'Fleet Master Seahorn - only while Get Our People Out is taken'),
(22, 1, 225959, 0, 0, 48, 0, 450685, 0, 0, '', 0, 'Fleet Master Seahorn - once per player'),
(22, 1, 225960, 0, 0, 9, 0, 83128, 0, 0, '', 0, 'Hobart Grapplehammer - only while Get Our People Out is taken'),
(22, 1, 225960, 0, 0, 48, 0, 450686, 0, 0, '', 0, 'Hobart Grapplehammer - once per player'),
(22, 1, 228219, 0, 0, 9, 0, 83128, 0, 0, '', 0, 'Cave entrance - only while the quest is taken');
