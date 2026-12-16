-- The Venomous Abyss (map 3004), the Pit of Fangs: the causeway from the foot of the stair down from the Blood Altar
-- door to the south edge of The Twin Fangs' triangular platform. Retail walks a stone causeway straight north across
-- the Deadly Venom (liquid 1294, surface z 466.2, 21 yd deep: the pit floor is at z 444.9) between them, drawn on the
-- minimap like the platform; the raid WMO 12du_ulatek_raid01 and the client's minimap of our build have open venom
-- there, and GameObjects.db2 has no row for map 3004, so the entry is private.
-- The gap on the centre line y = 0: the stair foot ends at x 541.5 (z 468.0), the platform starts at x 561 (z 467.6;
-- 468.6 at y +-12); the stair is about 30 yd wide (y -15..15).
-- Display 127160 (FileDataID 8014772) is a 35.3 x 24.1 x 7.0 stone slab whose collision top sits at +2.91 over its
-- origin on its centre line and +3.34 at its corners. At size 1.3 (45.9 x 31.3) it spans the gap as wide as the stair
-- (a raid standing round a Hatchling of Vexhul over the causeway's edge at size 1 stepped off its 24 yd width): its
-- long X axis along the gap (orientation 0), x 528.3..574.2, y -15.7..15.7, centre-line top z 467.8 (+3.78), level
-- with both edges; its corners (+4.34, z 468.4) stay under the platform's floor (z 468.6) and the stair's.
-- It is always there (type 5).
DELETE FROM `gameobject_template` WHERE `entry` = 99138508;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138508, 5, 127160, 'Pit of Fangs Causeway', 1.3, '', 0);

SET @OGUID := 99823100;
DELETE FROM `gameobject` WHERE `guid` = @OGUID;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138508,3004,0,0,'14,15,16,17',0,0,0,-1,551.25,0,464.02,0,0,0,0,1,300,255,1,'',NULL,0);
