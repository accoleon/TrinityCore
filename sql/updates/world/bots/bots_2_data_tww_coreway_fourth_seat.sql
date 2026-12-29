-- The War Within, Isle of Dorn chapter 2 "Coreway and the Fourth Seat", Zygor
-- 'Leveling Guides\The War Within (70-80)\Story Campaigns\Intro & Isle of Dorn (Story Only)' steps 104-172
-- (ZygorLevelingCommonTWW.lua:3777-4036): 78460 Hypocenter, 78468 The Archive, 78457 Stones of Dornogal,
-- 78459 State of the Union, 78461 The Fourth Seat, 78464 Delve into the Earth, 79553 A Natural Remedy,
-- 78463 Building Blocks, 78462 Echoes of Compassion, 78470 The Proscenium, 79701 The Cavalry is Here,
-- 79721 Fire in the Hole and the offer of 78471 Convergence.
-- Positions: the guide points through UiMapAssignment (UiMap 2339 Dornogal, 2248 Isle of Dorn -> map 2552), as the
-- guide table's world_x/world_y; z = the `.bots floors` surface probed at (x, y).
-- Gossip option ids are the guide's `|gossip` ids; menus 91320-91331 are private (retail's menu ids are not known).
-- The Earthcrawl Mines (map 2680) is not on this server: its four in-delve objectives are credited by the
-- stand-in in zone_isle_of_dorn.cpp.
-- npcflag 1 gossip, 2 questgiver, 16777216 spellclick.
-- hostile mobs: Budling Morel, Rustul Titancap (79553) and the nerubians of 79701
-- 79553: Fungarian Chunks 213233 drop from the four mushroom mobs (wowhead item 213233)
-- 78463: Glittering Ore 211962 from the Unsorted Ore Pile (a chest, Data1 = loot id)
-- 78460: the Earthen Memory Gem 217610 (the quest's optional item objective, deposited for 78468) lies with the Dead
-- Earthen, a chest (Data1 = loot id)
-- gameobject scripts
-- Explorer's League Supplies (guide step 137 / quest 78464 objective 448250): no template exists in the client data
-- read here, so a private entry; the display is the generic supplies crate of 175628.
-- spellclick (36177 Dummy, as the beach chain): the click's OnSpellClick is the credit
-- Spawns
-- Coreway Worker, 35.08,66.48
-- Coreway Worker, 33.47,66.77
-- Coreway Worker, 33.64,64.10
-- Baelgrim, the Archive 29.65,59.68
-- Speaker Brinthe, 29.39,59.94
-- Merrix, 29.40,59.45
-- Merrix, Foundation Hall 39.87,26.00
-- Moira Thaurissan, 40.55,25.84
-- Auditor Balwurz, 39.09,24.15
-- Adelgonn, 41.86,72.64
-- Baelgrim, 41.77,72.66
-- Moira Thaurissan, 41.89,72.69
-- Findorn (talk), 41.79,72.96
-- Findorn (in the pool), 41.87,72.75
-- Ebona, 41.86,72.67
-- Injured Earthen
-- Brann Bronzebeard, the Earthcrawl Mines delve 38.87,73.27
-- Earthcrawl Mines entrance stand-in, 38.55,73.93
-- Fungarian Chunks mob
-- Moira Thaurissan, 56.53,52.03
-- Baelgrim, 56.56,52.02
-- Wenbrandt, 56.67,52.10
-- Baelgrim, 56.45,48.09
-- Wenbrandt, 56.42,47.95
-- Moira Thaurissan, 56.48,47.96
-- Nerubian burrow / check-up stand-in, tutorial burrow 56.74,52.13
-- Nerubian burrow / check-up stand-in, burrow 58.22,50.49
-- Nerubian burrow / check-up stand-in, burrow 56.79,49.37
-- Nerubian burrow / check-up stand-in, burrow 55.03,49.49
-- Nerubian burrow / check-up stand-in, Alleria Windrunner 56.26,50.25
-- Nerubian invader

-- 78459 and 78462 follow their quest of the story, or stand on their own while The War Within Recap (91864) is taken.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry` IN (78459, 78462);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(19, 0, 78459, 0, 0, 8, 0, 78457, 0, 0, '', 'State of the Union - Stones of Dornogal rewarded'),
(19, 0, 78459, 0, 1, 9, 0, 91864, 0, 0, '', 'State of the Union - The War Within Recap in progress'),
(19, 0, 78462, 0, 0, 8, 0, 79553, 0, 0, '', 'Echoes of Compassion - A Natural Remedy rewarded'),
(19, 0, 78462, 0, 1, 9, 0, 91864, 0, 0, '', 'Echoes of Compassion - The War Within Recap in progress');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND (`SourceGroup`, `SourceEntry`) IN ((91320, 0), (91321, 0), (91322, 0), (91323, 0), (91324, 0), (91325, 0), (91326, 0), (91326, 1), (91328, 0), (91329, 0), (91330, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91320, 0, 0, 0, 9, 0, 78457, 0, 0, '', 'Oathsworn Peacekeeper - Profession Trainer - Stones of Dornogal in progress'),
(15, 91321, 0, 0, 0, 9, 0, 78457, 0, 0, '', 'Breem - introduce yourself - Stones of Dornogal in progress'),
(15, 91322, 0, 0, 0, 9, 0, 78457, 0, 0, '', 'Ronesh - introduce yourself - Stones of Dornogal in progress'),
(15, 91323, 0, 0, 0, 9, 0, 78457, 0, 0, '', 'Brann Bronzebeard - You made it - Stones of Dornogal in progress'),
(15, 91324, 0, 0, 0, 9, 0, 78459, 0, 0, '', 'Merrix - Council of Dornogal - State of the Union in progress'),
(15, 91325, 0, 0, 0, 9, 0, 78461, 0, 0, '', 'Adelgonn - Are you Adelgonn - The Fourth Seat in progress'),
(15, 91326, 0, 0, 0, 48, 0, 446659, 0, 0, '', 'Brann Bronzebeard - go save the earthen - 78464 objective Speak to Brann not done'),
(15, 91326, 1, 0, 0, 48, 0, 446659, 0, 1, '', 'Brann Bronzebeard - What will you do now - 78464 objective Speak to Brann done'),
(15, 91326, 1, 0, 0, 48, 0, 447226, 0, 0, '', 'Brann Bronzebeard - What will you do now - 78464 objective Speak to Brann outside not done'),
(15, 91328, 0, 0, 0, 9, 0, 78464, 0, 0, '', 'Explorer\'s League Supplies - Delve into the Earth in progress'),
(15, 91329, 0, 0, 0, 9, 0, 78462, 0, 0, '', 'Findorn - Carry Findorn - Echoes of Compassion in progress'),
(15, 91330, 0, 0, 0, 9, 0, 78462, 0, 0, '', 'Ebona - How is Ebona doing - Echoes of Compassion in progress');

DELETE FROM `creature` WHERE `guid` IN (99313330, 99313331, 99313332, 99313333, 99313334, 99313335, 99313336, 99313337, 99313338, 99313339, 99313340, 99313341, 99313342, 99313343, 99313344, 99313345, 99313346, 99313347, 99313348, 99313349, 99313350, 99313351, 99313352, 99313353, 99313354, 99313355, 99313356, 99313357, 99313358, 99313359, 99313360, 99313361, 99313362, 99313363, 99313364, 99313365, 99313366, 99313367, 99313368, 99313369, 99313370, 99313371, 99313372, 99313373, 99313374, 99313375, 99313376, 99313377, 99313378, 99313379, 99313380, 99313381, 99313382, 99313383, 99313384, 99313385, 99313386, 99313387, 99313388, 99313389, 99313390, 99313391, 99313392, 99313393, 99313394, 99313395, 99313396, 99313397, 99313398, 99596006);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `StringId`) VALUES
-- The Oathsworn Peacekeeper of 78457's first objective, at the guide's point.
(99596006, 219014, 2552, 2457.62, -2176.77, 181.59, 1.5, 120, 0, 0, NULL),
(99313330, 216985, 2552, 2369.3, -2270, 162.72, 3, 60, 0, 0, NULL),
(99313331, 219992, 2552, 2365.2, -2236.2, 162.72, 3, 60, 0, 0, NULL),
(99313332, 219993, 2552, 2402.6, -2239.8, 162.96, 3, 60, 0, 0, NULL),
(99313333, 217853, 2552, 2464.5, -2156, 182.5, 3.3, 120, 0, 0, NULL),
(99313334, 217857, 2552, 2460.8, -2150.5, 182.78, 3.3, 120, 0, 0, NULL),
(99313335, 217854, 2552, 2467.7, -2150.7, 182.78, 3.3, 120, 0, 0, NULL),
(99313336, 217861, 2552, 2936, -2370.6, 266.25, 3.1, 120, 0, 0, NULL),
(99313337, 217864, 2552, 2938.2, -2384.9, 265.5, 3.1, 120, 0, 0, NULL),
(99313338, 223728, 2552, 2961.9, -2354.2, 271.85, 3.1, 120, 0, 0, NULL),
(99313339, 217879, 2552, 1002.7, -1914.8, 76.93, 3.1, 120, 0, 0, NULL),
(99313340, 217881, 2552, 1001.6, -1907.1, 78.11, 3.1, 120, 0, 0, NULL),
(99313341, 217878, 2552, 999.9, -1917.3, 77, 3.1, 120, 0, 0, NULL),
(99313342, 216109, 2552, 984.5, -1908.8, 78.54, 3.1, 120, 0, 0, NULL),
(99313343, 217502, 2552, 996.4, -1915.6, 76.98, 3.1, 120, 0, 0, NULL),
(99313344, 216111, 2552, 1001, -1914.8, 76.83, 3.1, 120, 0, 0, NULL),
(99313345, 215765, 2552, 1014.7, -1905.4, 78.15, 3.1, 60, 0, 0, NULL),
(99313346, 215765, 2552, 1019.2, -1912.2, 78.62, 3.1, 60, 0, 0, NULL),
(99313347, 215765, 2552, 982.8, -1921.6, 78.76, 3.1, 60, 0, 0, NULL),
(99313348, 215765, 2552, 981.6, -1919.9, 78.9, 3.1, 60, 0, 0, NULL),
(99313349, 223459, 2552, 1003.8, -1932.7, 78.52, 3.1, 60, 0, 0, NULL),
(99313350, 213030, 2552, 966.8, -1659.3, 82.55, 3.1, 120, 0, 0, NULL),
(99313351, 218113, 2552, 929.2, -1631.9, 83.3, 0, 120, 0, 0, 'earthcrawl_entrance'),
(99313352, 212579, 2552, 860, -1425, 45.84, 0, 180, 3, 1, NULL),
(99313353, 212579, 2552, 870, -1425, 44.06, 0, 180, 3, 1, NULL),
(99313354, 212579, 2552, 880, -1425, 43.28, 0, 180, 3, 1, NULL),
(99313355, 212579, 2552, 860, -1415, 45.65, 0, 180, 3, 1, NULL),
(99313356, 212579, 2552, 870, -1415, 43.4, 0, 180, 3, 1, NULL),
(99313357, 212577, 2552, 880, -1415, 43.24, 0, 180, 3, 1, NULL),
(99313358, 212577, 2552, 860, -1405, 44.23, 0, 180, 3, 1, NULL),
(99313359, 212577, 2552, 870, -1405, 43.29, 0, 180, 3, 1, NULL),
(99313360, 213115, 2552, 880, -1405, 43.97, 0, 180, 3, 1, NULL),
(99313361, 213115, 2552, 860, -1395, 43.49, 0, 180, 3, 1, NULL),
(99313362, 212578, 2552, 870, -1395, 43.31, 0, 180, 3, 1, NULL),
(99313363, 212578, 2552, 880, -1395, 43.93, 0, 180, 3, 1, NULL),
(99313364, 217898, 2552, 2177, -3168.5, 135.08, 3.1, 120, 0, 0, NULL),
(99313365, 217766, 2552, 2177.6, -3171, 135.16, 3.1, 120, 0, 0, NULL),
(99313366, 212295, 2552, 2173.1, -3180.4, 135.92, 3.1, 120, 0, 0, NULL),
(99313367, 217766, 2552, 2401.5, -3161.6, 167.29, 3.1, 120, 0, 0, NULL),
(99313368, 212295, 2552, 2409.5, -3159.1, 167.48, 3.1, 120, 0, 0, NULL),
(99313369, 217898, 2552, 2408.9, -3164.2, 167.47, 3.1, 120, 0, 0, NULL),
(99313370, 218113, 2552, 2171.3, -3186.4, 135.71, 0, 30, 0, 0, 'cinderbrew_burrow_1'),
(99313371, 218113, 2552, 2264.8, -3312.9, 142.58, 0, 30, 0, 0, 'cinderbrew_burrow_2'),
(99313372, 218113, 2552, 2328.6, -3190.7, 133.65, 0, 30, 0, 0, 'cinderbrew_burrow_3'),
(99313373, 218113, 2552, 2321.8, -3040.3, 143.73, 0, 30, 0, 0, 'cinderbrew_burrow_4'),
(99313374, 218113, 2552, 2278.5, -3145.4, 129.32, 0, 30, 0, 0, 'alleria_check'),
(99313375, 216197, 2552, 2225, -3190, 129.32, 0, 15, 2, 1, NULL),
(99313376, 216197, 2552, 2237, -3190, 129.32, 0, 15, 2, 1, NULL),
(99313377, 216197, 2552, 2249, -3190, 129.32, 0, 15, 2, 1, NULL),
(99313378, 216197, 2552, 2261, -3190, 129.32, 0, 15, 2, 1, NULL),
(99313379, 216197, 2552, 2225, -3182, 129.32, 0, 15, 2, 1, NULL),
(99313380, 216197, 2552, 2237, -3182, 129.32, 0, 15, 2, 1, NULL),
(99313381, 216197, 2552, 2249, -3182, 129.32, 0, 15, 2, 1, NULL),
(99313382, 216197, 2552, 2261, -3182, 129.32, 0, 15, 2, 1, NULL),
(99313383, 216197, 2552, 2225, -3174, 129.32, 0, 15, 2, 1, NULL),
(99313384, 216197, 2552, 2237, -3174, 129.32, 0, 15, 2, 1, NULL),
(99313385, 216197, 2552, 2249, -3174, 129.32, 0, 15, 2, 1, NULL),
(99313386, 216197, 2552, 2261, -3174, 129.32, 0, 15, 2, 1, NULL),
(99313387, 216197, 2552, 2225, -3166, 129.32, 0, 15, 2, 1, NULL),
(99313388, 216193, 2552, 2237, -3166, 129.32, 0, 15, 2, 1, NULL),
(99313389, 216193, 2552, 2249, -3166, 129.32, 0, 15, 2, 1, NULL),
(99313390, 216193, 2552, 2261, -3166, 129.32, 0, 15, 2, 1, NULL),
(99313391, 216192, 2552, 2225, -3158, 129.32, 0, 15, 2, 1, NULL),
(99313392, 216192, 2552, 2237, -3158, 129.32, 0, 15, 2, 1, NULL),
(99313393, 216192, 2552, 2249, -3158, 129.32, 0, 15, 2, 1, NULL),
(99313394, 216194, 2552, 2261, -3158, 129.32, 0, 15, 2, 1, NULL),
(99313395, 216194, 2552, 2225, -3150, 129.32, 0, 15, 2, 1, NULL),
(99313396, 216194, 2552, 2237, -3150, 129.32, 0, 15, 2, 1, NULL),
(99313397, 216191, 2552, 2249, -3150, 129.32, 0, 15, 2, 1, NULL),
(99313398, 217784, 2552, 2261, -3150, 129.32, 0, 15, 2, 1, NULL);

DELETE FROM `creature_loot_template` WHERE `Entry` IN (212577, 212578, 212579, 213115);
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `MaxCount`, `Comment`) VALUES
(212577, 0, 213233, 2, 'Budling Morel - Fungarian Chunks'),
(212578, 0, 213233, 2, 'Agaric Spreader - Fungarian Chunks'),
(212579, 0, 213233, 2, 'Scarlet Stinkcap - Fungarian Chunks'),
(213115, 0, 213233, 2, 'Rustul Titancap - Fungarian Chunks');

DELETE FROM `creature_questender` WHERE `id` IN (212295, 217853, 217857, 217861, 217879, 217881, 217898);
DELETE FROM `creature_questender` WHERE `id`=217766 AND `quest`=79701;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(212295, 79721),
(217766, 79701),
(217853, 78460),
(217857, 78468),
(217861, 78457),
(217861, 78459),
(217879, 78461),
(217879, 78462),
(217879, 78464),
(217879, 79553),
(217881, 78463),
(217898, 78470);

DELETE FROM `creature_queststarter` WHERE `id` IN (212295, 217766, 217854, 217857, 217864, 217878, 217879, 217881, 217898);
DELETE FROM `creature_queststarter` WHERE `id`=217861 AND `quest`=78459;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(212295, 79721),
(217766, 79701),
(217854, 78457),
(217857, 78468),
(217861, 78459),
(217864, 78461),
(217878, 78470),
(217879, 78462),
(217879, 78464),
(217879, 79553),
(217881, 78463),
(217898, 78471);

UPDATE `creature_template` SET `ScriptName`='npc_dornogal_signet_introduction' WHERE `entry` IN (206017, 212369, 212370);
UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (212295, 217766, 217853, 217854, 217857, 217864, 217878, 217881, 217898);
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (212577, 213115);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_brann_earthcrawl_mines' WHERE `entry`=213030;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `ScriptName`='npc_injured_earthen_echoes' WHERE `entry` IN (215765, 223459);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_findorn_pick_up' WHERE `entry`=216109;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_ebona_assess' WHERE `entry`=216111;
UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN (216192, 216197, 217784);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `ScriptName`='npc_coreway_worker_hypocenter' WHERE `entry` IN (216985, 219992, 219993);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `ScriptName`='npc_findorn_in_the_pool' WHERE `entry`=217502;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `ScriptName`='npc_merrix_council_of_dornogal' WHERE `entry`=217861;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `ScriptName`='npc_adelgonn_find' WHERE `entry`=217879;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_chapter2_credit_point' WHERE `entry`=218113;
UPDATE `creature_template` SET `unit_flags3`=0, `ScriptName`='npc_oathsworn_peacekeeper_profession_trainer' WHERE `entry`=219014;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (212577, 212578, 212579, 213115);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `StaticFlags1`, `VerifiedBuild`) VALUES
(212577, 0, 2797, 10, 0.5, 261936, 0, 212577, 0, 0),
(212578, 0, 2797, 10, 1, 261937, 0, 212578, 268435456, 56110),
(212579, 0, 2797, 10, 1, 261938, 0, 212579, 268435456, 56110),
(213115, 0, 2797, 10, 4, 262512, 72, 213115, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (212369, 213030, 216109, 216111, 217861, 217879, 219014, 223728);
DELETE FROM `creature_template_gossip` WHERE (`CreatureID`, `MenuID`) IN ((206017, 91323), (212370, 91322));
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(206017, 91323),
(212369, 91321),
(212370, 91322),
(213030, 91326),
(216109, 91329),
(216111, 91330),
(217861, 91324),
(217879, 91325),
(219014, 91320),
(223728, 91331);

DELETE FROM `gameobject` WHERE `guid` IN (99313330, 99313331, 99313332, 99313333, 99313334, 99313335, 99313336, 99313337, 99313338, 99313339, 99313340, 99313341, 99313342, 99313343, 99313344, 99313345, 99313346, 99313347);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99313330, 415587, 2552, 2393.8, -2233.9, 162.86, 1, 60, 255, 1),
(99313331, 433084, 2552, 2393.8, -2235.1, 162.82, 1, 60, 255, 1),
(99313332, 421552, 2552, 2423.6, -2204.3, 181.59, 1, 60, 255, 1),
(99313333, 421554, 2552, 2448.8, -2190, 181.59, 1, 60, 255, 1),
(99313334, 415587, 2552, 2468.8, -2190, 181.59, 1, 60, 255, 1),
(99313335, 432948, 2552, 2464.5, -2146.9, 188.25, 1, 30, 255, 1),
(99313336, 99133301, 2552, 966.2, -1661.8, 82.75, 1, 30, 255, 1),
(99313337, 423582, 2552, 2177.6, -3179.6, 135.56, 1, 30, 255, 1),
(99313338, 416950, 2552, 850, -1425, 47.5, 1, 60, 255, 1),
(99313339, 416950, 2552, 850, -1435, 48.82, 1, 60, 255, 1),
(99313340, 416950, 2552, 860, -1435, 48.13, 1, 60, 255, 1),
(99313341, 416950, 2552, 870, -1435, 46.68, 1, 60, 255, 1),
(99313342, 416950, 2552, 880, -1435, 45.41, 1, 60, 255, 1),
(99313343, 416950, 2552, 850, -1395, 44.5, 1, 60, 255, 1),
(99313344, 416950, 2552, 860, -1445, 49.81, 1, 60, 255, 1),
(99313345, 416950, 2552, 870, -1445, 47.97, 1, 60, 255, 1),
(99313346, 416950, 2552, 880, -1445, 46.46, 1, 60, 255, 1),
(99313347, 416950, 2552, 850, -1445, 51.14, 1, 60, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (416950, 433084);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `MinCount`, `MaxCount`, `Comment`) VALUES
(416950, 0, 211962, 0, 2, 3, 'Unsorted Ore Pile - Glittering Ore'),
(433084, 0, 217610, 1, 1, 1, 'Dead Earthen - Earthen Memory Gem');

DELETE FROM `gameobject_template` WHERE `entry`=99133301;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `ScriptName`) VALUES
(99133301, 10, 285, 'Explorer\'s League Supplies', 'go_explorers_league_supplies');
UPDATE `gameobject_template` SET `ScriptName`='go_coreway_rubble' WHERE `entry` IN (415587, 421552, 421554);
UPDATE `gameobject_template` SET `ScriptName`='go_earthen_teleporter_foundation_hall' WHERE `entry`=415760;
UPDATE `gameobject_template` SET `Data1`=416950 WHERE `entry`=416950;
UPDATE `gameobject_template` SET `ScriptName`='go_archival_repository_deposit' WHERE `entry`=432948;
UPDATE `gameobject_template` SET `Data1`=433084, `ScriptName`='go_dead_earthen_memory_gem' WHERE `entry`=433084;

DELETE FROM `gossip_menu` WHERE `MenuID` IN (91320, 91321, 91322, 91323, 91324, 91325, 91326, 91328, 91329, 91330, 91331);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91320, 16777215),
(91321, 16777215),
(91322, 16777215),
(91323, 16777215),
(91324, 16777215),
(91325, 16777215),
(91326, 16777215),
(91328, 16777215),
(91329, 16777215),
(91330, 16777215),
(91331, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91320, 91321, 91322, 91323, 91324, 91325, 91326, 91328, 91329, 91330);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(91320, 122786, 0, 'Profession Trainer', 1),
(91321, 120909, 0, '<Introduce yourself with Councilward\'s Signet.>', 1),
(91322, 120913, 0, '<Introduce yourself with Councilward\'s Signet.>', 1),
(91323, 122129, 0, 'You made it, Brann! What\'s going on here?', 1),
(91324, 122305, 0, 'Tell me about the Council of Dornogal.', 1),
(91325, 122307, 0, 'Are you Adelgonn?', 1),
(91326, 120958, 0, 'Let\'s go save the earthen in the delve.', 1),
(91326, 120969, 1, 'What will you do now?', 1),
(91328, 122660, 0, '<View Brann Bronzebeard\'s supplies.>', 1),
(91329, 120682, 0, '<Carry Findorn to the pool.>', 1),
(91330, 120684, 0, 'How is Ebona doing?', 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (215765, 216985, 217502, 219992, 219993, 223459);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(215765, 36177, 3),
(216985, 36177, 3),
(217502, 36177, 3),
(219992, 36177, 3),
(219993, 36177, 3),
(223459, 36177, 3);

DELETE FROM `quest_template_addon` WHERE `ID` IN (78457, 78459, 78461, 78462, 78463, 78464, 78468, 78470, 78471, 79553, 79701, 79721);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ProvidedItemCount`) VALUES
(78457, 78460, 1),
(78459, 0, 0),
(78461, 78459, 0),
(78462, 0, 0),
(78463, 78464, 0),
(78464, 78461, 0),
(78468, 78460, 0),
(78470, 78462, 0),
(78471, 79721, 0),
(79553, 78464, 0),
(79701, 78470, 0),
(79721, 78470, 0);
