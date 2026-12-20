-- Den of Nalorakk (map 2825): trash spawn points and pack links from pooled retail Mythic+ runs (+2..+25, 24 runs;
-- docs/evidence/i1903al/README.md, table 1).
-- Positions: the stretch between The Hoardmonger and Sentinel of Winter was drafted from Wowhead sightings (spread 7-19 yd).
-- A creature's retail spawn point is where it stands at its first damage taken (at most 1 s after its first combat event),
-- the same point (median spread <= 1.5 yd) in N runs; each is matched to the nearest spawn of the same creature id. z is the
-- navmesh height at the point. Moves of 2 yd or less are left alone (docs/evidence/i1903al/place-24.tsv).
UPDATE `creature` SET `position_x`=4278.30, `position_y`=-5612.80, `position_z`=73.28 WHERE `guid`=12195031 AND `id`=241808; -- Territorial Matriarch: 15.3 yd, first hit here in 19 runs (old z 73.2)
UPDATE `creature` SET `position_x`=4221.70, `position_y`=-5487.20, `position_z`=70.98 WHERE `guid`=12195009 AND `id`=241808; -- Territorial Matriarch: 12.0 yd, first hit here in 13 runs (old z 69)
UPDATE `creature` SET `position_x`=4313.00, `position_y`=-5601.80, `position_z`=73.20 WHERE `guid`=12195041 AND `id`=241808; -- Territorial Matriarch: 11.5 yd, first hit here in 11 runs (old z 73.2)
UPDATE `creature` SET `position_x`=4253.50, `position_y`=-5637.60, `position_z`=72.04 WHERE `guid`=12195022 AND `id`=241808; -- Territorial Matriarch: 5.1 yd, first hit here in 8 runs (old z 72.2)
UPDATE `creature` SET `position_x`=4315.50, `position_y`=-5601.00, `position_z`=73.20 WHERE `guid`=12195042 AND `id`=241809; -- Curious Yearling: 2.7 yd, first hit here in 17 runs (old z 73.2)
UPDATE `creature` SET `position_x`=4230.10, `position_y`=-5435.50, `position_z`=77.52 WHERE `guid`=12195014 AND `id`=241813; -- Thornclaw Gatherer: 12.0 yd, first hit here in 15 runs (old z 79.5)
UPDATE `creature` SET `position_x`=4259.00, `position_y`=-5457.60, `position_z`=74.11 WHERE `guid`=12195019 AND `id`=241814; -- Earthwhisper Tender: 2.4 yd, first hit here in 16 runs (old z 74.2)
UPDATE `creature` SET `position_x`=4311.40, `position_y`=-5638.10, `position_z`=73.20 WHERE `guid`=12195040 AND `id`=241816; -- Keen-Eyed Striker: 20.4 yd, first hit here in 7 runs (old z 73.2)
UPDATE `creature` SET `position_x`=4228.90, `position_y`=-5463.10, `position_z`=72.37 WHERE `guid`=12195017 AND `id`=241816; -- Keen-Eyed Striker: 9.8 yd, first hit here in 14 runs (old z 72.2)
UPDATE `creature` SET `position_x`=4507.60, `position_y`=-5333.60, `position_z`=79.97 WHERE `guid`=12195086 AND `id`=241869; -- Avatar of Determination: 4.0 yd, first hit here in 20 runs (old z 79.3)
UPDATE `creature` SET `position_x`=4549.30, `position_y`=-5399.30, `position_z`=82.22 WHERE `guid`=12195083 AND `id`=241872; -- Frigid Mauler: 40.3 yd, first hit here in 7 runs (old z 82.7)
UPDATE `creature` SET `position_x`=4491.30, `position_y`=-5412.30, `position_z`=89.29 WHERE `guid`=12195072 AND `id`=241872; -- Frigid Mauler: 19.1 yd, first hit here in 16 runs (old z 94.5)
UPDATE `creature` SET `position_x`=4484.90, `position_y`=-5411.30, `position_z`=89.87 WHERE `guid`=12195071 AND `id`=241872; -- Frigid Mauler: 16.2 yd, first hit here in 19 runs (old z 86.8)
UPDATE `creature` SET `position_x`=4548.90, `position_y`=-5390.40, `position_z`=82.58 WHERE `guid`=12195082 AND `id`=241872; -- Frigid Mauler: 11.0 yd, first hit here in 12 runs (old z 82.6)
UPDATE `creature` SET `position_x`=4413.40, `position_y`=-5534.80, `position_z`=98.72 WHERE `guid`=12195052 AND `id`=241872; -- Frigid Mauler: 6.3 yd, first hit here in 21 runs (old z 99.5)
UPDATE `creature` SET `position_x`=4435.70, `position_y`=-5515.50, `position_z`=98.34 WHERE `guid`=12195057 AND `id`=241872; -- Frigid Mauler: 4.8 yd, first hit here in 21 runs (old z 98.2)
UPDATE `creature` SET `position_x`=4500.80, `position_y`=-5537.20, `position_z`=99.89 WHERE `guid`=12195091 AND `id`=241872; -- Frigid Mauler: 4.1 yd, first hit here in 10 runs (old z 99.8)
UPDATE `creature` SET `position_x`=4557.50, `position_y`=-5399.40, `position_z`=83.09 WHERE `guid`=12195080 AND `id`=241874; -- Frostfang: 20.5 yd, first hit here in 16 runs (old z 83.3)
UPDATE `creature` SET `position_x`=4455.60, `position_y`=-5460.60, `position_z`=95.66 WHERE `guid`=12195064 AND `id`=241874; -- Frostfang: 17.5 yd, first hit here in 22 runs (old z 95.6)
UPDATE `creature` SET `position_x`=4478.20, `position_y`=-5521.60, `position_z`=99.03 WHERE `guid`=12195061 AND `id`=241874; -- Frostfang: 12.4 yd, first hit here in 14 runs (old z 99.3)
UPDATE `creature` SET `position_x`=4556.40, `position_y`=-5390.60, `position_z`=83.05 WHERE `guid`=12195081 AND `id`=241874; -- Frostfang: 9.8 yd, first hit here in 16 runs (old z 82.5)
UPDATE `creature` SET `position_x`=4519.60, `position_y`=-5395.20, `position_z`=82.41 WHERE `guid`=12195075 AND `id`=241876; -- Glacial Revenant: 26.4 yd, first hit here in 6 runs (old z 84.9)
UPDATE `creature` SET `position_x`=4441.90, `position_y`=-5512.70, `position_z`=99.37 WHERE `guid`=12195058 AND `id`=241876; -- Glacial Revenant: 9.6 yd, first hit here in 8 runs (old z 98.3)
UPDATE `creature` SET `position_x`=4498.10, `position_y`=-5333.90, `position_z`=81.06 WHERE `guid`=12195085 AND `id`=241876; -- Glacial Revenant: 7.4 yd, first hit here in 17 runs (old z 79.6)
UPDATE `creature` SET `position_x`=4439.70, `position_y`=-5520.30, `position_z`=98.71 WHERE `guid`=12195056 AND `id`=241911; -- Terra Rumbler: 19.1 yd, first hit here in 11 runs (old z 98.7)
UPDATE `creature` SET `position_x`=4308.10, `position_y`=-5635.90, `position_z`=73.21 WHERE `guid`=12195039 AND `id`=241911; -- Terra Rumbler: 16.9 yd, first hit here in 9 runs (old z 73.2)

-- Pack links: creatures engaged within 2.5 s of each other in at least 80% of the runs that engaged both (4 runs or more),
-- spawned within 13 yd of each other, become one formation that aggroes together (groupAI 3, no formation movement).
-- The Foraging spawns had none (docs/evidence/i1903al/packs-24.tsv).
DELETE FROM `creature_formations` WHERE `leaderGUID` IN (11000473,11000500,11000510,11000542,11000551,11000566,11000592,11000579,11000619,11000625)
    OR `memberGUID` IN (11000473,11000485,11000500,11000520,11000510,11000513,11000514,11000533,11000542,11000543,11000551,11000557,11000567,
                        11000553,11000558,11000566,11000562,11000564,11000592,11000579,11000580,11000585,11000608,11000611,11000613,11000618,11000619,
                        11000620,11000622,11000625);
INSERT INTO `creature_formations` (`leaderGUID`,`memberGUID`,`dist`,`angle`,`groupAI`,`point_1`,`point_2`) VALUES
(11000473,11000473,0,0,3,0,0),(11000473,11000485,0,0,3,0,0),                                                         -- 2 Thornclaw Gatherer (4343,-5017)
(11000500,11000500,0,0,3,0,0),(11000500,11000520,0,0,3,0,0),                                                         -- Keen-Eyed Striker + Thornclaw Gatherer (4316,-5066)
(11000510,11000510,0,0,3,0,0),(11000510,11000513,0,0,3,0,0),                                                         -- 2 Thornclaw Gatherer (4268,-5003)
(11000542,11000542,0,0,3,0,0),(11000542,11000543,0,0,3,0,0),(11000542,11000514,0,0,3,0,0),(11000542,11000533,0,0,3,0,0), -- Territorial Matriarch + Curious Yearling + 2 Keen-Eyed Striker (4315,-5118)
(11000551,11000551,0,0,3,0,0),(11000551,11000557,0,0,3,0,0),(11000551,11000567,0,0,3,0,0),                            -- Territorial Matriarch + 2 Curious Yearling (4265,-5151)
(11000566,11000566,0,0,3,0,0),(11000566,11000553,0,0,3,0,0),(11000566,11000558,0,0,3,0,0),                            -- Earthwhisper Tender + 2 Thornclaw Gatherer (4348,-5166)
(11000592,11000592,0,0,3,0,0),(11000592,11000562,0,0,3,0,0),(11000592,11000564,0,0,3,0,0),                            -- Earthwhisper Tender + 2 Thornclaw Gatherer (4309,-5173)
(11000579,11000579,0,0,3,0,0),(11000579,11000580,0,0,3,0,0),(11000579,11000585,0,0,3,0,0),                            -- 3 Keen-Eyed Striker (4217,-5144)
(11000619,11000619,0,0,3,0,0),(11000619,11000608,0,0,3,0,0),(11000619,11000611,0,0,3,0,0),(11000619,11000613,0,0,3,0,0),(11000619,11000618,0,0,3,0,0), -- Territorial Matriarch + 4 Curious Yearling (4163,-5156)
(11000625,11000625,0,0,3,0,0),(11000625,11000620,0,0,3,0,0),(11000625,11000622,0,0,3,0,0);                            -- Spirit of Hunger + Earthwhisper Tender + Thornclaw Gatherer (4124,-5124)
