-- The Coiled Isle (zone 16365) graveyards. The client data holds no graveyard positions, so which places are graveyards is an
-- estimate: six AreaPOI points of the isle's named areas, spread over it. Heights are the server's ground.
-- The Spirit Healer 3 yards from each point

DELETE FROM `creature` WHERE `guid` IN (99842001, 99842002, 99842003, 99842004, 99842005, 99842006);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99842001, 6491, 5942.32, -12119.3, 137.64, 3.14, 300),
(99842002, 6491, 6842.81, -13103, 8.44, 3.14, 300),
(99842003, 6491, 4344.92, -12836.4, 4.39, 3.14, 300),
(99842004, 6491, 5214.71, -11179.7, 176.34, 3.14, 300),
(99842005, 6491, 7000.06, -11058.4, 148.7, 3.14, 300),
(99842006, 6491, 5057.24, -9481.25, 199.18, 3.14, 300);

DELETE FROM `graveyard_zone` WHERE `ID` IN (913780, 913781, 913782, 913783, 913784, 913785);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(913780, 16365, 'The Coiled Isle - Tokka\'s Landing'),
(913781, 16365, 'The Coiled Isle - Mlurkkr Mire'),
(913782, 16365, 'The Coiled Isle - The Whispering Marsh'),
(913783, 16365, 'The Coiled Isle - Gate of the Eastern Fang'),
(913784, 16365, 'The Coiled Isle - Blistering Terrace'),
(913785, 16365, 'The Coiled Isle - The Forum');

DELETE FROM `world_safe_locs` WHERE `ID` IN (913780, 913781, 913782, 913783, 913784, 913785);
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(913780, 0, 5939.32, -12119.3, 137.64, 0, 'The Coiled Isle - Tokka\'s Landing - GY'),
(913781, 0, 6839.81, -13103, 8.44, 0, 'The Coiled Isle - Mlurkkr Mire - GY'),
(913782, 0, 4341.92, -12836.4, 4.39, 0, 'The Coiled Isle - The Whispering Marsh - GY'),
(913783, 0, 5211.71, -11179.7, 176.34, 0, 'The Coiled Isle - Gate of the Eastern Fang - GY'),
(913784, 0, 6997.06, -11058.4, 148.7, 0, 'The Coiled Isle - Blistering Terrace - GY'),
(913785, 0, 5054.24, -9481.25, 199.18, 0, 'The Coiled Isle - The Forum - GY');
