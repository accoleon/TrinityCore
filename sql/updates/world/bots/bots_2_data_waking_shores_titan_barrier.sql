-- Quest 66442, Elementalist Taiyang 190352 at the titan barrier: his option 54908 "I'm ready." credits 190859 (the fire and
-- air orbs tested) and puts the client's extra action button on the player (aura 374745, override spell 374469 Test the
-- Orb of Primal Stone). That spell sends event 80819, which credits 189904 (barrier destroyed) and takes the button away.
-- The option stays until the quest is done, so a lost button can be had again. Taiyang's demonstration of the first two orbs
-- (about 40 s of dialogue) is not reproduced. His SmartAI rows are in the Dragon Isles smart script file.

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=190352;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190352, 9876012);

DELETE FROM `gossip_menu` WHERE `MenuID`=9876012;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876012, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=9876012;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876012, 54908, 0, 'I\'m ready.');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=9876012;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876012, 0, 0, 0, 47, 0, 66442, 8, 0, '', 'Taiyang: option 54908 while quest 66442 is incomplete');

DELETE FROM `event_script_names` WHERE `Id`=80819;
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(80819, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE `source_type`=3 AND `entryorguid`=80819;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(80819, 3, 0, 1, 87, 0, 0, 33, 189904, 0, 0, 7, 0, 'Test the Orb of Primal Stone - credit 189904 to the caster (66442)'),
(80819, 3, 1, 0, 61, 0, 0, 28, 374745, 0, 0, 7, 0, 'Linked - remove the extra action button');
