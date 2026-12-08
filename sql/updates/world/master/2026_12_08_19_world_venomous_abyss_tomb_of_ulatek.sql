-- The Venomous Abyss (map 3004), The Tomb of Ula'tek: the bridges onto The Coiled Altar and the place Ula'tek is fought.
-- No sniff of ours carries the wing's gameobjects, so the entries are private.
-- The raid WMO 12du_ulatek_raid01 runs the tomb along y = 0: the entrance corridor's floor ends at x 1074.5 (z 447.1),
-- The Coiled Altar is a platform x 1108.8..1207.5, y -45..45 (z 447.5) over a pit whose floor is z 316, and the far
-- landing starts at x 1240.9 (z 447.2). Both holes are 34 yd along x, the length of the Tomb Bridge slab (display 127160,
-- 35.3 x 24.1, centre-line top +2.91 over its origin); each bridge spans its hole with that top level with the edges.
-- The altar's bridges are always there (type 5).
DELETE FROM `gameobject_template` WHERE `entry` = 99138504;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138504, 5, 127160, 'Coiled Altar Bridge', 1, '', 0);

SET @OGUID := 99401606;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID+1;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138504,3004,0,0,'14,15,16,17',0,0,0,-1,1091.65,0,444.4,0,0,0,0,1,300,255,1,'',NULL,0),
(@OGUID+1,99138504,3004,0,0,'14,15,16,17',0,0,0,-1,1224.2,0,444.3,0,0,0,0,1,300,255,1,'',NULL,0);

-- Retail fights Ula'tek on a platform gameobject (12du_ulatek_raid_platform, display 120540, a 76 yd square that breaks
-- into four pieces) over the venom pit of the arena below the far hall (pit centre about (1563, 0), rim z 393); Ula'tek
-- and its tail Gore Rattle lie about 38 yd apart. This server spawns no such gameobject and the navmesh carries no
-- gameobject floor, so the two stand on the far hall's floor (x 1336..1392, y -76..76, z 448): Gore Rattle against the
-- hall's west wall, Ula'tek 60 yd south of it, both away from the round opening over the arena stairs at (1386, 0).
UPDATE `creature` SET `position_x`=1350, `position_y`=-10, `position_z`=448.0, `orientation`=0 WHERE `guid`=99401965 AND `id`=268956;
UPDATE `creature` SET `position_x`=1342, `position_y`=50, `position_z`=448.0, `orientation`=4.71 WHERE `guid`=99401979 AND `id`=259555;
