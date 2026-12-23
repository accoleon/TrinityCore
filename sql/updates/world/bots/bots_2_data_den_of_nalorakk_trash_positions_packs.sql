-- Den of Nalorakk (map 2825): trash spawn points and pack links from pooled retail Mythic+ runs (+2..+25).
-- Positions: the stretch between The Hoardmonger and Sentinel of Winter was drafted from Wowhead sightings (spread 7-19 yd).
-- A creature's retail spawn point is where it stands at its first damage taken (at most 1 s after its first combat event),
-- the same point (median spread <= 1.5 yd) in N runs; each is matched to the nearest spawn of the same creature id. z is the
-- navmesh height at the point. Moves of 2 yd or less are left alone.
-- Territorial Matriarch: 15.3 yd, first hit here in 19 runs (old z 73.2)
-- Territorial Matriarch: 12.0 yd, first hit here in 13 runs (old z 69)
-- Territorial Matriarch: 11.5 yd, first hit here in 11 runs (old z 73.2)
-- Territorial Matriarch: 5.1 yd, first hit here in 8 runs (old z 72.2)
-- Curious Yearling: 2.7 yd, first hit here in 17 runs (old z 73.2)
-- Thornclaw Gatherer: 12.0 yd, first hit here in 15 runs (old z 79.5)
-- Earthwhisper Tender: 2.4 yd, first hit here in 16 runs (old z 74.2)
-- Keen-Eyed Striker: 20.4 yd, first hit here in 7 runs (old z 73.2)
-- Keen-Eyed Striker: 9.8 yd, first hit here in 14 runs (old z 72.2)
-- Avatar of Determination: 4.0 yd, first hit here in 20 runs (old z 79.3)
-- Frigid Mauler: 40.3 yd, first hit here in 7 runs (old z 82.7)
-- Frigid Mauler: 19.1 yd, first hit here in 16 runs (old z 94.5)
-- Frigid Mauler: 16.2 yd, first hit here in 19 runs (old z 86.8)
-- Frigid Mauler: 11.0 yd, first hit here in 12 runs (old z 82.6)
-- Frigid Mauler: 6.3 yd, first hit here in 21 runs (old z 99.5)
-- Frigid Mauler: 4.8 yd, first hit here in 21 runs (old z 98.2)
-- Frigid Mauler: 4.1 yd, first hit here in 10 runs (old z 99.8)
-- Frostfang: 20.5 yd, first hit here in 16 runs (old z 83.3)
-- Frostfang: 17.5 yd, first hit here in 22 runs (old z 95.6)
-- Frostfang: 12.4 yd, first hit here in 14 runs (old z 99.3)
-- Frostfang: 9.8 yd, first hit here in 16 runs (old z 82.5)
-- Glacial Revenant: 26.4 yd, first hit here in 6 runs (old z 84.9)
-- Glacial Revenant: 9.6 yd, first hit here in 8 runs (old z 98.3)
-- Glacial Revenant: 7.4 yd, first hit here in 17 runs (old z 79.6)
-- Terra Rumbler: 19.1 yd, first hit here in 11 runs (old z 98.7)
-- Terra Rumbler: 16.9 yd, first hit here in 9 runs (old z 73.2)
-- Pack links: creatures engaged within 2.5 s of each other in at least 80% of the runs that engaged both (4 runs or more),
-- spawned within 13 yd of each other, become one formation that aggroes together (groupAI 3, no formation movement).
-- The Foraging spawns had none.
-- 2 Thornclaw Gatherer (4343,-5017)
-- Keen-Eyed Striker + Thornclaw Gatherer (4316,-5066)
-- 2 Thornclaw Gatherer (4268,-5003)
-- Territorial Matriarch + Curious Yearling + 2 Keen-Eyed Striker (4315,-5118)
-- Territorial Matriarch + 2 Curious Yearling (4265,-5151)
-- Earthwhisper Tender + 2 Thornclaw Gatherer (4348,-5166)
-- Earthwhisper Tender + 2 Thornclaw Gatherer (4309,-5173)
-- 3 Keen-Eyed Striker (4217,-5144)
-- Territorial Matriarch + 4 Curious Yearling (4163,-5156)
-- Spirit of Hunger + Earthwhisper Tender + Thornclaw Gatherer (4124,-5124)

DELETE FROM `creature` WHERE `guid` IN (12195009, 12195014, 12195017, 12195019, 12195022, 12195031, 12195039, 12195040, 12195041, 12195042, 12195052, 12195056, 12195057, 12195058, 12195061, 12195064, 12195071, 12195072, 12195075, 12195080, 12195081, 12195082, 12195083, 12195085, 12195086, 12195091);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `spawntimesecs`) VALUES
(12195009, 241808, 2825, '1,2,8,23,205', 4221.7, -5487.2, 70.98, 7200),
(12195014, 241813, 2825, '1,2,8,23,205', 4230.1, -5435.5, 77.52, 7200),
(12195017, 241816, 2825, '1,2,8,23,205', 4228.9, -5463.1, 72.37, 7200),
(12195019, 241814, 2825, '1,2,8,23,205', 4259, -5457.6, 74.11, 7200),
(12195022, 241808, 2825, '1,2,8,23,205', 4253.5, -5637.6, 72.04, 7200),
(12195031, 241808, 2825, '1,2,8,23,205', 4278.3, -5612.8, 73.28, 7200),
(12195039, 241911, 2825, '1,2,8,23,205', 4308.1, -5635.9, 73.21, 7200),
(12195040, 241816, 2825, '1,2,8,23,205', 4311.4, -5638.1, 73.2, 7200),
(12195041, 241808, 2825, '1,2,8,23,205', 4313, -5601.8, 73.2, 7200),
(12195042, 241809, 2825, '1,2,8,23,205', 4315.5, -5601, 73.2, 7200),
(12195052, 241872, 2825, '1,2,8,23,205', 4413.4, -5534.8, 98.72, 7200),
(12195056, 241911, 2825, '1,2,8,23,205', 4439.7, -5520.3, 98.71, 7200),
(12195057, 241872, 2825, '1,2,8,23,205', 4435.7, -5515.5, 98.34, 7200),
(12195058, 241876, 2825, '1,2,8,23,205', 4441.9, -5512.7, 99.37, 7200),
(12195061, 241874, 2825, '1,2,8,23,205', 4478.2, -5521.6, 99.03, 7200),
(12195064, 241874, 2825, '1,2,8,23,205', 4455.6, -5460.6, 95.66, 7200),
(12195071, 241872, 2825, '1,2,8,23,205', 4484.9, -5411.3, 89.87, 7200),
(12195072, 241872, 2825, '1,2,8,23,205', 4491.3, -5412.3, 89.29, 7200),
(12195075, 241876, 2825, '1,2,8,23,205', 4519.6, -5395.2, 82.41, 7200),
(12195080, 241874, 2825, '1,2,8,23,205', 4557.5, -5399.4, 83.09, 7200),
(12195081, 241874, 2825, '1,2,8,23,205', 4556.4, -5390.6, 83.05, 7200),
(12195082, 241872, 2825, '1,2,8,23,205', 4548.9, -5390.4, 82.58, 7200),
(12195083, 241872, 2825, '1,2,8,23,205', 4549.3, -5399.3, 82.22, 7200),
(12195085, 241876, 2825, '1,2,8,23,205', 4498.1, -5333.9, 81.06, 7200),
(12195086, 241869, 2825, '1,2,8,23,205', 4507.6, -5333.6, 79.97, 7200),
(12195091, 241872, 2825, '1,2,8,23,205', 4500.8, -5537.2, 99.89, 7200);

DELETE FROM `creature_formations` WHERE `memberGUID` IN (11000473, 11000485, 11000500, 11000510, 11000513, 11000514, 11000520, 11000533, 11000542, 11000543, 11000551, 11000553, 11000557, 11000558, 11000562, 11000564, 11000566, 11000567, 11000579, 11000580, 11000585, 11000592, 11000608, 11000611, 11000613, 11000618, 11000619, 11000620, 11000622, 11000625);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(11000473, 11000473, 0, 0, 3),
(11000473, 11000485, 0, 0, 3),
(11000500, 11000500, 0, 0, 3),
(11000510, 11000510, 0, 0, 3),
(11000510, 11000513, 0, 0, 3),
(11000542, 11000514, 0, 0, 3),
(11000500, 11000520, 0, 0, 3),
(11000542, 11000533, 0, 0, 3),
(11000542, 11000542, 0, 0, 3),
(11000542, 11000543, 0, 0, 3),
(11000551, 11000551, 0, 0, 3),
(11000566, 11000553, 0, 0, 3),
(11000551, 11000557, 0, 0, 3),
(11000566, 11000558, 0, 0, 3),
(11000592, 11000562, 0, 0, 3),
(11000592, 11000564, 0, 0, 3),
(11000566, 11000566, 0, 0, 3),
(11000551, 11000567, 0, 0, 3),
(11000579, 11000579, 0, 0, 3),
(11000579, 11000580, 0, 0, 3),
(11000579, 11000585, 0, 0, 3),
(11000592, 11000592, 0, 0, 3),
(11000619, 11000608, 0, 0, 3),
(11000619, 11000611, 0, 0, 3),
(11000619, 11000613, 0, 0, 3),
(11000619, 11000618, 0, 0, 3),
(11000619, 11000619, 0, 0, 3),
(11000625, 11000620, 0, 0, 3),
(11000625, 11000622, 0, 0, 3),
(11000625, 11000625, 0, 0, 3);
