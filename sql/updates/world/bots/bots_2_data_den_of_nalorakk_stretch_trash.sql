-- Den of Nalorakk (map 2825): trash between The Hoardmonger 241812 and Sentinel of Winter 244100.
-- Rows adopted as drafted (build/dungeon-recon/den-of-nalorakk-stretch/creature.sql); navmesh check: all 93 rows within 0.01 yd of the mesh and reachable from the nearest guide walk point.
-- The stretch templates were unfinished (faction 35, ContentTuningID 0, no StaticFlags1): give them the spawned Den trash's faction 16, tuning 3906 and StaticFlags1 268435456.
-- Snow Orb Stalker 251189 (invisible stalker models 169/11686, casts Create Bonfire 1253083 for players) keeps its faction 35.
-- Earthwhisper Tender g26: addon-local
-- Thornclaw Gatherer g26: wowhead, 9 sighting(s), spread 10.2 yd
-- Territorial Matriarch g27: wowhead, 4 sighting(s), spread 7.7 yd
-- Curious Yearling g27: wowhead, 2 sighting(s), spread 1.9 yd
-- Curious Yearling g27: wowhead, 1 sighting(s), spread 0.0 yd
-- Curious Yearling g27: wowhead, 2 sighting(s), spread 1.7 yd
-- Territorial Matriarch g28: wowhead, 10 sighting(s), spread 7.8 yd
-- Territorial Matriarch g28: wowhead, 6 sighting(s), spread 7.7 yd
-- Curious Yearling g28: wowhead, 7 sighting(s), spread 4.5 yd
-- Curious Yearling g28: wowhead, 3 sighting(s), spread 3.9 yd
-- Curious Yearling g28: wowhead, 6 sighting(s), spread 6.1 yd
-- Curious Yearling g28: wowhead, 7 sighting(s), spread 7.0 yd
-- Thornclaw Gatherer g29: wowhead, 2 sighting(s), spread 1.7 yd
-- Earthwhisper Tender g30: wowhead, 1 sighting(s), spread 0.0 yd
-- Thornclaw Gatherer g30: wowhead, 34 sighting(s), spread 17.5 yd
-- Keen-Eyed Striker g30: wowhead, 48 sighting(s), spread 19.2 yd
-- Keen-Eyed Striker g31: wowhead, 1 sighting(s), spread 0.0 yd
-- Earthwhisper Tender g32: wowhead, 2 sighting(s), spread 2.0 yd
-- Thornclaw Gatherer g32: wowhead, 11 sighting(s), spread 11.8 yd
-- Thornclaw Gatherer g32: wowhead, 5 sighting(s), spread 4.9 yd
-- Territorial Matriarch g33: wowhead, 5 sighting(s), spread 6.0 yd
-- Curious Yearling g33: wowhead, 1 sighting(s), spread 0.0 yd
-- Terra Rumbler g34: addon-local
-- Earthwhisper Tender g35: wowhead, 1 sighting(s), spread 0.0 yd
-- Keen-Eyed Striker g35: wowhead, 28 sighting(s), spread 17.1 yd
-- Keen-Eyed Striker g36: addon-local
-- Territorial Matriarch g37: wowhead, 8 sighting(s), spread 11.2 yd
-- Frostfang g37: wowhead, 1 sighting(s), spread 0.0 yd
-- Curious Yearling g37: wowhead, 9 sighting(s), spread 6.8 yd
-- Curious Yearling g37: wowhead, 5 sighting(s), spread 6.8 yd
-- Territorial Matriarch g38: addon-local
-- Curious Yearling g38: addon-local
-- Terra Rumbler g39: wowhead, 16 sighting(s), spread 18.2 yd
-- Keen-Eyed Striker g39: wowhead, 38 sighting(s), spread 19.7 yd
-- Territorial Matriarch g40: wowhead, 21 sighting(s), spread 13.6 yd
-- Curious Yearling g40: wowhead, 15 sighting(s), spread 9.6 yd
-- Curious Yearling g40: wowhead, 10 sighting(s), spread 14.5 yd
-- Territorial Matriarch g41: addon-local
-- Curious Yearling g41: addon-local
-- Frostfang g42: wowhead, 1 sighting(s), spread 0.0 yd
-- Frostfang g42: addon-local
-- Frostfang g43: wowhead, 1 sighting(s), spread 0.0 yd
-- Frigid Mauler g44: wowhead, 10 sighting(s), spread 8.6 yd
-- Terra Rumbler g45: wowhead, 3 sighting(s), spread 3.1 yd
-- Terra Rumbler g45: wowhead, 1 sighting(s), spread 0.0 yd
-- Terra Rumbler g46: wowhead, 21 sighting(s), spread 19.0 yd
-- Frigid Mauler g46: wowhead, 20 sighting(s), spread 17.3 yd
-- Glacial Revenant g46: wowhead, 23 sighting(s), spread 21.4 yd
-- Frostfang g47: wowhead, 1 sighting(s), spread 0.0 yd
-- Frostfang g47: addon-local
-- Frostfang g48: wowhead, 1 sighting(s), spread 0.0 yd
-- Frostfang g48: addon-local
-- Avatar of Determination g49: wowhead, 27 sighting(s), spread 32.2 yd
-- Terra Rumbler g50: wowhead, 2 sighting(s), spread 33.5 yd
-- Glacial Revenant g50: wowhead, 1 sighting(s), spread 0.0 yd
-- Glacial Revenant g50: addon-local
-- Glacial Revenant g51: wowhead, 14 sighting(s), spread 8.0 yd
-- Glacial Revenant g51: wowhead, 1 sighting(s), spread 0.0 yd
-- Frigid Mauler g52: wowhead, 25 sighting(s), spread 14.0 yd
-- Frigid Mauler g52: wowhead, 7 sighting(s), spread 14.5 yd
-- Terra Rumbler g53: addon-local
-- Terra Rumbler g54: wowhead, 15 sighting(s), spread 32.3 yd
-- Glacial Revenant g54: wowhead, 18 sighting(s), spread 28.7 yd

DELETE FROM `creature` WHERE `guid` IN (12195015, 12195018, 12195024, 12195025, 12195026, 12195027, 12195029, 12195030, 12195032, 12195033, 12195036, 12195037, 12195038, 12195044, 12195045, 12195046, 12195050, 12195051, 12195053, 12195054, 12195055, 12195059, 12195060, 12195062, 12195063, 12195068, 12195073, 12195076, 12195077, 12195078, 12195079, 12195087, 12195088);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `spawntimesecs`) VALUES
(12195015, 241814, 2825, '1,2,8,23,205', 4234.33, -5458, 73.97, 7200),
(12195018, 241816, 2825, '1,2,8,23,205', 4232.08, -5636.88, 71.59, 7200),
(12195024, 241809, 2825, '1,2,8,23,205', 4247.08, -5629, 71.95, 7200),
(12195025, 241911, 2825, '1,2,8,23,205', 4261, -5675.36, 72.77, 7200),
(12195026, 241911, 2825, '1,2,8,23,205', 4260.54, -5667.86, 72.61, 7200),
(12195027, 241814, 2825, '1,2,8,23,205', 4246.33, -5488.38, 68.81, 7200),
(12195029, 241816, 2825, '1,2,8,23,205', 4279.38, -5681.28, 71.96, 7200),
(12195030, 241816, 2825, '1,2,8,23,205', 4273.32, -5684.83, 72.98, 7200),
(12195032, 241874, 2825, '1,2,8,23,205', 4280.83, -5607.62, 73.5, 7200),
(12195033, 241874, 2825, '1,2,8,23,205', 4283.83, -5611, 73.24, 7200),
(12195036, 241808, 2825, '1,2,8,23,205', 4296.56, -5667.38, 72.58, 7200),
(12195037, 241809, 2825, '1,2,8,23,205', 4296.03, -5672.79, 72.61, 7200),
(12195038, 241809, 2825, '1,2,8,23,205', 4300.63, -5670.59, 72.87, 7200),
(12195044, 241808, 2825, '1,2,8,23,205', 4342.08, -5671.52, 73.69, 7200),
(12195045, 241809, 2825, '1,2,8,23,205', 4345.19, -5677.1, 74.09, 7200),
(12195046, 241809, 2825, '1,2,8,23,205', 4349.37, -5673.43, 74.13, 7200),
(12195050, 241874, 2825, '1,2,8,23,205', 4386.58, -5589.62, 84.3, 7200),
(12195051, 241874, 2825, '1,2,8,23,205', 4386.58, -5593, 84.13, 7200),
(12195053, 241911, 2825, '1,2,8,23,205', 4422.08, -5577.62, 93.07, 7200),
(12195054, 241911, 2825, '1,2,8,23,205', 4443.58, -5566, 97.96, 7200),
(12195055, 241911, 2825, '1,2,8,23,205', 4431.58, -5573.88, 95.38, 7200),
(12195059, 241874, 2825, '1,2,8,23,205', 4475.83, -5519.88, 98.95, 7200),
(12195060, 241874, 2825, '1,2,8,23,205', 4481.08, -5523.25, 99.03, 7200),
(12195062, 241874, 2825, '1,2,8,23,205', 4453.33, -5456.88, 96.25, 7200),
(12195063, 241874, 2825, '1,2,8,23,205', 4460.08, -5458, 96.5, 7200),
(12195068, 241876, 2825, '1,2,8,23,205', 4502.05, -5487.26, 99.62, 7200),
(12195073, 241911, 2825, '1,2,8,23,205', 4514.25, -5441.73, 98.07, 7200),
(12195076, 241876, 2825, '1,2,8,23,205', 4543.2, -5430.83, 94, 7200),
(12195077, 241874, 2825, '1,2,8,23,205', 4486.33, -5368, 84.16, 7200),
(12195078, 241874, 2825, '1,2,8,23,205', 4484.08, -5371.38, 84.48, 7200),
(12195079, 241874, 2825, '1,2,8,23,205', 4556.08, -5393.88, 83.08, 7200),
(12195087, 250478, 2825, '1,2,8,23,205', 4519.33, -5300.5, 72.94, 7200),
(12195088, 251189, 2825, '1,2,8,23,205', 4611.58, -5188, 52.47, 7200);

DELETE FROM `creature_formations` WHERE `memberGUID` IN (12195000, 12195001, 12195002, 12195003, 12195004, 12195005, 12195006, 12195007, 12195008, 12195009, 12195010, 12195011, 12195012, 12195013, 12195015, 12195016, 12195017, 12195019, 12195020, 12195021, 12195022, 12195023, 12195024, 12195025, 12195026, 12195027, 12195028, 12195029, 12195030, 12195031, 12195032, 12195033, 12195034, 12195035, 12195036, 12195037, 12195038, 12195039, 12195040, 12195041, 12195042, 12195043, 12195044, 12195045, 12195046, 12195047, 12195048, 12195049, 12195050, 12195051, 12195053, 12195054, 12195055, 12195056, 12195057, 12195058, 12195059, 12195060, 12195061, 12195062, 12195063, 12195064, 12195066, 12195067, 12195068, 12195071, 12195072, 12195074, 12195075, 12195077, 12195078, 12195079, 12195080, 12195081, 12195082, 12195083, 12195084, 12195085, 12195086, 12195089, 12195090, 12195091, 12195092);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(12195000, 12195000, 0, 0, 3),
(12195000, 12195001, 0, 0, 3),
(12195000, 12195002, 0, 0, 3),
(12195003, 12195003, 0, 0, 3),
(12195003, 12195004, 0, 0, 3),
(12195003, 12195005, 0, 0, 3),
(12195003, 12195006, 0, 0, 3),
(12195003, 12195007, 0, 0, 3),
(12195008, 12195008, 0, 0, 3),
(12195008, 12195009, 0, 0, 3),
(12195008, 12195010, 0, 0, 3),
(12195008, 12195011, 0, 0, 3),
(12195008, 12195012, 0, 0, 3),
(12195008, 12195013, 0, 0, 3),
(12195015, 12195015, 0, 0, 3),
(12195015, 12195016, 0, 0, 3),
(12195015, 12195017, 0, 0, 3),
(12195019, 12195019, 0, 0, 3),
(12195019, 12195020, 0, 0, 3),
(12195019, 12195021, 0, 0, 3),
(12195022, 12195022, 0, 0, 3),
(12195022, 12195023, 0, 0, 3),
(12195022, 12195024, 0, 0, 3),
(12195025, 12195025, 0, 0, 3),
(12195025, 12195026, 0, 0, 3),
(12195027, 12195027, 0, 0, 3),
(12195027, 12195028, 0, 0, 3),
(12195029, 12195029, 0, 0, 3),
(12195029, 12195030, 0, 0, 3),
(12195031, 12195031, 0, 0, 3),
(12195031, 12195032, 0, 0, 3),
(12195031, 12195033, 0, 0, 3),
(12195031, 12195034, 0, 0, 3),
(12195031, 12195035, 0, 0, 3),
(12195036, 12195036, 0, 0, 3),
(12195036, 12195037, 0, 0, 3),
(12195036, 12195038, 0, 0, 3),
(12195039, 12195039, 0, 0, 3),
(12195039, 12195040, 0, 0, 3),
(12195041, 12195041, 0, 0, 3),
(12195041, 12195042, 0, 0, 3),
(12195041, 12195043, 0, 0, 3),
(12195044, 12195044, 0, 0, 3),
(12195044, 12195045, 0, 0, 3),
(12195044, 12195046, 0, 0, 3),
(12195047, 12195047, 0, 0, 3),
(12195047, 12195048, 0, 0, 3),
(12195047, 12195049, 0, 0, 3),
(12195050, 12195050, 0, 0, 3),
(12195050, 12195051, 0, 0, 3),
(12195053, 12195053, 0, 0, 3),
(12195053, 12195054, 0, 0, 3),
(12195053, 12195055, 0, 0, 3),
(12195056, 12195056, 0, 0, 3),
(12195056, 12195057, 0, 0, 3),
(12195056, 12195058, 0, 0, 3),
(12195059, 12195059, 0, 0, 3),
(12195059, 12195060, 0, 0, 3),
(12195059, 12195061, 0, 0, 3),
(12195062, 12195062, 0, 0, 3),
(12195062, 12195063, 0, 0, 3),
(12195062, 12195064, 0, 0, 3),
(12195066, 12195066, 0, 0, 3),
(12195066, 12195067, 0, 0, 3),
(12195066, 12195068, 0, 0, 3),
(12195071, 12195071, 0, 0, 3),
(12195071, 12195072, 0, 0, 3),
(12195074, 12195074, 0, 0, 3),
(12195074, 12195075, 0, 0, 3),
(12195077, 12195077, 0, 0, 3),
(12195077, 12195078, 0, 0, 3),
(12195079, 12195079, 0, 0, 3),
(12195079, 12195080, 0, 0, 3),
(12195079, 12195081, 0, 0, 3),
(12195079, 12195082, 0, 0, 3),
(12195079, 12195083, 0, 0, 3),
(12195084, 12195084, 0, 0, 3),
(12195084, 12195085, 0, 0, 3),
(12195084, 12195086, 0, 0, 3),
(12195089, 12195089, 0, 0, 3),
(12195089, 12195090, 0, 0, 3),
(12195091, 12195091, 0, 0, 3),
(12195091, 12195092, 0, 0, 3);

DELETE FROM `creature_template_difficulty` WHERE `Entry`=251189;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `StaticFlags1`) VALUES
(251189, 0, 3906, 331993, 16777216, 16, 268435456);
