-- The Prey vendors in Astalor's Sanctum, Silvermoon City (map 0): Construct V'anore (252956, Rewards) and Construct
-- Ali'a (258181, Decor Specialist). Zygor's map points on UiMap 2393 are 55.67, 65.88 and 55.79, 66.04 (UiMapAssignment
-- 68573); z is the floor of the Sanctum's room with the Hunt Table (the roof is at 46.93), the facing is an estimate.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` IN (252956, 258181);

SET @CGUID := 8001378;
DELETE FROM `creature` WHERE `guid` IN (@CGUID, @CGUID + 1);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID, 252956, 0, 15969, 16634, '0', 0, 0, 0, -1, 0, 0, 8540.41, -4897.66, 25.20, 5.50, 120, 0, 0, 0, 0),
(@CGUID + 1, 258181, 0, 15969, 16634, '0', 0, 0, 0, -1, 0, 0, 8537.42, -4901.02, 25.20, 5.50, 120, 0, 0, 0, 0);

-- PlayerConditionID 158339-158348 are the client's "Requires Preyhunter's Journey rank N" (currency 3514 at least N; the
-- one titled rank 3, 158342, asks for 4). The costs are the ItemExtendedCost rows of the prices in AllTheThings.
DELETE FROM `npc_vendor` WHERE `entry` IN (252956, 258181);
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`, `BonusListIDs`, `PlayerConditionID`, `IgnoreFiltering`, `VerifiedBuild`) VALUES
(252956, 1, 275312, 0, 0, 11030, 1, '', 158341, 0, 0), -- Formula: Furious Tiki Mask
(252956, 2, 273061, 0, 0, 11725, 1, '', 158341, 0, 0), -- Plans: Hunter's Ritual Stone
(252956, 3, 275275, 0, 0, 11726, 1, '', 158341, 0, 0), -- Recipe: Ersatz Venom Splatter
(252956, 4, 276229, 0, 0, 11140, 1, '', 158339, 0, 0), -- Preyhunter's Trophy Stand
(252956, 5, 276258, 0, 0, 11347, 1, '', 158339, 0, 0), -- Companion Command Crystal
(252956, 6, 258029, 0, 0, 11144, 1, '', 158344, 0, 0), -- Vaunted Preyhunter's Plumed Helm
(252956, 7, 258031, 0, 0, 11144, 1, '', 158344, 0, 0), -- Vaunted Preyhunter's Knapsack
(252956, 8, 258027, 0, 0, 11144, 1, '', 158344, 0, 0), -- Vaunted Preyhunter's Shoulder-Spikes
(252956, 9, 278101, 0, 0, 11351, 1, '', 158345, 0, 0), -- Ensemble: Preyhunter's Polished Armor
(252956, 10, 278103, 0, 0, 11351, 1, '', 158345, 0, 0), -- Ensemble: Preyhunter's Rugged Armor
(252956, 11, 278104, 0, 0, 11351, 1, '', 158345, 0, 0), -- Ensemble: Preyhunter's Sleek Armor
(252956, 12, 278105, 0, 0, 11351, 1, '', 158345, 0, 0), -- Ensemble: Preyhunter's Refined Armor
(252956, 13, 278261, 0, 0, 11351, 1, '', 158345, 0, 0), -- Arsenal: Preyhunter's Lost Armaments
(252956, 14, 275704, 0, 0, 10991, 1, '', 158346, 0, 0), -- Preyhunter's Riftbreaker
(252956, 15, 275702, 0, 0, 10991, 1, '', 158346, 0, 0), -- Preyhunter's Prismguard
(252956, 16, 279092, 0, 0, 11720, 1, '', 158347, 0, 0), -- Anguish-Touched Pouch
(252956, 17, 275660, 0, 0, 11716, 1, '', 158348, 0, 0); -- Preyhunter's Fury

INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`, `BonusListIDs`, `PlayerConditionID`, `IgnoreFiltering`, `VerifiedBuild`) VALUES
(258181, 1, 278123, 0, 0, 11705, 1, '', 158340, 0, 0), -- Sturdy Silvermoon Crate Lid
(258181, 2, 278126, 0, 0, 11705, 1, '', 158341, 0, 0), -- Mysterious Sin'dorei Candlestick
(258181, 3, 278130, 0, 0, 11705, 1, '', 158342, 0, 0), -- Gilded Silvermoon Compass
(258181, 4, 278134, 0, 0, 11705, 1, '', 158339, 0, 0), -- Sturdy Silvermoon Crate
(258181, 5, 250870, 0, 0, 11761, 1, '', 158343, 0, 0), -- Crimson Crystal Fragment
(258181, 6, 253449, 0, 0, 11761, 1, '', 158343, 0, 0), -- Bound Silvermoon Drapes
(258181, 7, 278145, 0, 0, 11761, 1, '', 158344, 0, 0), -- Stonecarved Sin'dorei Jar
(258181, 8, 278148, 0, 0, 11761, 1, '', 158345, 0, 0), -- Adorned Sin'dorei Satchel
(258181, 9, 278151, 0, 0, 11704, 1, '', 158347, 0, 0), -- Blood Knight's Decorative Shield
(258181, 10, 250868, 0, 0, 11704, 1, '', 158348, 0, 0), -- Crimson Crystal Column
(258181, 11, 278380, 0, 0, 10948, 1, '', 0, 0, 0), -- Preyhunter's Terror Bust
(258181, 12, 278376, 0, 0, 11347, 1, '', 0, 0, 0), -- Preyhunter's Terror Effigy
(258181, 13, 278369, 0, 0, 11347, 1, '', 0, 0, 0), -- Preyhunter's Scaled Effigy
(258181, 14, 278372, 0, 0, 11347, 1, '', 0, 0, 0); -- Preyhunter's Fanged Effigy

-- The Season 2 busts and effigies unlock with an achievement.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 258181;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(23, 258181, 278380, 0, 0, 17, 0, 63453, 0, 0, 0, 'Terror Bust - One, Two, Ral''kala''s Coming for You'),
(23, 258181, 278376, 0, 0, 17, 0, 63454, 0, 0, 0, 'Terror Effigy - Nine, Ten, Never Sleep Again'),
(23, 258181, 278369, 0, 0, 17, 0, 63451, 0, 0, 0, 'Scaled Effigy - Scales for Days'),
(23, 258181, 278372, 0, 0, 17, 0, 63452, 0, 0, 0, 'Fanged Effigy - Fangs for the Memories');
