-- Fertile Soil (377096) in The Waking Shores for quest 66737 'A Better Start'.
-- The goober is player-cast: using it credits objective 431783 (gameobject 377096) and casts
-- Fertile Soil Ping (374746), which triggers Kill Credit - Seeds Planted (374801, credit 190813).
SET @OGUID := 99470020;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID+0 AND @OGUID+6;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(@OGUID+0,377096,2444,0,0,'0',0,0,1955.56,202.249,92.1523,5.62168,0,0,-0.324753,0.945799,300,255,1,0),
(@OGUID+1,377096,2444,0,0,'0',0,0,1964.84,167.067,92.6723,3.49719,0,0,-0.984236,0.176862,300,255,1,0),
(@OGUID+2,377096,2444,0,0,'0',0,0,1963.84,143.374,92.4837,3.14376,0,0,-0.999999,0.0010827,300,255,1,0),
(@OGUID+3,377096,2444,0,0,'0',0,0,1948.29,128.188,92.1497,2.73142,0,0,-0.979044,-0.20365,300,255,1,0),
(@OGUID+4,377096,2444,0,0,'0',0,0,1964.35,159.765,92.8982,2.80996,0,0,-0.986284,-0.165056,300,255,1,0),
(@OGUID+5,377096,2444,0,0,'0',0,0,1961.2,180.991,92.1222,0.445914,0,0,-0.221115,-0.975248,300,255,1,0),
(@OGUID+6,377096,2444,0,0,'0',0,0,1933.21,211.146,91.6158,1.68684,0,0,-0.746923,-0.664911,300,255,1,0);
