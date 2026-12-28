-- Light Stroll (92736): the four clues between the Luminescent Corpse and Hannan. The objects' own spells give the hidden
-- credit of the first three, a click on the Fallen Potatoad gives the fourth, and each found clue counts in the log.

DELETE FROM `gameobject` WHERE `guid` IN (99861020, 99861021, 99861022);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99861020, 618300, 2694, 15355, -704.1, 485.6, 1226.49, 0, 0, 1, 60, 255, 1),
(99861021, 614157, 2694, 15355, -768.7, 486.4, 1240.34, 0, 0, 1, 60, 255, 1),
(99861022, 618309, 2694, 15355, -837.9, 456.9, 1253.23, 0, 0, 1, 60, 255, 1);

DELETE FROM `creature` WHERE `guid`=99861020;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99861020, 256243, 2694, 15355, -877.2, 425, 1263.74, 2.6, 60, 0, 0);

DELETE FROM `creature_template_addon` WHERE `entry`=256243;
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES
(256243, 7);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=256243;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=256243;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(256243, 1285657, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=256243;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 256243, 1285657, 0, 0, 47, 0, 92736, 8, 0, 0, '', 'Fallen Potatoad spell click: quest taken and not complete'),
(18, 256243, 1285657, 0, 0, 48, 0, 468089, 0, 1, 0, '', 'Fallen Potatoad spell click: third clue found');

DELETE FROM `quest_template_addon` WHERE `ID`=92736;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(92736, 'SmartQuest');

DELETE FROM `smart_scripts` WHERE `entryorguid`=92736 AND `source_type`=5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(92736, 5, 0, 0, 48, 0, 468088, 0, 33, 260059, 0, 0, 7, 0, 0, 'Light Stroll - First clue found - Credit Clue Found'),
(92736, 5, 1, 0, 48, 0, 466844, 0, 33, 260059, 0, 0, 7, 0, 0, 'Light Stroll - Second clue found - Credit Clue Found'),
(92736, 5, 2, 0, 48, 0, 468089, 0, 33, 260059, 0, 0, 7, 0, 0, 'Light Stroll - Third clue found - Credit Clue Found'),
(92736, 5, 3, 0, 48, 0, 467303, 0, 33, 260059, 0, 0, 7, 0, 0, 'Light Stroll - Fourth clue found - Credit Clue Found');
