-- Potatoad Tots (92738): a click catches a Lightspored Potadpole, which credits it and takes it away until it respawns.
-- Hannan waits for the finished quest by the water at Har'alnor's edge.

DELETE FROM `creature` WHERE `guid` BETWEEN 99861030 AND 99861048;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99861030, 253105, 2694, 15355, -1124.1, 751.4, 1199.77, 5.2, 300, 0, 0),
(99861031, 253539, 2694, 15355, -914, 453, 1260.06, 0.0, 60, 5, 1),
(99861032, 253539, 2694, 15355, -898, 471, 1256.73, 1.1, 60, 5, 1),
(99861033, 253539, 2694, 15355, -935.8, 459.1, 1257.27, 2.2, 60, 5, 1),
(99861034, 253539, 2694, 15355, -994, 725, 1224.83, 3.3, 60, 5, 1),
(99861035, 253539, 2694, 15355, -1016.6, 716.6, 1222.35, 4.4, 60, 5, 1),
(99861036, 253539, 2694, 15355, -1010, 700, 1226.36, 5.5, 60, 5, 1),
(99861037, 253539, 2694, 15355, -1060, 725, 1210.15, 0.32, 60, 5, 1),
(99861038, 253539, 2694, 15355, -1104, 717, 1197.98, 1.42, 60, 5, 1),
(99861039, 253539, 2694, 15355, -1097.3, 716.6, 1199.31, 2.52, 60, 5, 1),
(99861040, 253539, 2694, 15355, -1140, 690, 1194.18, 3.62, 60, 5, 1),
(99861041, 253539, 2694, 15355, -1168, 701.5, 1196.29, 4.72, 60, 5, 1),
(99861042, 253539, 2694, 15355, -1176, 698, 1196.87, 5.82, 60, 5, 1),
(99861043, 253539, 2694, 15355, -1185, 684, 1197.22, 0.64, 60, 5, 1),
(99861044, 253539, 2694, 15355, -1104, 606, 1196.13, 1.74, 60, 5, 1),
(99861045, 253539, 2694, 15355, -1097.3, 610.6, 1197.44, 2.84, 60, 5, 1),
(99861046, 253539, 2694, 15355, -1110, 660, 1195.91, 3.94, 60, 5, 1),
(99861047, 253539, 2694, 15355, -1050, 600, 1210.29, 5.04, 60, 5, 1),
(99861048, 253539, 2694, 15355, -1030.2, 582.6, 1217.01, 6.14, 60, 5, 1);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry`=253539;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=253539;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(253539, 1269002, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=253539;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 253539, 1269002, 0, 0, 47, 0, 92738, 8, 0, 0, '', 'Lightspored Potadpole spell click: quest taken and not complete');

DELETE FROM `smart_scripts` WHERE `entryorguid`=253539 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(253539, 0, 0, 1, 8, 1, 1269002, 0, 33, 253539, 0, 0, 7, 0, 0, 'Lightspored Potadpole - On spell hit Catching - Credit the invoker, once per spawn'),
(253539, 0, 1, 0, 61, 0, 0, 0, 41, 500, 60, 0, 1, 0, 0, 'Lightspored Potadpole - On link - Despawn and respawn');
