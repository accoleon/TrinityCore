-- Smothered in the Crib (91339): Invasive Offspring and Netherhunter Hatchlings, drained by a click.
-- Points: on the navmesh around the three Zygor rows and the quest_poi area. Estimates: the number, the places, the respawn, the
-- click's spell (Siphoning), the name of the credit entry (247158), which no data gives.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=246641 AND `SourceEntry`=1231833 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=246642 AND `SourceEntry`=1231833 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 246642, 1231833, 0, 0, 47, 0, 91339, 8, 0, 0, '', '246642 click - quest 91339 in progress and the objective open'),
(18, 246642, 1231833, 0, 0, 48, 0, 462791, 0, 9, 1, '', '246642 click - quest 91339 in progress and the objective open'),
(18, 246641, 1231833, 0, 0, 47, 0, 91339, 8, 0, 0, '', '246641 click - quest 91339 in progress and the objective open'),
(18, 246641, 1231833, 0, 0, 48, 0, 462791, 0, 9, 1, '', '246641 click - quest 91339 in progress and the objective open');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988155 AND 99988172;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988155, 246642, 2771, 324.2, -196.8, -422.78, 0.4, 30, 2, 1),
(99988156, 246642, 2771, 347.2, -201.2, -421.97, 2.1, 30, 2, 1),
(99988157, 246642, 2771, 341.1, -201.4, -424.33, 3.8, 30, 2, 1),
(99988158, 246642, 2771, 326.1, -190.4, -422.82, 5.5, 30, 2, 1),
(99988159, 246642, 2771, 332.9, -189.7, -423.12, 0.92, 30, 2, 1),
(99988160, 246641, 2771, 412.3, -149, -417.73, 2.62, 30, 2, 1),
(99988161, 246641, 2771, 407.6, -135.1, -420.72, 4.32, 30, 2, 1),
(99988162, 246641, 2771, 423.3, -150.7, -419.53, 6.02, 30, 2, 1),
(99988163, 246641, 2771, 402.3, -157.0, -419.19, 1.44, 30, 2, 1),
(99988164, 246641, 2771, 422.7, -156.1, -419.74, 3.14, 30, 2, 1),
(99988165, 246641, 2771, 445.5, -33.1, -367.95, 4.84, 30, 2, 1),
(99988166, 246641, 2771, 440.8, -37.2, -367.85, 0.26, 30, 2, 1),
(99988167, 246641, 2771, 448.2, -27.1, -368.03, 1.96, 30, 2, 1),
(99988168, 246641, 2771, 450.6, -35.2, -367.37, 3.66, 30, 2, 1),
(99988169, 246641, 2771, 455.7, -30.4, -368.38, 5.36, 30, 2, 1),
(99988170, 246641, 2771, 361, 68, -402.58, 0.78, 30, 2, 1),
(99988171, 246641, 2771, 181, 10, -366.36, 2.48, 30, 2, 1),
(99988172, 246641, 2771, 356.8, 60.6, -402.83, 4.18, 30, 2, 1);

DELETE FROM `creature_template` WHERE `entry`=247158;
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `type`, `unit_class`, `unit_flags`, `flags_extra`) VALUES (247158, 'Smothered in the Crib Credit', 35, 10, 1, 33554944, 128);
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=246642;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=246642;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=246641;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=246641;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (246642, 246641);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(246642, 1231833, 1),
(246641, 1231833, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (246641, 246642);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(246642, 0, 0, 1, 8, 1231833, 0, 0, 0, 0, 33, 247158, 0, 7, 0, 0, 0, 0, 'Invasive Offspring - Drained - Credit'),
(246642, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn'),
(246641, 0, 0, 1, 8, 1231833, 0, 0, 0, 0, 33, 247158, 0, 7, 0, 0, 0, 0, 'Netherhunter Hatchling - Drained - Credit'),
(246641, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn');
