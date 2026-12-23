-- The Isle of Quel'Danas of the Midnight introduction (map 2858).

-- Three wounded defenders stand on the plaza, not under its floor.
UPDATE `creature` SET `position_z` = 53.81 WHERE `guid` IN (99400769, 99400771) AND `id` = 238756;
UPDATE `creature` SET `position_z` = 53.81 WHERE `guid` = 99400772 AND `id` = 239455;

-- Every character of the introduction kills the same named targets: they are back within a minute, the counted enemies within two.
UPDATE `creature` SET `spawntimesecs` = 60 WHERE `map` = 2858 AND `spawntimesecs` > 60 AND `id` IN (240478, 240598, 240600, 240601, 240892, 246317);
UPDATE `creature` SET `spawntimesecs` = 60 WHERE `map` = 2858 AND `spawntimesecs` > 60 AND `id` IN (240915, 240921, 240950, 240958, 240963, 240965, 241012);
UPDATE `creature` SET `spawntimesecs` = 120 WHERE `map` = 2858 AND `spawntimesecs` > 120
  AND `id` IN (238186, 238855, 238856, 238872, 241617, 244047, 244053, 245706, 245707, 259731);

-- The defenders and civilians a character rouses vanish with the click: every character of the introduction needs a dozen.
UPDATE `creature` SET `spawntimesecs` = 60 WHERE `map` = 2858 AND `spawntimesecs` > 60
  AND `id` IN (238756, 239455, 240543, 240068, 240073, 240074, 240075, 240125, 240152, 240156);

-- Five of the civilians stand in a house whose door the navmesh does not open: they flee in the street with the others.
UPDATE `creature` SET `position_x` = 11004.0, `position_y` = -4181.5, `position_z` = 17.46 WHERE `guid` = 99400780 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 10994.5, `position_y` = -4183.0, `position_z` = 17.46 WHERE `guid` = 99400785 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 11001.5, `position_y` = -4177.5, `position_z` = 17.46 WHERE `guid` = 99400786 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 10990.5, `position_y` = -4176.5, `position_z` = 17.46 WHERE `guid` = 99400789 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 10999.0, `position_y` = -4171.5, `position_z` = 17.46 WHERE `guid` = 99400803 AND `map` = 2858;

-- The rescued civilians come back as fast as their spawns say, not on the 300 s their despawn forced.
UPDATE `smart_scripts` SET `action_param2` = 60 WHERE `entryorguid` IN (240068, 240073, 240074, 240075, 240125, 240152, 240156, 240543) AND `source_type` = 0 AND `action_type` = 41 AND `action_param2` = 300;

-- Civilians beside Gloomstress, where the rescue goes on.
DELETE FROM `creature` WHERE `guid` BETWEEN 99400900 AND 99400902;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99400900, 240068, 2858, 16182, '0', 26778, 10925.0, -4240.5, 19.22, 0.8, 60),
(99400901, 240068, 2858, 16182, '0', 26778, 10916.0, -4235.0, 19.09, 0.8, 60),
(99400902, 240068, 2858, 16182, '0', 26778, 10928.0, -4250.0, 20.06, 0.8, 60);

-- A Quel'Danas Sentinel is activated once: its click is closed to a player who has its own objective of Severing the Void (91274).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceEntry` = 1224587 AND `ConditionTypeOrReference` = 48
    AND `SourceGroup` IN (246227, 246239, 246245, 246251, 246255);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 246227, 1224587, 0, 0, 48, 0, 462345, 0, 0, 0, 0, 0, '', 'Quel''Danas Sentinel - not activated yet by the player'),
(18, 246239, 1224587, 0, 0, 48, 0, 462350, 0, 0, 0, 0, 0, '', 'Quel''Danas Sentinel - not activated yet by the player'),
(18, 246245, 1224587, 0, 0, 48, 0, 462351, 0, 0, 0, 0, 0, '', 'Quel''Danas Sentinel - not activated yet by the player'),
(18, 246251, 1224587, 0, 0, 48, 0, 462354, 0, 0, 0, 0, 0, '', 'Quel''Danas Sentinel - not activated yet by the player'),
(18, 246255, 1224587, 0, 0, 48, 0, 462355, 0, 0, 0, 0, 0, '', 'Quel''Danas Sentinel - not activated yet by the player');

-- The Void-Breach Pylon that came back after its fall takes attacks from a player beside it who has activated the five sentinels.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 246317 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 246317 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(246317, 0, 0, 0, 10, 0, 100, 0, 2, 40, 1000, 1000, 1, 144, 0, 1, 'Void-Breach Pylon - Player in sight with 5 sentinels activated - Becomes attackable');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 246317 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 246317, 0, 0, 48, 0, 462352, 0, 5, 0, 0, 0, '', 'Pylon unlock: the player has the 5th sentinel credit');
