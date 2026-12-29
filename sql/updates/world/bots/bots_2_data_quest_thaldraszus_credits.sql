-- Thaldraszus: the talks, clicks and arrivals whose credit no other row gives.
-- Eyes and Ears (66166): the Goblet on the inn's table is examined with a click.
-- Temporal Difficulties (66080): coming to Siaszerathel in the Flowing Forest finds the missing recruit.
-- Feels Like the First Time (66083): Andantenormu 190479 trains the player by the collector; the Time-Lost Artifact is returned by a click, which
-- ends the training. Its own spell stuns the user and nothing here ends that, so the click casts none.
-- If We Could Turn Back Time (66085): Siaszerathel 186843 answers by an option once the first rift is closed, Aeonormu by the option
-- at the end of his talk.
-- Where There's a Ward, There's a Way (70139): the two ward stones stand at the ends of their halls.
-- Options whose menu the world data lacks carry the guides' option ids. Estimates: the options' texts and the arrival's range.

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=190479;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (186843, 187504, 190290);
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=377124;
UPDATE `gameobject_template` SET `Data10`=0, `AIName`='SmartGameObjectAI' WHERE `entry`=376407;

DELETE FROM `creature` WHERE `guid` IN (99994300, 99994301);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99994300, 190290, 2444, -899.5, -2449, 1085.2, 0, 60),
(99994301, 190479, 2444, -1084.4, -2711.2, 1039.8, 3.6, 60);

DELETE FROM `gameobject` WHERE `guid` IN (99942300, 99942301, 99942302, 99942303);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99942300, 377124, 2444, 186.8, -880, 843.6, 0, 1, 10, 255, 1),
(99942301, 376407, 2444, -1089.8, -2717.3, 1040, 0, 1, 10, 255, 1),
(99942302, 380872, 2444, 512, -2171.6, 788.3, 0, 1, 10, 255, 1),
(99942303, 379662, 2444, -32.8, -2198.9, 788.3, 0, 1, 10, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (186843, 190479);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(186843, 10186843),
(190479, 10190479);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10186843, 10190479);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10186843, 16777215),
(10190479, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10186843, 10190479);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10186843, 56086, 0, 'What are you looking at?', 1),
(10190479, 55340, 0, 'I''m ready to begin the training.', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (186843, 187504, 190290, 190479);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (376407, 377124);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190290, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 190290, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Missing recruit - Player within 20 yd - Credit'),
(190479, 0, 0, 1, 62, 10190479, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Andantenormu - On option - Close gossip'),
(190479, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 190474, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Andantenormu - Linked - Credit'),
(186843, 0, 0, 1, 62, 10186843, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Siaszerathel - On option - Close gossip'),
(186843, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 194573, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Siaszerathel - Linked - Credit'),
(187504, 0, 0, 1, 62, 28202, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Aeonormu - On option - Close gossip'),
(187504, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 190835, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Aeonormu - Linked - Credit'),
(377124, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 189967, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Goblet - On use - Credit'),
(376407, 1, 0, 1, 64, 0, 0, 0, 0, 0, 33, 190477, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Time-Lost Artifact - On use - Credit'),
(376407, 1, 1, 0, 61, 0, 0, 0, 0, 0, 33, 190478, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Time-Lost Artifact - Linked - Credit the restored timeline');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10186843 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10190479 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=190290 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10186843, 0, 0, 0, 9, 0, 66085, 0, 0, 0, '', 'Siaszerathel - while the quest is taken'),
(15, 10186843, 0, 0, 0, 48, 0, 423987, 0, 1, 0, '', 'Siaszerathel - once the first rift is closed'),
(15, 10186843, 0, 0, 0, 48, 0, 430141, 0, 0, 0, '', 'Siaszerathel - until credited'),
(15, 10190479, 0, 0, 0, 9, 0, 66083, 0, 0, 0, '', 'Andantenormu - while the quest is taken'),
(15, 10190479, 0, 0, 0, 48, 0, 427785, 0, 0, 0, '', 'Andantenormu - until credited'),
(22, 1, 190290, 0, 0, 9, 0, 66080, 0, 0, 0, '', 'Missing recruit - while the quest is taken'),
(22, 1, 190290, 0, 0, 48, 0, 427626, 0, 0, 0, '', 'Missing recruit - until credited');
