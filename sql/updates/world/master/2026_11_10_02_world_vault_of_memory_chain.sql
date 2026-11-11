-- Roadmap item 761: the War Within campaign's Vault of Memory sub-chain, 83271 "There's Always Another Secret" ->
-- 83286 "What's Hidden Beneath Dornogal" -> 83315 "Preparing for the Unknown" (Zygor ZygorLevelingCommonTWW.lua:13838-13866).
-- Retail reference: video Sxhb4D3EqCo (Dagran's gossip 1:52, the waygate 2:08-2:20, the vault 2:28).
-- Positions: the guide points (UiMap 2339 Dornogal / 2367 Vault of Memory -> world through UiMapAssignment), z = the
-- `.bots position` "ground: vmap" floor probed on slice-i761 at (x, y):
--   The Archive (area 15381) floor 182.50 at Dagran / the waygate; Moira's floor 181.75 (area 15046);
--   the Vault of Memory is WMO 16115 (groups 70901/70902, WMOAreaTable 124710 "Vault of Memory", AreaTableID 0, so the
--   terrain area stays 14717) under the ADT surface (86.55 at 2023,-2455): floor -389.10 at Brinthe / the console,
--   -389.02 at the 454773 arrival, -392.02 at the exit waygate; each with a navmesh poly within 2 yd.
-- Entries from wowhead: 453194 "Deactivated Waygate" (type Interactive, displayId 74263, Dornogal 29.9,59.7) has no
-- gameobject_template row; 453183 "Waygate the Upper Floor" (goober, spell 454775, playerCast) is the exit, at
-- Vault of Memory 49.9,35.9. Guid blocks 99307610..99307612 (creature and gameobject) are unused.

SET @CGUID := 99307610;
SET @OGUID := 99307610;

-- Quest givers (npcflag: 1 gossip, 2 questgiver) and Dagran's C++ gossip script.
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` IN (214917, 226040);
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_dagran_thaurissan_ii_archive' WHERE `entry` = 217859;

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+2;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID+0, 214917, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2469.10, -2200.71, 181.75, 1.571, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Moira Thaurissan, Dornogal 31.78,59.35
(@CGUID+1, 217859, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2460.42, -2158.29, 182.50, 0.000, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Dagran Thaurissan II, The Archive 29.76,59.97
(@CGUID+2, 226040, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2022.96, -2455.05, -389.10, 0.000, 120, 0, 0, NULL, 0, NULL, '', NULL, 0); -- High Speaker Brinthe, Vault of Memory 49.89,60.73

-- The Deactivated Waygate: a goober whose script shows gossip 90532 and, once activated, casts 454773.
DELETE FROM `gameobject_template` WHERE `entry` = 453194;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`, `Data24`, `Data25`, `Data26`, `Data27`, `Data28`, `Data29`, `Data30`, `Data31`, `Data32`, `Data33`, `Data34`, `RequiredLevel`, `ContentTuningId`, `ScriptName`, `VerifiedBuild`) VALUES
(453194, 10, 74263, 'Deactivated Waygate', '', '', '', 0.35, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2862, 'go_dornogal_deactivated_waygate', 0); -- Data3 autoClose 1, Data20 AllowMultiInteract
UPDATE `gameobject_template` SET `ScriptName` = 'go_central_archives_console' WHERE `entry` = 453747;

DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID+0 AND @OGUID+2;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID+0, 453194, 2552, 0, 0, '0', 0, 0, 0, -1, 2464.62, -2158.50, 182.50, 4.6923, 0, 0, 0.713945, -0.700202, 120, 255, 1, '', NULL, 0),   -- Deactivated Waygate, The Archive 29.77,59.67
(@OGUID+1, 453747, 2552, 0, 0, '0', 0, 0, 0, -1, 2014.89, -2454.88, -389.10, 0.0000, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0),                 -- Central Archives Console, Vault of Memory 49.85,63.66
(@OGUID+2, 453183, 2552, 0, 0, '0', 0, 0, 0, -1, 2091.32, -2455.09, -392.02, 3.1528, 0, 0, 0.999984, 0.005585, 120, 255, 1, '', NULL, 0);    -- Waygate the Upper Floor, Vault of Memory 49.9,35.9

-- Where the two teleports land: the vault's arrival (Vault of Memory 49.76,56.17) and the Archive's waygate.
DELETE FROM `spell_target_position` WHERE `ID` IN (454773, 454775);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(454773, 0, 0, 2552, 2035.51, -2454.51, -389.02, 3.1528, 0), -- Teleport to the Archives (MA)
(454775, 0, 0, 2552, 2464.60, -2161.50, 182.50, 4.6923, 0);  -- Teleport Back to Dornogal (MA)

-- Quest relations.
DELETE FROM `creature_queststarter` WHERE `quest` IN (83271, 83286, 83315);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(214917, 83271, 0),
(226040, 83286, 0),
(226040, 83315, 0);
DELETE FROM `creature_questender` WHERE `quest` IN (83271, 83286, 83315);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(226040, 83271, 0),
(226040, 83286, 0),
(214917, 83315, 0);

-- Gossip: Dagran (broadcast 266654 "...Are ye ready tae go with us?"), the waygate and the console (menu 35273 is the
-- console template's Data19). Menus 90531/90532 and npc_text 905312 are private: retail's ids are not known.
DELETE FROM `npc_text` WHERE `ID` = 905312;
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`, `Probability6`, `Probability7`, `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`, `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(905312, 1, 0, 0, 0, 0, 0, 0, 0, 266654, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (90531, 90532, 35273);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(90531, 905312, 0),
(90532, 16777215, 0),
(35273, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (90531, 90532, 35273);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(90531, 122851, 0, 0, 'I''m ready.', 0, 0, 1, 0, 0, 0, 0, 0, 0),                                 -- "(Quest) I'm ready." (QuestLabelPrepend)
(90532, 122852, 0, 0, '<Gently tap the center of the waypoint.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(35273, 122926, 0, 0, '<Attempt restarting the console.>', 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 217859;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(217859, 90531, 0);
-- Each option is offered while its objective is open (CONDITION_QUEST_OBJECTIVE_PROGRESS = 0).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (90531, 90532, 35273);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 90531, 0, 0, 0, 48, 0, 450767, 0, 0, '', 0, 0, 0, '', 'Dagran Thaurissan II - I''m ready - quest 83271 objective Talk to Dagran Thaurissan II not done'),
(15, 90532, 0, 0, 0, 48, 0, 450762, 0, 0, '', 0, 0, 0, '', 'Deactivated Waygate - tap - quest 83271 objective Waygate activated not done'),
(15, 35273, 0, 0, 0, 48, 0, 450808, 0, 0, '', 0, 0, 0, '', 'Central Archives Console - restart - quest 83286 objective Restart the central console not done');

-- Lines 71102 / 71108 (video-recon drafts adopted as conversations; retail's conversation ids are not known, so the
-- ids are private 905xxx). Brinthe speaks from off-screen (a talking-head actor), Dagran is his Archive spawn.
DELETE FROM `conversation_template` WHERE `Id` IN (905312, 905313);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(905312, 71102, 0, 0, '', 0),
(905313, 71108, 0, 0, '', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (71102, 71108);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(71102, 0, 0, 0, 0, 0), -- broadcast 266594 "I have validated a destination for the teleporter. Activate it when you are ready, $n."
(71108, 0, 0, 0, 0, 0); -- broadcast 266599 "It works! Oh, I hope it's more books or gems... Let's go!"
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (905312, 905313);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(905312, 905312, 0, 0, 226040, 122811, 0, 0, 0),
(905313, 905313, @CGUID+1, 0, 0, 0, 0, 0, 0);
