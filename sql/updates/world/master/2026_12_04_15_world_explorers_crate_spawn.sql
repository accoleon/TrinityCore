-- Secret Research (69899), The Waking Shores: "Break the crate open."
--
-- Objective 429896 is a use of the Explorer's Crate 378891, but this tree spawns 378891 on map 2785 only, so the
-- objective cannot be completed beside Iyali. The spawn below comes from the LoreWalker TDB (gameobject
-- 710000000948): map 2444, zone 13644, area 13733, (1039.2, 992.003, 112.361), rotation (0, 0, 0, 1), phase 0.
--
-- Adapted, not copied:
--   the guid follows the gameobject guid block 99466440-99466459 that the Ruby Lifecalling migration reserves;
--   spawntimesecs is 120 (inferred: the mine has 7200; the crate is shared by every player on the quest);
--   VerifiedBuild 0.

DELETE FROM `gameobject` WHERE `guid`=99466460;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466460,378891,2444,13644,13733,'0',0,0,0,-1,1039.2,992.003,112.361,0,0,0,0,1,120,255,1,'',NULL,0);
