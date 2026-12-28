-- No Fear of the Dark (86549): three Shadow Foci around Magister Umbric. A click on a focus starts its calibration (the
-- client's Calibrating auras, 20 seconds); a click on another focus while it lasts connects the two and calibrates from
-- there. Each of the three pairs counts once, by its hidden objective; a focus with both pairs connected starts nothing.
-- Points: Zygor, UiMap 2393, z from the navmesh. Estimates: which entry and aura stands at which point, the orientations.

DELETE FROM `creature` WHERE `guid` BETWEEN 99863030 AND 99863032;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99863030, 243071, 0, 8548.4, -4317.8, 21.93, 0, 120, 0, 0),
(99863031, 243070, 0, 8554.6, -4329.3, 21.93, 0, 120, 0, 0),
(99863032, 239479, 0, 8538.1, -4329.9, 21.93, 0, 120, 0, 0);

UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry` IN (239479, 243070, 243071);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `SourceEntry` IN (239479, 243070, 243071);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 243071, 0, 0, 1, 0, 1232059, 0, 0, 1, '', 'Shadow Focus 1 - start group 0'),
(22, 1, 243071, 0, 0, 1, 0, 1232060, 0, 0, 1, '', 'Shadow Focus 1 - start group 0'),
(22, 1, 243071, 0, 0, 48, 0, 458757, 0, 0, 0, '', 'Shadow Focus 1 - start group 0'),
(22, 1, 243071, 0, 0, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 1 - start group 0'),
(22, 1, 243071, 0, 1, 1, 0, 1232059, 0, 0, 1, '', 'Shadow Focus 1 - start group 1'),
(22, 1, 243071, 0, 1, 48, 0, 458759, 0, 1, 0, '', 'Shadow Focus 1 - start group 1'),
(22, 1, 243071, 0, 1, 48, 0, 458757, 0, 0, 0, '', 'Shadow Focus 1 - start group 1'),
(22, 1, 243071, 0, 1, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 1 - start group 1'),
(22, 1, 243071, 0, 2, 1, 0, 1232060, 0, 0, 1, '', 'Shadow Focus 1 - start group 2'),
(22, 1, 243071, 0, 2, 1, 0, 1232059, 0, 0, 1, '', 'Shadow Focus 1 - start group 2'),
(22, 1, 243071, 0, 2, 48, 0, 458759, 0, 0, 0, '', 'Shadow Focus 1 - start group 2'),
(22, 1, 243071, 0, 2, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 1 - start group 2'),
(22, 1, 243071, 0, 3, 1, 0, 1232060, 0, 0, 1, '', 'Shadow Focus 1 - start group 3'),
(22, 1, 243071, 0, 3, 48, 0, 458757, 0, 1, 0, '', 'Shadow Focus 1 - start group 3'),
(22, 1, 243071, 0, 3, 48, 0, 458759, 0, 0, 0, '', 'Shadow Focus 1 - start group 3'),
(22, 1, 243071, 0, 3, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 1 - start group 3'),
(22, 1, 243070, 0, 0, 1, 0, 1232058, 0, 0, 1, '', 'Shadow Focus 2 - start group 0'),
(22, 1, 243070, 0, 0, 1, 0, 1232060, 0, 0, 1, '', 'Shadow Focus 2 - start group 0'),
(22, 1, 243070, 0, 0, 48, 0, 458757, 0, 0, 0, '', 'Shadow Focus 2 - start group 0'),
(22, 1, 243070, 0, 0, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 2 - start group 0'),
(22, 1, 243070, 0, 1, 1, 0, 1232058, 0, 0, 1, '', 'Shadow Focus 2 - start group 1'),
(22, 1, 243070, 0, 1, 48, 0, 458758, 0, 1, 0, '', 'Shadow Focus 2 - start group 1'),
(22, 1, 243070, 0, 1, 48, 0, 458757, 0, 0, 0, '', 'Shadow Focus 2 - start group 1'),
(22, 1, 243070, 0, 1, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 2 - start group 1'),
(22, 1, 243070, 0, 2, 1, 0, 1232060, 0, 0, 1, '', 'Shadow Focus 2 - start group 2'),
(22, 1, 243070, 0, 2, 1, 0, 1232058, 0, 0, 1, '', 'Shadow Focus 2 - start group 2'),
(22, 1, 243070, 0, 2, 48, 0, 458758, 0, 0, 0, '', 'Shadow Focus 2 - start group 2'),
(22, 1, 243070, 0, 2, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 2 - start group 2'),
(22, 1, 243070, 0, 3, 1, 0, 1232060, 0, 0, 1, '', 'Shadow Focus 2 - start group 3'),
(22, 1, 243070, 0, 3, 48, 0, 458757, 0, 1, 0, '', 'Shadow Focus 2 - start group 3'),
(22, 1, 243070, 0, 3, 48, 0, 458758, 0, 0, 0, '', 'Shadow Focus 2 - start group 3'),
(22, 1, 243070, 0, 3, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 2 - start group 3'),
(22, 1, 239479, 0, 0, 1, 0, 1232058, 0, 0, 1, '', 'Shadow Focus 3 - start group 0'),
(22, 1, 239479, 0, 0, 1, 0, 1232059, 0, 0, 1, '', 'Shadow Focus 3 - start group 0'),
(22, 1, 239479, 0, 0, 48, 0, 458759, 0, 0, 0, '', 'Shadow Focus 3 - start group 0'),
(22, 1, 239479, 0, 0, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 3 - start group 0'),
(22, 1, 239479, 0, 1, 1, 0, 1232058, 0, 0, 1, '', 'Shadow Focus 3 - start group 1'),
(22, 1, 239479, 0, 1, 48, 0, 458758, 0, 1, 0, '', 'Shadow Focus 3 - start group 1'),
(22, 1, 239479, 0, 1, 48, 0, 458759, 0, 0, 0, '', 'Shadow Focus 3 - start group 1'),
(22, 1, 239479, 0, 1, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 3 - start group 1'),
(22, 1, 239479, 0, 2, 1, 0, 1232059, 0, 0, 1, '', 'Shadow Focus 3 - start group 2'),
(22, 1, 239479, 0, 2, 1, 0, 1232058, 0, 0, 1, '', 'Shadow Focus 3 - start group 2'),
(22, 1, 239479, 0, 2, 48, 0, 458758, 0, 0, 0, '', 'Shadow Focus 3 - start group 2'),
(22, 1, 239479, 0, 2, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 3 - start group 2'),
(22, 1, 239479, 0, 3, 1, 0, 1232059, 0, 0, 1, '', 'Shadow Focus 3 - start group 3'),
(22, 1, 239479, 0, 3, 48, 0, 458759, 0, 1, 0, '', 'Shadow Focus 3 - start group 3'),
(22, 1, 239479, 0, 3, 48, 0, 458758, 0, 0, 0, '', 'Shadow Focus 3 - start group 3'),
(22, 1, 239479, 0, 3, 47, 0, 86549, 8, 0, 0, '', 'Shadow Focus 3 - start group 3'),
(22, 4, 243071, 0, 0, 1, 0, 1232059, 0, 0, 0, '', 'Shadow Focus 1 - row 3 group 0'),
(22, 4, 243071, 0, 0, 48, 0, 458757, 0, 0, 0, '', 'Shadow Focus 1 - row 3 group 0'),
(22, 8, 243071, 0, 0, 1, 0, 1232060, 0, 0, 0, '', 'Shadow Focus 1 - row 7 group 0'),
(22, 8, 243071, 0, 0, 48, 0, 458759, 0, 0, 0, '', 'Shadow Focus 1 - row 7 group 0'),
(22, 4, 243070, 0, 0, 1, 0, 1232058, 0, 0, 0, '', 'Shadow Focus 2 - row 3 group 0'),
(22, 4, 243070, 0, 0, 48, 0, 458757, 0, 0, 0, '', 'Shadow Focus 2 - row 3 group 0'),
(22, 8, 243070, 0, 0, 1, 0, 1232060, 0, 0, 0, '', 'Shadow Focus 2 - row 7 group 0'),
(22, 8, 243070, 0, 0, 48, 0, 458758, 0, 0, 0, '', 'Shadow Focus 2 - row 7 group 0'),
(22, 4, 239479, 0, 0, 1, 0, 1232058, 0, 0, 0, '', 'Shadow Focus 3 - row 3 group 0'),
(22, 4, 239479, 0, 0, 48, 0, 458759, 0, 0, 0, '', 'Shadow Focus 3 - row 3 group 0'),
(22, 8, 239479, 0, 0, 1, 0, 1232059, 0, 0, 0, '', 'Shadow Focus 3 - row 7 group 0'),
(22, 8, 239479, 0, 0, 48, 0, 458758, 0, 0, 0, '', 'Shadow Focus 3 - row 7 group 0');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (239479, 243070, 243071);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(243071, 0, 0, 1, 64, 0, 0, 0, 0, 28, 1232059, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On click, nothing to connect - Drop the other calibration'),
(243071, 0, 1, 2, 61, 0, 0, 0, 0, 28, 1232060, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Drop the other calibration'),
(243071, 0, 2, 0, 61, 0, 0, 0, 0, 134, 1232058, 2, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Calibrating'),
(243071, 0, 3, 4, 64, 0, 0, 0, 0, 33, 243066, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On click while focus 2 calibrates - Credit the pair'),
(243071, 0, 4, 5, 61, 0, 0, 0, 0, 33, 239477, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Credit the connection'),
(243071, 0, 5, 6, 61, 0, 0, 0, 0, 28, 1232059, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Drop the other calibration'),
(243071, 0, 6, 0, 61, 0, 0, 0, 0, 134, 1232058, 2, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Calibrating'),
(243071, 0, 7, 8, 64, 0, 0, 0, 0, 33, 243068, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On click while focus 3 calibrates - Credit the pair'),
(243071, 0, 8, 9, 61, 0, 0, 0, 0, 33, 239477, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Credit the connection'),
(243071, 0, 9, 10, 61, 0, 0, 0, 0, 28, 1232060, 0, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Drop the other calibration'),
(243071, 0, 10, 0, 61, 0, 0, 0, 0, 134, 1232058, 2, 0, 7, 0, 0, 'Shadow Focus 1 - On link - Calibrating'),
(243070, 0, 0, 1, 64, 0, 0, 0, 0, 28, 1232058, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On click, nothing to connect - Drop the other calibration'),
(243070, 0, 1, 2, 61, 0, 0, 0, 0, 28, 1232060, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Drop the other calibration'),
(243070, 0, 2, 0, 61, 0, 0, 0, 0, 134, 1232059, 2, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Calibrating'),
(243070, 0, 3, 4, 64, 0, 0, 0, 0, 33, 243066, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On click while focus 1 calibrates - Credit the pair'),
(243070, 0, 4, 5, 61, 0, 0, 0, 0, 33, 239477, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Credit the connection'),
(243070, 0, 5, 6, 61, 0, 0, 0, 0, 28, 1232058, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Drop the other calibration'),
(243070, 0, 6, 0, 61, 0, 0, 0, 0, 134, 1232059, 2, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Calibrating'),
(243070, 0, 7, 8, 64, 0, 0, 0, 0, 33, 243067, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On click while focus 3 calibrates - Credit the pair'),
(243070, 0, 8, 9, 61, 0, 0, 0, 0, 33, 239477, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Credit the connection'),
(243070, 0, 9, 10, 61, 0, 0, 0, 0, 28, 1232060, 0, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Drop the other calibration'),
(243070, 0, 10, 0, 61, 0, 0, 0, 0, 134, 1232059, 2, 0, 7, 0, 0, 'Shadow Focus 2 - On link - Calibrating'),
(239479, 0, 0, 1, 64, 0, 0, 0, 0, 28, 1232058, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On click, nothing to connect - Drop the other calibration'),
(239479, 0, 1, 2, 61, 0, 0, 0, 0, 28, 1232059, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Drop the other calibration'),
(239479, 0, 2, 0, 61, 0, 0, 0, 0, 134, 1232060, 2, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Calibrating'),
(239479, 0, 3, 4, 64, 0, 0, 0, 0, 33, 243068, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On click while focus 1 calibrates - Credit the pair'),
(239479, 0, 4, 5, 61, 0, 0, 0, 0, 33, 239477, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Credit the connection'),
(239479, 0, 5, 6, 61, 0, 0, 0, 0, 28, 1232058, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Drop the other calibration'),
(239479, 0, 6, 0, 61, 0, 0, 0, 0, 134, 1232060, 2, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Calibrating'),
(239479, 0, 7, 8, 64, 0, 0, 0, 0, 33, 243067, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On click while focus 2 calibrates - Credit the pair'),
(239479, 0, 8, 9, 61, 0, 0, 0, 0, 33, 239477, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Credit the connection'),
(239479, 0, 9, 10, 61, 0, 0, 0, 0, 28, 1232059, 0, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Drop the other calibration'),
(239479, 0, 10, 0, 61, 0, 0, 0, 0, 134, 1232060, 2, 0, 7, 0, 0, 'Shadow Focus 3 - On link - Calibrating');

-- The portal counts as entered by the click that opens it, once the foci are connected; its spell teleports.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=504395;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=504395;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(504395, 1, 0, 0, 64, 0, 0, 0, 0, 33, 239600, 0, 0, 7, 0, 0, 'Portal to Voidstorm - On use - Credit the portal of No Fear of the Dark');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=1 AND `SourceEntry`=504395;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 504395, 1, 0, 48, 0, 458756, 0, 3, 0, '', 'Portal to Voidstorm - credit once the three foci are connected');
