-- Item 1090: Quel'Danas intro start (88719) through 89012, stage B of item 1046.
-- creature guids 99400700..99400808 (this file), 99400000..99400583 and gameobject 99401000..99401089 (the sniff port).
-- Heights: the Sunwell Ramparts group, the Light's Summons landing, Alonsus Faol and two kill-zone mobs stand on the
-- WMO deck (the vmap floor), not on the ADT terrain under it: the terrain under the Ramparts deck is a separate
-- navmesh island (the indoor lower level) that does not connect to Parhelion Plaza.
-- Phases (Phase.db2 ids unused elsewhere in this DB): 26775 Sunwell Ramparts group, 26776 Parhelion Plaza group,
-- 26777 Sunstrider Rise group, 26778 Silver Landing group, 26782 Arator next to the player; the sniff rows sit in
-- 26780 and 26781 (stages 1091/1092 activate them).
SET @CGUID := 99400700;
SET @RAMP := 26775;

DELETE FROM `phase_area` WHERE `PhaseId` IN (26775,26776,26777,26778,26782) AND `AreaId` = 16182;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16182, 26775, 'Sunwell Ramparts (Liadrin 236692): Last Bastion of the Light 86769 not yet taken'),
(16182, 26776, 'Parhelion Plaza and the 86780 kill zone: 86769 taken or rewarded, The Hour of Need 86805 not yet taken'),
(16182, 26777, 'Sunstrider Rise: 86769 rewarded, The Hour of Need 86805 not yet taken'),
(16182, 26778, 'Silver Landing: The Hour of Need 86805 or A Safe Path 89012 in progress or complete'),
(16182, 26782, 'Arator next to the player: 86805 in progress or complete, A Safe Path 89012 not yet taken');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` IN (26775,26776,26777,26778,26782) AND `SourceEntry` = 16182;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 26775, 16182, 0, 0, 47, 0, 86769, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26775 if quest 86769 state mask 1'),
(26, 26776, 16182, 0, 0, 47, 0, 86769, 74, 0, '', 0, 0, 0, '', 'Apply Phase 26776 if quest 86769 state mask 74'),
(26, 26776, 16182, 0, 0, 47, 0, 86805, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26776 if quest 86805 state mask 1'),
(26, 26777, 16182, 0, 0, 47, 0, 86769, 64, 0, '', 0, 0, 0, '', 'Apply Phase 26777 if quest 86769 state mask 64'),
(26, 26777, 16182, 0, 0, 47, 0, 86805, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26777 if quest 86805 state mask 1'),
(26, 26778, 16182, 0, 0, 47, 0, 86805, 10, 0, '', 0, 0, 0, '', 'Apply Phase 26778 if quest 86805 state mask 10'),
(26, 26778, 16182, 0, 1, 47, 0, 89012, 10, 0, '', 0, 0, 0, '', 'Apply Phase 26778 if quest 89012 state mask 10'),
(26, 26782, 16182, 0, 0, 47, 0, 86805, 10, 0, '', 0, 0, 0, '', 'Apply Phase 26782 if quest 86805 state mask 10'),
(26, 26782, 16182, 0, 0, 47, 0, 89012, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26782 if quest 89012 state mask 1');
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+158;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `VerifiedBuild`) VALUES
(@CGUID+0, 236692, 2858, 16182, 0, '0', 26775, 0, 0, 0, 11151.11, -4485.33, 80.05, 3.8851, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lady Liadrin, Sunwell Ramparts (88719 ender, 86769 giver)
(@CGUID+1, 236896, 2858, 16182, 0, '0', 26775, 0, 0, 0, 11154.11, -4483.33, 79.72, 3.8851, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lor'themar beside Liadrin
(@CGUID+2, 236906, 2858, 16182, 0, '0', 26775, 0, 0, 0, 11153.11, -4488.33, 79.97, 3.8851, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Turalyon beside Liadrin
(@CGUID+3, 236693, 2858, 16182, 0, '0', 26776, 0, 0, 0, 11020.34, -4405.33, 79.79, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lady Liadrin, Parhelion Plaza (86769 ender, 86770 giver)
(@CGUID+4, 236906, 2858, 16182, 0, '0', 26776, 0, 0, 0, 11014.15, -4404.37, 79.78, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- High Exarch Turalyon (86780 and 89271 giver)
(@CGUID+5, 236657, 2858, 16182, 0, '0', 26776, 0, 0, 0, 11018.52, -4267.44, 66.90, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lothraxion (86770 recruit)
(@CGUID+6, 237211, 2858, 16182, 0, '0', 26776, 0, 0, 0, 11149.56, -4382.46, 55.98, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Faerin Lothar (86770 recruit)
(@CGUID+7, 236959, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10868.00, -4352.70, 53.66, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Arator (89271 objective)
(@CGUID+8, 236789, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10882.36, -4285.50, 71.25, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Alonsus Faol (86770 recruit)
(@CGUID+9, 236954, 2858, 16182, 0, '0', 26777, 0, 0, 0, 11032.50, -4064.21, 66.64, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- High Exarch Turalyon, Sunstrider Rise (86780 and 89271 ender)
(@CGUID+10, 236896, 2858, 16182, 0, '0', 26777, 0, 0, 0, 11026.95, -4065.49, 66.63, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lor'themar, Sunstrider Rise (86770 ender, 86805 giver)
(@CGUID+11, 237222, 2858, 16182, 0, '0', 26782, 0, 0, 0, 11024.95, -4063.49, 66.63, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Arator next to the player (89012 giver)
(@CGUID+12, 236961, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10754.73, -4255.57, 17.69, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lor'themar, Silver Landing (86805 and 89012 ender)
(@CGUID+13, 240573, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10851.80, -4250.13, 17.76, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- credit trigger: Proceed to the Silver Landing
(@CGUID+14, 240478, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10919.84, -4256.16, 19.95, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Gloomstress (89012 kill)
-- 86780 kill zone: 16 hostile spawns at least 24 yd apart on the plaza-wall level (navmesh-checked), one or two
-- per pull; 238879 credit (Pummeler, Defiler, Gorged, Voidborn, Conjurer) x10, 238724 x3, 242193 x3.
(@CGUID+15, 238856, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10910.00, -4142.00, 54.30, 0.0000, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+16, 238855, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10886.00, -4142.00, 54.80, 0.7300, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+17, 238788, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10934.00, -4142.00, 55.40, 1.4600, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+18, 238872, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10910.00, -4118.00, 54.50, 2.1900, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+19, 238874, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10886.00, -4166.00, 54.80, 2.9200, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+20, 239390, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10886.00, -4118.00, 56.20, 3.6500, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+21, 252487, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10934.00, -4118.00, 54.70, 4.3800, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+22, 238856, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10862.00, -4150.00, 54.10, 5.1100, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+23, 238790, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10910.00, -4094.00, 55.30, 5.8400, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+24, 238855, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10862.00, -4126.00, 54.60, 0.2900, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+25, 238872, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10886.00, -4094.00, 54.60, 1.0200, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+26, 239864, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10934.00, -4094.00, 54.70, 1.7500, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+27, 238874, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10894.00, -4190.00, 59.50, 2.4800, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+28, 249655, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10958.00, -4102.00, 59.10, 3.2100, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+29, 252487, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10910.00, -4070.00, 59.10, 3.9400, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+30, 239390, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10870.00, -4206.00, 58.30, 4.6700, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+66, 238756, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10914.53, -4151.10, 53.81, 0.7415, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+67, 238756, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10929.32, -4123.74, 53.81, 2.6258, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+68, 238756, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10936.56, -4144.07, 53.81, 4.7548, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+69, 238756, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10934.37, -4151.08, 40.72, 0.9545, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+70, 238756, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10886.34, -4131.79, 53.81, 3.0707, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+71, 238756, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10920.77, -4164.03, 42.67, 0.2462, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+72, 239455, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10927.60, -4162.67, 25.11, 4.1964, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+73, 239455, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10915.06, -4153.11, 53.81, 4.8015, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+74, 239455, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10935.50, -4147.17, 53.81, 3.5986, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+75, 239455, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10918.01, -4143.52, 53.81, 5.4980, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+76, 239455, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10902.79, -4149.93, 53.81, 1.9703, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+77, 239455, 2858, 16182, 0, '0', 26776, 0, 0, 0, 10894.17, -4148.69, 53.81, 4.3665, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86780 kill zone
(@CGUID+78, 240125, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11015.41, -4169.78, 17.98, 2.4988, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+79, 240156, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10985.51, -4183.55, 17.46, 5.7576, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+80, 240074, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11002.46, -4195.91, 18.91, 3.1181, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+81, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10987.53, -4169.71, 17.46, 1.0448, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+82, 240156, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11007.77, -4176.52, 17.46, 2.5223, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+83, 240125, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10983.85, -4169.22, 17.46, 1.7448, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+84, 240075, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10992.17, -4173.74, 17.46, 0.8599, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+85, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10999.95, -4194.96, 18.89, 2.7037, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+86, 240156, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10999.17, -4198.74, 25.00, 3.4554, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+87, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10988.08, -4196.30, 18.47, 4.4362, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+88, 240068, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11022.06, -4180.61, 17.82, 6.1950, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+89, 240068, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10990.16, -4201.22, 21.80, 4.2875, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+90, 240152, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10982.84, -4189.46, 17.55, 2.3892, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+91, 240075, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10987.75, -4181.69, 17.46, 1.4491, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+92, 240075, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10992.41, -4178.97, 17.46, 0.5211, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+93, 240152, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10980.38, -4182.74, 17.46, 0.9502, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+94, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10986.30, -4169.25, 17.46, 4.1355, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+95, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11011.36, -4174.00, 17.84, 0.0758, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+96, 240074, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11008.55, -4165.76, 17.51, 5.2193, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+97, 240073, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11016.81, -4175.05, 17.98, 1.1451, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+98, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10981.58, -4187.24, 17.46, 1.7705, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+99, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10984.60, -4192.81, 17.92, 0.9148, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+100, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10989.74, -4186.40, 17.46, 3.3572, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+101, 240073, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11017.72, -4173.15, 17.98, 3.8296, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+102, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10978.93, -4184.02, 17.46, 2.0009, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+103, 240074, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11004.91, -4201.56, 28.02, 0.7881, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+104, 240068, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10990.40, -4194.67, 18.37, 5.3958, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+105, 240543, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10999.97, -4186.01, 17.46, 5.9674, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+106, 240125, 2858, 16182, 0, '0', 26778, 0, 0, 0, 10986.19, -4183.66, 17.46, 4.1132, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+107, 240073, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11002.02, -4192.46, 18.16, 4.6458, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- 86805 rescue
(@CGUID+108, 240152, 2858, 16182, 0, '0', 26778, 0, 0, 0, 11017.42, -4171.06, 17.98, 2.8677, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0); -- 86805 rescue

-- ---------------------------------------------------------------- creature templates
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (238788,238790,238855,238856,238872,238874,239390,239864,240478,249655,252487);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2718 WHERE `DifficultyID` = 0 AND `ContentTuningID` = 0 AND `Entry` IN (238788,238790,238855,238856,238872,238874,239390,239864,240478,249655,252487);
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 236692;
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 236693;
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 236906;
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 236954;
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 236896;
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 236961;
UPDATE `creature_template` SET `npcflag` = 2 WHERE `entry` = 237222;
UPDATE `creature_template` SET `npcflag` = 3 WHERE `entry` = 236959;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 236657;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 237211;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 236789;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 238756;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240068;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240073;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240074;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240075;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240125;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240152;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 240156;
UPDATE `creature_template` SET `npcflag` = 16777216 WHERE `entry` = 240543;
UPDATE `creature_template` SET `npcflag` = 16777216 WHERE `entry` = 239455;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (236692,236896,236657,237211,236789,236959,238756,240068,240073,240074,240075,240125,240152,240156,240543,239455,240573,241677);
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 128, `unit_flags` = `unit_flags` | 33554944 WHERE `entry` = 240573;
DELETE FROM `npc_text` WHERE `ID` BETWEEN 906101 AND 906105;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(906101, 1, 283169, 0),
(906102, 1, 283177, 0),
(906103, 1, 283179, 0),
(906104, 1, 282408, 0),
(906105, 1, 285656, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` BETWEEN 90610 AND 90629;
DELETE FROM `gossip_menu_option` WHERE `MenuID` BETWEEN 90610 AND 90629;
DELETE FROM `creature_template_gossip` WHERE `MenuID` BETWEEN 90610 AND 90629;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(90610, 906101, 0),
(90611, 906103, 0),
(90612, 906102, 0),
(90613, 906104, 0),
(90614, 906105, 0),
(90615, 906105, 0),
(90616, 906105, 0),
(90617, 906105, 0),
(90618, 906105, 0),
(90619, 906105, 0),
(90620, 906105, 0),
(90621, 906105, 0);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `VerifiedBuild`) VALUES
(90610, 132514, 0, 0, 'The Vanguard rallies at Sunstrider Rise.', 0, 0, 0, 0, 0, 0, 0, 0),
(90611, 132513, 0, 0, 'The Vanguard rallies at Sunstrider Rise.', 0, 0, 0, 0, 0, 0, 0, 0),
(90612, 132515, 0, 0, 'The Vanguard rallies at Sunstrider Rise.', 0, 0, 0, 0, 0, 0, 0, 0),
(90613, 132388, 0, 0, 'Your father sent me to find you.', 0, 0, 0, 0, 0, 0, 0, 0),
(90613, 132387, 1, 0, 'We must rally the Vanguard.', 0, 0, 0, 0, 0, 0, 0, 0),
(90613, 132389, 2, 0, 'What happened to you?', 0, 0, 0, 0, 0, 0, 0, 0),
(90614, 132365, 0, 0, 'Join me in battle!', 0, 0, 0, 0, 0, 0, 0, 0),
(90615, 132653, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0),
(90616, 132656, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0),
(90617, 132685, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0),
(90618, 132654, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0),
(90619, 132686, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0),
(90620, 132670, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0),
(90621, 132655, 0, 0, 'Arator and I will see you safely to the boats.', 0, 0, 0, 0, 0, 0, 0, 0);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(236657, 90610, 0),
(237211, 90611, 0),
(236789, 90612, 0),
(236959, 90613, 0),
(238756, 90614, 0),
(240068, 90615, 0),
(240073, 90616, 0),
(240152, 90617, 0),
(240075, 90618, 0),
(240156, 90619, 0),
(240125, 90620, 0),
(240074, 90621, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` BETWEEN 90610 AND 90629;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 90610, 0, 0, 0, 47, 0, 86770, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86770 is in progress'),
(15, 90611, 0, 0, 0, 47, 0, 86770, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86770 is in progress'),
(15, 90612, 0, 0, 0, 47, 0, 86770, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86770 is in progress'),
(15, 90613, 0, 0, 0, 47, 0, 89271, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 89271 is in progress'),
(15, 90613, 1, 0, 0, 47, 0, 89271, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 89271 is in progress'),
(15, 90614, 0, 0, 0, 47, 0, 86780, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86780 is in progress'),
(15, 90615, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90616, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90617, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90618, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90619, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90620, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90621, 0, 0, 0, 47, 0, 86805, 8, 0, '', 0, 0, 0, '', 'Option shown while quest 86805 is in progress');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 39008 AND `SourceEntry` = 8;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 39008, 8, 0, 0, 17, 0, 42045, 0, 0, '', 0, 0, 0, '', 'Skip the Midnight introduction: only with achievement 42045');

-- ---------------------------------------------------------------- quest givers
DELETE FROM `creature_queststarter` WHERE `quest` IN (86769,86770,86780,89271,86805,89012) AND `id` IN (236692,236693,236906,236896,237222,236959);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(236692, 86769, 0),
(236693, 86770, 0),
(236906, 86780, 0),
(236906, 89271, 0),
(236896, 86805, 0),
(237222, 89012, 0),
(236959, 89012, 0);
DELETE FROM `creature_questender` WHERE `quest` IN (86805) AND `id` = 236961;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES (236961, 86805, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` IN (86805, 89012);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(19, 0, 86805, 0, 0, 8, 0, 86770, 0, 0, '', 0, 0, 0, '', 'The Hour of Need: Champions of Quel''Danas rewarded'),
(19, 0, 86805, 0, 0, 8, 0, 89271, 0, 0, '', 0, 0, 0, '', 'The Hour of Need: My Son rewarded'),
(19, 0, 86805, 0, 0, 8, 0, 86780, 0, 0, '', 0, 0, 0, '', 'The Hour of Need: Where Heroes Hold rewarded'),
(19, 0, 89012, 0, 0, 9, 0, 86805, 0, 0, '', 0, 0, 0, '', 'A Safe Path: The Hour of Need in progress'),
(19, 0, 89012, 0, 1, 8, 0, 86805, 0, 0, '', 0, 0, 0, '', 'A Safe Path: The Hour of Need rewarded');
UPDATE `quest_template` SET `RewardSpell` = 0 WHERE `ID` IN (86770, 86780, 89271) AND `RewardSpell` = 1279974;

-- ---------------------------------------------------------------- Light's Summons (88719)
DELETE FROM `spell_target_position` WHERE `ID` = 1260848 AND `EffectIndex` = 2;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(1260848, 2, 0, 2858, 11124.66, -4509.65, 79.46, 0.7435, 0);
DELETE FROM `spell_linked_spell` WHERE `spell_trigger` = 1227749 AND `spell_effect` = 1260848;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES (1227749, 1260848, 0, 'Light''s Summon item: cast Light''s Summons (credit 241691 and teleport to the Sunwell Ramparts)');

-- ---------------------------------------------------------------- SmartAI
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (236692,236896,236657,237211,236789,236959,238756,240068,240073,240074,240075,240125,240152,240156,240543,239455,240573);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 241677 AND `id` IN (2, 3);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `comment`) VALUES
(241677, 0, 2, 3, 62, 0, 100, 0, 39008, 3, 0, 0, 0, 85, 1260848, 2, 0, 7, 'On gossip action 3 from menu 39008 selected - Gossip player: Cast Light''s Summons (credit 241691, teleport to Quel''Danas)'),
(241677, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'Linked - On gossip action 3 from menu 39008 selected - Gossip player: Cast Light''s Summons (credit 241691, teleport to Quel''Danas)'),
(236896, 0, 0, 0, 19, 0, 100, 0, 86805, 0, 0, 0, 0, 33, 242748, 0, 0, 7, 'On quest 86805 accepted - Give kill credit 242748 (Agree to help Lorthemar)'),
(240573, 0, 0, 0, 10, 0, 100, 0, 1, 12, 5000, 5000, 1, 33, 240573, 0, 0, 7, 'Player in line of sight (12 yd) - Give kill credit 240573 (Proceed to the Silver Landing)'),
(236657, 0, 0, 1, 62, 0, 100, 0, 90610, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90610 selected - Close gossip, recruit credit 236657'),
(236657, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 236657, 0, 0, 7, 'Linked - On gossip 0 from menu 90610 selected - Close gossip, recruit credit 236657'),
(237211, 0, 0, 1, 62, 0, 100, 0, 90611, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90611 selected - Close gossip, recruit credit 237211'),
(237211, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 237211, 0, 0, 7, 'Linked - On gossip 0 from menu 90611 selected - Close gossip, recruit credit 237211'),
(236789, 0, 0, 1, 62, 0, 100, 0, 90612, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90612 selected - Close gossip, recruit credit 236789'),
(236789, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 236789, 0, 0, 7, 'Linked - On gossip 0 from menu 90612 selected - Close gossip, recruit credit 236789'),
(236959, 0, 0, 1, 62, 0, 100, 0, 90613, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 236959, 0, 0, 7, 'Linked - On gossip 0 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 2, 3, 62, 0, 100, 0, 90613, 1, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 1 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 236959, 0, 0, 7, 'Linked - On gossip 1 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 4, 0, 62, 0, 100, 0, 90613, 2, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 2 from menu 90613 selected - Close gossip'),
(238756, 0, 0, 1, 62, 0, 100, 0, 90614, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90614 selected - Close gossip, recruit credit 238756, despawn'),
(238756, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 238756, 0, 0, 7, 'Linked - On gossip 0 from menu 90614 selected - Close gossip, recruit credit 238756, despawn'),
(238756, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 120, 0, 1, 'Linked - On gossip 0 from menu 90614 selected - Close gossip, recruit credit 238756, despawn'),
(240068, 0, 0, 1, 62, 0, 100, 0, 90615, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240068, 0, 0, 7, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240073, 0, 0, 1, 62, 0, 100, 0, 90616, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240073, 0, 0, 7, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240152, 0, 0, 1, 62, 0, 100, 0, 90617, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240152, 0, 0, 7, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240075, 0, 0, 1, 62, 0, 100, 0, 90618, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240075, 0, 0, 7, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240156, 0, 0, 1, 62, 0, 100, 0, 90619, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240156, 0, 0, 7, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240125, 0, 0, 1, 62, 0, 100, 0, 90620, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240125, 0, 0, 7, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240074, 0, 0, 1, 62, 0, 100, 0, 90621, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240074, 0, 0, 7, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240576, 0, 0, 7, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240543, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1224587, 2, 0, 7, 'On spellclick - Cast spell 1224587 (credit 240050, Civilian Rescued), credit 240543 (Heal Targets), despawn'),
(240543, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 240543, 0, 0, 7, 'Linked - On spellclick - Cast spell 1224587 (credit 240050, Civilian Rescued), credit 240543 (Heal Targets), despawn'),
(240543, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On spellclick - Cast spell 1224587 (credit 240050, Civilian Rescued), credit 240543 (Heal Targets), despawn'),
(239455, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 239455, 0, 0, 7, 'On spellclick - Give kill credit 239455 (Injured Defender healed), despawn'),
(239455, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 300, 0, 1, 'Linked - On spellclick - Give kill credit 239455 (Injured Defender healed), despawn');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (240543, 239455);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (240543, 1246659, 1, 0), (239455, 1246659, 1, 0);

-- A Safe Path 89012 ends at Lor'themar on the Silver Landing (236961, build 66192); the build-66102 ender row for the
-- Ramparts/Sunstrider Rise copy (236896) is phased out where the quest is turned in.
DELETE FROM `creature_questender` WHERE `id` = 236896 AND `quest` = 89012;

-- ---------------------------------------------------------------- Travel to Quel'Danas credit (88719)
-- A serverside areatrigger over the Light's Summons landing (11124.66, -4509.65, 79.46) gives credit 239653 on entry
-- while 88719 is in progress, so a player that arrives and does not move is credited (Liadrin's OOC_LOS needs movement).
DELETE FROM `areatrigger_template` WHERE `Id` = 99401100 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `VerifiedBuild`) VALUES (99401100, 1, 1, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99401100 AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(99401100, 1, 99401100, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 12, 12, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` = 99401100;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99401100, 99401100, 1, 2858, '0', 11124.66, -4509.65, 79.46, 0.7435, 0, 26775, 0, 'SmartAreaTriggerAI', 'Sunwell Ramparts landing - credit 239653 for 88719', 0);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 99401100 AND `source_type` = 12;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(99401100, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 239653, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On AreaTrigger enter - reward Credit 239653 (Travel to Quel''Danas) to Invoker');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 28 AND `SourceGroup` = 99401100 AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(28, 99401100, 1, 0, 0, 47, 0, 88719, 8, 0, '', 0, 0, 0, '', 'Only trigger areatrigger when quest 88719 is in progress');
