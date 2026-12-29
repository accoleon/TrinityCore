-- The Conquered Heroes (91145): the place of the lost squad, its three bodies and Callum Ashvow, where Knight Anais is caught up with.
-- Points: Zygor and quest_poi_points. Ground z: the navmesh floor. Estimates: the ranges, the poses, the click's spell (Investigating).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=245982 AND `SourceEntry`=1241813 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=245987 AND `SourceEntry`=1241813 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=252590 AND `SourceEntry`=1241813 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=246033 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=253427 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=245982 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=245987 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=246033 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=252590 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 253427, 0, 0, 47, 0, 91145, 8, 0, 0, '', '253427 credits by approach - quest 91145 in progress'),
(22, 1, 253427, 0, 0, 48, 0, 462313, 0, 0, 0, '', '253427 credits by approach - quest 91145 in progress'),
(18, 245982, 1241813, 0, 0, 47, 0, 91145, 8, 0, 0, '', '245982 click - quest 91145 in progress and the objective open'),
(18, 245982, 1241813, 0, 0, 48, 0, 465731, 0, 1, 1, '', '245982 click - quest 91145 in progress and the objective open'),
(32, 5, 245982, 0, 0, 47, 0, 91145, 8, 0, 0, '', 'Confessor Revik - visible while The Conquered Heroes is in progress'),
(18, 252590, 1241813, 0, 0, 47, 0, 91145, 8, 0, 0, '', '252590 click - quest 91145 in progress and the objective open'),
(18, 252590, 1241813, 0, 0, 48, 0, 465733, 0, 1, 1, '', '252590 click - quest 91145 in progress and the objective open'),
(32, 5, 252590, 0, 0, 47, 0, 91145, 8, 0, 0, '', 'Scout Danna - visible while The Conquered Heroes is in progress'),
(18, 245987, 1241813, 0, 0, 47, 0, 91145, 8, 0, 0, '', '245987 click - quest 91145 in progress and the objective open'),
(18, 245987, 1241813, 0, 0, 48, 0, 465732, 0, 1, 1, '', '245987 click - quest 91145 in progress and the objective open'),
(32, 5, 245987, 0, 0, 47, 0, 91145, 8, 0, 0, '', 'Knight Riandron - visible while The Conquered Heroes is in progress'),
(22, 1, 246033, 0, 0, 47, 0, 91145, 8, 0, 0, '', '246033 credits by approach - quest 91145 in progress'),
(22, 1, 246033, 0, 0, 48, 0, 465287, 0, 0, 0, '', '246033 credits by approach - quest 91145 in progress'),
(32, 5, 246033, 0, 0, 47, 0, 91145, 8, 0, 0, '', 'Callum Ashvow - visible while The Conquered Heroes is in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988178 AND 99988182;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988178, 253427, 2771, 1822.1, 46.3, -330.43, 0, 30, 0, 0),
(99988179, 245982, 2771, 1822.1, 46.3, -330.43, 1.2, 20, 0, 0),
(99988180, 252590, 2771, 1841.1, 29, -325.43, 1.2, 20, 0, 0),
(99988181, 245987, 2771, 1859.4, 41.2, -325.12, 1.2, 20, 0, 0),
(99988182, 246033, 2771, 1961.2, 20.9, -327.13, 3.1, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=253427;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=253427;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=245982;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=245982;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=252590;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=252590;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=245987;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=245987;
DELETE FROM `creature_template_addon` WHERE `entry` IN (245982, 252590, 245987);
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES (245982, 7), (252590, 7), (245987, 7);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=246033;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (245982, 252590, 245987);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(245982, 1241813, 1),
(252590, 1241813, 1),
(245987, 1241813, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (245982, 245987, 246033, 252590, 253427);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(253427, 0, 0, 0, 10, 2, 30, 0, 0, 1, 33, 253427, 0, 7, 0, 0, 0, 0, 'Player within 30 yd - Credit'),
(245982, 0, 0, 0, 73, 0, 0, 0, 0, 0, 33, 253354, 0, 7, 0, 0, 0, 0, 'Confessor Revik - Investigated - Credit'),
(252590, 0, 0, 0, 73, 0, 0, 0, 0, 0, 33, 253354, 0, 7, 0, 0, 0, 0, 'Scout Danna - Investigated - Credit'),
(245987, 0, 0, 0, 73, 0, 0, 0, 0, 0, 33, 253354, 0, 7, 0, 0, 0, 0, 'Knight Riandron - Investigated - Credit'),
(246033, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 246033, 0, 7, 0, 0, 0, 0, 'Player within 20 yd - Credit');
