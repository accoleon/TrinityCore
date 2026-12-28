-- Flicker in the Dark (86542), Voidstorm: T'era fights only the players who are to subdue her. She is subdued at 30% of
-- her health and does not die; Lothraxion, Arator and Alleria Windrunner join the fight when she is attacked.

-- T'era (spawn 99580014) and her opponents: phase 23677, from the 15th Dark Splinter until T'era is subdued
-- (its phase_area row is in bots_2_data_prey_hunt_creatures.sql, with the area's other phases)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=23677 AND `SourceEntry`=15458;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ScriptName`, `Comment`) VALUES
(26, 23677, 15458, 0, 0, 48, 0, 459120, 0, 15, 0, '', 'Flicker in the Dark - 15 Dark Splinters slain'),
(26, 23677, 15458, 0, 0, 48, 0, 459121, 0, 0, 0, '', 'Flicker in the Dark - T\'era not subdued');

-- The two objectives of the phase's conditions re-evaluate the player's phases when they complete
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (459120, 459121);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `UpdatePhaseShift`) VALUES
(459120, 1),
(459121, 1);

-- Wowhead map points 38.8,85.2 and 38.9,85.3
DELETE FROM `creature` WHERE `guid` IN (99816670, 99816671, 99816672);
INSERT INTO `creature` (`guid`, `id`, `map`, `PhaseId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99816670, 240230, 2771, 23677, 0, -120.1, 855.6, -350.6, 2.48, 30),
(99816671, 240231, 2771, 23677, 1, -117.1, 849.8, -350.9, 2.42, 30),
(99816672, 240232, 2771, 23677, 1, -128.2, 846.9, -350.5, 2.15, 30);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (240230, 240231, 240232, 240272);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (240230, 240231, 240232, 240272);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(240272, 0, 0, 1, 4, 0, 0, 0, 0, 0, 42, 0, 25, 1, 0, 0, 'T\'era - On Aggro - Set Invincibility Hp 25%'),
(240272, 0, 1, 2, 61, 0, 0, 0, 0, 0, 45, 1, 1, 11, 240230, 60, 'T\'era - On Aggro - Set Data 1 1 on Lothraxion'),
(240272, 0, 2, 3, 61, 0, 0, 0, 0, 0, 45, 1, 1, 11, 240231, 60, 'T\'era - On Aggro - Set Data 1 1 on Arator'),
(240272, 0, 3, 0, 61, 0, 0, 0, 0, 0, 45, 1, 1, 11, 240232, 60, 'T\'era - On Aggro - Set Data 1 1 on Alleria Windrunner'),
(240272, 0, 4, 5, 2, 1, 0, 30, 0, 0, 33, 240524, 0, 0, 0, 0, 'T\'era - Between 0-30% Health - Quest Credit \'Flicker in the Dark\' (T\'era subdued)'),
(240272, 0, 5, 0, 61, 0, 0, 0, 0, 0, 41, 500, 20, 1, 0, 0, 'T\'era - Between 0-30% Health - Force Despawn'),
(240230, 0, 0, 1, 38, 0, 1, 1, 0, 0, 2, 1665, 0, 1, 0, 0, 'Lothraxion - On Data Set 1 1 - Set Faction 1665'),
(240230, 0, 1, 2, 61, 0, 0, 0, 0, 0, 42, 0, 20, 1, 0, 0, 'Lothraxion - On Data Set 1 1 - Set Invincibility Hp 20%'),
(240230, 0, 2, 0, 61, 0, 0, 0, 0, 0, 49, 0, 0, 19, 240272, 80, 'Lothraxion - On Data Set 1 1 - Attack Start T\'era'),
(240230, 0, 3, 0, 7, 0, 0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 'Lothraxion - On Evade - Restore Faction'),
(240231, 0, 0, 1, 38, 0, 1, 1, 0, 0, 2, 1665, 0, 1, 0, 0, 'Arator - On Data Set 1 1 - Set Faction 1665'),
(240231, 0, 1, 2, 61, 0, 0, 0, 0, 0, 42, 0, 20, 1, 0, 0, 'Arator - On Data Set 1 1 - Set Invincibility Hp 20%'),
(240231, 0, 2, 0, 61, 0, 0, 0, 0, 0, 49, 0, 0, 19, 240272, 80, 'Arator - On Data Set 1 1 - Attack Start T\'era'),
(240231, 0, 3, 0, 7, 0, 0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 'Arator - On Evade - Restore Faction'),
(240232, 0, 0, 1, 38, 0, 1, 1, 0, 0, 2, 1665, 0, 1, 0, 0, 'Alleria Windrunner - On Data Set 1 1 - Set Faction 1665'),
(240232, 0, 1, 2, 61, 0, 0, 0, 0, 0, 42, 0, 20, 1, 0, 0, 'Alleria Windrunner - On Data Set 1 1 - Set Invincibility Hp 20%'),
(240232, 0, 2, 0, 61, 0, 0, 0, 0, 0, 49, 0, 0, 19, 240272, 80, 'Alleria Windrunner - On Data Set 1 1 - Attack Start T\'era'),
(240232, 0, 3, 0, 7, 0, 0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 'Alleria Windrunner - On Evade - Restore Faction');
