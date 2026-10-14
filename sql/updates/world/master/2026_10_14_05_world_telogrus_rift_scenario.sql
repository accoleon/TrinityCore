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
(1616, 'Telogrus Rift', 1372.864, 2925.0, 56.0, 4.712, 0, 0);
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

-- Dialogue (retail wording; Umbric ids are client BroadcastText with sound kits, Alleria's wording is not in the client DB2 -> text only)
DELETE FROM `creature_text` WHERE `CreatureID` IN (126646, 126602) AND `GroupID` < 4;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(126646, 0, 0, 'Alleria Windrunner!? How did... My, what an unexpected honor!', 12, 0, 100, 0, 0, 94645, 0, 143642, 0, 'Umbric - meeting'),
(126646, 1, 0, 'My people and I heard tales of what transpired on Argus. As you might imagine, we have a keen interest in your interaction with the darkened naaru.', 12, 0, 100, 0, 0, 94646, 0, 143643, 0, 'Umbric - meeting'),
(126646, 2, 0, 'Indeed! Like you, we believe the void can be used to defend life rather than consume it. We have made great progress, Lady Windrunner, but many mysteries remain.', 12, 0, 100, 0, 0, 94647, 0, 143645, 0, 'Umbric - meeting'),
(126646, 3, 0, 'Take this cube, for instance. It is an ancient device, perhaps even predating life on Azeroth. It seems to have been locked, and we cannot yet open it.', 12, 0, 100, 0, 0, 94648, 0, 143646, 0, 'Umbric - meeting'),
(126602, 0, 0, 'There, up ahead. That must be Umbric.', 12, 0, 100, 0, 0, 94936, 0, 143640, 0, 'Alleria - arrival'),
(126602, 1, 0, 'Magister Umbric! I am Alleria Windrunner.', 12, 0, 100, 0, 0, 94937, 0, 143641, 0, 'Alleria - meeting'),
(126602, 2, 0, 'Another time, perhaps. This champion and I have been searching for you. We know of your exile from Silvermoon and felt we shared common ground.', 12, 0, 100, 0, 0, 94938, 0, 143644, 0, 'Alleria - meeting'),
(126602, 3, 0, 'Careful, Umbric. Answers to such mysteries often come at a price.', 12, 0, 100, 0, 0, 94939, 0, 143647, 0, 'Alleria - meeting');

-- Alleria (130919, spire) says the accept line when 48962 is accepted (video: BroadcastText 142599, SoundKit 94968).
DELETE FROM `creature_text` WHERE `CreatureID` = 130919;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(130919, 0, 0, 'We are ready to proceed. Stay on your guard, $p. We do not know what we might find inside.', 12, 0, 100, 0, 0, 94968, 0, 142599, 0, 'Alleria - accept 48962');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 130919 AND `source_type` = 0 AND `id` IN (4);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(130919, 0, 4, 0, 19, 0, 100, 0, 48962, 1, 0, 7, 'Alleria - on accept 48962 - say 142599');
