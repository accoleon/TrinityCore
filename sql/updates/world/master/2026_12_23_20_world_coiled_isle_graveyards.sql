-- The Coiled Isle (zone 16365) graveyards. The client data holds no graveyard positions, so which places are graveyards is an
-- estimate: six AreaPOI points of the isle's named areas, spread over it. Heights are the server's ground.
DELETE FROM `world_safe_locs` WHERE `ID` BETWEEN 913780 AND 913785;
INSERT INTO `world_safe_locs` (`ID`,`MapID`,`LocX`,`LocY`,`LocZ`,`Facing`,`TransportSpawnId`,`Comment`) VALUES
(913780,0,5939.32,-12119.3,137.64,0,NULL,'The Coiled Isle - Tokka''s Landing - GY'),
(913781,0,6839.81,-13103.0,8.44,0,NULL,'The Coiled Isle - Mlurkkr Mire - GY'),
(913782,0,4341.92,-12836.4,4.39,0,NULL,'The Coiled Isle - The Whispering Marsh - GY'),
(913783,0,5211.71,-11179.7,176.34,0,NULL,'The Coiled Isle - Gate of the Eastern Fang - GY'),
(913784,0,6997.06,-11058.4,148.7,0,NULL,'The Coiled Isle - Blistering Terrace - GY'),
(913785,0,5054.24,-9481.25,199.18,0,NULL,'The Coiled Isle - The Forum - GY');
DELETE FROM `graveyard_zone` WHERE `ID` BETWEEN 913780 AND 913785;
INSERT INTO `graveyard_zone` (`ID`,`GhostZone`,`Comment`) VALUES
(913780,16365,'The Coiled Isle - Tokka''s Landing'),
(913781,16365,'The Coiled Isle - Mlurkkr Mire'),
(913782,16365,'The Coiled Isle - The Whispering Marsh'),
(913783,16365,'The Coiled Isle - Gate of the Eastern Fang'),
(913784,16365,'The Coiled Isle - Blistering Terrace'),
(913785,16365,'The Coiled Isle - The Forum');
-- The Spirit Healer 3 yards from each point
DELETE FROM `creature` WHERE `guid` BETWEEN 99842001 AND 99842006;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES
(99842001,6491,0,'0',5942.32,-12119.3,137.64,3.14,300,0,0,0),
(99842002,6491,0,'0',6842.81,-13103.0,8.44,3.14,300,0,0,0),
(99842003,6491,0,'0',4344.92,-12836.4,4.39,3.14,300,0,0,0),
(99842004,6491,0,'0',5214.71,-11179.7,176.34,3.14,300,0,0,0),
(99842005,6491,0,'0',7000.06,-11058.4,148.7,3.14,300,0,0,0),
(99842006,6491,0,'0',5057.24,-9481.25,199.18,3.14,300,0,0,0);
