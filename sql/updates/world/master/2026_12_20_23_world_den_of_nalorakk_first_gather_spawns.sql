-- Den of Nalorakk (map 2825), the Foraging spawns of the keystone route's first gather, from pooled retail Mythic+ runs
-- (+2..+25, a creature's first own position at its first damage taken):
--   Earthwhisper Tender 11000539 (4298.3,-5039.4) is never seen on Mythic or Mythic Keystone: the one Tender at that spot
--   stands at (4299.3,-5045.4) = 11000528 in every run that engaged it (14 of 54), never two. It stays on Normal, Heroic
--   and Follower.
--   The Territorial Matriarch 11000542 pack holds two Curious Yearlings: (4320.0,-5114.6) = 11000543 and (4314.7,-5113.6),
--   two per run in 16 runs; the second, engaged with the Matriarch in every run that engaged both, is added to its
--   formation.
SET @CGUID := 12197020;

UPDATE `creature` SET `spawnDifficulties`='1,2,205' WHERE `guid`=11000539 AND `id`=241814;

DELETE FROM `creature` WHERE `guid`=@CGUID+0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+0,241809,2825,16368,16388,'1,2,8,23,205',0,0,0,-1,0,0,4314.70,-5113.60,98.90,4.37,7200,0,0,0,0);

DELETE FROM `creature_addon` WHERE `guid`=@CGUID+0;
INSERT INTO `creature_addon` (`guid`,`PathId`,`mount`,`MountCreatureID`,`StandState`,`AnimTier`,`VisFlags`,`SheathState`,`PvPFlags`,`emote`,`aiAnimKit`,`movementAnimKit`,`meleeAnimKit`,`visibilityDistanceType`,`auras`) VALUES
(@CGUID+0,0,0,0,0,0,0,1,0,431,0,0,0,0,'');

DELETE FROM `creature_formations` WHERE `memberGUID`=@CGUID+0;
INSERT INTO `creature_formations` (`leaderGUID`,`memberGUID`,`dist`,`angle`,`groupAI`,`point_1`,`point_2`) VALUES
(11000542,@CGUID+0,0,0,3,0,0);
