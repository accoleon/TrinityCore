-- The Venomous Abyss (map 3004): the stone causeway into Mor'zahi's Tomb (The Lost Explorers' camp, The Serpent Warren).
-- The raid WMO 12du_ulatek_raid01 leaves a rectangular hole x 685.6..711.6, y 379.3..412.9 between the hall floor
-- and the camp (both edges at z 450.8), framed by the two hex braziers at (686.7, 374.6) and (710.3, 374.6). Retail
-- players walk a causeway across it; it is a gameobject no sniff of ours carries, so the entry is private.
-- Display 127160 (FileDataID 8014772) is a 35.3 x 24.1 x 7.0 stone slab whose collision top sits at +3.34 over its
-- origin at its corners and +2.91 on its centre line: turned a quarter (its long X axis along world Y) and centred on the hole, its centre-line top 0.03 yd under the north edge (z 450.8) and its corners 0.2 yd over the south one (z 451.0).
-- Type 5 (generic): always present, no interaction.
DELETE FROM `gameobject_template` WHERE `entry` = 99138501;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138501, 5, 127160, 'Tomb Causeway', 1, '', 0);

SET @OGUID := 99401602;
DELETE FROM `gameobject` WHERE `guid` = @OGUID;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138501,3004,0,0,'14,15,16,17',0,0,0,-1,698.6,396.1,447.86,1.5707964,0,0,0.7071068,0.7071068,300,255,1,'',NULL,0);
