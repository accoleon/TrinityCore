-- The Venomous Abyss (map 3004): the stone bridges of Mor'zahi's Tomb (The Lost Explorers' platform, The Serpent Warren)
-- and the causeway into Sszorak's arena. No sniff of ours carries them, so the entries are private.
-- The raid WMO 12du_ulatek_raid01 leaves four-fold symmetric rectangular holes around the platform (centre 698.6, 470.4,
-- floor z 451): east x 685.6..711.6, y 379.3..412.9 to the entrance hall (edges z 450.8 and 451.0, braziers at
-- (686.7, 374.6) and (710.3, 374.6)); west y 527.6..561.8 to the venom hall that leads on to Sszorak (edges z 451.4 and
-- 451.1); north x 756.3..789.8 to Mor'zahi's Tomb, where the opening roleplay runs (edges z 451.1 and 450.7). Retail:
-- the east and north bridges withdraw when The Lost Explorers are engaged and extend again on the kill or a wipe; the
-- west bridge extends on the kill only.
-- Their entries are doors (type 0): GO_STATE_READY is extended with collision on, GO_STATE_ACTIVE withdrawn with
-- collision off; instance_the_venomous_abyss sets the state from the encounter (the spawn state is the NOT_STARTED one).
-- Sszorak's arena has a diagonal hole at its southwest door: the band between the lines x - y = -152 and x - y = -108
-- (about 32 yd across, edges z 528), crossed on the line through (339.1, 468.9) along (1, -1), where the hall's floor
-- and the arena's door overlap; its causeway is always there (type 5).
-- Display 127160 (FileDataID 8014772, animations 0 and 146..149) is a 35.3 x 24.1 x 7.0 stone slab whose collision top
-- sits at +3.34 over its origin at its corners and +2.91 on its centre line: its long X axis across the hole and its
-- centre-line top about level with the edges (the east one: 450.77 against 450.8 and 451.0).
DELETE FROM `gameobject_template` WHERE `entry` IN (99138501, 99138502, 99138503);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138501, 0, 127160, 'Tomb Bridge', 1, '', 0), -- east and north
(99138502, 5, 127160, 'Serpent Warren Causeway', 1, '', 0),
(99138503, 0, 127160, 'Tomb Bridge', 1, '', 0); -- west
-- The bridges are not selectable (GO_FLAG_NOT_SELECTABLE): nobody opens them, so the server's collision for a door a
-- player could open (the bot walk validator's player-opened-doors pass) keeps them solid while extended.
DELETE FROM `gameobject_template_addon` WHERE `entry` IN (99138501, 99138503);
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES
(99138501, 0, 16),
(99138503, 0, 16);

SET @OGUID := 99401602;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID+3;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138501,3004,0,0,'14,15,16,17',0,0,0,-1,698.6,396.1,447.86,1.5707964,0,0,0.7071068,0.7071068,300,255,1,'',NULL,0),
(@OGUID+1,99138503,3004,0,0,'14,15,16,17',0,0,0,-1,698.6,544.7,447.86,4.7123890,0,0,0.7071068,-0.7071068,300,255,0,'',NULL,0),
(@OGUID+2,99138502,3004,0,0,'14,15,16,17',0,0,0,-1,339.1,468.9,525.15,5.4977871,0,0,0.3826834,-0.9238795,300,255,1,'',NULL,0),
(@OGUID+3,99138501,3004,0,0,'14,15,16,17',0,0,0,-1,773.0,470.4,447.86,0,0,0,0,1,300,255,1,'',NULL,0);
