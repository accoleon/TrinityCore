-- Item 529 run 1: Telogrus Rift (Void Elf unlock scenario; map 1622, scenario 1410, LFGDungeons 1616).
-- FIX 1: the spire rift phase (10150) also shows while quest 48962 is incomplete (8) or complete (2),
-- so it survives the turn-in of 49787 (retail: Alleria hands out 48962 at the spire top, then the rift is clicked).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 10150 AND `ElseGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 10150, 0, 0, 1, 47, 0, 48962, 10, 0, '', 0, 0, 0, '', 'Rift to Telogrus phase: also while Quest 48962 is incomplete or complete (item 529)');

-- The scenario for map 1622 on difficulty 12 (both factions -> 1410), the LFG entrance for effect 227
-- (SPELL_EFFECT_TELEPORT_TO_LFG_DUNGEON, spell 250798 -> LFGDungeons 1616) and the instance script.
DELETE FROM `scenarios` WHERE `map` = 1622;
INSERT INTO `scenarios` (`map`, `difficulty`, `scenario_A`, `scenario_H`) VALUES (1622, 12, 1410, 1410);
DELETE FROM `lfg_dungeon_template` WHERE `dungeonId` = 1616;
INSERT INTO `lfg_dungeon_template` (`dungeonId`, `name`, `position_x`, `position_y`, `position_z`, `orientation`, `requiredItemLevel`, `VerifiedBuild`) VALUES
(1616, 'Telogrus Rift', 1372.864, 2902.0, 57.5, 4.712, 0, 0);
DELETE FROM `instance_template` WHERE `map` = 1622;
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES (1622, 0, 'instance_telogrus_rift');

-- Magister Umbric (126646): gossip "What is this place?" completes step 0; Alleria stand-in 126602; void rift GO 415210.
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_telogrus_umbric' WHERE `entry` = 126646;
UPDATE `creature_template` SET `ScriptName` = 'npc_telogrus_alleria' WHERE `entry` = 126602;
DELETE FROM `gossip_menu` WHERE `MenuID` = 90529;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (90529, 32740, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 90529;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(90529, 900529, 0, 0, 'What is this place?', 136659, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 126646;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (126646, 90529, 0);
UPDATE `gameobject_template` SET `ScriptName` = 'go_telogrus_void_rift' WHERE `entry` = 415210;

-- Dialogue = Conversations built from the client ConversationLine chains (DB2), speakers by actor index:
-- 0 Alleria, 1 Umbric, 2 Durzaan (actors are attached by guid in the ConversationAI scripts, so no conversation_actors rows).
-- Ids 905291-905293: the free block next to the gossip menu 90529 (max existing conversation_template.Id is 31006).
DELETE FROM `creature_text` WHERE `CreatureID` IN (126646, 126602) AND `GroupID` < 4;
DELETE FROM `conversation_template` WHERE `Id` IN (905291, 905292, 905293);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(905291, 15152, 0, 0, 'conversation_telogrus_plain', 0);   -- 143640 'There, up ahead. That must be Umbric.' (Alleria walks to Umbric)
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(905292, 15183, 0, 0, 'conversation_telogrus_meeting', 0),   -- 143641 .. 143647, 135512 'Look out!' (yell)
(905293, 14247, 0, 0, 'conversation_telogrus_plain', 0);   -- 141052 Durzaan .. 141056 Alleria
DELETE FROM `conversation_line_template` WHERE `Id` IN (15152,15183,15184,15185,15186,15187,15188,15432,15189,14247,14248,14252,14669,14249,14250,14251);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(15152, 0, 0, 0, 0, 0),
(15183, 0, 0, 0, 0, 0), (15184, 0, 1, 0, 0, 0), (15185, 0, 1, 0, 0, 0), (15186, 0, 0, 0, 0, 0),
(15187, 0, 1, 0, 0, 0), (15188, 0, 1, 0, 0, 0), (15432, 0, 0, 0, 0, 0), (15189, 0, 0, 0, 1, 0),
(14247, 0, 2, 0, 0, 0), (14248, 0, 0, 0, 0, 0), (14252, 0, 2, 0, 0, 0), (14669, 0, 2, 0, 0, 0),
(14249, 0, 0, 0, 0, 0), (14250, 0, 1, 0, 0, 0), (14251, 0, 0, 0, 0, 0);

-- (the accept line now lives on the owner-only Alleria clone 905289, see the end of this file)

-- ROOT CAUSE of 'right-click on the rift does nothing' (item 529 run 3): the loader does not add UNIT_NPC_FLAG_SPELLCLICK (16777216) - it only
-- strips it when there is no npc_spellclick_spells row - so the client never sent CMSG_SPELL_CLICK for creature 130877 (Mole Machine 143567 carries the flag in the data).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 130877;

-- Stage 3/4 mobs: Netherguard Transmogrifier 126493 / Phaseblade 126491 / Adept 126492 (faction set to hostile in the script; template faction is 35).
UPDATE `creature_template` SET `ScriptName` = 'npc_telogrus_netherguard' WHERE `entry` IN (126491, 126492, 126493);
DELETE FROM `creature_text` WHERE `CreatureID` IN (126492, 126493) AND `GroupID` = 0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(126493, 0, 0, 'The Dark Ones demand your end.', 12, 0, 100, 0, 0, 88415, 0, 130987, 0, 'Netherguard Transmogrifier - aggro'),
(126492, 0, 0, 'I serve the end of all things.', 12, 0, 100, 0, 0, 86802, 0, 130997, 0, 'Netherguard Adept - aggro');

-- Stages 5-10 + ending as Conversations (DB2 ConversationLine chains; actor idx 0 Alleria, 1 Umbric, 2 Durzaan)
DELETE FROM `conversation_template` WHERE `Id` IN (905294, 905295, 905296, 905297, 905298, 905299, 905300, 905301, 905303);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(905294, 14253, 0, 0, 'conversation_telogrus_plain', 0),
(905295, 14255, 0, 0, 'conversation_telogrus_plain', 0),
(905296, 15162, 0, 0, 'conversation_telogrus_plain', 0),
(905297, 15164, 0, 0, 'conversation_telogrus_plain', 0),
(905298, 15166, 0, 0, 'conversation_telogrus_plain', 0),
(905299, 15168, 0, 0, 'conversation_telogrus_plain', 0),
(905300, 15172, 0, 0, 'conversation_telogrus_plain', 0),
(905301, 15174, 0, 0, 'conversation_telogrus_plain', 0),
(905303, 15177, 0, 0, 'conversation_telogrus_plain', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (14253,15151,14254,14255,14256,15162,15164,15165,15166,15167,15168,15169,15170,15171,15172,15173,15174,15175,15177,14258,14259,14257,15178,15179,15180,15181);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(14253, 0, 2, 0, 0, 0),
(15151, 0, 0, 0, 0, 0),
(14254, 0, 0, 0, 0, 0),
(14255, 0, 0, 0, 0, 0),
(14256, 0, 2, 0, 0, 0),
(15162, 0, 2, 0, 0, 0),
(15164, 0, 2, 0, 0, 0),
(15165, 0, 0, 0, 0, 0),
(15166, 0, 2, 0, 0, 0),
(15167, 0, 0, 0, 0, 0),
(15168, 0, 2, 0, 0, 0),
(15169, 0, 2, 0, 0, 0),
(15170, 0, 0, 0, 0, 0),
(15171, 0, 2, 0, 0, 0),
(15172, 0, 2, 0, 0, 0),
(15173, 0, 0, 0, 0, 0),
(15174, 0, 2, 0, 0, 0),
(15175, 0, 0, 0, 0, 0),
(15177, 0, 1, 0, 0, 0),
(14258, 0, 0, 0, 0, 0),
(14259, 0, 0, 0, 0, 0),
(14257, 0, 1, 0, 0, 0),
(15178, 0, 0, 0, 0, 0),
(15179, 0, 1, 0, 0, 0),
(15180, 0, 0, 0, 0, 0),
(15181, 0, 1, 0, 0, 0);

-- Scripts for the later stages: Dark Manifestation, Nhr'ghesh, Durzaan report to the instance; forge / exit stand-in gameobjects are goobers
UPDATE `creature_template` SET `ScriptName` = 'npc_telogrus_netherguard' WHERE `entry` IN (126559, 126589, 126470);
UPDATE `gameobject_template` SET `ScriptName` = 'go_telogrus_void_rift' WHERE `entry` IN (415220, 415223);
-- Alleria 'Over here!' (135513, sound 87490) at ~9:53 of the timeline
DELETE FROM `creature_text` WHERE `CreatureID` = 126602 AND `GroupID` = 0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(126602, 0, 0, 'Over here!', 12, 0, 100, 0, 0, 87490, 0, 135513, 0, 'Alleria - stage 3');

-- Item 529 run 5: per-viewer Alleria. The shared spire follower 130919 keeps its retail template name 'High Elf Ranger' (what other players see).
-- The quest holder sees an owner-only personal clone (entry 905289, C++ zone_ghostlands.cpp conversation 6636) named 'Alleria Windrunner'; it takes over
-- the quest relations, AI and the 142599 accept line of 130919 (the accept/turn-in NPC the owner talks to is the clone).
UPDATE `creature_template` SET `name` = 'High Elf Ranger' WHERE `entry` = 130919;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 130919 AND `source_type` = 0 AND `id` = 4;
DELETE FROM `creature_text` WHERE `CreatureID` = 130919;

DELETE FROM `creature_template` WHERE `entry` = 905289;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 905289;
DELETE FROM `creature_template_difficulty` WHERE `Entry` = 905289;
DELETE FROM `creature_template_addon` WHERE `entry` = 905289;
DELETE FROM `creature_queststarter` WHERE `id` = 905289;
DELETE FROM `creature_questender` WHERE `id` = 905289;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 905289 AND `source_type` = 0;
DELETE FROM `creature_text` WHERE `CreatureID` = 905289;

CREATE TEMPORARY TABLE `tmp_a1` SELECT * FROM `creature_template` WHERE `entry` = 130919;
UPDATE `tmp_a1` SET `entry` = 905289, `name` = 'Alleria Windrunner';
INSERT INTO `creature_template` SELECT * FROM `tmp_a1`;
DROP TEMPORARY TABLE `tmp_a1`;
CREATE TEMPORARY TABLE `tmp_a2` SELECT * FROM `creature_template_model` WHERE `CreatureID` = 130919;
UPDATE `tmp_a2` SET `CreatureID` = 905289;
INSERT INTO `creature_template_model` SELECT * FROM `tmp_a2`;
DROP TEMPORARY TABLE `tmp_a2`;
CREATE TEMPORARY TABLE `tmp_a3` SELECT * FROM `creature_template_difficulty` WHERE `Entry` = 130919;
UPDATE `tmp_a3` SET `Entry` = 905289;
INSERT INTO `creature_template_difficulty` SELECT * FROM `tmp_a3`;
DROP TEMPORARY TABLE `tmp_a3`;
CREATE TEMPORARY TABLE `tmp_a4` SELECT * FROM `creature_template_addon` WHERE `entry` = 130919;
UPDATE `tmp_a4` SET `entry` = 905289;
INSERT INTO `creature_template_addon` SELECT * FROM `tmp_a4`;
DROP TEMPORARY TABLE `tmp_a4`;
CREATE TEMPORARY TABLE `tmp_a5` SELECT * FROM `smart_scripts` WHERE `entryorguid` = 130919 AND `source_type` = 0;
UPDATE `tmp_a5` SET `entryorguid` = 905289;
INSERT INTO `smart_scripts` SELECT * FROM `tmp_a5`;
DROP TEMPORARY TABLE `tmp_a5`;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (905289, 48962);
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (905289, 49787);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(905289, 0, 4, 0, 19, 0, 100, 0, 48962, 1, 0, 7, 'Alleria (owner clone) - on accept 48962 - say 142599');
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(905289, 0, 0, 'We are ready to proceed. Stay on your guard, $p. We do not know what we might find inside.', 12, 0, 100, 0, 0, 94968, 0, 142599, 0, 'Alleria - accept 48962');
