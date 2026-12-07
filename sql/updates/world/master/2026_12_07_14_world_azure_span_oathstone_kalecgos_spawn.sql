-- Reclaiming the Oathstone (65854): Kalecgos 186187 gives the "Oathstone reclaimed" credit (423455) from SmartAI event 64
-- (gossip hello). Its only spawn is at (-4950,1009), about 570 yd from the Oathstone where Sindragosa 186188 stands, so a
-- second spawn is placed at the Oathstone (Zygor point 39.44,63.18, floor z 758.45, facing Sindragosa). Gossip menu 27996
-- with the option Zygor names (gossip 54821) is linked to the entry. The greeting text is LoreWalker's npc_text 27996.

DELETE FROM `creature` WHERE `guid` = 99475300;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(99475300, 186187, 2444, '0', 0, 0, -1, 0, 0, -5513, 1200, 758.45, 5.0892, 300, 0, 0, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 186187;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(186187, 27996, 0);

DELETE FROM `npc_text` WHERE `ID` = 27996;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(27996, 1, 103316, 46924);

DELETE FROM `gossip_menu` WHERE `MenuID` = 27996;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(27996, 27996, 46924);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 27996;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(27996, 54821, 0, 0, 'I''m ready to see you reclaim the Azure Oathstone.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 3 WHERE `entry` = 186187;
