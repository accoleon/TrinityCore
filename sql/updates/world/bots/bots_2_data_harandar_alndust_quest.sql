-- A quest that is talked through: the volunteers stand in the quest's area and the quest giver at the place the second
-- objective names. Each gives its credit when its gossip option is picked, and the option is offered only while its
-- objective is open. A volunteer leaves shortly after giving its credit.

DELETE FROM `creature` WHERE `guid` BETWEEN 99917001 AND 99917033;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99917001, 241655, 2694, 15355, '0', 1, -1307.43, 1066.05, 1153.11, 3.03099, 300, 0, 0),
(99917002, 241690, 2694, 15355, '0', 1, -596.02, 1138.69, 1283.93, 0.387349, 30, 0, 0),
(99917003, 241690, 2694, 15355, '0', 1, -637.33, 1137.2, 1276.41, 0.139113, 30, 0, 0),
(99917004, 241690, 2694, 15355, '0', 1, -609.262, 1110.87, 1276.18, 6.18668, 30, 0, 0),
(99917005, 241690, 2694, 15355, '0', 1, -619.305, 1111.35, 1276.2, 4.79966, 30, 0, 0),
(99917006, 241690, 2694, 15355, '0', 1, -616.988, 1111.48, 1276.18, 4.22318, 30, 0, 0),
(99917007, 241690, 2694, 15355, '0', 1, -610.549, 1106.64, 1276.21, 5.67274, 30, 0, 0),
(99917008, 241690, 2694, 15355, '0', 1, -635.548, 1110.42, 1275.43, 3.54823, 30, 0, 0),
(99917009, 241690, 2694, 15355, '0', 1, -640.962, 1113.2, 1275.44, 6.27435, 30, 0, 0),
(99917010, 241690, 2694, 15355, '0', 1, -731.451, 1133.76, 1262.66, 2.87695, 30, 0, 0),
(99917011, 241690, 2694, 15355, '0', 1, -735.857, 1137.59, 1262.52, 4.84123, 30, 0, 0),
(99917012, 241690, 2694, 15355, '0', 1, -740.874, 1138.7, 1262.63, 2.64211, 30, 0, 0),
(99917013, 241690, 2694, 15355, '0', 1, -742.048, 1142.19, 1262.27, 4.71007, 30, 0, 0),
(99917014, 241690, 2694, 15355, '0', 1, -752.648, 1084.98, 1270.62, 4.79882, 30, 0, 0),
(99917015, 241690, 2694, 15355, '0', 1, -759.756, 1083.71, 1270.86, 3.62072, 30, 0, 0),
(99917016, 241690, 2694, 15355, '0', 1, -761.991, 1085.03, 1270.74, 5.06193, 30, 0, 0),
(99917017, 241690, 2694, 15355, '0', 1, -760.596, 1094.08, 1270.19, 2.9924, 30, 0, 0),
(99917018, 241690, 2694, 15355, '0', 1, -755.077, 1088.32, 1270.32, 1.65566, 30, 0, 0),
(99917019, 241690, 2694, 15355, '0', 1, -759.065, 1092.46, 1270.25, 5.66276, 30, 0, 0),
(99917020, 241690, 2694, 15355, '0', 1, -754.201, 1093.15, 1270.26, 4.01342, 30, 0, 0),
(99917021, 241690, 2694, 15355, '0', 1, -768.259, 1149.13, 1270.67, 2.81254, 30, 0, 0),
(99917022, 241690, 2694, 15355, '0', 1, -770.542, 1150.85, 1271.1, 5.01166, 30, 0, 0),
(99917023, 241690, 2694, 15355, '0', 1, -799.746, 1181.52, 1280.07, 5.07213, 30, 0, 0),
(99917024, 241690, 2694, 15355, '0', 1, -792.71, 1174.7, 1278.38, 3.26493, 30, 0, 0),
(99917025, 241690, 2694, 15355, '0', 1, -850.657, 1159.07, 1285.67, 6.01226, 30, 0, 0),
(99917028, 241690, 2694, 15355, '0', 1, -879.391, 1169.97, 1286.57, 1.71927, 30, 0, 0),
(99917029, 241690, 2694, 15355, '0', 1, -878.607, 1175.89, 1286.68, 4.65509, 30, 0, 0),
(99917030, 241690, 2694, 15355, '0', 1, -891.398, 1163.31, 1286.96, 3.26729, 30, 0, 0),
(99917031, 241690, 2694, 15355, '0', 1, -889.837, 1167.3, 1287.28, 3.81628, 30, 0, 0),
(99917032, 241690, 2694, 15355, '0', 1, -887.738, 1165.07, 1287.34, 3.03481, 30, 0, 0),
(99917033, 241690, 2694, 15355, '0', 1, -811.529, 1137.45, 1275.95, 0.836062, 30, 0, 0);

-- Gossip flag, added to whatever other flags the templates carry; the quest giver is also a friendly quest giver.
UPDATE `creature_template` SET `faction` = 35, `npcflag` = `npcflag` | 3, `AIName` = 'SmartAI' WHERE `entry` = 241655;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 241690;

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38704, 38712);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(38704, 16777215, 0),
(38712, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38704, 38712);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`, `VerifiedBuild`) VALUES
(38704, 132933, 0, 0, '<Ask about this area.>', 1, 0),
(38712, 132939, 0, 0, 'This alndust will protect you from the Lightbloom so we can fight them.', 1, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (241655, 241690);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(241655, 38704, 0),
(241690, 38712, 0);

-- Every spawn of the quest giver shares the menu: the area condition keeps the option to the place the objective names.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (38704, 38712);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 38704, 0, 0, 0, 9, 0, 86882, 0, 0, 0, 'Show the option while the quest is active'),
(15, 38704, 0, 0, 0, 48, 0, 459725, 0, 5, 0, 'Show the option once the first objective is complete'),
(15, 38704, 0, 0, 0, 48, 0, 460165, 0, 0, 0, 'Show the option while its objective is open'),
(15, 38704, 0, 0, 0, 23, 0, 15933, 0, 0, 0, 'Show the option only in the area the objective names'),
(15, 38712, 0, 0, 0, 9, 0, 86882, 0, 0, 0, 'Show the option while the quest is active'),
(15, 38712, 0, 0, 0, 48, 0, 459725, 0, 5, 1, 'Show the option while its objective is open');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (241655, 241690);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(241655, 0, 0, 1, 62, 100, 38704, 0, 33, 241655, 7, 'Hannan - On Gossip Option 0 Selected - Quest Credit'),
(241655, 0, 1, 0, 61, 100, 0, 0, 72, 0, 7, 'Hannan - On Link - Close Gossip'),
(241690, 0, 0, 1, 62, 100, 38712, 0, 33, 241690, 7, 'Eager Volunteer - On Gossip Option 0 Selected - Quest Credit'),
(241690, 0, 1, 2, 61, 100, 0, 0, 72, 0, 7, 'Eager Volunteer - On Link - Close Gossip'),
(241690, 0, 2, 0, 61, 100, 0, 0, 41, 2000, 1, 'Eager Volunteer - On Link - Despawn After Two Seconds');
