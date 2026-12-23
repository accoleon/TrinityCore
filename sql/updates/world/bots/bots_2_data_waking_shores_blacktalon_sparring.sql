-- Sharp Practice (66078), the Blacktalon Avengers (187187) and Assassins (187189) around the Obsidian Bulwark.
-- Objective 423893 "Blacktalon tested" (kill credit 187158) is a spar: the gossip option 54628 "I'm here to test
-- your combat skills." of menu 27829 turns the Blacktalon hostile and it attacks the player; at 15% health it
-- yields - every player on its tap list gets kill credit 187158 - restores its faction and evades. It cannot
-- drop below 10% health while sparring, so a hard hit does not kill it.
-- Gossip menu, option and npc_text 16777339 (broadcast text 217003) from the LoreWalker TDB, VerifiedBuild 0.
-- The option shows while Sharp Practice is in the quest log and incomplete.
-- The spar replaces the gossip faction change (id 0) and the Avenger's credit on aggro (id 9); the combat casts stay.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=27829 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 27829, 0, 0, 0, 47, 0, 66078, 8, 0, '', 'Blacktalon - show gossip option 54628 while quest 66078 is incomplete');

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (187187, 187189);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (187187, 187189);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(187187, 27829),
(187189, 27829);

DELETE FROM `gossip_menu` WHERE `MenuID`=27829;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(27829, 16777339);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=27829;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `BoxText`) VALUES
(27829, 54628, 0, 'I\'m here to test your combat skills.', '');

DELETE FROM `npc_text` WHERE `ID`=16777339;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777339, 1, 217003);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND (`entryorguid`, `id`, `link`) IN ((187187, 0, 20), (187187, 20, 21), (187187, 21, 22), (187187, 22, 0), (187187, 23, 24), (187187, 24, 25), (187187, 26, 0), (187189, 0, 20), (187189, 20, 21), (187189, 21, 22), (187189, 22, 0), (187189, 23, 24), (187189, 24, 25), (187189, 26, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(187187, 0, 0, 20, 62, 27829, 0, 0, 0, 72, 0, 0, 7, 'Blacktalon Avenger - On gossip option 0 of menu 27829 selected - Close gossip'),
(187187, 0, 20, 21, 61, 0, 0, 0, 0, 2, 14, 0, 1, 'Blacktalon Avenger - Linked - Set faction 14'),
(187187, 0, 21, 22, 61, 0, 0, 0, 0, 42, 0, 10, 1, 'Blacktalon Avenger - Linked - Set invincibility at 10% health'),
(187187, 0, 22, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 'Blacktalon Avenger - Linked - Attack the gossip player'),
(187187, 0, 23, 24, 2, 0, 15, 1000, 1000, 33, 187158, 0, 1, 'Blacktalon Avenger - At 15% health - Give kill credit Blacktalon Avenger (187158) to the tap list'),
(187187, 0, 24, 25, 61, 0, 0, 0, 0, 2, 0, 0, 1, 'Blacktalon Avenger - Linked - Restore faction'),
(187187, 0, 26, 0, 7, 0, 0, 0, 0, 2, 0, 0, 1, 'Blacktalon Avenger - On evade - Restore faction'),
(187189, 0, 0, 20, 62, 27829, 0, 0, 0, 72, 0, 0, 7, 'Blacktalon Assassin - On gossip option 0 of menu 27829 selected - Close gossip'),
(187189, 0, 20, 21, 61, 0, 0, 0, 0, 2, 14, 0, 1, 'Blacktalon Assassin - Linked - Set faction 14'),
(187189, 0, 21, 22, 61, 0, 0, 0, 0, 42, 0, 10, 1, 'Blacktalon Assassin - Linked - Set invincibility at 10% health'),
(187189, 0, 22, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 'Blacktalon Assassin - Linked - Attack the gossip player'),
(187189, 0, 23, 24, 2, 0, 15, 1000, 1000, 33, 187158, 0, 1, 'Blacktalon Assassin - At 15% health - Give kill credit Blacktalon Avenger (187158) to the tap list'),
(187189, 0, 24, 25, 61, 0, 0, 0, 0, 2, 0, 0, 1, 'Blacktalon Assassin - Linked - Restore faction'),
(187189, 0, 26, 0, 7, 0, 0, 0, 0, 2, 0, 0, 1, 'Blacktalon Assassin - On evade - Restore faction');
