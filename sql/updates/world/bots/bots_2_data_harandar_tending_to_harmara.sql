-- A creature fed by a spell click: the click offers the client's feeding spell, the spell's hit gives the
-- click's kill credit to the clicker, and the creature despawns until it respawns. The click is offered while
-- the quest is taken and not complete. A goober gives its use credit only while the quest it names is
-- incomplete, so it names the quest whose objective it fills. The creatures a used goober summons are hostile.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=237623 AND `SourceEntry`=1224416;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 237623, 1224416, 0, 0, 47, 0, 86914, 8, 0, '', 'Hungry Rotling spell click: quest taken and not complete');

DELETE FROM `creature` WHERE `guid` IN (99910001, 99910002, 99910003, 99910004, 99910005, 99910006, 99910007, 99910008, 99910009, 99910010);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910001, 237623, 2694, 15355, 1204.53, 989.23, 1328.27, 0, 60, 5, 1),
(99910002, 237623, 2694, 15355, 1137.26, 962.88, 1345.64, 2.4, 60, 5, 1),
(99910003, 237623, 2694, 15355, 1214.63, 913.5, 1330.39, 4.8, 60, 5, 1),
(99910004, 237623, 2694, 15355, 1355.97, 898.35, 1345.71, 0.92, 60, 5, 1),
(99910005, 237623, 2694, 15355, 1265.1, 852.92, 1329.36, 3.32, 60, 5, 1),
(99910006, 237623, 2694, 15355, 1295.39, 822.62, 1332.57, 5.72, 60, 5, 1),
(99910007, 237623, 2694, 15355, 1174.24, 792.33, 1334.13, 1.83, 60, 5, 1),
(99910008, 237623, 2694, 15355, 1325.68, 762.04, 1334.34, 4.23, 60, 5, 1),
(99910009, 237623, 2694, 15355, 1214.62, 746.9, 1331.51, 0.35, 60, 5, 1),
(99910010, 237623, 2694, 15355, 1234.82, 701.46, 1337.81, 2.75, 60, 5, 1);

UPDATE `creature_template` SET `KillCredit1`=0, `faction`=35, `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry`=237623;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=240871;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=240871;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`) VALUES
(240871, 0, 3087, 11, 0.3, 320090);

DELETE FROM `gameobject` WHERE `guid` IN (99910001, 99910002, 99910003, 99910004, 99910005, 99910006, 99910007, 99910008, 99910009, 99910010, 99910011, 99910012, 99910013, 99910014, 99910015, 99910016, 99910017, 99910018, 99910019, 99910020, 99910021, 99910022, 99910023, 99910024);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99910001, 523801, 2694, 15355, 1128.81, 936.22, 1346.94, 0, 0, 1, 60, 255, 1),
(99910002, 523801, 2694, 15355, 1194.43, 921.07, 1329.93, 2.4, 0.932039, 0.362358, 60, 255, 1),
(99910003, 523801, 2694, 15355, 1345.87, 913.5, 1344.12, 4.8, 0.675463, -0.737394, 60, 255, 1),
(99910004, 523801, 2694, 15355, 1199.48, 883.21, 1332.68, 0.92, 0.443948, 0.896052, 60, 255, 1),
(99910005, 523801, 2694, 15355, 1123.76, 883.21, 1342.98, 3.32, 0.996024, -0.089085, 60, 255, 1),
(99910006, 523801, 2694, 15355, 1179.29, 875.64, 1333.45, 5.72, 0.277886, -0.960614, 60, 255, 1),
(99910007, 523801, 2694, 15355, 1350.92, 868.06, 1346.27, 1.83, 0.792563, 0.609791, 60, 255, 1),
(99910008, 523801, 2694, 15355, 1295.39, 845.34, 1331.6, 4.23, 0.85554, -0.517737, 60, 255, 1),
(99910009, 523801, 2694, 15355, 1265.1, 845.34, 1331.76, 0.35, 0.174108, 0.984727, 60, 255, 1),
(99910010, 523801, 2694, 15355, 1171.52, 798.78, 1334.79, 2.75, 0.980893, 0.194548, 60, 255, 1),
(99910011, 523801, 2694, 15355, 1270.15, 784.76, 1331.6, 5.15, 0.53676, -0.843735, 60, 255, 1),
(99910012, 523801, 2694, 15355, 1229.77, 784.76, 1330.2, 1.27, 0.593178, 0.805072, 60, 255, 1),
(99910013, 523801, 2694, 15355, 1275.2, 709.03, 1336.28, 3.67, 0.965301, -0.261141, 60, 255, 1),
(99910014, 508743, 2694, 15355, 1169.19, 996.8, 1341.41, 6.07, 0.106391, -0.994324, 60, 255, 1),
(99910015, 508743, 2694, 15355, 1194.43, 951.37, 1327.76, 2.18, 0.886627, 0.462485, 60, 255, 1),
(99910016, 508743, 2694, 15355, 1128.81, 868.06, 1341.25, 4.58, 0.752331, -0.658786, 60, 255, 1),
(99910017, 508743, 2694, 15355, 1290.34, 860.49, 1329.82, 0.7, 0.342898, 0.939373, 60, 255, 1),
(99910018, 508743, 2694, 15355, 1189.39, 860.49, 1330.76, 3.1, 0.999784, 0.020795, 60, 255, 1),
(99910019, 508743, 2694, 15355, 1265.11, 815.05, 1331.76, 5.5, 0.381661, -0.924302, 60, 255, 1),
(99910020, 508743, 2694, 15355, 1174.24, 792.33, 1334.49, 1.62, 0.724287, 0.689498, 60, 255, 1),
(99910021, 508743, 2694, 15355, 1315.59, 777.19, 1333.51, 4.02, 0.905091, -0.425219, 60, 255, 1),
(99910022, 508743, 2694, 15355, 1224.72, 769.61, 1331.06, 0.13, 0.064954, 0.997888, 60, 255, 1),
(99910023, 508743, 2694, 15355, 1194.43, 739.32, 1335.55, 2.53, 0.953608, 0.301053, 60, 255, 1),
(99910024, 508743, 2694, 15355, 1260.06, 731.75, 1331.77, 4.93, 0.62614, -0.779711, 60, 255, 1);

UPDATE `gameobject_template` SET `Data1`=86914 WHERE `entry`=508743;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=237623;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(237623, 1224416, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=237623 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(237623, 0, 0, 1, 8, 1, 1224416, 33, 237623, 0, 7, 'Hungry Rotling - On feeding spell hit - kill credit to the invoker, once per spawn'),
(237623, 0, 1, 0, 61, 0, 0, 41, 500, 60, 1, 'Hungry Rotling - Linked - despawn and respawn');
