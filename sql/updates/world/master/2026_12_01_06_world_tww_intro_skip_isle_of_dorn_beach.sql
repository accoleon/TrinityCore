-- Roadmap item 1302: the War Within intro for a character that takes the retail intro skip, Zygor
-- 'Leveling Guides\The War Within (70-80)\Story Campaigns\Intro & Isle of Dorn (Story Only)' steps 1-12 and 73-104
-- (ZygorLevelingCommonTWW.lua:3356-3700): 81930 (Alliance) / 78713 (Horde) "The War Within" -> Silithus ->
-- gossip 123176 "<Skip the Dalaran introduction and travel to Dornogal.>" -> Brann 83543 -> Scouting Map 83548 ->
-- the Isle of Dorn beach chain 78530-78536 -> Baelgrim 217852 (78460).
-- Positions: the guide points and the wowhead mapper points (UiMap 84 Stormwind, 85 Orgrimmar, 81 Silithus,
-- 2248 Isle of Dorn, 2339 Dornogal -> world through UiMapAssignment); z = the `.bots floors` top walkable surface
-- probed on slice-i1302 at (x, y), except Silithus, whose Wound terrain (swap map 1817) is read from Magni's
-- Encampment spawns (-93.32). The Dalaran introduction (guide steps 13-72, map 2731) is item 1332: nothing of it here.

SET @CGUID := 99313020;
SET @OGUID := 99313020;

-- Tracking quests: 79573 (wowhead "Tracking Quest": the intro skip is unlocked) and 83621 (the guide's
-- `completedq(83621)` gate on the skip branch, steps 71-73: the skip was taken). No givers, no rewards.
DELETE FROM `quest_template` WHERE `ID` IN (79573, 83621);
INSERT INTO `quest_template` (`ID`, `QuestType`, `Flags`, `LogTitle`, `VerifiedBuild`) VALUES
(79573, 2, 1024, 'Tracking Quest', 0),                                  -- QUEST_FLAGS_TRACKING_EVENT
(83621, 2, 1024, 'Tracking Quest - Dalaran Introduction Skipped', 0);

-- The Silithus Wound terrain (swap map 1817) was gated at level 110 before the level squish, so a level-70
-- character saw pre-Wound Silithus and the guide's `not InPhase("Old Silithus")` never held: level 50 now.
UPDATE `conditions` SET `ConditionValue1` = 50 WHERE `SourceTypeOrReferenceId` = 25 AND `SourceEntry` = 1817
    AND `ConditionTypeOrReference` = 27 AND `ConditionValue1` = 110;

-- Quest givers. npcflag 1 gossip, 2 questgiver, 16777216 spellclick.
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` IN (221967, 221949, 223166, 212450, 211859, 216628, 217852);
UPDATE `creature_template` SET `npcflag` = 3, `ScriptName` = 'npc_silithus_war_within_skip' WHERE `entry` IN (213620, 213625);
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_thrall_impossible_odds' WHERE `entry` = 219757;
UPDATE `creature_template` SET `npcflag` = 2, `ScriptName` = 'npc_dornogal_scouting_map' WHERE `entry` = 227038;
UPDATE `creature_template` SET `ScriptName` = 'npc_baelgrim_dornogal_wall' WHERE `entry` = 216628;
UPDATE `creature_template` SET `ScriptName` = 'npc_baelgrim_dornogal_regroup' WHERE `entry` = 217852;
UPDATE `creature_template` SET `npcflag` = 16777216, `ScriptName` = 'npc_isle_of_dorn_polymorphed_victim' WHERE `entry` = 214543;
UPDATE `creature_template` SET `npcflag` = 16777216, `ScriptName` = 'npc_isle_of_dorn_damaged_arcane_relic' WHERE `entry` = 212795;
UPDATE `creature_template` SET `npcflag` = 16777216, `ScriptName` = 'npc_lokren_they_come_from_below' WHERE `entry` = 212696;
UPDATE `creature_template` SET `faction` = 16, `ScriptName` = 'npc_queensguard_zirix' WHERE `entry` = 211858;
UPDATE `gameobject_template` SET `ScriptName` = 'go_isle_of_dorn_crash_survivor_aid' WHERE `entry` IN (414957, 414919, 415005, 414927, 414871);

-- The click spells: 36177 "Dummy" (one DUMMY effect on the caster, instant, self range) cast by and on the
-- clicker; the creature's OnSpellClick is the credit.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (214543, 212795, 212696);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(214543, 36177, 3, 0),
(212795, 36177, 3, 0),
(212696, 36177, 3, 0);

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+30;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
-- the two starters of "The War Within" (wowhead quest 81930 / 78713 Start)
(@CGUID+0,  221967, 0,    0, 0, '0', 0, 0, 0, -1,   0, 0, -8835.60,   637.00,  95.20, 5.400, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Lady Jaina Proudmoore, Stormwind 62.5,72.5
(@CGUID+1,  221949, 1,    0, 0, '0', 0, 0, 0, -1,   0, 0,  1590.30, -4367.30,  20.93, 1.000, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Thrall, Orgrimmar Valley of Strength 49.5,77.3
-- Silithus, Magni's Encampment in the Wound (terrain swap 1817)
(@CGUID+2,  213620, 1,    0, 0, '0', 0, 0, 0, 1817, 0, 0, -7092.40,  1279.30, -93.32, 2.300, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Thrall, Silithus 41.96,45.05
(@CGUID+3,  213625, 1,    0, 0, '0', 0, 0, 0, 1817, 0, 0, -7095.60,  1279.80, -93.32, 1.000, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Lady Jaina Proudmoore, Silithus 41.93,45.11
-- Isle of Dorn, the beach (Tranquil Strand): phase 22642, the beach's phase (area 14774) that the bot holds from 78529 or 83548 on; a phase-0 spawn is hidden while it does
(@CGUID+4,  211994, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2007.20,  -859.40,   7.51, 3.500, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Lady Jaina Proudmoore, 29.51,55.01
(@CGUID+5,  211993, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2003.80,  -854.20,   7.03, 3.500, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Thrall, 29.45,55.07
(@CGUID+6,  212450, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2010.50,  -863.50,   7.64, 3.500, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Anduin Wrynn, 29.53,54.98
(@CGUID+7,  223166, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2001.50,  -982.40,  15.40, 1.600, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Archmage Aethas Sunreaver, 30.95,55.11
(@CGUID+8,  213624, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1946.30,  -927.70,  23.41, 3.100, 120, 0, 0, NULL, 0, NULL, 'npc_magni_secure_the_beach', NULL, 0), -- Magni Bronzebeard, 30.31,56.08
(@CGUID+9,  211858, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1920.60,  -917.50,  25.60, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Queensguard Zirix, 30.19,56.53
(@CGUID+10, 211859, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1966.20,  -937.10,  20.84, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, 30.42,55.73
(@CGUID+11, 214543, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1989.60,  -994.40,  19.15, 0.000,  30, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Polymorphed Victim, 31.09,55.32
(@CGUID+12, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1954.30, -1029.40,  32.68, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Damaged Arcane Relic, 31.50,55.94 (guide point)
(@CGUID+13, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1996.40,  -935.40,  17.56, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 30.4,55.2
(@CGUID+14, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1996.40,  -969.60,  16.88, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 30.8,55.2
(@CGUID+15, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2042.00,  -986.70,  22.68, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31,54.4
(@CGUID+16, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2099.00, -1003.80,  19.83, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31.2,53.4
(@CGUID+17, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1973.60, -1020.90,  24.47, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31.4,55.6
(@CGUID+18, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1893.90, -1020.90,  32.02, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31.4,57
(@CGUID+19, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2064.80, -1038.00,  14.38, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31.6,54
(@CGUID+20, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  2019.20, -1038.00,  18.15, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31.6,54.8
(@CGUID+21, 212795, 2552, 0, 0, '0', 0, 22642, 0, -1,   0, 0,  1928.00, -1038.00,  28.05, 0.000,  30, 0, 0, NULL, 0, NULL, '', NULL, 0), -- 31.6,56.4
-- Dornogal
(@CGUID+22, 216628, 2552, 0, 0, '0', 0, 0, 0, -1,   0, 0,  2247.20, -2238.30, 192.04, 3.900, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, Dornogal 33.57,75.20: the gate passage under the wall (z 192.04); retail stands him on the wall top (z 245.49), reached on the Trained Stormrook
(@CGUID+23, 212696, 2552, 0, 0, '0', 0, 0, 0, -1,   0, 0,  2240.10, -2245.40, 192.04, 3.900, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Lokren, Dornogal 33.91,75.71, beside Baelgrim under the wall
(@CGUID+24, 217852, 2552, 0, 0, '0', 0, 0, 0, -1,   0, 0,  2400.80, -2293.50, 162.96, 3.400, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, Dornogal 36.20,64.23
(@CGUID+25, 219757, 2552, 0, 0, '0', 0, 0, 0, -1,   0, 0,  2384.80, -2299.60, 163.02, 0.300, 120, 0, 0, NULL, 0, NULL, '', NULL, 0); -- Thrall, Dornogal 36.49,65.37

DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID+0 AND @OGUID+5;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID+0, 414957, 2552, 0, 0, '0', 0, 22642, 0, -1, 2030.60,  -920.00, 14.37, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Hastily-Prepared Antidote, 30.22,54.60
(@OGUID+1, 415005, 2552, 0, 0, '0', 0, 22642, 0, -1, 2136.60,  -932.00, 11.43, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Dalaran Power Shard, 30.36,52.74
(@OGUID+2, 414927, 2552, 0, 0, '0', 0, 22642, 0, -1, 2053.40, -1021.70, 14.90, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Rittsyn's Soulstone, 31.41,54.20
(@OGUID+3, 414871, 2552, 0, 0, '0', 0, 22642, 0, -1, 2000.40,  -979.90, 16.11, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0); -- Sunreaver Satchel, 30.92,55.13

-- Quest relations (wowhead Start / End tabs). Thrall 211993's 78714 row is the Dalaran introduction's (item 1332).
DELETE FROM `creature_queststarter` WHERE `quest` IN (81930, 78713, 83543, 83548, 83550, 83551, 83552, 78530, 78532, 78533, 78534, 78535, 78536, 78460);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(221967, 81930, 0),
(221949, 78713, 0),
(206017, 83543, 0),
(227038, 83548, 0),
(227038, 83550, 0),
(227038, 83551, 0),
(227038, 83552, 0),
(211994, 78530, 0),
(223166, 78532, 0),
(212450, 78533, 0),
(211859, 78534, 0),
(216628, 78535, 0),
(217852, 78536, 0),
(217852, 78460, 0);
DELETE FROM `creature_questender` WHERE `quest` IN (81930, 78713, 83548, 78530, 78531, 78532, 78533, 78534, 78535, 78536);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(213625, 81930, 0),
(213620, 78713, 0),
(211994, 83548, 0),
(211994, 78530, 0),
(211993, 78531, 0),
(211994, 78532, 0),
(211859, 78533, 0),
(216628, 78534, 0),
(217852, 78535, 0),
(217852, 78536, 0);

-- Brann offers 83543 only on the skip branch (the guide's `completedq(83621)`), and the Scouting Map's zones
-- while 83543 is in the log or done (CONDITION_SOURCE_TYPE_QUEST_AVAILABLE).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` IN (83543, 83548, 83550, 83551, 83552);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(19, 0, 83543, 0, 0, 8,  0, 83621, 0,  0, '', 0, 0, 0, '', 'Adventuring in Khaz Algar - the Dalaran introduction was skipped (83621 rewarded)'),
(19, 0, 83548, 0, 0, 47, 0, 83543, 74, 0, '', 0, 0, 0, '', 'Isle of Dorn - Adventuring in Khaz Algar taken, complete or rewarded'),
(19, 0, 83550, 0, 0, 47, 0, 83543, 74, 0, '', 0, 0, 0, '', 'The Ringing Deeps - Adventuring in Khaz Algar taken, complete or rewarded'),
(19, 0, 83551, 0, 0, 47, 0, 83543, 74, 0, '', 0, 0, 0, '', 'Hallowfall - Adventuring in Khaz Algar taken, complete or rewarded'),
(19, 0, 83552, 0, 0, 47, 0, 83543, 74, 0, '', 0, 0, 0, '', 'Azj-Kahet - Adventuring in Khaz Algar taken, complete or rewarded');

-- Tranquil Strand - Nerubian Battle (phase 22642, the beach's nerubians of 78530) is shown with 78529 (the
-- Dalaran introduction's landing); on the skip branch the beach chain starts at 83548 instead.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 22642 AND `ElseGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 22642, 0, 0, 1, 47, 0, 83548, 74, 0, '', 0, 0, 0, '', 'Apply Phase 22642 if Quest 83548 is taken | complete | rewarded');

-- Gossip. Menus 91302-91304 are private (retail's ids are not known); 16777215 is the default npc text.
-- Option 123176 is offered only to a character with 79573 rewarded (CONDITION_QUESTREWARDED);
-- option 121391 while 78536 "Speak to Thrall" is open (CONDITION_QUEST_OBJECTIVE_PROGRESS = 0).
DELETE FROM `gossip_menu` WHERE `MenuID` IN (91302, 91303, 91304);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(91302, 16777215, 0),
(91303, 16777215, 0),
(91304, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91302, 91303, 91304);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(91302, 123176, 0, 0, 'I have heard this tale before. <Skip the Dalaran introduction and travel to Dornogal.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(91303, 123176, 0, 0, 'I have heard this tale before. <Skip the Dalaran introduction and travel to Dornogal.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(91304, 121391, 0, 0, 'What is the plan?', 0, 0, 1, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (213620, 213625, 219757);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(213620, 91302, 0),
(213625, 91303, 0),
(219757, 91304, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (91302, 91303, 91304);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91302, 0, 0, 0, 8,  0, 79573,  0, 0, '', 0, 0, 0, '', 'Thrall (Silithus) - skip the Dalaran introduction - 79573 rewarded'),
(15, 91303, 0, 0, 0, 8,  0, 79573,  0, 0, '', 0, 0, 0, '', 'Lady Jaina Proudmoore (Silithus) - skip the Dalaran introduction - 79573 rewarded'),
(15, 91304, 0, 0, 0, 48, 0, 446376, 0, 0, '', 0, 0, 0, '', 'Thrall (Dornogal) - What is the plan? - quest 78536 objective Speak to Thrall not done');

-- Teleportation Scroll 227669 (spell 460271): effect 0 DUMMY is the teleport to Magni's Encampment in Silithus.
DELETE FROM `spell_script_names` WHERE `spell_id` = 460271 AND `ScriptName` = 'spell_war_within_teleportation_scroll';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(460271, 'spell_war_within_teleportation_scroll');
