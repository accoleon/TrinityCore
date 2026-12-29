-- The Fallen Wake (90922): the Familiar Shades and the Glowering Shade of the Gnawing Reach, freed by a click.
-- Points: quest_poi_points and Zygor. Ground z: the navmesh floor. Estimates: the click's spell (Freeing), the respawn; the attack at the Glowering Shade is not played.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=244981 AND `SourceEntry`=1259357 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=252455 AND `SourceEntry`=1259357 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=244981 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=252455 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 244981, 1259357, 0, 0, 47, 0, 90922, 8, 0, 0, '', '244981 click - quest 90922 in progress and the objective open'),
(18, 244981, 1259357, 0, 0, 48, 0, 464923, 0, 3, 1, '', '244981 click - quest 90922 in progress and the objective open'),
(18, 252455, 1259357, 0, 0, 47, 0, 90922, 8, 0, 0, '', '252455 click - quest 90922 in progress and the objective open'),
(18, 252455, 1259357, 0, 0, 48, 0, 465176, 0, 1, 1, '', '252455 click - quest 90922 in progress and the objective open'),
(32, 5, 244981, 0, 0, 47, 0, 90922, 8, 0, 0, '', 'Familiar Shade - visible while The Fallen Wake is in progress'),
(32, 5, 252455, 0, 0, 47, 0, 90922, 8, 0, 0, '', 'Glowering Shade - visible while The Fallen Wake is in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988188 AND 99988191;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988188, 244981, 2771, 1941.5, -1080.9, -454.44, 0.6, 30, 0, 0),
(99988189, 244981, 2771, 2393.1, -1141.9, -455.74, 2.3, 30, 0, 0),
(99988190, 244981, 2771, 2607.4, -904.9, -448.86, 4.0, 30, 0, 0),
(99988191, 252455, 2771, 2574.9, -329.1, -427.39, 1.5, 30, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=244981;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=244981;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=252455;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=252455;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (244981, 252455);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(244981, 1259357, 1),
(252455, 1259357, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (244981, 252455);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(244981, 0, 0, 1, 8, 1259357, 0, 0, 0, 0, 33, 244981, 0, 7, 0, 0, 0, 0, 'Familiar Shade - Freed - Credit'),
(244981, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn'),
(252455, 0, 0, 1, 8, 1259357, 0, 0, 0, 0, 33, 252455, 0, 7, 0, 0, 0, 0, 'Glowering Shade - Freed - Credit'),
(252455, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn');
