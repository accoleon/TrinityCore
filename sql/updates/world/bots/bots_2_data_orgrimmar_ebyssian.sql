-- Ebyssian 190239 in Orgrimmar where both guides send a Horde player for The Dragon Isles Await (65435, "Meet Ebyssian in
-- Orgrimmar") and for 65437, beside the quest giver Ebyssian 184215. His spawn at the zeppelin tower stays for 65443.
-- The height is the floor's; the facing is chosen.

DELETE FROM `creature` WHERE `guid`=99936003;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99936003, 190239, 1, 14, 2046.2, -4274.6, 95.47, 4.33, 120);

-- Aspectral Invitation 65437, "Speak with Ebyssian": his option 55582 of both guides gives the credit 184790. In retail the option
-- casts 373797, which also plays scene 3003; the scene has no server data here, so the credit comes directly. The option's text is ours.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=190239;
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=190239;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190239, 9876016);
DELETE FROM `gossip_menu` WHERE `MenuID`=9876016;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876016, 68);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=9876016;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876016, 55582, 0, 'I am ready to hear the invitation.');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=9876016;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876016, 0, 0, 0, 47, 0, 65437, 8, 0, '', 'Ebyssian: option 55582 while quest 65437 is incomplete');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=190239;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(190239, 0, 0, 1, 62, 9876016, 0, 33, 184790, 7, 'Ebyssian - On gossip option 55582 selected - Kill credit 184790 (65437)'),
(190239, 0, 1, 0, 61, 0, 0, 72, 0, 7, 'Ebyssian - On gossip option 55582 selected - Close gossip'),
(190239, 0, 2, 0, 37, 0, 0, 81, 3, 1, 'Ebyssian - On AI init - gossip flag beside the quest giver flag');
