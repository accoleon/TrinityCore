-- Roadmap item 1333: the War Within, Isle of Dorn chapter 2 "Coreway and the Fourth Seat", Zygor
-- 'Leveling Guides\The War Within (70-80)\Story Campaigns\Intro & Isle of Dorn (Story Only)' steps 104-172
-- (ZygorLevelingCommonTWW.lua:3777-4036): 78460 Hypocenter, 78468 The Archive, 78457 Stones of Dornogal,
-- 78459 State of the Union, 78461 The Fourth Seat, 78464 Delve into the Earth, 79553 A Natural Remedy,
-- 78463 Building Blocks, 78462 Echoes of Compassion, 78470 The Proscenium, 79701 The Cavalry is Here,
-- 79721 Fire in the Hole and the offer of 78471 Convergence.
-- Positions: the guide points through UiMapAssignment (UiMap 2339 Dornogal, 2248 Isle of Dorn -> map 2552), as the
-- guide table's world_x/world_y; z = the `.bots floors` surface probed on slice-i1333 at (x, y).
-- Gossip option ids are the guide's `|gossip` ids; menus 91320-91331 are private (retail's menu ids are not known).
-- The Earthcrawl Mines (map 2680) is not on this server (item 1351): its four in-delve objectives are credited by the
-- stand-in in zone_isle_of_dorn.cpp.

SET @CGUID := 99313330;
SET @OGUID := 99313330;

-- npcflag 1 gossip, 2 questgiver, 16777216 spellclick.
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` IN (217853, 217857, 217854, 217864, 217878, 217898, 217881, 217766, 212295);
UPDATE `creature_template` SET `npcflag` = 3, `ScriptName` = 'npc_merrix_council_of_dornogal' WHERE `entry` = 217861;
UPDATE `creature_template` SET `npcflag` = 3, `ScriptName` = 'npc_adelgonn_find' WHERE `entry` = 217879;
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_auditor_balwurz_talk' WHERE `entry` = 223728;
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_oathsworn_peacekeeper_profession_trainer' WHERE `entry` = 219014;
UPDATE `creature_template` SET `ScriptName` = 'npc_dornogal_signet_introduction' WHERE `entry` IN (212369, 212370, 206017);
UPDATE `creature_template` SET `npcflag` = 16777216, `ScriptName` = 'npc_coreway_worker_hypocenter' WHERE `entry` IN (216985, 219992, 219993);
UPDATE `creature_template` SET `npcflag` = 16777216, `ScriptName` = 'npc_injured_earthen_echoes' WHERE `entry` IN (215765, 223459);
UPDATE `creature_template` SET `npcflag` = 16777216, `ScriptName` = 'npc_findorn_in_the_pool' WHERE `entry` = 217502;
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_findorn_pick_up' WHERE `entry` = 216109;
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_ebona_assess' WHERE `entry` = 216111;
UPDATE `creature_template` SET `npcflag` = 1, `ScriptName` = 'npc_brann_earthcrawl_mines' WHERE `entry` = 213030;
UPDATE `creature_template` SET `ScriptName` = 'npc_chapter2_credit_point' WHERE `entry` = 218113;
-- hostile mobs: Budling Morel, Rustul Titancap (79553) and the nerubians of 79701
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (212577, 213115);
UPDATE `creature_template` SET `faction` = 16 WHERE `entry` IN (216191, 216192, 216193, 216194, 216197, 217784);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2797 WHERE `Entry` IN (212577, 213115) AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `LootID` = `Entry` WHERE `Entry` IN (212577, 212578, 212579, 213115) AND `DifficultyID` = 0;

-- 79553: Fungarian Chunks 213233 drop from the four mushroom mobs (wowhead item 213233)
DELETE FROM `creature_loot_template` WHERE `Entry` IN (212577, 212578, 212579, 213115);
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(212577, 0, 213233, 100, 0, 1, 0, 1, 2, 'Budling Morel - Fungarian Chunks'),
(212578, 0, 213233, 100, 0, 1, 0, 1, 2, 'Agaric Spreader - Fungarian Chunks'),
(212579, 0, 213233, 100, 0, 1, 0, 1, 2, 'Scarlet Stinkcap - Fungarian Chunks'),
(213115, 0, 213233, 100, 0, 1, 0, 1, 2, 'Rustul Titancap - Fungarian Chunks');

-- 78463: Glittering Ore 211962 from the Unsorted Ore Pile (a chest, Data1 = loot id)
UPDATE `gameobject_template` SET `Data1` = 416950 WHERE `entry` = 416950;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 416950;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(416950, 0, 211962, 100, 0, 1, 0, 2, 3, 'Unsorted Ore Pile - Glittering Ore');

-- 78460: the Earthen Memory Gem 217610 (the quest's optional item objective, deposited for 78468) lies with the Dead
-- Earthen, a chest (Data1 = loot id)
UPDATE `gameobject_template` SET `Data1` = 433084 WHERE `entry` = 433084;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 433084;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(433084, 0, 217610, 100, 1, 1, 0, 1, 1, 'Dead Earthen - Earthen Memory Gem');

-- gameobject scripts
UPDATE `gameobject_template` SET `ScriptName` = 'go_coreway_rubble' WHERE `entry` IN (415587, 421552, 421554);
UPDATE `gameobject_template` SET `ScriptName` = 'go_dead_earthen_memory_gem' WHERE `entry` = 433084;
UPDATE `gameobject_template` SET `ScriptName` = 'go_archival_repository_deposit' WHERE `entry` = 432948;
UPDATE `gameobject_template` SET `ScriptName` = 'go_earthen_teleporter_foundation_hall' WHERE `entry` = 415760;
-- Explorer's League Supplies (guide step 137 / quest 78464 objective 448250): no template exists in the client data
-- read here, so a private entry; the display is the generic supplies crate of 175628.
DELETE FROM `gameobject_template` WHERE `entry` = 99133301;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99133301, 10, 285, 'Explorer''s League Supplies', 1, 'go_explorers_league_supplies', 0);

-- spellclick (36177 Dummy, as the beach chain): the click's OnSpellClick is the credit
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (216985, 219992, 219993, 215765, 223459, 217502);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(216985, 36177, 3, 0),
(219992, 36177, 3, 0),
(219993, 36177, 3, 0),
(215765, 36177, 3, 0),
(223459, 36177, 3, 0),
(217502, 36177, 3, 0);

-- Spawns
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+99;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID+0, 216985, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2369.30, -2270.00, 162.72, 3.000, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Coreway Worker, 35.08,66.48
(@CGUID+1, 219992, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2365.20, -2236.20, 162.72, 3.000, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Coreway Worker, 33.47,66.77
(@CGUID+2, 219993, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2402.60, -2239.80, 162.96, 3.000, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Coreway Worker, 33.64,64.10
(@CGUID+3, 217853, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2464.50, -2156.00, 182.50, 3.300, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, the Archive 29.65,59.68
(@CGUID+4, 217857, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2460.80, -2150.50, 182.78, 3.300, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Speaker Brinthe, 29.39,59.94
(@CGUID+5, 217854, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2467.70, -2150.70, 182.78, 3.300, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Merrix, 29.40,59.45
(@CGUID+6, 217861, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2936.00, -2370.60, 266.25, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Merrix, Foundation Hall 39.87,26.00
(@CGUID+7, 217864, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2938.20, -2384.90, 265.50, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Moira Thaurissan, 40.55,25.84
(@CGUID+8, 223728, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2961.90, -2354.20, 271.85, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Auditor Balwurz, 39.09,24.15
(@CGUID+9, 217879, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1002.70, -1914.80, 76.93, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Adelgonn, 41.86,72.64
(@CGUID+10, 217881, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1001.60, -1907.10, 78.11, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, 41.77,72.66
(@CGUID+11, 217878, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 999.90, -1917.30, 77.00, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Moira Thaurissan, 41.89,72.69
(@CGUID+12, 216109, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 984.50, -1908.80, 78.54, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Findorn (talk), 41.79,72.96
(@CGUID+13, 217502, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 996.40, -1915.60, 76.98, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Findorn (in the pool), 41.87,72.75
(@CGUID+14, 216111, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1001.00, -1914.80, 76.83, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Ebona, 41.86,72.67
(@CGUID+15, 215765, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1014.70, -1905.40, 78.15, 3.100, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Injured Earthen
(@CGUID+16, 215765, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1019.20, -1912.20, 78.62, 3.100, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Injured Earthen
(@CGUID+17, 215765, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 982.80, -1921.60, 78.76, 3.100, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Injured Earthen
(@CGUID+18, 215765, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 981.60, -1919.90, 78.90, 3.100, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Injured Earthen
(@CGUID+19, 223459, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1003.80, -1932.70, 78.52, 3.100, 60, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Injured Earthen
(@CGUID+20, 213030, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 966.80, -1659.30, 82.55, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Brann Bronzebeard, the Earthcrawl Mines delve 38.87,73.27
(@CGUID+21, 218113, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 929.20, -1631.90, 83.30, 0.000, 120, 0, 0, NULL, 0, NULL, '', 'earthcrawl_entrance', 0), -- Earthcrawl Mines entrance stand-in, 38.55,73.93
(@CGUID+22, 212579, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 860.00, -1425.00, 45.84, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+23, 212579, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 870.00, -1425.00, 44.06, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+24, 212579, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 880.00, -1425.00, 43.28, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+25, 212579, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 860.00, -1415.00, 45.65, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+26, 212579, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 870.00, -1415.00, 43.40, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+27, 212577, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 880.00, -1415.00, 43.24, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+28, 212577, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 860.00, -1405.00, 44.23, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+29, 212577, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 870.00, -1405.00, 43.29, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+30, 213115, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 880.00, -1405.00, 43.97, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+31, 213115, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 860.00, -1395.00, 43.49, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+32, 212578, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 870.00, -1395.00, 43.31, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+33, 212578, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 880.00, -1395.00, 43.93, 0.000, 180, 3, 0, NULL, 1, NULL, '', NULL, 0), -- Fungarian Chunks mob
(@CGUID+34, 217898, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2177.00, -3168.50, 135.08, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Moira Thaurissan, 56.53,52.03
(@CGUID+35, 217766, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2177.60, -3171.00, 135.16, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, 56.56,52.02
(@CGUID+36, 212295, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2173.10, -3180.40, 135.92, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Wenbrandt, 56.67,52.10
(@CGUID+37, 217766, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2401.50, -3161.60, 167.29, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Baelgrim, 56.45,48.09
(@CGUID+38, 212295, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2409.50, -3159.10, 167.48, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Wenbrandt, 56.42,47.95
(@CGUID+39, 217898, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2408.90, -3164.20, 167.47, 3.100, 120, 0, 0, NULL, 0, NULL, '', NULL, 0), -- Moira Thaurissan, 56.48,47.96
(@CGUID+40, 218113, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2171.30, -3186.40, 135.71, 0.000, 30, 0, 0, NULL, 0, NULL, '', 'cinderbrew_burrow_1', 0), -- Nerubian burrow / check-up stand-in, tutorial burrow 56.74,52.13
(@CGUID+41, 218113, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2264.80, -3312.90, 142.58, 0.000, 30, 0, 0, NULL, 0, NULL, '', 'cinderbrew_burrow_2', 0), -- Nerubian burrow / check-up stand-in, burrow 58.22,50.49
(@CGUID+42, 218113, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2328.60, -3190.70, 133.65, 0.000, 30, 0, 0, NULL, 0, NULL, '', 'cinderbrew_burrow_3', 0), -- Nerubian burrow / check-up stand-in, burrow 56.79,49.37
(@CGUID+43, 218113, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2321.80, -3040.30, 143.73, 0.000, 30, 0, 0, NULL, 0, NULL, '', 'cinderbrew_burrow_4', 0), -- Nerubian burrow / check-up stand-in, burrow 55.03,49.49
(@CGUID+44, 218113, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2278.50, -3145.40, 129.32, 0.000, 30, 0, 0, NULL, 0, NULL, '', 'alleria_check', 0), -- Nerubian burrow / check-up stand-in, Alleria Windrunner 56.26,50.25
(@CGUID+45, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2225.00, -3190.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+46, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2237.00, -3190.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+47, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2249.00, -3190.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+48, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2261.00, -3190.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+49, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2225.00, -3182.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+50, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2237.00, -3182.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+51, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2249.00, -3182.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+52, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2261.00, -3182.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+53, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2225.00, -3174.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+54, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2237.00, -3174.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+55, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2249.00, -3174.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+56, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2261.00, -3174.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+57, 216197, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2225.00, -3166.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+58, 216193, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2237.00, -3166.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+59, 216193, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2249.00, -3166.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+60, 216193, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2261.00, -3166.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+61, 216192, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2225.00, -3158.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+62, 216192, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2237.00, -3158.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+63, 216192, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2249.00, -3158.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+64, 216194, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2261.00, -3158.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+65, 216194, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2225.00, -3150.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+66, 216194, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2237.00, -3150.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+67, 216191, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2249.00, -3150.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0), -- Nerubian invader
(@CGUID+68, 217784, 2552, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2261.00, -3150.00, 129.32, 0.000, 15, 2, 0, NULL, 1, NULL, '', NULL, 0); -- Nerubian invader

DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID+0 AND @OGUID+29;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID+0, 415587, 2552, 0, 0, '0', 0, 0, 0, -1, 2393.80, -2233.90, 162.86, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Coreway Rubble, 33.36,64.73
(@OGUID+1, 433084, 2552, 0, 0, '0', 0, 0, 0, -1, 2393.80, -2235.10, 162.82, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Dead Earthen, 33.42,64.73
(@OGUID+2, 421552, 2552, 0, 0, '0', 0, 0, 0, -1, 2423.60, -2204.30, 181.59, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Coreway Rubble, 31.95,62.60
(@OGUID+3, 421554, 2552, 0, 0, '0', 0, 0, 0, -1, 2448.80, -2190.00, 181.59, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Coreway Rubble, 31.27,60.80
(@OGUID+4, 415587, 2552, 0, 0, '0', 0, 0, 0, -1, 2468.80, -2190.00, 181.59, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Coreway Rubble, 31.27,59.37
(@OGUID+5, 432948, 2552, 0, 0, '0', 0, 0, 0, -1, 2464.50, -2146.90, 188.25, 0.000, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Archival Repository, 29.22,59.68 (upstairs)
(@OGUID+6, 99133301, 2552, 0, 0, '0', 0, 0, 0, -1, 966.20, -1661.80, 82.75, 0.000, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Explorer's League Supplies, 38.90,73.28
(@OGUID+7, 423582, 2552, 0, 0, '0', 0, 0, 0, -1, 2177.60, -3179.60, 135.56, 0.000, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Cinderbrew Keg, 56.66,52.02
(@OGUID+8, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 850.00, -1425.00, 47.50, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+9, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 850.00, -1435.00, 48.82, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+10, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 860.00, -1435.00, 48.13, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+11, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 870.00, -1435.00, 46.68, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+12, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 880.00, -1435.00, 45.41, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+13, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 850.00, -1395.00, 44.50, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+14, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 860.00, -1445.00, 49.81, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+15, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 870.00, -1445.00, 47.97, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+16, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 880.00, -1445.00, 46.46, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0), -- Unsorted Ore Pile
(@OGUID+17, 416950, 2552, 0, 0, '0', 0, 0, 0, -1, 850.00, -1445.00, 51.14, 0.000, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0); -- Unsorted Ore Pile

-- Quest relations (wowhead Start / End tabs of each quest; 78460's starter 217852 is chapter 1's).
DELETE FROM `creature_queststarter` WHERE `quest` IN (78468, 78457, 78459, 78461, 78464, 79553, 78463, 78462, 78470, 79701, 79721, 78471);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(217857, 78468, 0),
(217854, 78457, 0),
(217861, 78459, 0),
(217864, 78461, 0),
(217879, 78464, 0),
(217879, 79553, 0),
(217881, 78463, 0),
(217879, 78462, 0),
(217878, 78470, 0),
(217766, 79701, 0),
(212295, 79721, 0),
(217898, 78471, 0);
DELETE FROM `creature_questender` WHERE `quest` IN (78460, 78468, 78457, 78459, 78461, 78464, 79553, 78463, 78462, 78470, 79701, 79721);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(217853, 78460, 0),
(217857, 78468, 0),
(217861, 78457, 0),
(217861, 78459, 0),
(217879, 78461, 0),
(217879, 78464, 0),
(217879, 79553, 0),
(217881, 78463, 0),
(217879, 78462, 0),
(217898, 78470, 0),
(217766, 79701, 0),
(212295, 79721, 0);

-- The chapter's order (each quest is offered once the one before it in the guide is rewarded)
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(78468, 78460), (78457, 78460), (78459, 78457), (78461, 78459), (78464, 78461), (79553, 78464), (78463, 78464),
(78462, 79553), (78470, 78462), (79701, 78470), (79721, 78470), (78471, 79721)
ON DUPLICATE KEY UPDATE `PrevQuestID` = VALUES(`PrevQuestID`);

-- Gossip. Option ids are the guide's; every option is offered while its quest is in progress
-- (CONDITION_QUESTTAKEN 9 on the option, SourceTypeOrReferenceId 15).
DELETE FROM `gossip_menu` WHERE `MenuID` BETWEEN 91320 AND 91331;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(91320, 16777215, 0), (91321, 16777215, 0), (91322, 16777215, 0), (91323, 16777215, 0), (91324, 16777215, 0), (91325, 16777215, 0),
(91326, 16777215, 0), (91328, 16777215, 0), (91329, 16777215, 0), (91330, 16777215, 0), (91331, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` BETWEEN 91320 AND 91330;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(91320, 122786, 0, 0, 'Profession Trainer', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91321, 120909, 0, 0, '<Introduce yourself with Councilward''s Signet.>', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91322, 120913, 0, 0, '<Introduce yourself with Councilward''s Signet.>', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91323, 122129, 0, 0, 'You made it, Brann! What''s going on here?', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91324, 122305, 0, 0, 'Tell me about the Council of Dornogal.', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91325, 122307, 0, 0, 'Are you Adelgonn?', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91326, 120958, 0, 0, 'Let''s go save the earthen in the delve.', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91326, 120969, 1, 0, 'What will you do now?', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91328, 122660, 0, 0, '<View Brann Bronzebeard''s supplies.>', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91329, 120682, 0, 0, '<Carry Findorn to the pool.>', 0, 0, 1, 0, 0, 0, 0, 0, 0),
(91330, 120684, 0, 0, 'How is Ebona doing?', 0, 0, 1, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (219014, 212369, 212370, 206017, 217861, 217879, 213030, 216109, 216111, 223728) AND `MenuID` BETWEEN 91320 AND 91331;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(219014, 91320, 0),
(212369, 91321, 0),
(212370, 91322, 0),
(206017, 91323, 0),
(217861, 91324, 0),
(217879, 91325, 0),
(213030, 91326, 0),
(216109, 91329, 0),
(216111, 91330, 0),
(223728, 91331, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` BETWEEN 91320 AND 91330;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91320, 0, 0, 0, 9, 0, 78457, 0, 0, '', 0, 0, 0, '', 'Oathsworn Peacekeeper - Profession Trainer - Stones of Dornogal in progress'),
(15, 91321, 0, 0, 0, 9, 0, 78457, 0, 0, '', 0, 0, 0, '', 'Breem - introduce yourself - Stones of Dornogal in progress'),
(15, 91322, 0, 0, 0, 9, 0, 78457, 0, 0, '', 0, 0, 0, '', 'Ronesh - introduce yourself - Stones of Dornogal in progress'),
(15, 91323, 0, 0, 0, 9, 0, 78457, 0, 0, '', 0, 0, 0, '', 'Brann Bronzebeard - You made it - Stones of Dornogal in progress'),
(15, 91324, 0, 0, 0, 9, 0, 78459, 0, 0, '', 0, 0, 0, '', 'Merrix - Council of Dornogal - State of the Union in progress'),
(15, 91325, 0, 0, 0, 9, 0, 78461, 0, 0, '', 0, 0, 0, '', 'Adelgonn - Are you Adelgonn - The Fourth Seat in progress'),
(15, 91326, 0, 0, 0, 48, 0, 446659, 0, 0, '', 0, 0, 0, '', 'Brann Bronzebeard - go save the earthen - 78464 objective Speak to Brann not done'),
(15, 91326, 1, 0, 0, 48, 0, 446659, 0, 1, '', 0, 0, 0, '', 'Brann Bronzebeard - What will you do now - 78464 objective Speak to Brann done'),
(15, 91326, 1, 0, 0, 48, 0, 447226, 0, 0, '', 0, 0, 0, '', 'Brann Bronzebeard - What will you do now - 78464 objective Speak to Brann outside not done'),
(15, 91328, 0, 0, 0, 9, 0, 78464, 0, 0, '', 0, 0, 0, '', 'Explorer''s League Supplies - Delve into the Earth in progress'),
(15, 91329, 0, 0, 0, 9, 0, 78462, 0, 0, '', 0, 0, 0, '', 'Findorn - Carry Findorn - Echoes of Compassion in progress'),
(15, 91330, 0, 0, 0, 9, 0, 78462, 0, 0, '', 0, 0, 0, '', 'Ebona - How is Ebona doing - Echoes of Compassion in progress');
