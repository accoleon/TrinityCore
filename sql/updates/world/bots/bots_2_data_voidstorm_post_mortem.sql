-- Post-Mortem (86544): the Overwhelmed Scouts of Locus Point take a click each, and the quest's hidden objective (255138)
-- is credited near Lothraxion and near Alleria Windrunner once Maella's report, the sequenced objective before it, is in: the quest
-- does not complete without it and nothing shows it to the player.
-- Points: the first three scouts stand at the Zygor rows, the others inside the quest_poi area. Ground z: the navmesh floor.
-- Estimates: the number of scouts, the respawn, the click's spell (Assisting), the places of the hidden credit,
-- the name of its creature entry, which no data gives.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=240546 AND `SourceEntry`=1232135 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=255138 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=240546 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 255138, 0, 0, 47, 0, 86544, 8, 0, 0, '', '255138 credits by approach - quest 86544 in progress'),
(22, 1, 255138, 0, 0, 48, 0, 466696, 0, 0, 0, '', '255138 credits by approach - quest 86544 in progress'),
(22, 1, 255138, 0, 0, 48, 0, 459483, 0, 1, 0, '', '255138 credits by approach - after the sequenced objective before it'),
(18, 240546, 1232135, 0, 0, 47, 0, 86544, 8, 0, 0, '', '240546 click - quest 86544 in progress and the objective open'),
(18, 240546, 1232135, 0, 0, 48, 0, 461215, 0, 3, 1, '', '240546 click - quest 86544 in progress and the objective open'),
(32, 5, 240546, 0, 0, 47, 0, 86544, 8, 0, 0, '', 'Overwhelmed Scout - visible while Post-Mortem is in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988100 AND 99988109;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988100, 240546, 2771, 599.5, 566.1, -241.82, 0.5, 20, 0, 0),
(99988101, 240546, 2771, 552, 520.4, -239.46, 2.2, 20, 0, 0),
(99988102, 240546, 2771, 542.5, 497, -238.86, 3.9, 20, 0, 0),
(99988103, 240546, 2771, 602, 622, -247.85, 5.6, 20, 0, 0),
(99988104, 240546, 2771, 651, 593, -255.39, 1.02, 20, 0, 0),
(99988105, 240546, 2771, 636.7, 488.1, -234.53, 2.72, 20, 0, 0),
(99988106, 240546, 2771, 628.2, 503.1, -237.21, 4.42, 20, 0, 0),
(99988107, 240546, 2771, 540.7, 526.2, -231.04, 6.12, 20, 0, 0),
(99988108, 255138, 2771, 653, 586, -255.7, 0, 30, 0, 0),
(99988109, 255138, 2771, 590, 560, -241.6, 0.0, 30, 0, 0);

DELETE FROM `creature_template` WHERE `entry`=255138;
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `type`, `unit_class`, `unit_flags`, `flags_extra`) VALUES (255138, 'Post-Mortem Hidden Credit', 35, 10, 1, 33554944, 128);
DELETE FROM `creature_template_model` WHERE `CreatureID`=255138;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES (255138, 0, 52318, 1, 1);
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=255138;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=255138;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=240546;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=240546;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (240546);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(240546, 1232135, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (240546, 255138);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(255138, 0, 0, 0, 10, 2, 30, 0, 0, 1, 33, 255138, 0, 7, 0, 0, 0, 0, 'Player within 30 yd - Credit'),
(240546, 0, 0, 1, 8, 1232135, 0, 0, 0, 0, 33, 240546, 0, 7, 0, 0, 0, 0, 'Overwhelmed Scout - Assisted - Credit'),
(240546, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 20, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn');
DELETE FROM `smart_scripts` WHERE `source_type`=5 AND `entryorguid`=86544;
DELETE FROM `quest_template_addon` WHERE `ID`=86544;
