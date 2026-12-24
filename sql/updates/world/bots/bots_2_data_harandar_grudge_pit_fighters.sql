-- The fighters of an arena and the creatures that join its fights: hostile, scaled like the elites beside them, and spawned.
-- A quest's progress bar counts them, the fighters through their creature label. Without a spawn only the elites count.
-- Positions: LoreWalker. Estimates: the position of the one fighter LoreWalker has none of (on the walkable ground of
-- the navmesh beside the guide's hunt point), and the fighters' respawn time (every player on the quest hunts them).

UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (243771, 243772, 243773, 243774, 243780);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3087, `HealthScalingExpansion` = 11 WHERE `DifficultyID` = 0 AND `Entry` IN (243771, 243772, 243773, 243774, 243780);

DELETE FROM `creature` WHERE `guid` BETWEEN 99988001 AND 99988009;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES
(99988001,243771,2694,'0',1,-804.542,-1797.6,910.487,4.016,60,0,0,0),
(99988002,243772,2694,'0',0,-813.955,-1848.47,910.974,6.02775,60,0,0,0),
(99988003,243773,2694,'0',0,-776.77,-1878.63,913.47,2.985,60,0,0,0), -- estimate
(99988004,243774,2694,'0',1,-787.003,-1879.49,911.975,2.985,60,0,0,0),
(99988005,243780,2694,'0',0,-805.992,-1814.75,910.245,0.0558118,30,0,0,0),
(99988006,243780,2694,'0',0,-809.999,-1850.83,910.665,2.4942,30,0,0,0),
(99988007,243780,2694,'0',0,-834.83,-1843.04,910.769,1.93896,30,0,0,0),
(99988008,243780,2694,'0',0,-791.39,-1878.78,911.445,6.15464,30,0,0,0),
(99988009,243780,2694,'0',0,-808.247,-1801.32,910.436,0.840996,30,25,1,0);
