-- Reclaiming the Oathstone (65854): Kalecgos 186187 gives the "Oathstone reclaimed" credit (423455) from SmartAI event 64
-- (gossip hello). Its only spawn is at (-4950,1009), about 570 yd from the Oathstone where Sindragosa 186188 stands, so a
-- second spawn is placed at the Oathstone (Zygor point 39.44,63.18, floor z 758.45, facing Sindragosa). Gossip menu 27996
-- with the option Zygor names (gossip 54821) is linked to the entry. The greeting text is LoreWalker's npc_text 27996.

DELETE FROM `creature` WHERE `guid`=99475300;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99475300, 186187, 2444, -5513, 1200, 758.45, 5.0892, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=186187;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=186187;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(186187, 27996);

DELETE FROM `gossip_menu` WHERE `MenuID`=27996;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(27996, 27996, 46924);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=27996;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(27996, 54821, 0, 'I\'m ready to see you reclaim the Azure Oathstone.');

DELETE FROM `npc_text` WHERE `ID`=27996;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(27996, 1, 103316, 46924);
