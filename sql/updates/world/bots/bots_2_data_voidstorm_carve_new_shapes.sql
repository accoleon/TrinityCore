-- And Carve New Shapes (92607): Orin Straylight (254009) is freed from his shade by a click of the Shadow Chisel.
-- Point: Zygor. Ground z: the navmesh floor. Estimates: the orientation, the respawn.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=1260707 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=254009 AND `SourceEntry`=1260707 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=254009 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 254009, 1260707, 0, 0, 47, 0, 92607, 8, 0, 0, '', '254009 click - quest 92607 in progress and the objective open'),
(18, 254009, 1260707, 0, 0, 48, 0, 465443, 0, 1, 1, '', '254009 click - quest 92607 in progress and the objective open'),
(13, 1, 1260707, 0, 0, 31, 0, 3, 254009, 0, 0, '', 'Shadow Chisel - targets Orin Straylight 254009'),
(32, 5, 254009, 0, 0, 47, 0, 92607, 8, 0, 0, '', 'Orin Straylight - visible until freed in And Carve New Shapes'),
(32, 5, 254009, 0, 0, 48, 0, 465443, 0, 0, 0, '', 'Orin Straylight - visible until freed in And Carve New Shapes');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988114 AND 99988114;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988114, 254009, 2771, 4293.5, 482, -219.4, 1.0, 20, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=254009;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=254009;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (254009);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(254009, 1260707, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (254009);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(254009, 0, 0, 0, 8, 1260707, 0, 0, 0, 0, 33, 254009, 0, 7, 0, 0, 0, 0, 'Orin Straylight - Freed - Credit');
