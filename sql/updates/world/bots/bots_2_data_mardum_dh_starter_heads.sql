-- Demon Hunter starter (Mardum, map 1481): the heads after 40077, a targeted port of stefalwow's retail-sourced
-- rows (sql/custom/world/World/BrokenIsles/Mardum/Mardum_Main.sql, Mardum_Spawns.sql). Only rows missing here.
-- 38766 Before We're Overrun: Jace Darkweaver gives it; Doom Commander Beliash (zone_mardum.cpp) gives credit 106003
-- 39515 Vengeance Will Be Mine! / 39516 Cry Havoc and Let Slip the Illidari! / 39663 On Felbat Wings: Kayn Sunfury
-- 40051 Fel Secrets: Kor'vas Bloodthorn at the Illidari Foothold
-- The spec branch: Vengeance (tracking quest 39518) -> 39515, Havoc (39517) -> 39516; both lead to 39663
-- PlayerChoice 231 (sent by spell 194938, the Tome of Fel Secrets) -> playerchoice_fel_secrets (zone_mardum.cpp)
-- Phases at the Illidari Foothold: Kor'vas (5343, until On Felbat Wings is done) and Mannethrel (5357), after The Imp Mother's Tome
-- Spawns (stefalwow Mardum_Spawns.sql): Beliash (Molten Shore, phase 5095), Kor'vas (5343), Mannethrel (5357), Izal Whitemoon
-- (the fel bats), and the Tome of Fel Secrets (5343)
-- 'Taught' credits for 39515/39516: each gossip option is shown while its quest is in progress and makes the invoker cast
-- the matching kill-credit spell (194996 Allari, 195019 Cyana, 195020 Kayn, 195021 Kor'vas, 195022 Mannethrel)

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 18435, 1), (15, 18435, 2), (15, 18776, 0), (15, 18823, 0), (15, 18823, 1), (15, 18935, 0), (15, 18935, 1), (15, 18936, 0), (15, 18936, 1), (15, 18937, 0), (15, 18937, 1), (26, 5343, 0), (26, 5357, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 18435, 1, 0, 0, 47, 0, 39515, 8, 0, '', 0, 'Kayn gossip option 1 shown when quest 39515 Vengeance Will Be Mine! is in progress'),
(15, 18435, 2, 0, 0, 47, 0, 39516, 8, 0, '', 0, 'Kayn gossip option 2 shown when quest 39516 Cry Havoc and Let Slip the Illidari! is in progress'),
(15, 18776, 0, 0, 0, 47, 0, 39663, 8, 0, '', 0, 'Izal gossip option 0 shown when quest 39663 On Felbat Wings is in progress'),
(15, 18823, 0, 0, 0, 47, 0, 39515, 8, 0, '', 0, 'Mannethrel gossip option 0 shown when quest 39515 Vengeance Will Be Mine! is in progress'),
(15, 18823, 1, 0, 0, 47, 0, 39516, 8, 0, '', 0, 'Mannethrel gossip option 1 shown when quest 39516 Cry Havoc and Let Slip the Illidari! is in progress'),
(15, 18935, 0, 0, 0, 47, 0, 39515, 8, 0, '', 0, 'Allari gossip option 0 shown when quest 39515 Vengeance Will Be Mine! is in progress'),
(15, 18935, 1, 0, 0, 47, 0, 39516, 8, 0, '', 0, 'Allari gossip option 1 shown when quest 39516 Cry Havoc and Let Slip the Illidari! is in progress'),
(15, 18936, 0, 0, 0, 47, 0, 39515, 8, 0, '', 0, 'Cyana gossip option 0 shown when quest 39515 Vengeance Will Be Mine! is in progress'),
(15, 18936, 1, 0, 0, 47, 0, 39516, 8, 0, '', 0, 'Cyana gossip option 1 shown when quest 39516 Cry Havoc and Let Slip the Illidari! is in progress'),
(15, 18937, 0, 0, 0, 47, 0, 39515, 8, 0, '', 0, 'Kor\'vas gossip option 0 shown when quest 39515 Vengeance Will Be Mine! is in progress'),
(15, 18937, 1, 0, 0, 47, 0, 39516, 8, 0, '', 0, 'Kor\'vas gossip option 1 shown when quest 39516 Cry Havoc and Let Slip the Illidari! is in progress'),
(26, 5343, 0, 0, 0, 47, 0, 39663, 66, 0, '', 1, 'Phase 5343 Kor\'vas at Illidari Foothold NOT active when quest 39663 On Felbat Wings is complete/rewarded'),
(26, 5343, 0, 0, 0, 47, 0, 40222, 66, 0, '', 0, 'Phase 5343 Kor\'vas at Illidari Foothold active when quest 40222 The Imp Mother\'s Tome is complete/rewarded'),
(26, 5357, 0, 0, 0, 47, 0, 40222, 66, 0, '', 0, 'Phase 5357 Mannethrel Darkstar at Illidari Foothold active when quest 40222 The Imp Mother\'s Tome is complete/rewarded');

DELETE FROM `creature` WHERE `guid` IN (70033001, 70033020, 70033074, 70033191);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseUseFlags`, `PhaseId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `VerifiedBuild`) VALUES
(70033001, 93221, 1481, 7705, 7742, 0, 5095, 1, 1590.79, 2713.33, 19.3174, 5.56466, 720, 69587),
(70033020, 96652, 1481, 7705, 7712, 0, 5357, 1, 1460.23, 1773.33, 54.5285, 4.12288, 180, 69587),
(70033074, 96653, 1481, 7705, 7712, 1, 0, 1, 1452.15, 1688.47, 47.3072, 1.61391, 180, 69587),
(70033191, 99045, 1481, 7705, 7712, 0, 5343, 1, 1451.27, 1766.19, 54.438, 5.4641, 180, 69587);

DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((93127, 39515), (93127, 39516), (93127, 39663), (93759, 38766), (99045, 40051));
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(93127, 39515, 69587),
(93127, 39516, 69587),
(93127, 39663, 69587),
(93759, 38766, 69587),
(99045, 40051, 69587);

UPDATE `creature_template` SET `unit_flags2`=2048, `ScriptName`='npc_doom_commander_beliash' WHERE `entry`=93221;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (96652, 96653, 99045);

DELETE FROM `gameobject` WHERE `guid`=70707071;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(70707071, 245112, 1481, 7705, 7712, 5343, 1455.87, 1761.76, 55.652, 2.07669, 0.861565, 0.507647, 7200, 255, 1, 69814);

DELETE FROM `phase_area` WHERE `AreaId`=7712 AND `PhaseId` IN (5343, 5357);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(7712, 5343, 'Mardum - Kor\'vas at Illidari Foothold'),
(7712, 5357, 'Mardum - Mannethrel Darkstar at Illidari Foothold');

DELETE FROM `playerchoice` WHERE `ChoiceId`=231;
INSERT INTO `playerchoice` (`ChoiceId`, `Question`, `ScriptName`, `VerifiedBuild`) VALUES
(231, 'Which demon hunter specialization do you want to learn?', 'playerchoice_fel_secrets', 69814);

DELETE FROM `playerchoice_response` WHERE `ChoiceId`=231;
INSERT INTO `playerchoice_response` (`ChoiceId`, `ResponseId`, `Index`, `ChoiceArtFileId`, `Header`, `SubHeader`, `Answer`, `Description`, `Confirmation`, `VerifiedBuild`) VALUES
(231, 478, 0, 1274664, 'Havoc', 'Havoc', 'Havoc', 'Continue your mastery of Havoc.\n\nHavoc specialized demon hunters can use Metamorphosis to turn into winged demons. They focus on Melee DPS.\n\nChoosing Havoc grants |cFFFF0000|Hspell:162264|h[Metamorphosis]|h|r as well as |cFFFF0000|Hspell:185164|h[Mastery: Demonic Presence]|h|r.', '', 69814),
(231, 479, 1, 1274665, 'Vengeance', 'Vengeance', 'Vengeance', 'Change to mastery of Vengeance.\n\nVengeance specialized demon hunters can use Metamorphosis to turn into spiked demons. They focus on Tanking.\n\nChoosing Vengeance grants |cFFFF0000|Hspell:187827|h[Metamorphosis]|h|r as well as |cFFFF0000|Hspell:203747|h[Mastery: Fel Blood]|h|r.\n\nYour |cFFFF0000|Hspell:198013|h[Eye Beam]|h|r will change into |cFFFF0000|Hspell:212084|h[Fel Devastation]|h|r.', '', 69814);

DELETE FROM `quest_template_addon` WHERE `ID` IN (39515, 39516);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`) VALUES
(39515, 39518, 39663),
(39516, 39517, 39663);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (96652, 96653, 99045);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `link`=0 AND (`entryorguid`, `id`) IN ((93127, 8), (93127, 9), (96420, 2), (96420, 3), (96655, 2), (96655, 3));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param_string`, `target_type`, `target_param_string`, `comment`) VALUES
(93127, 0, 8, 0, 62, 18435, 1, 134, 195020, 2, '', 7, '', 'Kayn gossip option 1 -> invoker casts 195020 (kill credit Kayn)'),
(93127, 0, 9, 0, 62, 18435, 2, 134, 195020, 2, '', 7, '', 'Kayn gossip option 2 -> invoker casts 195020 (kill credit Kayn)'),
(96420, 0, 2, 0, 62, 18936, 0, 134, 195019, 2, '', 7, '', 'Cyana gossip option 0 -> invoker casts 195019 (kill credit Cyana)'),
(96420, 0, 3, 0, 62, 18936, 1, 134, 195019, 2, '', 7, '', 'Cyana gossip option 1 -> invoker casts 195019 (kill credit Cyana)'),
(96652, 0, 0, 0, 62, 18823, 0, 134, 195022, 2, '', 7, '', 'Mannethrel gossip option 0 -> invoker casts 195022 (kill credit Mannethrel)'),
(96652, 0, 1, 0, 62, 18823, 1, 134, 195022, 2, '', 7, '', 'Mannethrel gossip option 1 -> invoker casts 195022 (kill credit Mannethrel)'),
(96653, 0, 0, 0, 62, 18776, 0, 134, 192136, 2, '', 7, '', 'Izal gossip option 0 -> invoker casts 192136 (Ride to the Fel Hammer credit + taxi)'),
(96655, 0, 2, 0, 62, 18935, 0, 134, 194996, 2, '', 7, '', 'Allari gossip option 0 -> invoker casts 194996 (kill credit Allari)'),
(96655, 0, 3, 0, 62, 18935, 1, 134, 194996, 2, '', 7, '', 'Allari gossip option 1 -> invoker casts 194996 (kill credit Allari)'),
(99045, 0, 0, 0, 62, 18937, 0, 134, 195021, 2, '', 7, '', 'Kor\'vas gossip option 0 -> invoker casts 195021 (kill credit Kor\'vas)'),
(99045, 0, 1, 0, 62, 18937, 1, 134, 195021, 2, '', 7, '', 'Kor\'vas gossip option 1 -> invoker casts 195021 (kill credit Kor\'vas)');
