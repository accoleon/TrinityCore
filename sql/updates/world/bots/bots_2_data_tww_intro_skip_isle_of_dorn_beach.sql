-- the War Within intro for a character that takes the retail intro skip, Zygor
-- 'Leveling Guides\The War Within (70-80)\Story Campaigns\Intro & Isle of Dorn (Story Only)' steps 1-12 and 73-104
-- (ZygorLevelingCommonTWW.lua:3356-3700): 81930 (Alliance) / 78713 (Horde) "The War Within" -> Silithus ->
-- gossip 123176 "<Skip the Dalaran introduction and travel to Dornogal.>" -> Brann 83543 -> Scouting Map 83548 ->
-- the Isle of Dorn beach chain 78530-78536 -> Baelgrim 217852 (78460).
-- Positions: the guide points and the wowhead mapper points (UiMap 84 Stormwind, 85 Orgrimmar, 81 Silithus,
-- 2248 Isle of Dorn, 2339 Dornogal -> world through UiMapAssignment); z = the `.bots floors` top walkable surface

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 91302, 0), (15, 91303, 0), (15, 91304, 0), (19, 0, 83543), (19, 0, 83548), (19, 0, 83550), (19, 0, 83551), (19, 0, 83552));
DELETE FROM `conditions` WHERE `SourceId`=0 AND `ConditionTarget`=0 AND `ConditionValue3`=0 AND `ConditionStringValue1`='' AND (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`) IN ((25, 0, 1817, 0, 27, 50, 3), (25, 0, 1817, 0, 27, 110, 3), (26, 22642, 0, 1, 47, 83548, 74));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91302, 0, 0, 0, 8, 0, 79573, 0, 0, '', 'Thrall (Silithus) - skip the Dalaran introduction - 79573 rewarded'),
(15, 91303, 0, 0, 0, 8, 0, 79573, 0, 0, '', 'Lady Jaina Proudmoore (Silithus) - skip the Dalaran introduction - 79573 rewarded'),
(15, 91304, 0, 0, 0, 48, 0, 446376, 0, 0, '', 'Thrall (Dornogal) - What is the plan? - quest 78536 objective Speak to Thrall not done'),
(19, 0, 83543, 0, 0, 8, 0, 83621, 0, 0, '', 'Adventuring in Khaz Algar - the Dalaran introduction was skipped (83621 rewarded)'),
(19, 0, 83548, 0, 0, 47, 0, 83543, 74, 0, '', 'Isle of Dorn - Adventuring in Khaz Algar taken, complete or rewarded'),
(19, 0, 83550, 0, 0, 47, 0, 83543, 74, 0, '', 'The Ringing Deeps - Adventuring in Khaz Algar taken, complete or rewarded'),
(19, 0, 83551, 0, 0, 47, 0, 83543, 74, 0, '', 'Hallowfall - Adventuring in Khaz Algar taken, complete or rewarded'),
(19, 0, 83552, 0, 0, 47, 0, 83543, 74, 0, '', 'Azj-Kahet - Adventuring in Khaz Algar taken, complete or rewarded'),
(25, 0, 1817, 0, 0, 27, 0, 50, 3, 0, '', 'TerrainSwap 1817 only when player has level 110'),
(26, 22642, 0, 0, 1, 47, 0, 83548, 74, 0, '', 'Apply Phase 22642 if Quest 83548 is taken | complete | rewarded');

DELETE FROM `creature` WHERE `guid` IN (99313020, 99313021, 99313022, 99313023, 99313024, 99313025, 99313026, 99313027, 99313028, 99313029, 99313030, 99313031, 99313032, 99313033, 99313034, 99313035, 99313036, 99313037, 99313038, 99313039, 99313040, 99313041, 99313042, 99313043, 99313044, 99313045);
INSERT INTO `creature` (`guid`, `id`, `map`, `PhaseId`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `ScriptName`) VALUES
(99313020, 221967, 0, 0, -1, -8835.6, 637, 95.2, 5.4, 120, 0, 0, ''),
(99313021, 221949, 1, 0, -1, 1590.3, -4367.3, 20.93, 1, 120, 0, 0, ''),
(99313022, 213620, 1, 0, 1817, -7092.4, 1279.3, -93.32, 2.3, 120, 0, 0, ''),
(99313023, 213625, 1, 0, 1817, -7095.6, 1279.8, -93.32, 1, 120, 0, 0, ''),
(99313024, 211994, 2552, 22642, -1, 2007.2, -859.4, 7.51, 3.5, 120, 0, 0, ''),
(99313025, 211993, 2552, 22642, -1, 2003.8, -854.2, 7.03, 3.5, 120, 0, 0, ''),
(99313026, 212450, 2552, 22642, -1, 2010.5, -863.5, 7.64, 3.5, 120, 0, 0, ''),
(99313027, 223166, 2552, 22642, -1, 2001.5, -982.4, 15.4, 1.6, 120, 0, 0, ''),
(99313028, 213624, 2552, 22642, -1, 1946.3, -927.7, 23.41, 3.1, 120, 0, 0, 'npc_magni_secure_the_beach'),
(99313029, 211858, 2552, 22642, -1, 1920.6, -917.5, 25.6, 0, 30, 0, 0, ''),
(99313030, 211859, 2552, 22642, -1, 1966.2, -937.1, 20.84, 3.1, 120, 0, 0, ''),
(99313031, 214543, 2552, 22642, -1, 1989.6, -994.4, 19.15, 0, 30, 3, 1, ''),
(99313032, 212795, 2552, 22642, -1, 1954.3, -1029.4, 32.68, 0, 30, 0, 0, ''),
(99313033, 212795, 2552, 22642, -1, 1996.4, -935.4, 17.56, 0, 30, 0, 0, ''),
(99313034, 212795, 2552, 22642, -1, 1996.4, -969.6, 16.88, 0, 30, 0, 0, ''),
(99313035, 212795, 2552, 22642, -1, 2042, -986.7, 22.68, 0, 30, 0, 0, ''),
(99313036, 212795, 2552, 22642, -1, 2099, -1003.8, 19.83, 0, 30, 0, 0, ''),
(99313037, 212795, 2552, 22642, -1, 1973.6, -1020.9, 24.47, 0, 30, 0, 0, ''),
(99313038, 212795, 2552, 22642, -1, 1893.9, -1020.9, 32.02, 0, 30, 0, 0, ''),
(99313039, 212795, 2552, 22642, -1, 2064.8, -1038, 14.38, 0, 30, 0, 0, ''),
(99313040, 212795, 2552, 22642, -1, 2019.2, -1038, 18.15, 0, 30, 0, 0, ''),
(99313041, 212795, 2552, 22642, -1, 1928, -1038, 28.05, 0, 30, 0, 0, ''),
(99313042, 216628, 2552, 0, -1, 2247.2, -2238.3, 192.04, 3.9, 120, 0, 0, ''),
(99313043, 212696, 2552, 0, -1, 2240.1, -2245.4, 192.04, 3.9, 120, 0, 0, ''),
(99313044, 217852, 2552, 0, -1, 2400.8, -2293.5, 162.96, 3.4, 120, 0, 0, ''),
(99313045, 219757, 2552, 0, -1, 2384.8, -2299.6, 163.02, 0.3, 120, 0, 0, '');

DELETE FROM `creature_questender` WHERE `id` IN (211859, 211994, 213620, 216628, 217852);
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((211993, 78531), (213625, 81930));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(211859, 78533),
(211993, 78531),
(211994, 78530),
(211994, 78532),
(211994, 83548),
(213620, 78713),
(213625, 81930),
(216628, 78534),
(217852, 78535),
(217852, 78536);

DELETE FROM `creature_queststarter` WHERE `id` IN (211859, 212450, 216628, 217852, 221949, 221967, 223166, 227038);
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((206017, 83543), (211994, 78530));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(206017, 83543),
(211859, 78534),
(211994, 78530),
(212450, 78533),
(216628, 78535),
(217852, 78460),
(217852, 78536),
(221949, 78713),
(221967, 81930),
(223166, 78532),
(227038, 83548),
(227038, 83550),
(227038, 83551),
(227038, 83552);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (211859, 212450, 221949, 221967, 223166);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `ScriptName`='npc_lokren_they_come_from_below' WHERE `entry`=212696;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `ScriptName`='npc_isle_of_dorn_damaged_arcane_relic' WHERE `entry`=212795;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `ScriptName`='npc_silithus_war_within_skip' WHERE `entry` IN (213620, 213625);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `ScriptName`='npc_isle_of_dorn_polymorphed_victim' WHERE `entry`=214543;
UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `ScriptName`='npc_baelgrim_dornogal_wall' WHERE `entry`=216628;
UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `ScriptName`='npc_baelgrim_dornogal_regroup' WHERE `entry`=217852;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_thrall_impossible_odds' WHERE `entry`=219757;
UPDATE `creature_template` SET `npcflag`=2, `unit_flags3`=16777216, `ScriptName`='npc_dornogal_scouting_map' WHERE `entry`=227038;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (213620, 213625, 219757);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(213620, 91302),
(213625, 91303),
(219757, 91304);

DELETE FROM `gameobject` WHERE `guid` IN (99313020, 99313021, 99313022, 99313023);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `PhaseId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99313020, 414957, 2552, 22642, 2030.6, -920, 14.37, 1, 30, 255, 1),
(99313021, 415005, 2552, 22642, 2136.6, -932, 11.43, 1, 30, 255, 1),
(99313022, 414927, 2552, 22642, 2053.4, -1021.7, 14.9, 1, 30, 255, 1),
(99313023, 414871, 2552, 22642, 2000.4, -979.9, 16.11, 1, 30, 255, 1);

UPDATE `gameobject_template` SET `ScriptName`='go_isle_of_dorn_crash_survivor_aid' WHERE `entry` IN (414871, 414919, 414927, 414957, 415005);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (91302, 91303, 91304);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91302, 16777215),
(91303, 16777215),
(91304, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91302, 91303, 91304);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(91302, 123176, 0, 'I have heard this tale before. <Skip the Dalaran introduction and travel to Dornogal.>', 0),
(91303, 123176, 0, 'I have heard this tale before. <Skip the Dalaran introduction and travel to Dornogal.>', 0),
(91304, 121391, 0, 'What is the plan?', 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (212696, 212795, 214543);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(212696, 36177, 3),
(212795, 36177, 3),
(214543, 36177, 3);

DELETE FROM `quest_template` WHERE `ID` IN (79573, 83621);
INSERT INTO `quest_template` (`ID`, `Flags`, `LogTitle`) VALUES
(79573, 1024, 'Tracking Quest'),
(83621, 1024, 'Tracking Quest - Dalaran Introduction Skipped');

DELETE FROM `spell_script_names` WHERE `spell_id`=460271;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(460271, 'spell_war_within_teleportation_scroll');
