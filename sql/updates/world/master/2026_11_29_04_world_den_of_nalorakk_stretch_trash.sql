-- Den of Nalorakk (map 2825): trash between The Hoardmonger 241812 and Sentinel of Winter 244100 (item 1274).
-- Rows adopted as drafted (build/dungeon-recon/den-of-nalorakk-stretch/creature.sql); navmesh check: all 93 rows within 0.01 yd of the mesh and reachable from the nearest guide walk point.
-- The stretch templates were unfinished (faction 35, ContentTuningID 0, no StaticFlags1): give them the spawned Den trash's faction 16, tuning 3906 and StaticFlags1 268435456.
-- Snow Orb Stalker 251189 (invisible stalker models 169/11686, casts Create Bonfire 1253083 for players) keeps its faction 35.
SET @CGUID := 12195000;

UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN (241869,241872,241874,241876,241911,250478);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906, `StaticFlags1`=268435456 WHERE `Entry` IN (241869,241872,241874,241876,241911,250478,251189) AND `DifficultyID`=0;

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+92;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+0,241814,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4206.52,-5476.71,73.07,0,7200,0,0,0,0), -- Earthwhisper Tender g26: addon-local
(@CGUID+1,241814,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4207.25,-5483.97,72.09,0,7200,0,0,0,0), -- Earthwhisper Tender g26: addon-local
(@CGUID+2,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4228.50,-5489.00,69.99,0,7200,0,0,0,0), -- Thornclaw Gatherer g26: wowhead, 9 sighting(s), spread 10.2 yd
(@CGUID+3,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4240.14,-5467.00,72.33,0,7200,0,0,0,0), -- Territorial Matriarch g27: wowhead, 4 sighting(s), spread 7.7 yd
(@CGUID+4,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4228.33,-5464.75,71.88,0,7200,0,0,0,0), -- Curious Yearling g27: wowhead, 2 sighting(s), spread 1.9 yd
(@CGUID+5,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4208.08,-5470.38,73.94,0,7200,0,0,0,0), -- Curious Yearling g27: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+6,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4227.58,-5472.62,71.39,0,7200,0,0,0,0), -- Curious Yearling g27: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+7,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4234.71,-5468.69,71.41,0,7200,0,0,0,0), -- Curious Yearling g27: wowhead, 2 sighting(s), spread 1.7 yd
(@CGUID+8,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4246.63,-5481.18,69.14,0,7200,0,0,0,0), -- Territorial Matriarch g28: wowhead, 10 sighting(s), spread 7.8 yd
(@CGUID+9,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4231.83,-5493.81,68.97,0,7200,0,0,0,0), -- Territorial Matriarch g28: wowhead, 6 sighting(s), spread 7.7 yd
(@CGUID+10,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4234.87,-5488.86,68.57,0,7200,0,0,0,0), -- Curious Yearling g28: wowhead, 7 sighting(s), spread 4.5 yd
(@CGUID+11,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4236.83,-5513.88,65.21,0,7200,0,0,0,0), -- Curious Yearling g28: wowhead, 3 sighting(s), spread 3.9 yd
(@CGUID+12,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4246.21,-5482.19,68.85,0,7200,0,0,0,0), -- Curious Yearling g28: wowhead, 6 sighting(s), spread 6.1 yd
(@CGUID+13,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4221.79,-5483.55,71.39,0,7200,0,0,0,0), -- Curious Yearling g28: wowhead, 7 sighting(s), spread 7.0 yd
(@CGUID+14,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4232.46,-5423.69,79.50,0,7200,0,0,0,0), -- Thornclaw Gatherer g29: wowhead, 2 sighting(s), spread 1.7 yd
(@CGUID+15,241814,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4234.33,-5458.00,73.97,0,7200,0,0,0,0), -- Earthwhisper Tender g30: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+16,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4243.97,-5469.58,71.99,0,7200,0,0,0,0), -- Thornclaw Gatherer g30: wowhead, 34 sighting(s), spread 17.5 yd
(@CGUID+17,241816,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4238.02,-5466.70,72.22,0,7200,0,0,0,0), -- Keen-Eyed Striker g30: wowhead, 48 sighting(s), spread 19.2 yd
(@CGUID+18,241816,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4232.08,-5636.88,71.59,0,7200,0,0,0,0), -- Keen-Eyed Striker g31: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+19,241814,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4260.96,-5456.31,74.23,0,7200,0,0,0,0), -- Earthwhisper Tender g32: wowhead, 2 sighting(s), spread 2.0 yd
(@CGUID+20,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4263.17,-5455.24,74.19,0,7200,0,0,0,0), -- Thornclaw Gatherer g32: wowhead, 11 sighting(s), spread 11.8 yd
(@CGUID+21,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4262.53,-5487.93,69.22,0,7200,0,0,0,0), -- Thornclaw Gatherer g32: wowhead, 5 sighting(s), spread 4.9 yd
(@CGUID+22,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4254.43,-5632.60,72.16,0,7200,0,0,0,0), -- Territorial Matriarch g33: wowhead, 5 sighting(s), spread 6.0 yd
(@CGUID+23,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4253.08,-5629.00,72.34,0,7200,0,0,0,0), -- Curious Yearling g33: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+24,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4247.08,-5629.00,71.95,0,7200,0,0,0,0), -- Curious Yearling g33: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+25,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4261.00,-5675.36,72.77,0,7200,0,0,0,0), -- Terra Rumbler g34: addon-local
(@CGUID+26,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4260.54,-5667.86,72.61,0,7200,0,0,0,0), -- Terra Rumbler g34: addon-local
(@CGUID+27,241814,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4246.33,-5488.38,68.81,0,7200,0,0,0,0), -- Earthwhisper Tender g35: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+28,241816,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4249.79,-5493.28,68.73,0,7200,0,0,0,0), -- Keen-Eyed Striker g35: wowhead, 28 sighting(s), spread 17.1 yd
(@CGUID+29,241816,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4279.38,-5681.28,71.96,0,7200,0,0,0,0), -- Keen-Eyed Striker g36: addon-local
(@CGUID+30,241816,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4273.32,-5684.83,72.98,0,7200,0,0,0,0), -- Keen-Eyed Striker g36: addon-local
(@CGUID+31,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4292.46,-5618.59,73.24,0,7200,0,0,0,0), -- Territorial Matriarch g37: wowhead, 8 sighting(s), spread 11.2 yd
(@CGUID+32,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4280.83,-5607.62,73.50,0,7200,0,0,0,0), -- Frostfang g37: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+33,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4283.83,-5611.00,73.24,0,7200,0,0,0,0), -- Frostfang g37: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+34,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4283.58,-5612.38,73.25,0,7200,0,0,0,0), -- Curious Yearling g37: wowhead, 9 sighting(s), spread 6.8 yd
(@CGUID+35,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4298.98,-5633.05,73.33,0,7200,0,0,0,0), -- Curious Yearling g37: wowhead, 5 sighting(s), spread 6.8 yd
(@CGUID+36,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4296.56,-5667.38,72.58,0,7200,0,0,0,0), -- Territorial Matriarch g38: addon-local
(@CGUID+37,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4296.03,-5672.79,72.61,0,7200,0,0,0,0), -- Curious Yearling g38: addon-local
(@CGUID+38,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4300.63,-5670.59,72.87,0,7200,0,0,0,0), -- Curious Yearling g38: addon-local
(@CGUID+39,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4309.52,-5619.09,73.20,0,7200,0,0,0,0), -- Terra Rumbler g39: wowhead, 16 sighting(s), spread 18.2 yd
(@CGUID+40,241816,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4314.88,-5618.02,73.20,0,7200,0,0,0,0), -- Keen-Eyed Striker g39: wowhead, 38 sighting(s), spread 19.7 yd
(@CGUID+41,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4323.29,-5606.93,73.20,0,7200,0,0,0,0), -- Territorial Matriarch g40: wowhead, 21 sighting(s), spread 13.6 yd
(@CGUID+42,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4313.23,-5602.45,73.20,0,7200,0,0,0,0), -- Curious Yearling g40: wowhead, 15 sighting(s), spread 9.6 yd
(@CGUID+43,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4339.56,-5604.02,74.78,0,7200,0,0,0,0), -- Curious Yearling g40: wowhead, 10 sighting(s), spread 14.5 yd
(@CGUID+44,241808,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4342.08,-5671.52,73.69,0,7200,0,0,0,0), -- Territorial Matriarch g41: addon-local
(@CGUID+45,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4345.19,-5677.10,74.09,0,7200,0,0,0,0), -- Curious Yearling g41: addon-local
(@CGUID+46,241809,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4349.37,-5673.43,74.13,0,7200,0,0,0,0), -- Curious Yearling g41: addon-local
(@CGUID+47,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4336.33,-5635.75,73.48,0,7200,0,0,0,0), -- Frostfang g42: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+48,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4342.85,-5621.41,74.43,0,7200,0,0,0,0), -- Frostfang g42: addon-local
(@CGUID+49,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4344.62,-5635.14,74.32,0,7200,0,0,0,0), -- Frostfang g42: addon-local
(@CGUID+50,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4386.58,-5589.62,84.30,0,7200,0,0,0,0), -- Frostfang g43: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+51,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4386.58,-5593.00,84.13,0,7200,0,0,0,0), -- Frostfang g43: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+52,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4408.18,-5531.24,99.51,0,7200,0,0,0,0), -- Frigid Mauler g44: wowhead, 10 sighting(s), spread 8.6 yd
(@CGUID+53,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4422.08,-5577.62,93.07,0,7200,0,0,0,0), -- Terra Rumbler g45: wowhead, 3 sighting(s), spread 3.1 yd
(@CGUID+54,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4443.58,-5566.00,97.96,0,7200,0,0,0,0), -- Terra Rumbler g45: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+55,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4431.58,-5573.88,95.38,0,7200,0,0,0,0), -- Terra Rumbler g45: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+56,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4421.62,-5514.25,98.71,0,7200,0,0,0,0), -- Terra Rumbler g46: wowhead, 21 sighting(s), spread 19.0 yd
(@CGUID+57,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4432.71,-5511.66,98.23,0,7200,0,0,0,0), -- Frigid Mauler g46: wowhead, 20 sighting(s), spread 17.3 yd
(@CGUID+58,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4432.62,-5515.13,98.33,0,7200,0,0,0,0), -- Glacial Revenant g46: wowhead, 23 sighting(s), spread 21.4 yd
(@CGUID+59,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4475.83,-5519.88,98.95,0,7200,0,0,0,0), -- Frostfang g47: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+60,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4481.08,-5523.25,99.03,0,7200,0,0,0,0), -- Frostfang g47: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+61,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4469.65,-5530.54,99.27,0,7200,0,0,0,0), -- Frostfang g47: addon-local
(@CGUID+62,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4453.33,-5456.88,96.25,0,7200,0,0,0,0), -- Frostfang g48: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+63,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4460.08,-5458.00,96.50,0,7200,0,0,0,0), -- Frostfang g48: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+64,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4441.16,-5470.54,95.58,0,7200,0,0,0,0), -- Frostfang g48: addon-local
(@CGUID+65,241869,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4449.61,-5498.12,98.85,0,7200,0,0,0,0), -- Avatar of Determination g49: wowhead, 27 sighting(s), spread 32.2 yd
(@CGUID+66,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4490.08,-5474.31,98.19,0,7200,0,0,0,0), -- Terra Rumbler g50: wowhead, 2 sighting(s), spread 33.5 yd
(@CGUID+67,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4468.33,-5489.50,96.91,0,7200,0,0,0,0), -- Glacial Revenant g50: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+68,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4502.05,-5487.26,99.62,0,7200,0,0,0,0), -- Glacial Revenant g50: addon-local
(@CGUID+69,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4461.15,-5456.31,96.88,0,7200,0,0,0,0), -- Glacial Revenant g51: wowhead, 14 sighting(s), spread 8.0 yd
(@CGUID+70,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4475.83,-5414.12,90.69,0,7200,0,0,0,0), -- Glacial Revenant g51: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+71,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4483.48,-5395.18,86.75,0,7200,0,0,0,0), -- Frigid Mauler g52: wowhead, 25 sighting(s), spread 14.0 yd
(@CGUID+72,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4479.79,-5427.46,94.49,0,7200,0,0,0,0), -- Frigid Mauler g52: wowhead, 7 sighting(s), spread 14.5 yd
(@CGUID+73,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4514.25,-5441.73,98.07,0,7200,0,0,0,0), -- Terra Rumbler g53: addon-local
(@CGUID+74,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4508.98,-5389.38,83.86,0,7200,0,0,0,0), -- Terra Rumbler g54: wowhead, 15 sighting(s), spread 32.3 yd
(@CGUID+75,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4496.08,-5383.19,84.91,0,7200,0,0,0,0), -- Glacial Revenant g54: wowhead, 18 sighting(s), spread 28.7 yd
(@CGUID+76,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4543.20,-5430.83,94.00,0,7200,0,0,0,0), -- Glacial Revenant g55: addon-local
(@CGUID+77,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4486.33,-5368.00,84.16,0,7200,0,0,0,0), -- Frostfang g56: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+78,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4484.08,-5371.38,84.48,0,7200,0,0,0,0), -- Frostfang g56: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+79,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4556.08,-5393.88,83.08,0,7200,0,0,0,0), -- Frostfang g57: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+80,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4552.68,-5379.45,83.26,0,7200,0,0,0,0), -- Frostfang g57: addon-local
(@CGUID+81,241874,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4546.89,-5388.14,82.53,0,7200,0,0,0,0), -- Frostfang g57: addon-local
(@CGUID+82,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4543.33,-5380.94,82.59,0,7200,0,0,0,0), -- Frigid Mauler g57: wowhead, 18 sighting(s), spread 10.3 yd
(@CGUID+83,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4517.78,-5374.19,82.72,0,7200,0,0,0,0), -- Frigid Mauler g57: wowhead, 14 sighting(s), spread 13.2 yd
(@CGUID+84,241911,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4512.84,-5334.60,79.12,0,7200,0,0,0,0), -- Terra Rumbler g59: wowhead, 32 sighting(s), spread 29.2 yd
(@CGUID+85,241876,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4503.09,-5328.49,79.60,0,7200,0,0,0,0), -- Glacial Revenant g59: wowhead, 17 sighting(s), spread 21.2 yd
(@CGUID+86,241869,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4508.44,-5329.66,79.28,0,7200,0,0,0,0), -- Avatar of Determination g59: wowhead, 37 sighting(s), spread 25.3 yd
(@CGUID+87,250478,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4519.33,-5300.50,72.94,0,7200,0,0,0,0), -- The Winter Squall g60: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+88,251189,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4611.58,-5188.00,52.47,0,7200,0,0,0,0), -- Snow Orb Stalker g61: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+89,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4258.33,-5435.50,77.56,0,7200,0,0,0,0), -- Thornclaw Gatherer g76: wowhead, 4 sighting(s), spread 3.8 yd
(@CGUID+90,241813,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4244.83,-5431.00,78.19,0,7200,0,0,0,0), -- Thornclaw Gatherer g76: wowhead, 1 sighting(s), spread 0.0 yd
(@CGUID+91,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4497.29,-5535.02,99.76,0,7200,0,0,0,0), -- Frigid Mauler g77: wowhead, 13 sighting(s), spread 4.1 yd
(@CGUID+92,241872,2825,0,0,'1,2,8,23,205',0,0,0,-1,0,0,4506.21,-5540.69,100.36,0,7200,0,0,0,0); -- Frigid Mauler g77: wowhead, 2 sighting(s), spread 3.8 yd

DELETE FROM `creature_formations` WHERE `leaderGUID` BETWEEN @CGUID+0 AND @CGUID+92;
INSERT INTO `creature_formations` (`leaderGUID`,`memberGUID`,`dist`,`angle`,`groupAI`,`point_1`,`point_2`) VALUES
(@CGUID+0,@CGUID+0,0,0,3,0,0),
(@CGUID+0,@CGUID+1,0,0,3,0,0),
(@CGUID+0,@CGUID+2,0,0,3,0,0),
(@CGUID+3,@CGUID+3,0,0,3,0,0),
(@CGUID+3,@CGUID+4,0,0,3,0,0),
(@CGUID+3,@CGUID+5,0,0,3,0,0),
(@CGUID+3,@CGUID+6,0,0,3,0,0),
(@CGUID+3,@CGUID+7,0,0,3,0,0),
(@CGUID+8,@CGUID+8,0,0,3,0,0),
(@CGUID+8,@CGUID+9,0,0,3,0,0),
(@CGUID+8,@CGUID+10,0,0,3,0,0),
(@CGUID+8,@CGUID+11,0,0,3,0,0),
(@CGUID+8,@CGUID+12,0,0,3,0,0),
(@CGUID+8,@CGUID+13,0,0,3,0,0),
(@CGUID+15,@CGUID+15,0,0,3,0,0),
(@CGUID+15,@CGUID+16,0,0,3,0,0),
(@CGUID+15,@CGUID+17,0,0,3,0,0),
(@CGUID+19,@CGUID+19,0,0,3,0,0),
(@CGUID+19,@CGUID+20,0,0,3,0,0),
(@CGUID+19,@CGUID+21,0,0,3,0,0),
(@CGUID+22,@CGUID+22,0,0,3,0,0),
(@CGUID+22,@CGUID+23,0,0,3,0,0),
(@CGUID+22,@CGUID+24,0,0,3,0,0),
(@CGUID+25,@CGUID+25,0,0,3,0,0),
(@CGUID+25,@CGUID+26,0,0,3,0,0),
(@CGUID+27,@CGUID+27,0,0,3,0,0),
(@CGUID+27,@CGUID+28,0,0,3,0,0),
(@CGUID+29,@CGUID+29,0,0,3,0,0),
(@CGUID+29,@CGUID+30,0,0,3,0,0),
(@CGUID+31,@CGUID+31,0,0,3,0,0),
(@CGUID+31,@CGUID+32,0,0,3,0,0),
(@CGUID+31,@CGUID+33,0,0,3,0,0),
(@CGUID+31,@CGUID+34,0,0,3,0,0),
(@CGUID+31,@CGUID+35,0,0,3,0,0),
(@CGUID+36,@CGUID+36,0,0,3,0,0),
(@CGUID+36,@CGUID+37,0,0,3,0,0),
(@CGUID+36,@CGUID+38,0,0,3,0,0),
(@CGUID+39,@CGUID+39,0,0,3,0,0),
(@CGUID+39,@CGUID+40,0,0,3,0,0),
(@CGUID+41,@CGUID+41,0,0,3,0,0),
(@CGUID+41,@CGUID+42,0,0,3,0,0),
(@CGUID+41,@CGUID+43,0,0,3,0,0),
(@CGUID+44,@CGUID+44,0,0,3,0,0),
(@CGUID+44,@CGUID+45,0,0,3,0,0),
(@CGUID+44,@CGUID+46,0,0,3,0,0),
(@CGUID+47,@CGUID+47,0,0,3,0,0),
(@CGUID+47,@CGUID+48,0,0,3,0,0),
(@CGUID+47,@CGUID+49,0,0,3,0,0),
(@CGUID+50,@CGUID+50,0,0,3,0,0),
(@CGUID+50,@CGUID+51,0,0,3,0,0),
(@CGUID+53,@CGUID+53,0,0,3,0,0),
(@CGUID+53,@CGUID+54,0,0,3,0,0),
(@CGUID+53,@CGUID+55,0,0,3,0,0),
(@CGUID+56,@CGUID+56,0,0,3,0,0),
(@CGUID+56,@CGUID+57,0,0,3,0,0),
(@CGUID+56,@CGUID+58,0,0,3,0,0),
(@CGUID+59,@CGUID+59,0,0,3,0,0),
(@CGUID+59,@CGUID+60,0,0,3,0,0),
(@CGUID+59,@CGUID+61,0,0,3,0,0),
(@CGUID+62,@CGUID+62,0,0,3,0,0),
(@CGUID+62,@CGUID+63,0,0,3,0,0),
(@CGUID+62,@CGUID+64,0,0,3,0,0),
(@CGUID+66,@CGUID+66,0,0,3,0,0),
(@CGUID+66,@CGUID+67,0,0,3,0,0),
(@CGUID+66,@CGUID+68,0,0,3,0,0),
(@CGUID+69,@CGUID+69,0,0,3,0,0),
(@CGUID+69,@CGUID+70,0,0,3,0,0),
(@CGUID+71,@CGUID+71,0,0,3,0,0),
(@CGUID+71,@CGUID+72,0,0,3,0,0),
(@CGUID+74,@CGUID+74,0,0,3,0,0),
(@CGUID+74,@CGUID+75,0,0,3,0,0),
(@CGUID+77,@CGUID+77,0,0,3,0,0),
(@CGUID+77,@CGUID+78,0,0,3,0,0),
(@CGUID+79,@CGUID+79,0,0,3,0,0),
(@CGUID+79,@CGUID+80,0,0,3,0,0),
(@CGUID+79,@CGUID+81,0,0,3,0,0),
(@CGUID+79,@CGUID+82,0,0,3,0,0),
(@CGUID+79,@CGUID+83,0,0,3,0,0),
(@CGUID+84,@CGUID+84,0,0,3,0,0),
(@CGUID+84,@CGUID+85,0,0,3,0,0),
(@CGUID+84,@CGUID+86,0,0,3,0,0),
(@CGUID+89,@CGUID+89,0,0,3,0,0),
(@CGUID+89,@CGUID+90,0,0,3,0,0),
(@CGUID+91,@CGUID+91,0,0,3,0,0),
(@CGUID+91,@CGUID+92,0,0,3,0,0);
