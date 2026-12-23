-- the War Within campaign's Vault of Memory sub-chain, 83271 "There's Always Another Secret" ->
-- 83286 "What's Hidden Beneath Dornogal" -> 83315 "Preparing for the Unknown" (Zygor ZygorLevelingCommonTWW.lua:13838-13866).
-- Retail reference: video Sxhb4D3EqCo (Dagran's gossip 1:52, the waygate 2:08-2:20, the vault 2:28).
-- Positions: the guide points (UiMap 2339 Dornogal / 2367 Vault of Memory -> world through UiMapAssignment), z = the

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (35273, 90531, 90532);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 35273, 0, 0, 0, 48, 0, 450808, 0, 0, '', 'Central Archives Console - restart - quest 83286 objective Restart the central console not done'),
(15, 90531, 0, 0, 0, 48, 0, 450767, 0, 0, '', 'Dagran Thaurissan II - I\'m ready - quest 83271 objective Talk to Dagran Thaurissan II not done'),
(15, 90532, 0, 0, 0, 48, 0, 450762, 0, 0, '', 'Deactivated Waygate - tap - quest 83271 objective Waygate activated not done');

DELETE FROM `conversation_actors` WHERE `ConversationId` IN (905312, 905313);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`) VALUES
(905312, 905312, 0, 0, 226040, 122811),
(905313, 905313, 99307611, 0, 0, 0);

DELETE FROM `conversation_line_template` WHERE `Id` IN (71102, 71108);
INSERT INTO `conversation_line_template` (`Id`) VALUES
(71102),
(71108);

DELETE FROM `conversation_template` WHERE `Id` IN (905312, 905313);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`) VALUES
(905312, 71102),
(905313, 71108);

DELETE FROM `creature` WHERE `guid` IN (99307610, 99307611, 99307612);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99307610, 214917, 2552, 2469.1, -2200.71, 181.75, 1.571),
(99307611, 217859, 2552, 2460.42, -2158.29, 182.5, 0),
(99307612, 226040, 2552, 2022.96, -2455.05, -389.1, 0);

DELETE FROM `creature_questender` WHERE `id`=226040;
DELETE FROM `creature_questender` WHERE `id`=214917 AND `quest`=83315;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(214917, 83315),
(226040, 83271),
(226040, 83286);

DELETE FROM `creature_queststarter` WHERE `id`=226040;
DELETE FROM `creature_queststarter` WHERE `id`=214917 AND `quest`=83271;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(214917, 83271),
(226040, 83286),
(226040, 83315);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (214917, 226040);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_dagran_thaurissan_ii_archive' WHERE `entry`=217859;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=217859;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(217859, 90531);

DELETE FROM `gameobject` WHERE `guid` IN (99307610, 99307611, 99307612);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99307610, 453194, 2552, 2464.62, -2158.5, 182.5, 4.6923, 0.713945, -0.700202, 120, 255, 1),
(99307611, 453747, 2552, 2014.89, -2454.88, -389.1, 0, 0, 1, 120, 255, 1),
(99307612, 453183, 2552, 2091.32, -2455.09, -392.02, 3.1528, 0.999984, 0.005585, 120, 255, 1);

DELETE FROM `gameobject_template` WHERE `entry`=453194;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data3`, `Data20`, `ContentTuningId`, `ScriptName`) VALUES
(453194, 10, 74263, 'Deactivated Waygate', 0.35, 1, 1, 2862, 'go_dornogal_deactivated_waygate');
UPDATE `gameobject_template` SET `ScriptName`='go_central_archives_console' WHERE `entry`=453747;

DELETE FROM `gossip_menu` WHERE `MenuID` IN (35273, 90531, 90532);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(35273, 16777215),
(90531, 905312),
(90532, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (35273, 90531, 90532);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(35273, 122926, 0, '<Attempt restarting the console.>', 0),
(90531, 122851, 0, 'I\'m ready.', 1),
(90532, 122852, 0, '<Gently tap the center of the waypoint.>', 0);

DELETE FROM `npc_text` WHERE `ID`=905312;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(905312, 1, 266654);

DELETE FROM `spell_target_position` WHERE `ID` IN (454773, 454775);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(454773, 0, 0, 2552, 2035.51, -2454.51, -389.02, 3.1528),
(454775, 0, 0, 2552, 2464.6, -2161.5, 182.5, 4.6923);
