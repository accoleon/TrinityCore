-- Let It In (92158): the Insidious Reflection of Claw's Edge and the Weakened Entity it leaves behind, caught by a click.
-- Points: quest_poi_points and Zygor. Ground z: the navmesh floor. Level scaling: the zone's (3321). Estimates: the respawns, the wander
-- distance, and the reflection standing there in place of coming to a player who feigns death.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=251282 AND `SourceEntry`=1249075 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=248810 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=251282 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(32, 5, 248810, 0, 0, 47, 0, 92158, 8, 0, 0, '', 'Insidious Reflection - visible until defeated in Let It In'),
(32, 5, 248810, 0, 0, 48, 0, 464309, 0, 0, 0, '', 'Insidious Reflection - visible until defeated in Let It In'),
(18, 251282, 1249075, 0, 0, 47, 0, 92158, 8, 0, 0, '', '251282 click - quest 92158 in progress and the objective open'),
(18, 251282, 1249075, 0, 0, 48, 0, 466839, 0, 1, 1, '', '251282 click - quest 92158 in progress and the objective open'),
(32, 5, 251282, 0, 0, 47, 0, 92158, 8, 0, 0, '', 'Weakened Entity - visible once the reflection is defeated, until caught'),
(32, 5, 251282, 0, 0, 48, 0, 464309, 0, 1, 0, '', 'Weakened Entity - visible once the reflection is defeated, until caught'),
(32, 5, 251282, 0, 0, 48, 0, 466839, 0, 0, 0, '', 'Weakened Entity - visible once the reflection is defeated, until caught');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988194 AND 99988195;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988194, 248810, 2771, 3516, -1151.7, -80.01, 2.0, 60, 0, 0),
(99988195, 251282, 2771, 3507.9, -1154.9, -79.32, 2.0, 20, 4, 1);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry`=248810;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321, `HealthScalingExpansion`=11 WHERE `Entry`=248810 AND `DifficultyID`=0;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=251282;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=251282;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (251282);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(251282, 1249075, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (251282);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(251282, 0, 0, 0, 8, 1249075, 0, 0, 0, 0, 33, 251282, 0, 7, 0, 0, 0, 0, 'Weakened Entity - Caught - Credit');
