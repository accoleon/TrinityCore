-- Bring In the Expert (69901), The Waking Shores: objective 429388 is five uses of the Sunlight Flower 378348
-- (GOOBER, lock 2173), but this tree spawns no 378348, so the objective cannot be completed.
-- The five spawns below come from the LoreWalker TDB (gameobject 710000000739, 710000000748, 710000000749,
-- 710000000758, 710000000759): map 2444, zone 13644, phase 0, rotations as in the source rows.
--
-- Adapted, not copied:
--   the guids follow the gameobject guid block 99466440-99466460 that earlier migrations reserve;
--   spawntimesecs is 120 (inferred: the source has 7200; the flowers are shared by every player on the quest);
--   VerifiedBuild 0.
-- The low-altitude duplicates in the source (z 27-37) are not spawned.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99466461 AND 99466465;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466461,378348,2444,13644,13739,'0',0,0,0,-1,1243.74,1300.59,67.999,5.33058,0,0,-0.458496,0.888696,120,255,1,'',NULL,0),
(99466462,378348,2444,13644,0,'0',0,0,0,-1,1146.01,1221.28,93.9623,0,0,0,0,1,120,255,1,'',NULL,0),
(99466463,378348,2444,13644,0,'0',0,0,0,-1,1114.3,1419.17,108.598,0,0,0,0,1,120,255,1,'',NULL,0),
(99466464,378348,2444,13644,0,'0',0,0,0,-1,955.349,1188.03,212.645,3.80607,0,0,-0.945314,0.32616,120,255,1,'',NULL,0),
(99466465,378348,2444,13644,0,'0',0,0,0,-1,995.747,1569.74,106.898,3.97499,0,0,-0.91443,0.404745,120,255,1,'',NULL,0);
