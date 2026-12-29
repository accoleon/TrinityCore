-- O Lonely Star (92603): Orin Straylight asleep (254113) is woken by a click; the one who talks (254114) stands up after.
-- Point: quest_poi_points and Zygor. Ground z: the navmesh floor. Estimates: the pose, the orientation, the respawn.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=1261063 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=254113 AND `SourceEntry`=1261063 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=254113 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=254114 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 254113, 1261063, 0, 0, 47, 0, 92603, 8, 0, 0, '', '254113 click - quest 92603 in progress and the objective open'),
(18, 254113, 1261063, 0, 0, 48, 0, 466229, 0, 1, 1, '', '254113 click - quest 92603 in progress and the objective open'),
(13, 1, 1261063, 0, 0, 31, 0, 3, 254113, 0, 0, '', 'Waking - targets Orin Straylight 254113'),
(32, 5, 254113, 0, 0, 47, 0, 92603, 8, 0, 0, '', 'Orin Straylight asleep - visible until woken in O Lonely Star'),
(32, 5, 254113, 0, 0, 48, 0, 466229, 0, 0, 0, '', 'Orin Straylight asleep - visible until woken in O Lonely Star'),
(32, 5, 254114, 0, 0, 47, 0, 92603, 8, 0, 0, '', 'Orin Straylight awake - visible once woken in O Lonely Star'),
(32, 5, 254114, 0, 0, 48, 0, 466229, 0, 1, 0, '', 'Orin Straylight awake - visible once woken in O Lonely Star');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988114 AND 99988114;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988114, 254113, 2771, 2841.2, 171.2, -109.1, 1.0, 20, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=254113;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=254113;
DELETE FROM `creature_template_addon` WHERE `entry`=254113;
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES (254113, 3);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (254113);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(254113, 1261063, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (254113);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(254113, 0, 0, 0, 8, 1261063, 0, 0, 0, 0, 33, 254113, 0, 7, 0, 0, 0, 0, 'Orin Straylight - Woken - Credit');
