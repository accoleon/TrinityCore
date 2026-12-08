-- The Venomous Abyss (map 3004): the stone causeways of Mor'zahi's Tomb (The Lost Explorers' camp, The Serpent Warren).
-- The raid WMO 12du_ulatek_raid01 leaves two rectangular holes at the tomb's doors, mirrored about y 470.4: the east one
-- x 685.6..711.6, y 379.3..412.9 between the hall floor and the camp (both edges at z 450.8), framed by the two hex
-- braziers at (686.7, 374.6) and (710.3, 374.6), and the west one y 527.6..561.8 between the camp and the venom hall
-- toward Sszorak (edges at z 451.4 and 451.1). Sszorak's arena has a third, diagonal one at its southwest door: the
-- band between the lines x - y = -152 and x - y = -108 (about 32 yd across, edges at z 528), crossed on the line
-- through (339.1, 468.9) along (1, -1), where the hall's floor and the arena's door overlap. Retail players walk a
-- causeway across each; it is a gameobject no sniff of ours carries, so the entry is private.
-- Display 127160 (FileDataID 8014772) is a 35.3 x 24.1 x 7.0 stone slab whose collision top sits at +3.34 over its
-- origin at its corners and +2.91 on its centre line: its long X axis across the hole and its centre-line top about level with the edges (the east one: 450.77 against 450.8 and 451.0).
-- Type 5 (generic): always present, no interaction.
DELETE FROM `gameobject_template` WHERE `entry` = 99138501;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138501, 5, 127160, 'Tomb Causeway', 1, '', 0);

SET @OGUID := 99401602;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID+2;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138501,3004,0,0,'14,15,16,17',0,0,0,-1,698.6,396.1,447.86,1.5707964,0,0,0.7071068,0.7071068,300,255,1,'',NULL,0),
(@OGUID+1,99138501,3004,0,0,'14,15,16,17',0,0,0,-1,698.6,544.7,447.86,4.7123890,0,0,0.7071068,-0.7071068,300,255,1,'',NULL,0),
(@OGUID+2,99138501,3004,0,0,'14,15,16,17',0,0,0,-1,339.1,468.9,525.15,5.4977871,0,0,0.3826834,-0.9238795,300,255,1,'',NULL,0);
