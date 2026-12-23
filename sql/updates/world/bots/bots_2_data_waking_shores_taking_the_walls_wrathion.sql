-- Taking the Walls (66044) and The Courage of One's Convictions (65939), Wrathion inside the Obsidian Citadel.
-- Wrathion 186933 flies in by the citadel entrance, starts 66044 and offers "I am ready to assist you." (gossip option
-- 54627 of menu 27827); Wrathion 196265 waits past Champion Choruk on the upper citadel, ends 65939 and 66044 and
-- starts Obsidian Oathstone (66049). The two spawns and their quest relations carry each other's entry: guid 99030170
-- by the entrance (2253, 2315, 163) is 186933, guid 99030182 on the upper citadel (2245, 2544, 216) is 196265.
-- Wrathion 186933 offers gossip menu 27827 (LoreWalker menu and npc_text 16777337, broadcast text 216996).
-- The option shows while Taking the Walls is in the quest log, incomplete, and Assist Wrathion (objective 423805) is not
-- yet credited: the guide's later wall-Wrathion rows must not select it again.
-- The option stands in for Wrathion's three flights: the server has no vehicle data for his ride (186933 and the
-- wall Wrathion 186935 have no VehicleId, spellclick or ride spell) and the Siege Arbalests 189735, 189740 and 186948
-- sit on wall tops no walk path reaches. Selecting it gives the kill credits the ride and the three arbalest clicks
-- give (Assist Wrathion 186933, South 189735, East 189740, North 186948 Siege Arbalest destroyed) and sets the player
-- down on the north platform beside the North Siege Arbalest, where the last flight drops a player, in reach of
-- Champion Choruk 186592 and Wrathion 196265.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=27827 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 27827, 0, 0, 0, 47, 0, 66044, 8, 0, '', 'Wrathion - show gossip option 54627 while quest 66044 is incomplete'),
(15, 27827, 0, 0, 0, 48, 0, 423805, 0, 0, '', 'Wrathion - show gossip option 54627 while Assist Wrathion is not credited');

DELETE FROM `creature_questender` WHERE `id`=196265;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(196265, 65939),
(196265, 66044);

DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((186933, 66044), (196265, 66049));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(186933, 66044),
(196265, 66049);

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=186933;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=186933;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(186933, 27827);

DELETE FROM `gossip_menu` WHERE `MenuID`=27827;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(27827, 16777337);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=27827;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `OptionBroadcastTextID`, `BoxText`) VALUES
(27827, 54627, 0, 'I am ready to assist you.', 160680, '');

DELETE FROM `npc_text` WHERE `ID`=16777337;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777337, 1, 216996);

DELETE FROM `smart_scripts` WHERE `entryorguid`=186933 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(186933, 0, 0, 1, 62, 27827, 33, 186933, 7, 0, 0, 0, 0, 'Wrathion - On gossip option 0 of menu 27827 selected - Give kill credit Assist Wrathion (186933)'),
(186933, 0, 1, 2, 61, 0, 33, 189735, 7, 0, 0, 0, 0, 'Wrathion - Linked - Give kill credit South Siege Arbalest (189735)'),
(186933, 0, 2, 3, 61, 0, 33, 189740, 7, 0, 0, 0, 0, 'Wrathion - Linked - Give kill credit East Siege Arbalest (189740)'),
(186933, 0, 3, 4, 61, 0, 33, 186948, 7, 0, 0, 0, 0, 'Wrathion - Linked - Give kill credit North Siege Arbalest (186948)'),
(186933, 0, 4, 5, 61, 0, 72, 0, 7, 0, 0, 0, 0, 'Wrathion - Linked - Close gossip'),
(186933, 0, 5, 0, 61, 0, 62, 2444, 7, 2368, 2416, 218, 2, 'Wrathion - Linked - Teleport invoker to the north platform');
