-- Telogrus Rift (Void Elf unlock scenario; map 1622, scenario 1410, LFGDungeons 1616).
-- FIX 1: the spire rift phase (10150) also shows while quest 48962 is incomplete (8) or complete (2),
-- so it survives the turn-in of 49787 (retail: Alleria hands out 48962 at the spire top, then the rift is clicked).
-- The scenario for map 1622 on difficulty 12 (both factions -> 1410), the LFG entrance for effect 227
-- (SPELL_EFFECT_TELEPORT_TO_LFG_DUNGEON, spell 250798 -> LFGDungeons 1616) and the instance script.
-- Magister Umbric (126646): gossip "What is this place?" completes step 0; Alleria stand-in 126602; void rift GO 415210.
-- Dialogue = Conversations built from the client ConversationLine chains (DB2), speakers by actor index:
-- 0 Alleria, 1 Umbric, 2 Durzaan (actors are attached by guid in the ConversationAI scripts, so no conversation_actors rows).
-- Ids 905291-905293: the free block next to the gossip menu 90529 (max existing conversation_template.Id is 31006).
-- 143640 'There, up ahead. That must be Umbric.' (Alleria walks to Umbric)
-- 143641 .. 143647, 135512 'Look out!' (yell)
-- 141052 Durzaan .. 141056 Alleria
-- (the accept line now lives on the owner-only Alleria clone 905289, see the end of this file)
-- ROOT CAUSE of 'right-click on the rift does nothing': the loader does not add UNIT_NPC_FLAG_SPELLCLICK (16777216) - it only
-- strips it when there is no npc_spellclick_spells row - so the client never sent CMSG_SPELL_CLICK for creature 130877 (Mole Machine 143567 carries the flag in the data).
-- Stage 3/4 mobs: Netherguard Transmogrifier 126493 / Phaseblade 126491 / Adept 126492 (faction set to hostile in the script; template faction is 35).
-- Stages 5-10 + ending as Conversations (DB2 ConversationLine chains; actor idx 0 Alleria, 1 Umbric, 2 Durzaan)
-- Scripts for the later stages: Dark Manifestation, Nhr'ghesh, Durzaan report to the instance; forge / exit stand-in gameobjects are goobers
-- Alleria 'Over here!' (135513, sound 87490) at ~9:53 of the timeline
-- /6: per-viewer Alleria. The shared spire follower 130919 keeps its retail template name 'High Elf Ranger' (what other players see).
-- The quest holder sees an owner-only personal clone of the RETAIL Alleria Windrunner 126321 (C++ zone_ghostlands.cpp conversation 6636 + login re-summon):
-- she is the 49787 ender, the 48962 starter and says the 142599 accept line.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=10150 AND `SourceEntry`=0 AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=48962 AND `ConditionValue2`=10 AND `ConditionValue3`=0 AND `ConditionStringValue1`='';
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(26, 10150, 0, 0, 1, 47, 0, 48962, 10, 0, '', 'Rift to Telogrus phase: also while Quest 48962 is incomplete or complete (item 529)');

DELETE FROM `conversation_line_template` WHERE `Id` IN (14247, 14248, 14249, 14250, 14251, 14252, 14253, 14254, 14255, 14256, 14257, 14258, 14259, 14669, 15151, 15152, 15162, 15164, 15165, 15166, 15167, 15168, 15169, 15170, 15171, 15172, 15173, 15174, 15175, 15177, 15178, 15179, 15180, 15181, 15183, 15184, 15185, 15186, 15187, 15188, 15189, 15432);
INSERT INTO `conversation_line_template` (`Id`, `ActorIdx`, `ChatType`) VALUES
(14247, 2, 0),
(14248, 0, 0),
(14249, 0, 0),
(14250, 1, 0),
(14251, 0, 0),
(14252, 2, 0),
(14253, 2, 0),
(14254, 0, 0),
(14255, 0, 0),
(14256, 2, 0),
(14257, 1, 0),
(14258, 0, 0),
(14259, 0, 0),
(14669, 2, 0),
(15151, 0, 0),
(15152, 0, 0),
(15162, 2, 0),
(15164, 2, 0),
(15165, 0, 0),
(15166, 2, 0),
(15167, 0, 0),
(15168, 2, 0),
(15169, 2, 0),
(15170, 0, 0),
(15171, 2, 0),
(15172, 2, 0),
(15173, 0, 0),
(15174, 2, 0),
(15175, 0, 0),
(15177, 1, 0),
(15178, 0, 0),
(15179, 1, 0),
(15180, 0, 0),
(15181, 1, 0),
(15183, 0, 0),
(15184, 1, 0),
(15185, 1, 0),
(15186, 0, 0),
(15187, 1, 0),
(15188, 1, 0),
(15189, 0, 1),
(15432, 0, 0);

UPDATE `creature_template` SET `ScriptName`='npc_telogrus_netherguard' WHERE `entry` IN (126470, 126491, 126492, 126493, 126559, 126589);
UPDATE `creature_template` SET `ScriptName`='npc_telogrus_alleria' WHERE `entry`=126602;
UPDATE `creature_template` SET `npcflag`=1, `ScriptName`='npc_telogrus_umbric' WHERE `entry`=126646;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags3`=16777216 WHERE `entry`=130877;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=126646;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(126646, 90529);

DELETE FROM `creature_text` WHERE `CreatureID` IN (126492, 126493, 126602);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(126492, 0, 0, 'I serve the end of all things.', 12, 100, 86802, 130997, 'Netherguard Adept - aggro'),
(126493, 0, 0, 'The Dark Ones demand your end.', 12, 100, 88415, 130987, 'Netherguard Transmogrifier - aggro'),
(126602, 0, 0, 'Over here!', 12, 100, 87490, 135513, 'Alleria - stage 3');

UPDATE `gameobject_template` SET `ScriptName`='go_telogrus_void_rift' WHERE `entry` IN (415210, 415220, 415223);

DELETE FROM `gossip_menu` WHERE `MenuID`=90529;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(90529, 32740);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=90529;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `OptionBroadcastTextID`) VALUES
(90529, 900529, 0, 'What is this place?', 136659);

DELETE FROM `instance_template` WHERE `map`=1622;
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(1622, 0, 'instance_telogrus_rift');

DELETE FROM `scenarios` WHERE `map`=1622;
INSERT INTO `scenarios` (`map`, `difficulty`, `scenario_A`, `scenario_H`) VALUES
(1622, 12, 1410, 1410);
