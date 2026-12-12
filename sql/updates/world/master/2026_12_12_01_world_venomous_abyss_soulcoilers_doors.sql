-- The Venomous Abyss (map 3004), The Soulcoilers: the two doors of the wing's first section.
-- - The entrance arch at the end of the entry corridor (the green-lit arch with the gem at its top, walkable opening
--   x 71..77, y -8..8, floor z 553.4): shut until both Venomfang Juggernauts of the first trash pack (spawned at x 60.6
--   in front of it) are dead.
-- - The north gate of The Soulcoil Well, straight behind Nek'zali (opening x 259..270, y -8..7, floor z 522.4): shut
--   until Nek'zali the Soulcoiler (DungeonEncounter 3470) is defeated.
-- No sniff of ours carries them, so the entries are private. Both are doors (type 0) spawned shut (GO_STATE_READY);
-- instance_the_venomous_abyss opens them (DoorData for the gate, the Juggernauts' deaths for the arch). They are not
-- selectable (GO_FLAG_NOT_SELECTABLE): nobody opens them by hand.
DELETE FROM `gameobject_template` WHERE `entry` IN (99138505, 99138506);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138505, 0, 127159, 'Soulcoil Well Gate', 1, '', 0),
(99138506, 0, 127061, 'Soulcoilers Entrance Door', 1, '', 0);
DELETE FROM `gameobject_template_addon` WHERE `entry` IN (99138505, 99138506);
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES
(99138505, 0, 48),
(99138506, 0, 48);

SET @OGUID := 99401608;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID+1;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138505,3004,0,0,'14,15,16,17',0,0,0,-1,265.0,-0.25,522.4,0,0,0,0,1,300,255,1,'',NULL,0),
(@OGUID+1,99138506,3004,0,0,'14,15,16,17',0,0,0,-1,74.0,0,553.4,0,0,0,0,1,300,255,1,'',NULL,0);
