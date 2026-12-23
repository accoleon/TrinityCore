-- A creature fed by a spell click: the click offers the client's feeding spell, the spell's hit gives the
-- click's kill credit to the clicker, and the creature despawns until it respawns. The click is offered while
-- the quest is taken and not complete. A goober gives its use credit only while the quest it names is
-- incomplete, so it names the quest whose objective it fills. The creatures a used goober summons are hostile.

UPDATE `creature_template` SET `npcflag` = 16777216, `AIName` = 'SmartAI' WHERE `entry` = 237623;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 237623;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(237623, 1224416, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 237623 AND `SourceEntry` = 1224416;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 237623, 1224416, 0, 0, 47, 0, 86914, 8, 0, 0, 0, 0, '', 'Hungry Rotling spell click: quest taken and not complete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 237623;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(237623, 0, 0, 1, '', 8, 0, 100, 1, 1224416, 0, 0, 0, 0, '', 33, 237623, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Hungry Rotling - On feeding spell hit - kill credit to the invoker, once per spawn'),
(237623, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 500, 60, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Hungry Rotling - Linked - despawn and respawn');

UPDATE `gameobject_template` SET `Data1` = 86914 WHERE `entry` = 508743;

UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 240871;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3087 WHERE `Entry` = 240871 AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` BETWEEN 99910001 AND 99910010;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910001, 237623, 2694, 15355, '0', 1204.53, 989.23, 1328.27, 0.0, 60, 5, 1),
(99910002, 237623, 2694, 15355, '0', 1137.26, 962.88, 1345.64, 2.4, 60, 5, 1),
(99910003, 237623, 2694, 15355, '0', 1214.63, 913.50, 1330.39, 4.8, 60, 5, 1),
(99910004, 237623, 2694, 15355, '0', 1355.97, 898.35, 1345.71, 0.92, 60, 5, 1),
(99910005, 237623, 2694, 15355, '0', 1265.10, 852.92, 1329.36, 3.32, 60, 5, 1),
(99910006, 237623, 2694, 15355, '0', 1295.39, 822.62, 1332.57, 5.72, 60, 5, 1),
(99910007, 237623, 2694, 15355, '0', 1174.24, 792.33, 1334.13, 1.83, 60, 5, 1),
(99910008, 237623, 2694, 15355, '0', 1325.68, 762.04, 1334.34, 4.23, 60, 5, 1),
(99910009, 237623, 2694, 15355, '0', 1214.62, 746.90, 1331.51, 0.35, 60, 5, 1),
(99910010, 237623, 2694, 15355, '0', 1234.82, 701.46, 1337.81, 2.75, 60, 5, 1);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99910001 AND 99910024;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99910001, 523801, 2694, 15355, '0', 1128.81, 936.22, 1346.94, 0.0, 0, 0, 0.000000, 1.000000, 60, 255, 1),
(99910002, 523801, 2694, 15355, '0', 1194.43, 921.07, 1329.93, 2.4, 0, 0, 0.932039, 0.362358, 60, 255, 1),
(99910003, 523801, 2694, 15355, '0', 1345.87, 913.50, 1344.12, 4.8, 0, 0, 0.675463, -0.737394, 60, 255, 1),
(99910004, 523801, 2694, 15355, '0', 1199.48, 883.21, 1332.68, 0.92, 0, 0, 0.443948, 0.896052, 60, 255, 1),
(99910005, 523801, 2694, 15355, '0', 1123.76, 883.21, 1342.98, 3.32, 0, 0, 0.996024, -0.089085, 60, 255, 1),
(99910006, 523801, 2694, 15355, '0', 1179.29, 875.64, 1333.45, 5.72, 0, 0, 0.277886, -0.960614, 60, 255, 1),
(99910007, 523801, 2694, 15355, '0', 1350.92, 868.06, 1346.27, 1.83, 0, 0, 0.792563, 0.609791, 60, 255, 1),
(99910008, 523801, 2694, 15355, '0', 1295.39, 845.34, 1331.60, 4.23, 0, 0, 0.855540, -0.517737, 60, 255, 1),
(99910009, 523801, 2694, 15355, '0', 1265.10, 845.34, 1331.76, 0.35, 0, 0, 0.174108, 0.984727, 60, 255, 1),
(99910010, 523801, 2694, 15355, '0', 1171.52, 798.78, 1334.79, 2.75, 0, 0, 0.980893, 0.194548, 60, 255, 1),
(99910011, 523801, 2694, 15355, '0', 1270.15, 784.76, 1331.60, 5.15, 0, 0, 0.536760, -0.843735, 60, 255, 1),
(99910012, 523801, 2694, 15355, '0', 1229.77, 784.76, 1330.20, 1.27, 0, 0, 0.593178, 0.805072, 60, 255, 1),
(99910013, 523801, 2694, 15355, '0', 1275.20, 709.03, 1336.28, 3.67, 0, 0, 0.965301, -0.261141, 60, 255, 1),
(99910014, 508743, 2694, 15355, '0', 1169.19, 996.80, 1341.41, 6.07, 0, 0, 0.106391, -0.994324, 60, 255, 1),
(99910015, 508743, 2694, 15355, '0', 1194.43, 951.37, 1327.76, 2.18, 0, 0, 0.886627, 0.462485, 60, 255, 1),
(99910016, 508743, 2694, 15355, '0', 1128.81, 868.06, 1341.25, 4.58, 0, 0, 0.752331, -0.658786, 60, 255, 1),
(99910017, 508743, 2694, 15355, '0', 1290.34, 860.49, 1329.82, 0.7, 0, 0, 0.342898, 0.939373, 60, 255, 1),
(99910018, 508743, 2694, 15355, '0', 1189.39, 860.49, 1330.76, 3.1, 0, 0, 0.999784, 0.020795, 60, 255, 1),
(99910019, 508743, 2694, 15355, '0', 1265.11, 815.05, 1331.76, 5.5, 0, 0, 0.381661, -0.924302, 60, 255, 1),
(99910020, 508743, 2694, 15355, '0', 1174.24, 792.33, 1334.49, 1.62, 0, 0, 0.724287, 0.689498, 60, 255, 1),
(99910021, 508743, 2694, 15355, '0', 1315.59, 777.19, 1333.51, 4.02, 0, 0, 0.905091, -0.425219, 60, 255, 1),
(99910022, 508743, 2694, 15355, '0', 1224.72, 769.61, 1331.06, 0.13, 0, 0, 0.064954, 0.997888, 60, 255, 1),
(99910023, 508743, 2694, 15355, '0', 1194.43, 739.32, 1335.55, 2.53, 0, 0, 0.953608, 0.301053, 60, 255, 1),
(99910024, 508743, 2694, 15355, '0', 1260.06, 731.75, 1331.77, 4.93, 0, 0, 0.626140, -0.779711, 60, 255, 1);
