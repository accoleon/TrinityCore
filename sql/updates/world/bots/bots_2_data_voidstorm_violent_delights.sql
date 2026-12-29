-- These Violent Delights (90873): the Master's Prospects and Ethereal Prospects freed by the Relic of Liberation (1236645), and the
-- three Unwilling Summons sent home by a click.
-- Points: on the navmesh inside the quest_poi area; the summons at the Zygor rows. Estimates: the number and places of the
-- prospects, the respawns.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=244768 AND `SourceEntry`=1237589 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 244768, 1237589, 0, 0, 47, 0, 90873, 8, 0, 0, '', '244768 click - quest 90873 in progress and the objective open'),
(18, 244768, 1237589, 0, 0, 48, 0, 461929, 0, 3, 1, '', '244768 click - quest 90873 in progress and the objective open');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988208 AND 99988228;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988208, 244769, 2771, 2727.7, 306.1, -108.77, 0.2, 45, 0, 0),
(99988209, 244769, 2771, 2780, 88, -106.28, 1.9, 45, 0, 0),
(99988210, 244769, 2771, 2888, 509, -106.56, 3.6, 45, 0, 0),
(99988211, 244769, 2771, 2833, 501, -103.69, 5.3, 45, 0, 0),
(99988212, 244769, 2771, 2709, 409, -107.88, 0.72, 45, 0, 0),
(99988213, 244769, 2771, 2645, 326, -106.82, 2.42, 45, 0, 0),
(99988214, 244769, 2771, 2654, 287, -111.22, 4.12, 45, 0, 0),
(99988215, 244769, 2771, 2884.3, 494.0, -107.13, 5.82, 45, 0, 0),
(99988216, 244769, 2771, 2634.3, 303.6, -109.42, 1.24, 45, 0, 0),
(99988217, 244769, 2771, 2661.1, 323.1, -108.41, 2.94, 45, 0, 0),
(99988218, 244769, 2771, 2833.4, 143.9, -108.08, 4.64, 45, 0, 0),
(99988219, 244769, 2771, 2779.1, 102.5, -102.87, 0.06, 45, 0, 0),
(99988220, 245916, 2771, 2839.4, 124.2, -102.5, 1.76, 45, 0, 0),
(99988221, 245916, 2771, 2839.7, 518.5, -103.38, 3.46, 45, 0, 0),
(99988222, 245916, 2771, 2680.2, 273.0, -110.58, 5.16, 45, 0, 0),
(99988223, 245916, 2771, 2740.1, 290.6, -108.36, 0.58, 45, 0, 0),
(99988224, 245916, 2771, 2797.2, 147.5, -99.3, 2.28, 45, 0, 0),
(99988225, 245916, 2771, 2745.7, 321.4, -109.44, 3.98, 45, 0, 0),
(99988226, 244768, 2771, 2741.3, 492.2, -94.18, 5.68, 30, 0, 0),
(99988227, 244768, 2771, 2654.6, 287, -111.23, 1.1, 30, 0, 0),
(99988228, 244768, 2771, 2647.6, 100.9, -99.08, 2.8, 30, 0, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=244769;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=245916;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=244768;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=244768;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (244768);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(244768, 1237589, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (244768, 244769, 245916);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(244769, 0, 0, 1, 8, 1236645, 0, 0, 0, 0, 33, 244769, 0, 7, 0, 0, 0, 0, 'Master\'s Prospect - Hit by the Relic of Liberation - Credit'),
(244769, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 45, 1, 0, 0, 0, 0, 'Master\'s Prospect - Linked - Despawn and respawn'),
(245916, 0, 0, 1, 8, 1236645, 0, 0, 0, 0, 33, 244769, 0, 7, 0, 0, 0, 0, 'Ethereal Prospect - Hit by the Relic of Liberation - Credit'),
(245916, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 45, 1, 0, 0, 0, 0, 'Ethereal Prospect - Linked - Despawn and respawn'),
(244768, 0, 0, 1, 8, 1237589, 0, 0, 0, 0, 33, 244694, 0, 7, 0, 0, 0, 0, 'Unwilling Summon - Sent home - Credit'),
(244768, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=3 AND `SourceEntry`=1236645;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(13, 3, 1236645, 0, 0, 31, 0, 3, 244769, 0, 'Relic of Liberation - targets Master\'s Prospect'),
(13, 3, 1236645, 0, 1, 31, 0, 3, 245916, 0, 'Relic of Liberation - targets Ethereal Prospect');
