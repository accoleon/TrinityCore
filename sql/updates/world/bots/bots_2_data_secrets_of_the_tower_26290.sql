-- Quest 26290 'Secrets of the Tower' (Westfall, Mortwake's Tower): QUEST_FLAGS_COMPLETION_EVENT, no objectives.
-- A player on 26290 (incomplete) under Potion of Shrouding 79528 who reaches the top floor of the tower
-- (AreaTrigger.db2 5994) sees Helix Gearbreaker 42655 report to the Shadowy Figure 42662 beside Helix's
-- Lumbering Oaf 42754; after the last line the player casts 'Quest Credit: 26290' 79534 (QUEST_COMPLETE 26290)
-- on itself. The three are summoned for that player only (PersonalSpawn) and despawn with a teleport visual.
-- Mercenary 42656: on aggro against a player on 26290, Agent Kearnen 7024 shoots it with Kill Shot 79525.
-- Trigger 5994 -> summon the Shadowy Figure (the player is the summoner and the scene's invoker)
-- The scene: the Shadowy Figure's timed action list. The credit's caster is the Shadowy Figure's summoner (the
-- player who entered the trigger, SMART_TARGET_OWNER_OR_SUMMONER): an action list started on JUST_SUMMONED has no
-- invoker (SmartAI::JustAppeared -> SmartScript::OnReset clears it, and timed actions are processed without one).
-- Mercenary 42656: Agent Kearnen's sniper shot when it engages a player on 26290; its melee is SmartAI's default

DELETE FROM `areatrigger_scripts` WHERE `entry`=5994;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(5994, 'SmartTrigger');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (5994, 42656);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 5994, 2, 0, 1, 0, 79528, 0, 0, '', 0, 'Mortwake\'s Tower trigger - invoker has aura \'Potion of Shrouding\''),
(22, 1, 5994, 2, 0, 29, 0, 42662, 40, 0, '', 1, 'Mortwake\'s Tower trigger - no Shadowy Figure within 40 yd (one scene at a time)'),
(22, 1, 5994, 2, 0, 47, 0, 26290, 8, 0, '', 0, 'Mortwake\'s Tower trigger - invoker has quest \'Secrets of the Tower\' incomplete'),
(22, 1, 42656, 0, 0, 47, 0, 26290, 8, 0, '', 0, 'Mercenary - invoker has quest \'Secrets of the Tower\' incomplete');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (42656, 42662);

DELETE FROM `creature_template_addon` WHERE `entry` IN (42655, 42662, 42754);
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(42655, '48143 69676'),
(42662, '48143 69676'),
(42754, '48143 69676');

DELETE FROM `creature_text` WHERE `CreatureID` IN (42655, 42662);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Emote`, `BroadcastTextId`, `comment`) VALUES
(42655, 0, 0, 'The gnolls have failed, mistress.', 12, 100, 1, 42536, 'Helix Gearbreaker - Secrets of the Tower'),
(42655, 1, 0, 'But mistress, the admiral is sti...', 12, 100, 1, 42538, 'Helix Gearbreaker - Secrets of the Tower'),
(42655, 2, 0, 'Yes, mistress.', 12, 100, 1, 42540, 'Helix Gearbreaker - Secrets of the Tower'),
(42655, 3, 0, 'Moonbrook, mistress?', 12, 100, 6, 42543, 'Helix Gearbreaker - Secrets of the Tower'),
(42662, 0, 0, 'They provided the distraction I required. We continue as planned.', 12, 100, 1, 42537, 'Shadowy Figure - Secrets of the Tower'),
(42662, 1, 0, 'We will free the admiral during the dawning.', 12, 100, 1, 42539, 'Shadowy Figure - Secrets of the Tower'),
(42662, 2, 0, 'Judgment day is soon upon us, Helix.', 12, 100, 1, 42541, 'Shadowy Figure - Secrets of the Tower'),
(42662, 3, 0, 'Call for the people. I wish to speak to them one last time before the dawning.', 12, 100, 1, 42542, 'Shadowy Figure - Secrets of the Tower'),
(42662, 4, 0, 'Aye. Tonight.', 12, 100, 273, 42544, 'Shadowy Figure - Secrets of the Tower');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((5994, 2), (42656, 0), (42662, 0), (4266200, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(5994, 2, 0, 0, 46, 0, 0, 12, 42662, 3, 90000, 0, 1, 8, 0, -11138.659, 545.2, 70.3, 0.19, 'Mortwake\'s Tower top floor - On Trigger - Summon Shadowy Figure (personal, 90 s)'),
(42656, 0, 0, 0, 4, 0, 0, 86, 79525, 2, 19, 7024, 200, 1, 0, 0, 0, 0, 0, 'Mercenary - On Aggro - Agent Kearnen Casts \'Kill Shot\' on Self'),
(42662, 0, 0, 0, 54, 0, 0, 80, 4266200, 2, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - On Just Summoned - Run Action List (Mortwake\'s Tower scene)'),
(4266200, 9, 0, 0, 0, 0, 0, 146, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Uninteractible'),
(4266200, 9, 1, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Passive'),
(4266200, 9, 2, 0, 0, 0, 0, 12, 42754, 3, 90000, 1, 1, 8, 0, -11128.11, 547.52, 70.41, 3.32, 'Shadowy Figure - Actionlist - Summon Helix\'s Lumbering Oaf (personal, stored 1)'),
(4266200, 9, 3, 0, 0, 0, 0, 12, 42655, 3, 90000, 2, 1, 8, 0, -11128.9, 549.3, 70.41, 3.5, 'Shadowy Figure - Actionlist - Summon Helix Gearbreaker (personal, stored 2)'),
(4266200, 9, 4, 0, 0, 0, 0, 146, 1, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Uninteractible (Oaf)'),
(4266200, 9, 5, 0, 0, 0, 0, 146, 1, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Uninteractible (Helix)'),
(4266200, 9, 6, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Passive (Oaf)'),
(4266200, 9, 7, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Passive (Helix)'),
(4266200, 9, 8, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Set Walk'),
(4266200, 9, 9, 0, 0, 0, 0, 69, 1, 0, 1, 0, 0, 8, 0, -11131.71, 546.81, 70.38, 0, 'Shadowy Figure - Actionlist - Move To Helix'),
(4266200, 9, 10, 0, 0, 2000, 2000, 1, 0, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Helix Says Line 0'),
(4266200, 9, 11, 0, 0, 6000, 6000, 66, 0, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Face Helix'),
(4266200, 9, 12, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Say Line 0'),
(4266200, 9, 13, 0, 0, 6000, 6000, 1, 1, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Helix Says Line 1'),
(4266200, 9, 14, 0, 0, 6000, 6000, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Say Line 1'),
(4266200, 9, 15, 0, 0, 6000, 6000, 1, 2, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Helix Says Line 2'),
(4266200, 9, 16, 0, 0, 6000, 6000, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Say Line 2'),
(4266200, 9, 17, 0, 0, 6000, 6000, 1, 3, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Say Line 3'),
(4266200, 9, 18, 0, 0, 6000, 6000, 1, 3, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Helix Says Line 3'),
(4266200, 9, 19, 0, 0, 6000, 6000, 1, 4, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Say Line 4'),
(4266200, 9, 20, 0, 0, 2000, 2000, 86, 79534, 2, 23, 0, 0, 23, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Summoner Casts \'Quest Credit: 26290\' on Self'),
(4266200, 9, 21, 0, 0, 1000, 1000, 11, 64446, 2, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Cast \'Teleport Visual Only\''),
(4266200, 9, 22, 0, 0, 0, 0, 11, 64446, 2, 0, 0, 0, 12, 1, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Cast \'Teleport Visual Only\' (Oaf)'),
(4266200, 9, 23, 0, 0, 0, 0, 41, 1000, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Despawn Oaf'),
(4266200, 9, 24, 0, 0, 0, 0, 41, 1000, 0, 0, 0, 0, 12, 2, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Despawn Helix'),
(4266200, 9, 25, 0, 0, 0, 0, 41, 1000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Shadowy Figure - Actionlist - Despawn Self');
