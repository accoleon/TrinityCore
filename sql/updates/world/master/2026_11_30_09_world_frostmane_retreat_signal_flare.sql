-- Item 1320: quest 25841 Strike From Above. Signal Flare (item 56048) casts spell 77488 (DUMMY, TARGET_UNIT_NEARBY_ENTRY, 20 yd):
-- the nearby-entry search needs a condition naming the two Frostmane Retreat bunnies, and each bunny's SmartAI credits its own
-- kill objective when the flare spell hits it.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 77488;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 77488, 0, 0, 31, 0, 3, 41372, 0, '', 0, 0, 0, '', 'Signal Flare: target Frostmane Retreat North'),
(13, 1, 77488, 0, 1, 31, 0, 3, 41373, 0, '', 0, 0, 0, '', 'Signal Flare: target Frostmane Retreat South');

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (41372, 41373);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (41372, 41373);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(41372, 0, 0, 0, 8, 0, 100, 0, 77488, 0, 0, 0, 0, 33, 41372, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Frostmane Retreat North - On spell hit Signal Flare - Quest credit'),
(41373, 0, 0, 0, 8, 0, 100, 0, 77488, 0, 0, 0, 0, 33, 41373, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Frostmane Retreat South - On spell hit Signal Flare - Quest credit');
