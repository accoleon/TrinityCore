-- The Prey vendors in Astalor's Sanctum, Silvermoon City (map 0): Construct V'anore (252956, Rewards) and Construct
-- Ali'a (258181, Decor Specialist). Zygor's map points on UiMap 2393 are 55.67, 65.88 and 55.79, 66.04 (UiMapAssignment
-- 68573); z is the floor of the Sanctum's room with the Hunt Table (the roof is at 46.93), the facing is an estimate.
-- PlayerConditionID 158339-158348 are the client's "Requires Preyhunter's Journey rank N" (currency 3514 at least N; the
-- one titled rank 3, 158342, asks for 4). The costs are the ItemExtendedCost rows of the prices in AllTheThings.
-- Formula: Furious Tiki Mask
-- Plans: Hunter's Ritual Stone
-- Recipe: Ersatz Venom Splatter
-- Preyhunter's Trophy Stand
-- Companion Command Crystal
-- Vaunted Preyhunter's Plumed Helm
-- Vaunted Preyhunter's Knapsack
-- Vaunted Preyhunter's Shoulder-Spikes
-- Ensemble: Preyhunter's Polished Armor
-- Ensemble: Preyhunter's Rugged Armor
-- Ensemble: Preyhunter's Sleek Armor
-- Ensemble: Preyhunter's Refined Armor
-- Arsenal: Preyhunter's Lost Armaments
-- Preyhunter's Riftbreaker
-- Preyhunter's Prismguard
-- Anguish-Touched Pouch
-- Preyhunter's Fury
-- Sturdy Silvermoon Crate Lid
-- Mysterious Sin'dorei Candlestick
-- Gilded Silvermoon Compass
-- Sturdy Silvermoon Crate
-- Crimson Crystal Fragment
-- Bound Silvermoon Drapes
-- Stonecarved Sin'dorei Jar
-- Adorned Sin'dorei Satchel
-- Blood Knight's Decorative Shield
-- Crimson Crystal Column
-- Preyhunter's Terror Bust
-- Preyhunter's Terror Effigy
-- Preyhunter's Scaled Effigy
-- Preyhunter's Fanged Effigy
-- The Season 2 busts and effigies unlock with an achievement.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=258181 AND `SourceEntry` IN (278369, 278372, 278376, 278380);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(23, 258181, 278369, 0, 0, 17, 0, 63451, 0, 0, '', 'Scaled Effigy - Scales for Days'),
(23, 258181, 278372, 0, 0, 17, 0, 63452, 0, 0, '', 'Fanged Effigy - Fangs for the Memories'),
(23, 258181, 278376, 0, 0, 17, 0, 63454, 0, 0, '', 'Terror Effigy - Nine, Ten, Never Sleep Again'),
(23, 258181, 278380, 0, 0, 17, 0, 63453, 0, 0, '', 'Terror Bust - One, Two, Ral\'kala\'s Coming for You');

DELETE FROM `creature` WHERE `guid` IN (8001378, 8001379);
INSERT INTO `creature` (`guid`, `id`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(8001378, 252956, 15969, 16634, 8540.41, -4897.66, 25.2, 5.5),
(8001379, 258181, 15969, 16634, 8537.42, -4901.02, 25.2, 5.5);

UPDATE `creature_template` SET `faction`=35, `npcflag`=128 WHERE `entry` IN (252956, 258181);

DELETE FROM `npc_vendor` WHERE `entry` IN (252956, 258181);
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `ExtendedCost`, `type`, `BonusListIDs`, `PlayerConditionID`) VALUES
(252956, 8, 258027, 11144, 1, '', 158344),
(252956, 6, 258029, 11144, 1, '', 158344),
(252956, 7, 258031, 11144, 1, '', 158344),
(252956, 2, 273061, 11725, 1, '', 158341),
(252956, 3, 275275, 11726, 1, '', 158341),
(252956, 1, 275312, 11030, 1, '', 158341),
(252956, 17, 275660, 11716, 1, '', 158348),
(252956, 15, 275702, 10991, 1, '', 158346),
(252956, 14, 275704, 10991, 1, '', 158346),
(252956, 4, 276229, 11140, 1, '', 158339),
(252956, 5, 276258, 11347, 1, '', 158339),
(252956, 9, 278101, 11351, 1, '', 158345),
(252956, 10, 278103, 11351, 1, '', 158345),
(252956, 11, 278104, 11351, 1, '', 158345),
(252956, 12, 278105, 11351, 1, '', 158345),
(252956, 13, 278261, 11351, 1, '', 158345),
(252956, 16, 279092, 11720, 1, '', 158347),
(258181, 10, 250868, 11704, 1, '', 158348),
(258181, 5, 250870, 11761, 1, '', 158343),
(258181, 6, 253449, 11761, 1, '', 158343),
(258181, 1, 278123, 11705, 1, '', 158340),
(258181, 2, 278126, 11705, 1, '', 158341),
(258181, 3, 278130, 11705, 1, '', 158342),
(258181, 4, 278134, 11705, 1, '', 158339),
(258181, 7, 278145, 11761, 1, '', 158344),
(258181, 8, 278148, 11761, 1, '', 158345),
(258181, 9, 278151, 11704, 1, '', 158347),
(258181, 13, 278369, 11347, 1, '', 0),
(258181, 14, 278372, 11347, 1, '', 0),
(258181, 12, 278376, 11347, 1, '', 0),
(258181, 11, 278380, 10948, 1, '', 0);
