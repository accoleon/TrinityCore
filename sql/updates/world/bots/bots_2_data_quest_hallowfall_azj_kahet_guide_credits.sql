-- Guide quests of Hallowfall and Azj-Kahet whose objectives no row of the server credits: Hallowfall's Torching Lights (80677), Time
-- Lost's keepsakes (80678 to 80681), Fishing is Good for the Soul (79160), A Murder Most Foul (80178), Burning Reflections (79647),
-- Voices from the Deep (80314), Cage, Match (78688), Lamp Lit (78695), The Final Resistance (78952), The Darkened Flame (78939),
-- Something Earthy (82843), Something Not Ruined (82844), The Bastion of Hallowfall (78613), The Price of Hope (82894), Nightwatch
-- (79297), The Bell Tolls (78615), A Candle in the Dark (78624), The Final Front (78627), Spice Up Your Life (82219), Cooking With
-- Style (82222), A Home Cooked Meal (82223); Azj-Kahet's Alone in the Dark (79139), A Guiding Thread (78354), A Seeming Respite
-- (78393), Making the Underworld Go Round (84664), Like a Spider on the Wall (78231), The Party's Over (79540).
-- "Come near" objectives are credited by a hidden credit creature at the quest's map point, talk objectives by the option the guides
-- name, clicked creatures by their gossip hello, item uses by the item's spell, objects by their use.
-- The menus 10000000 + creature entry are private: retail's menu ids are not in the data.
-- Estimates: places inside the quests' map areas, numbers and respawn times, coming-near ranges, health of the named fights, the names,
-- displays and places of the cookhouse's and dinner table's objects, the vendor prices.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (215006, 215213, 215404, 215425, 215528, 215529, 215611, 215696, 215697, 215698, 215972, 216020, 216848, 217274, 217275, 217276, 217332, 217487, 217508, 219109, 220225, 220247, 220740, 221709, 222321, 224757, 228184);
UPDATE `creature_template` SET `faction`=35, `npcflag`=`npcflag`|1 WHERE `entry` IN (216848, 219109, 220225, 221709, 224757);
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (215213, 215404, 215425, 215528, 215529, 215611, 215696, 215697, 215698, 215972, 216020, 217274, 217275, 217276, 217332, 217487, 217508, 220247, 222321);
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (433550, 433787, 433788, 434402, 441888, 9121481, 9121482, 9121483);

-- The fights scale with the zone and suit one player.
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2799 WHERE `Entry` IN (221363, 221366);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2799, `HealthModifier`=2 WHERE `Entry`=214415;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2799, `HealthModifier`=3 WHERE `Entry`=213208;
UPDATE `creature_template` SET `faction`=190 WHERE `entry` IN (221363, 221366);
-- Time Lost counts the shamblers and the Mirehat fungi.
UPDATE `creature_template` SET `KillCredit1`=221584 WHERE `entry` IN (220734, 221362, 221363, 221366);

-- The owners of three of Time Lost's mementos live in Hallowfall: its turn-in hands them over, and their quests take them.
UPDATE `quest_template` SET `RewardItem1`=219809, `RewardAmount1`=1, `RewardItem2`=219810, `RewardAmount2`=1, `RewardItem3`=219524, `RewardAmount3`=1 WHERE `ID`=80678;

DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((218289, 82894), (223754, 84664));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(218289, 82894),
(223754, 84664);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=218289;

-- Yamas sells the vial and credits a buyer beside him who holds it.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=228184;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `target_type`, `comment`) VALUES
(228184, 0, 0, 0, 60, 1000, 1000, 1000, 1000, 86, 463341, 2, 18, 20, 1, 'Yamas the Provider - Every second - Players in 20 yd Cast \'Kill Credit\'');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=463341;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(17, 0, 463341, 0, 0, 47, 0, 84664, 8, 0, 0, 'Kill Credit - Making the Underworld Go Round taken'),
(17, 0, 463341, 0, 0, 48, 0, 452984, 0, 0, 0, 'Kill Credit - Dubious Vial of Vigor not credited'),
(17, 0, 463341, 0, 0, 2, 0, 228913, 1, 0, 0, 'Kill Credit - Dubious Vial of Vigor held');

DELETE FROM `gameobject_template` WHERE `entry` IN (444030, 449187, 451408, 451512, 451554, 452387, 454353, 454361, 9121480, 9121481, 9121482, 9121483);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `size`, `Data0`, `Data1`, `Data2`, `Data3`, `Data8`, `ContentTuningId`, `AIName`, `ScriptName`) VALUES
(444030, 3, 12430, 'Light-Bathed Lotus', 'questinteract', 1, 3598, 444030, 1, 0, 82219, 2799, '', ''),
(449187, 10, 86372, 'Carrots for Chopping', 'questinteract', 0.5, 0, 82222, 0, 3000, 0, 0, '', ''),
(451408, 10, 46991, 'Cutting Board', 'questinteract', 1, 0, 82222, 0, 3000, 0, 0, '', 'go_cooking_with_style_cutting_board'),
(451512, 10, 6367, 'Spices', 'questinteract', 1, 0, 82222, 0, 3000, 0, 0, '', ''),
(451554, 10, 43248, 'Cheese for Throwing', 'questinteract', 1, 0, 82222, 0, 3000, 0, 0, '', ''),
(452387, 10, 30871, 'Chair', 'questinteract', 1, 0, 82223, 0, 3000, 0, 0, '', ''),
(454353, 10, 35771, 'Onion', 'questinteract', 1, 0, 82222, 0, 3000, 0, 0, '', ''),
(454361, 10, 51338, 'Potato', 'questinteract', 1, 0, 82222, 0, 3000, 0, 0, '', ''),
(9121480, 5, 86616, 'Kobyss Cage', '', 1, 0, 0, 0, 0, 0, 0, '', ''),
(9121481, 10, 75079, 'Water', 'questinteract', 1, 0, 82222, 0, 3000, 0, 0, 'SmartGameObjectAI', ''),
(9121482, 10, 11318, 'Your Stew', 'questinteract', 0.25, 0, 82223, 0, 3000, 0, 0, 'SmartGameObjectAI', ''),
(9121483, 10, 6491, 'Bandages', 'questinteract', 0.08, 0, 82894, 0, 3000, 0, 0, 'SmartGameObjectAI', '');

DELETE FROM `gameobject_questitem` WHERE `GameObjectEntry`=444030;
INSERT INTO `gameobject_questitem` (`GameObjectEntry`, `Idx`, `ItemId`) VALUES (444030, 0, 222953);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=444030;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(444030, 0, 222953, 100, 1, 1, 0, 1, 1, 'Light-Bathed Lotus Cuttings');

DELETE FROM `creature` WHERE `guid` BETWEEN 99996000 AND 99996299;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99996000, 220740, 2601, 1479.6, -676.7, -139.01, 0, 30, 0, 0),
(99996001, 220740, 2601, 1520, -824, -136.9, 0, 30, 0, 0),
(99996002, 220740, 2601, 1524, -819, -138.24, 0, 30, 0, 0),
(99996003, 220740, 2601, 1555, -815, -138.28, 0, 30, 0, 0),
(99996004, 220740, 2601, 1562, -812, -137.77, 0, 30, 0, 0),
(99996005, 220740, 2601, 1574, -751, -136.46, 0, 30, 0, 0),
(99996006, 220740, 2601, 1566, -748, -142.46, 0, 30, 0, 0),
(99996007, 220740, 2601, 1572, -472, -153.2, 0, 30, 0, 0),
(99996008, 220740, 2601, 1565, -476, -153.69, 0, 30, 0, 0),
(99996009, 220740, 2601, 1520, -466, -151.26, 0, 30, 0, 0),
(99996010, 220740, 2601, 1512, -470, -152.18, 0, 30, 0, 0),
(99996011, 220740, 2601, 1407, -611, -154.98, 0, 30, 0, 0),
(99996012, 220740, 2601, 1404, -614, -154.71, 0, 30, 0, 0),
(99996013, 220740, 2601, 1383, -649, -149.91, 0, 30, 0, 0),
(99996014, 220740, 2601, 1390, -655, -148.51, 0, 30, 0, 0),
(99996015, 220740, 2601, 1360, -762, -106.4, 0, 30, 0, 0),
(99996016, 220740, 2601, 1368, -758, -106.42, 0, 30, 0, 0),
(99996017, 220740, 2601, 1460, -690, -148.86, 0, 30, 0, 0),
(99996018, 220740, 2601, 1468, -684, -144.34, 0, 30, 0, 0),
(99996019, 220740, 2601, 1486, -672, -138.3, 0, 30, 0, 0),
(99996020, 220740, 2601, 1474, -668, -138.51, 0, 30, 0, 0),
(99996021, 220740, 2601, 1490, -682, -141.39, 0, 30, 0, 0),
(99996022, 220740, 2601, 1470, -676, -142.36, 0, 30, 0, 0),
(99996023, 220740, 2601, 1488, -678, -140.84, 0, 30, 0, 0),
(99996024, 221363, 2601, 1505, -600, -207.06, 0, 60, 5, 1),
(99996025, 221363, 2601, 1535, -625, -207.83, 0, 60, 5, 1),
(99996026, 221363, 2601, 1495, -635, -206.76, 0, 60, 5, 1),
(99996027, 221363, 2601, 1470, -600, -207.35, 0, 60, 5, 1),
(99996028, 221366, 2601, 1512, -605, -207.16, 0, 60, 0, 0),
(99996029, 221366, 2601, 1528, -620, -207.39, 0, 60, 0, 0),
(99996030, 221366, 2601, 1500, -645, -206.99, 0, 60, 0, 0),
(99996031, 221366, 2601, 1480, -590, -206.92, 0, 60, 0, 0),
(99996032, 217487, 2601, 1400, 1119, 69.27, 0, 60, 0, 0),
(99996033, 229060, 2601, 1440, 1125, 72.55, 0, 60, 5, 1),
(99996034, 229060, 2601, 1435, 1105, 72.51, 0, 60, 5, 1),
(99996035, 229059, 2601, 1410, 1095, 69.94, 0, 60, 5, 1),
(99996036, 229059, 2601, 1385, 1085, 73.45, 0, 60, 5, 1),
(99996037, 215006, 2601, 4033, 418, 1.47, 0, 30, 0, 0),
(99996038, 215006, 2601, 4043, 424, 1.52, 0, 30, 0, 0),
(99996039, 215006, 2601, 4074, 430, 1.42, 0, 30, 0, 0),
(99996040, 215006, 2601, 4066, 436, 1.15, 0, 30, 0, 0),
(99996041, 215006, 2601, 4076, 494, 1.53, 0, 30, 0, 0),
(99996042, 215006, 2601, 4067, 541, 8.18, 0, 30, 0, 0),
(99996043, 215006, 2601, 4059, 535, 3.86, 0, 30, 0, 0),
(99996044, 215006, 2601, 4039, 546, 5.23, 0, 30, 0, 0),
(99996045, 215006, 2601, 4003, 521, 0.79, 0, 30, 0, 0),
(99996046, 215006, 2601, 4010, 528, 3.4, 0, 30, 0, 0),
(99996047, 215006, 2601, 3993, 428, 1.4, 0, 30, 0, 0),
(99996048, 215006, 2601, 4001, 434, 1.18, 0, 30, 0, 0),
(99996049, 215006, 2601, 4039, 480, 0.14, 0, 30, 0, 0),
(99996050, 215006, 2601, 4020, 500, -0.22, 0, 30, 0, 0),
(99996051, 215006, 2601, 4050, 455, -0.22, 0, 30, 0, 0),
(99996052, 215006, 2601, 4015, 440, 0.99, 0, 30, 0, 0),
(99996053, 215611, 2601, 4358, 587, 82.41, 0, 60, 0, 0),
(99996054, 221709, 2601, 2717, -172, -76.9, 0, 60, 0, 0),
(99996055, 216848, 2601, 2620, -266.5, -0.45, 0, 60, 0, 0),
(99996056, 224757, 2601, 3027, -1516, -54.26, 0, 20, 0, 0),
(99996057, 224757, 2601, 3182, -1228, -71.7, 0, 20, 0, 0),
(99996058, 224757, 2601, 3091, -1226, -71.25, 0, 20, 0, 0),
(99996059, 224757, 2601, 2933, -1337, -65.22, 0, 20, 0, 0),
(99996060, 224757, 2601, 2956, -1402, -71.09, 0, 20, 0, 0),
(99996061, 224757, 2601, 3004, -1486, -70.19, 0, 20, 0, 0),
(99996062, 224757, 2601, 3040, -1370, -71.09, 0, 20, 0, 0),
(99996063, 224757, 2601, 3062, -1362, -71.44, 0, 20, 0, 0),
(99996064, 224757, 2601, 3035, -1345, -72.31, 0, 20, 0, 0),
(99996065, 224757, 2601, 3080, -1330, -72.47, 0, 20, 0, 0),
(99996066, 224757, 2601, 3010, -1400, -68.81, 0, 20, 0, 0),
(99996067, 224757, 2601, 3052, -1338, -71.2, 0, 20, 0, 0),
(99996068, 224757, 2601, 3070, -1350, -71.78, 0, 20, 0, 0),
(99996069, 224757, 2601, 3025, -1360, -71.29, 0, 20, 0, 0),
(99996070, 224757, 2601, 3050, -1380, -71.85, 0, 20, 0, 0),
(99996071, 224757, 2601, 3100, -1300, -70.68, 0, 20, 0, 0),
(99996072, 215697, 2601, 1859, 851, 127.68, 0, 60, 0, 0),
(99996073, 215696, 2601, 2075, 826, 182.37, 0, 60, 0, 0),
(99996074, 220225, 2601, 2071, 808, 186.1, 0, 20, 0, 0),
(99996075, 220225, 2601, 2071, 817, 186.1, 0, 20, 0, 0),
(99996076, 215698, 2601, 2005, 972, 173, 0, 60, 0, 0),
(99996077, 220247, 2601, 1786, 919, 128.42, 0, 60, 0, 0),
(99996078, 215972, 2601, 1826, 805, 124.7, 0, 60, 0, 0),
(99996079, 216020, 2601, 1916, 994, 123.61, 0, 60, 0, 0),
(99996080, 217332, 2601, 981, 1160, 43, 0, 60, 0, 0),
(99996081, 217332, 2601, 985, 1155, -117.09, 0, 60, 0, 0),
(99996082, 215213, 2601, -934, -440, -1163.52, 0, 60, 0, 0),
(99996083, 219109, 2601, -1075, -575, -1122.26, 0.3, 60, 0, 0),
(99996084, 222321, 2601, -882, -771, -1180.69, 0, 60, 0, 0),
(99996085, 215404, 2601, -757, -863, -1181.99, 0, 60, 0, 0),
(99996086, 215425, 2601, -596, -931, -1142.52, 0, 60, 0, 0),
(99996087, 215529, 2601, -368, -1439, -1093.76, 0, 60, 0, 0),
(99996088, 215528, 2601, -608, -1441, -1087.73, 0, 60, 0, 0),
(99996089, 217276, 2601, -1758, -999, -1243.95, 0, 60, 0, 0),
(99996090, 217275, 2601, -1860, -862, -1244.16, 0, 60, 0, 0),
(99996091, 217274, 2601, -1708, -877, -1249.45, 0, 60, 0, 0),
(99996092, 217508, 2601, -1180, -2872, -1185.92, 0, 60, 0, 0),
(99996093, 228184, 2601, -354, -1337, -1104.06, 2.0, 60, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99943000 AND 99943199;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99943000, 433550, 2601, 3603, -192, 5.31, 0, 0.0, 1.0, 30, 255, 1),
(99943001, 433788, 2601, 3691, -277, 0.43, 0, 0.0, 1.0, 30, 255, 1),
(99943002, 433787, 2601, 3568, -330, 5.12, 0, 0.0, 1.0, 30, 255, 1),
(99943003, 9121480, 2601, 4033, 418, 1.47, 0, 0.0, 1.0, 30, 255, 1),
(99943004, 9121480, 2601, 4043, 424, 1.52, 0, 0.0, 1.0, 30, 255, 1),
(99943005, 9121480, 2601, 4074, 430, 1.42, 0, 0.0, 1.0, 30, 255, 1),
(99943006, 9121480, 2601, 4066, 436, 1.15, 0, 0.0, 1.0, 30, 255, 1),
(99943007, 9121480, 2601, 4076, 494, 1.53, 0, 0.0, 1.0, 30, 255, 1),
(99943008, 9121480, 2601, 4067, 541, 8.18, 0, 0.0, 1.0, 30, 255, 1),
(99943009, 9121480, 2601, 4059, 535, 3.86, 0, 0.0, 1.0, 30, 255, 1),
(99943010, 9121480, 2601, 4039, 546, 5.23, 0, 0.0, 1.0, 30, 255, 1),
(99943011, 9121480, 2601, 4003, 521, 0.79, 0, 0.0, 1.0, 30, 255, 1),
(99943012, 9121480, 2601, 4010, 528, 3.4, 0, 0.0, 1.0, 30, 255, 1),
(99943013, 9121480, 2601, 3993, 428, 1.4, 0, 0.0, 1.0, 30, 255, 1),
(99943014, 9121480, 2601, 4001, 434, 1.18, 0, 0.0, 1.0, 30, 255, 1),
(99943015, 9121480, 2601, 4039, 480, 0.14, 0, 0.0, 1.0, 30, 255, 1),
(99943016, 9121480, 2601, 4020, 500, -0.22, 0, 0.0, 1.0, 30, 255, 1),
(99943017, 9121480, 2601, 4050, 455, -0.22, 0, 0.0, 1.0, 30, 255, 1),
(99943018, 9121480, 2601, 4015, 440, 0.99, 0, 0.0, 1.0, 30, 255, 1),
(99943019, 433767, 2601, 1856, 857, 128.7, 0, 0.0, 1.0, 30, 255, 1),
(99943020, 433767, 2601, 1864, 853, 128.7, 0, 0.0, 1.0, 30, 255, 1),
(99943021, 433767, 2601, 1853, 852, 128.7, 0, 0.0, 1.0, 30, 255, 1),
(99943022, 9121483, 2601, 2074, 807, 184.95, 0, 0.0, 1.0, 30, 255, 1),
(99943023, 9121483, 2601, 2077, 806, 184.95, 0, 0.0, 1.0, 30, 255, 1),
(99943024, 444030, 2601, 1781, 2047, 81.62, 0, 0.0, 1.0, 30, 255, 1),
(99943025, 444030, 2601, 1915, 2087, 72.64, 0, 0.0, 1.0, 30, 255, 1),
(99943026, 444030, 2601, 1953, 2164, 77.32, 0, 0.0, 1.0, 30, 255, 1),
(99943027, 444030, 2601, 1999, 2277, 83.18, 0, 0.0, 1.0, 30, 255, 1),
(99943028, 444030, 2601, 1941, 2339, 88.21, 0, 0.0, 1.0, 30, 255, 1),
(99943029, 444030, 2601, 1870, 2386, 93.4, 0, 0.0, 1.0, 30, 255, 1),
(99943030, 444030, 2601, 1824, 2406, 96.48, 0, 0.0, 1.0, 30, 255, 1),
(99943031, 444030, 2601, 1729, 2433, 97.34, 0, 0.0, 1.0, 30, 255, 1),
(99943032, 444030, 2601, 1829, 2249, 102.07, 0, 0.0, 1.0, 30, 255, 1),
(99943033, 444030, 2601, 1845, 2262, 99.15, 0, 0.0, 1.0, 30, 255, 1),
(99943034, 444030, 2601, 1812, 2238, 105.15, 0, 0.0, 1.0, 30, 255, 1),
(99943035, 444030, 2601, 1838, 2228, 99.71, 0, 0.0, 1.0, 30, 255, 1),
(99943036, 444030, 2601, 1860, 2240, 95.28, 0, 0.0, 1.0, 30, 255, 1),
(99943037, 444030, 2601, 1818, 2268, 105.27, 0, 0.0, 1.0, 30, 255, 1),
(99943038, 444030, 2601, 1880, 2200, 93.34, 0, 0.0, 1.0, 30, 255, 1),
(99943039, 444030, 2601, 1900, 2250, 89.46, 0, 0.0, 1.0, 30, 255, 1),
(99943040, 444030, 2601, 1850, 2300, 90.85, 0, 0.0, 1.0, 30, 255, 1),
(99943041, 444030, 2601, 1790, 2280, 112.13, 0, 0.0, 1.0, 30, 255, 1),
(99943042, 449187, 2601, 2194, 752, 184.9, 0, 0.0, 1.0, 30, 255, 1),
(99943043, 451554, 2601, 2191, 758, 183.5, 0, 0.0, 1.0, 30, 255, 1),
(99943044, 9121481, 2601, 2186, 742, 183.6, 0, 0.0, 1.0, 30, 255, 1),
(99943045, 451408, 2601, 2188, 753, 183.5, 0, 0.0, 1.0, 30, 255, 1),
(99943046, 451512, 2601, 2187, 746.5, 183.5, 0, 0.0, 1.0, 30, 255, 1),
(99943047, 454353, 2601, 2193.5, 747, 183.5, 0, 0.0, 1.0, 30, 255, 1),
(99943048, 454361, 2601, 2195.5, 750, 183.5, 0, 0.0, 1.0, 30, 255, 1),
(99943049, 452387, 2601, 2133, 696, 191, 0, 0.0, 1.0, 30, 255, 1),
(99943050, 9121482, 2601, 2135, 695, 192, 0, 0.0, 1.0, 30, 255, 1),
(99943051, 410834, 2601, -1714, -732, -1247.37, 0, 0.0, 1.0, 30, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (214402, 214404, 219109);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(214404, 10214404),
(214402, 10214402),
(219109, 10219109);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10214402, 10214404, 10219109);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10214404, 16777215, 0),
(10214402, 16777215, 0),
(10219109, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10214402, 10214404, 10219109);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10214404, 120685, 0, '<Tell Faerin what you learned.>', 1, 0),
(10214402, 121810, 0, 'Bring down the bubble.', 1, 0),
(10219109, 121150, 0, 'Where do we go from here?', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (215006, 215213, 215404, 215425, 215528, 215529, 215611, 215696, 215697, 215698, 215972, 216020, 216848, 217274, 217275, 217276, 217332, 217487, 217508, 219109, 220225, 220247, 220740, 221709, 222321, 224757) AND `id` BETWEEN 0 AND 9;
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (433550, 433787, 433788, 434402, 441888, 9121481, 9121482, 9121483) AND `id` BETWEEN 0 AND 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(220740, 0, 0, 1, 8, 444277, 0, 0, 0, 0, 33, 220740, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Moth Eggs - On Spellhit \'Lamplighter Firearm\' - Quest Credit'),
(220740, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Moth Eggs - On Spellhit \'Lamplighter Firearm\' - Despawn'),
(217487, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 217487, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Shinda Creedpike met - OOC LOS player 15 yd - Quest Credit'),
(441888, 1, 0, 0, 64, 1, 0, 0, 0, 0, 56, 221190, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Smashed Accoutrements - On gossip hello - Add Item \'Smashed Accoutrements\''),
(434402, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 222169, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Memory - On gossip hello - Quest Credit'),
(433550, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 220184, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Kobyss Shrine (Raised) - On gossip hello - Quest Credit'),
(433788, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 220183, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Kobyss Shrine (Submerged) - On gossip hello - Quest Credit'),
(433787, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 220182, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Kobyss Shrine (Guarded) - On gossip hello - Quest Credit'),
(215006, 0, 0, 1, 8, 430764, 0, 0, 0, 0, 33, 215006, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Kobyss Cage - On Spellhit \'Throw Torch\' - Quest Credit'),
(215006, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Kobyss Cage - On Spellhit \'Throw Torch\' - Despawn'),
(215611, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 215611, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Dawntower lit - OOC LOS player 15 yd - Quest Credit'),
(215611, 0, 1, 0, 60, 2000, 2000, 2000, 2000, 0, 33, 215611, 0, 0, 0, 0, 0, 18, 15, 0, 0, 0, 0, 0, 0, 'Dawntower lit - Every 2 seconds - Players in 15 yd Quest Credit'),
(221709, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Shadow Rift - On gossip hello - Close Gossip'),
(221709, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 221709, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Shadow Rift - On gossip hello - Quest Credit'),
(216848, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Darkfire - On gossip hello - Close Gossip'),
(216848, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 216857, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Darkfire - On gossip hello - Quest Credit'),
(224757, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Cave Taro - On gossip hello - Close Gossip'),
(224757, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Cave Taro - On gossip hello - Despawn'),
(224757, 0, 2, 0, 64, 0, 0, 0, 0, 0, 33, 224848, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Cave Taro - On gossip hello - Quest Credit'),
(224757, 0, 3, 0, 64, 0, 0, 0, 0, 0, 56, 224397, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Cave Taro - On gossip hello - Add Item \'Pristine Taro\''),
(224757, 0, 4, 0, 64, 0, 0, 0, 0, 0, 56, 224396, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Cave Taro - On gossip hello - Add Item \'Mangled Taro\''),
(215697, 0, 0, 0, 10, 2, 12, 0, 0, 1, 33, 215697, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Empire\'s Edge Inn - OOC LOS player 12 yd - Quest Credit'),
(215696, 0, 0, 0, 10, 2, 12, 0, 0, 1, 33, 215696, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Infirmary - OOC LOS player 12 yd - Quest Credit'),
(220225, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Injured Soldier - On gossip hello - Close Gossip'),
(220225, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 218428, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Injured Soldier - On gossip hello - Quest Credit'),
(9121483, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 220043, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Bandages - On gossip hello - Quest Credit'),
(215698, 0, 0, 1, 10, 2, 12, 0, 0, 1, 33, 220248, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Barracks - OOC LOS player 12 yd - Quest Credit'),
(215698, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 215698, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Barracks - OOC LOS player 12 yd - Quest Credit'),
(220247, 0, 0, 1, 10, 2, 15, 0, 0, 1, 33, 220248, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Mereldar wall - OOC LOS player 15 yd - Quest Credit'),
(220247, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 220247, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Mereldar wall - OOC LOS player 15 yd - Quest Credit'),
(215972, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 215972, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Mereldar armory - OOC LOS player 15 yd - Quest Credit'),
(216020, 0, 0, 0, 10, 2, 18, 0, 0, 1, 33, 216020, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Gates of Mereldar - OOC LOS player 18 yd - Quest Credit'),
(217332, 0, 0, 0, 10, 2, 25, 0, 0, 1, 33, 217332, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Light\'s Redoubt - OOC LOS player 25 yd - Quest Credit'),
(9121481, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 224305, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Water - On gossip hello - Quest Credit'),
(9121482, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 225589, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Your Stew - On gossip hello - Quest Credit'),
(215213, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 215213, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Eye of Ansurek - OOC LOS player 15 yd - Quest Credit'),
(219109, 0, 0, 1, 62, 10219109, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Orweyna - On option 0 selected - Close Gossip'),
(219109, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 215224, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Orweyna - On option 0 selected - Quest Credit'),
(222321, 0, 0, 0, 10, 2, 12, 0, 0, 1, 33, 222321, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Quest Credit'),
(222321, 0, 1, 0, 10, 2, 12, 0, 0, 1, 134, 430832, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Invoker Cast \'Weaver\'s Wile\''),
(215404, 0, 0, 1, 10, 2, 15, 0, 0, 1, 33, 215404, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Spindle followed across the bridge - OOC LOS player 15 yd - Quest Credit'),
(215404, 0, 1, 0, 61, 0, 0, 0, 0, 0, 28, 430832, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Spindle followed across the bridge - OOC LOS player 15 yd - Remove Aura'),
(215425, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 215425, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Spindle followed into the cliffs - OOC LOS player 15 yd - Quest Credit'),
(215529, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 215529, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Weaver\'s Lair repair vendor - OOC LOS player 15 yd - Quest Credit'),
(215528, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 215528, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Weaver\'s Lair flight master - OOC LOS player 15 yd - Quest Credit'),
(217276, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 217276, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Sureki Crier - OOC LOS player 15 yd - Quest Credit'),
(217275, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 217275, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Cuisine stalls - OOC LOS player 15 yd - Quest Credit'),
(217274, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 217274, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Tailors - OOC LOS player 15 yd - Quest Credit'),
(217508, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 217508, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Mmarl pool - OOC LOS player 15 yd - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `SourceEntry` IN (215006, 215213, 215404, 215425, 215528, 215529, 215611, 215696, 215697, 215698, 215972, 216020, 216848, 217274, 217275, 217276, 217332, 217487, 217508, 219109, 220225, 220247, 220740, 221709, 222321, 224757);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=1 AND `SourceEntry` IN (433550, 433787, 433788, 434402, 441888, 9121481, 9121482, 9121483);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10214402, 10214404, 10219109);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (430764, 444277);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 444277, 0, 0, 31, 0, 3, 220740, 0, 0, 'Lamplighter Firearm - Moth Eggs'),
(22, 1, 217487, 0, 0, 9, 0, 79160, 0, 0, 0, 'Shinda Creedpike met - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217487, 0, 0, 48, 0, 446030, 0, 0, 0, 'Shinda Creedpike met - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 441888, 1, 0, 47, 0, 80178, 8, 0, 0, 'Smashed Accoutrements - On gossip hello - Add Item \'Smashed Accoutrements\''),
(22, 1, 441888, 1, 0, 2, 0, 221190, 1, 0, 1, 'Smashed Accoutrements - On gossip hello - Add Item \'Smashed Accoutrements\''),
(22, 1, 434402, 1, 0, 47, 0, 79647, 8, 0, 0, 'Memory - On gossip hello - Quest Credit'),
(22, 1, 434402, 1, 0, 48, 0, 449092, 0, 3, 1, 'Memory - On gossip hello - Quest Credit'),
(22, 1, 434402, 1, 0, 48, 0, 448442, 0, 1, 0, 'Memory - On gossip hello - Quest Credit'),
(22, 1, 433550, 1, 0, 47, 0, 80314, 8, 0, 0, 'Kobyss Shrine (Raised) - On gossip hello - Quest Credit'),
(22, 1, 433550, 1, 0, 48, 0, 448009, 0, 0, 0, 'Kobyss Shrine (Raised) - On gossip hello - Quest Credit'),
(22, 1, 433788, 1, 0, 47, 0, 80314, 8, 0, 0, 'Kobyss Shrine (Submerged) - On gossip hello - Quest Credit'),
(22, 1, 433788, 1, 0, 48, 0, 448064, 0, 0, 0, 'Kobyss Shrine (Submerged) - On gossip hello - Quest Credit'),
(22, 1, 433787, 1, 0, 47, 0, 80314, 8, 0, 0, 'Kobyss Shrine (Guarded) - On gossip hello - Quest Credit'),
(22, 1, 433787, 1, 0, 48, 0, 448065, 0, 0, 0, 'Kobyss Shrine (Guarded) - On gossip hello - Quest Credit'),
(13, 1, 430764, 0, 0, 31, 0, 3, 215006, 0, 0, 'Throw Torch - Kobyss Cage'),
(22, 1, 215611, 0, 0, 9, 0, 78695, 0, 0, 0, 'Dawntower lit - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215611, 0, 0, 48, 0, 445837, 0, 0, 0, 'Dawntower lit - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215611, 0, 0, 48, 0, 445836, 0, 1, 0, 'Dawntower lit - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 221709, 0, 0, 47, 0, 78952, 8, 0, 0, 'Shadow Rift - On gossip hello - Close Gossip'),
(22, 1, 221709, 0, 0, 48, 0, 445176, 0, 0, 0, 'Shadow Rift - On gossip hello - Close Gossip'),
(22, 1, 216848, 0, 0, 47, 0, 78939, 8, 0, 0, 'Darkfire - On gossip hello - Close Gossip'),
(22, 1, 216848, 0, 0, 48, 0, 445168, 0, 0, 0, 'Darkfire - On gossip hello - Close Gossip'),
(15, 10214404, 0, 0, 0, 47, 0, 78939, 8, 0, 0, '<Tell Faerin what you learned.>'),
(15, 10214404, 0, 0, 0, 48, 0, 446673, 0, 0, 0, '<Tell Faerin what you learned.>'),
(15, 10214404, 0, 0, 0, 48, 0, 445169, 0, 4, 0, '<Tell Faerin what you learned.>'),
(22, 1, 224757, 0, 0, 47, 0, 82844, 8, 0, 0, 'Cave Taro - On gossip hello - Close Gossip'),
(22, 1, 224757, 0, 1, 47, 0, 82843, 8, 0, 0, 'Cave Taro - On gossip hello - Close Gossip'),
(22, 3, 224757, 0, 0, 47, 0, 82844, 8, 0, 0, 'Cave Taro - On gossip hello - Quest Credit'),
(22, 3, 224757, 0, 0, 48, 0, 450444, 0, 0, 0, 'Cave Taro - On gossip hello - Quest Credit'),
(22, 4, 224757, 0, 0, 47, 0, 82844, 8, 0, 0, 'Cave Taro - On gossip hello - Add Item \'Pristine Taro\''),
(22, 4, 224757, 0, 0, 48, 0, 450444, 0, 1, 0, 'Cave Taro - On gossip hello - Add Item \'Pristine Taro\''),
(22, 5, 224757, 0, 0, 47, 0, 82843, 8, 0, 0, 'Cave Taro - On gossip hello - Add Item \'Mangled Taro\''),
(22, 1, 215697, 0, 0, 9, 0, 78613, 0, 0, 0, 'Empire\'s Edge Inn - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 215697, 0, 0, 48, 0, 448001, 0, 0, 0, 'Empire\'s Edge Inn - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 215696, 0, 0, 9, 0, 82894, 0, 0, 0, 'Infirmary - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 215696, 0, 0, 48, 0, 450472, 0, 0, 0, 'Infirmary - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 220225, 0, 0, 47, 0, 82894, 8, 0, 0, 'Injured Soldier - On gossip hello - Close Gossip'),
(22, 1, 220225, 0, 0, 48, 0, 450473, 0, 0, 0, 'Injured Soldier - On gossip hello - Close Gossip'),
(22, 1, 220225, 0, 0, 48, 0, 450472, 0, 1, 0, 'Injured Soldier - On gossip hello - Close Gossip'),
(22, 1, 9121483, 1, 0, 47, 0, 82894, 8, 0, 0, 'Bandages - On gossip hello - Quest Credit'),
(22, 1, 9121483, 1, 0, 48, 0, 450474, 0, 0, 0, 'Bandages - On gossip hello - Quest Credit'),
(22, 1, 9121483, 1, 0, 48, 0, 450472, 0, 1, 0, 'Bandages - On gossip hello - Quest Credit'),
(22, 1, 215698, 0, 0, 9, 0, 79297, 0, 0, 0, 'Barracks - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 215698, 0, 0, 48, 0, 448797, 0, 0, 0, 'Barracks - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 220247, 0, 0, 9, 0, 79297, 0, 0, 0, 'Mereldar wall - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 220247, 0, 0, 48, 0, 445968, 0, 0, 0, 'Mereldar wall - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215972, 0, 0, 9, 0, 79297, 0, 0, 0, 'Mereldar armory - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215972, 0, 0, 48, 0, 448081, 0, 0, 0, 'Mereldar armory - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 216020, 0, 0, 9, 0, 78615, 0, 0, 0, 'Gates of Mereldar - OOC LOS player 18 yd - Quest Credit'),
(22, 1, 216020, 0, 0, 48, 0, 445981, 0, 0, 0, 'Gates of Mereldar - OOC LOS player 18 yd - Quest Credit'),
(15, 10214402, 0, 0, 0, 47, 0, 78624, 8, 0, 0, 'Bring down the bubble.'),
(15, 10214402, 0, 0, 0, 48, 0, 448335, 0, 0, 0, 'Bring down the bubble.'),
(22, 1, 217332, 0, 0, 9, 0, 78627, 0, 0, 0, 'Light\'s Redoubt - OOC LOS player 25 yd - Quest Credit'),
(22, 1, 217332, 0, 0, 48, 0, 446535, 0, 0, 0, 'Light\'s Redoubt - OOC LOS player 25 yd - Quest Credit'),
(22, 1, 9121481, 1, 0, 47, 0, 82222, 8, 0, 0, 'Water - On gossip hello - Quest Credit'),
(22, 1, 9121481, 1, 0, 48, 0, 450571, 0, 0, 0, 'Water - On gossip hello - Quest Credit'),
(22, 1, 9121482, 1, 0, 47, 0, 82223, 8, 0, 0, 'Your Stew - On gossip hello - Quest Credit'),
(22, 1, 9121482, 1, 0, 48, 0, 450612, 0, 0, 0, 'Your Stew - On gossip hello - Quest Credit'),
(22, 1, 215213, 0, 0, 9, 0, 79139, 0, 0, 0, 'Eye of Ansurek - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215213, 0, 0, 48, 0, 445586, 0, 0, 0, 'Eye of Ansurek - OOC LOS player 15 yd - Quest Credit'),
(15, 10219109, 0, 0, 0, 47, 0, 79139, 8, 0, 0, 'Where do we go from here?'),
(15, 10219109, 0, 0, 0, 48, 0, 445592, 0, 0, 0, 'Where do we go from here?'),
(15, 10219109, 0, 0, 0, 48, 0, 445586, 0, 1, 0, 'Where do we go from here?'),
(22, 1, 222321, 0, 0, 9, 0, 78354, 0, 0, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Quest Credit'),
(22, 1, 222321, 0, 0, 48, 0, 449146, 0, 0, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Quest Credit'),
(22, 2, 222321, 0, 0, 47, 0, 78354, 8, 0, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Invoker Cast \'Weaver\'s Wile\''),
(22, 2, 222321, 0, 0, 48, 0, 449146, 0, 1, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Invoker Cast \'Weaver\'s Wile\''),
(22, 2, 222321, 0, 0, 48, 0, 445594, 0, 0, 0, 'Spindle followed to the city - OOC LOS player 12 yd - Invoker Cast \'Weaver\'s Wile\''),
(22, 2, 222321, 0, 0, 1, 0, 430832, 0, 0, 1, 'Spindle followed to the city - OOC LOS player 12 yd - Invoker Cast \'Weaver\'s Wile\''),
(22, 1, 215404, 0, 0, 9, 0, 78354, 0, 0, 0, 'Spindle followed across the bridge - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215404, 0, 0, 48, 0, 445595, 0, 0, 0, 'Spindle followed across the bridge - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215425, 0, 0, 9, 0, 78354, 0, 0, 0, 'Spindle followed into the cliffs - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215425, 0, 0, 48, 0, 445596, 0, 0, 0, 'Spindle followed into the cliffs - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215529, 0, 0, 9, 0, 78393, 0, 0, 0, 'Weaver\'s Lair repair vendor - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215529, 0, 0, 48, 0, 445774, 0, 0, 0, 'Weaver\'s Lair repair vendor - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215528, 0, 0, 9, 0, 78393, 0, 0, 0, 'Weaver\'s Lair flight master - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 215528, 0, 0, 48, 0, 445765, 0, 0, 0, 'Weaver\'s Lair flight master - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217276, 0, 0, 9, 0, 78231, 0, 0, 0, 'Sureki Crier - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217276, 0, 0, 48, 0, 446514, 0, 0, 0, 'Sureki Crier - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217275, 0, 0, 9, 0, 78231, 0, 0, 0, 'Cuisine stalls - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217275, 0, 0, 48, 0, 446515, 0, 0, 0, 'Cuisine stalls - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217274, 0, 0, 9, 0, 78231, 0, 0, 0, 'Tailors - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217274, 0, 0, 48, 0, 446516, 0, 0, 0, 'Tailors - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217508, 0, 0, 9, 0, 79540, 0, 0, 0, 'Mmarl pool - OOC LOS player 15 yd - Quest Credit'),
(22, 1, 217508, 0, 0, 48, 0, 446672, 0, 0, 0, 'Mmarl pool - OOC LOS player 15 yd - Quest Credit');
