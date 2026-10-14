-- item 505: Dark Iron start-map exit. Mole Machine (316413, type 22 -> spell 288150) in Shadowforge City (map 2081)
-- and the spell's DB teleport destination in Stormwind (Zygor: Shadowforge 59.30,26.43 -> Stormwind 54.49,17.25).
-- guid 11800100: next to the existing 118000xx block (max gameobject guid was 11800004). No condition added:
-- the template carries no faction/quest limit (flags 0, no PlayerCondition).
DELETE FROM `gameobject` WHERE `guid` = 11800100;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(11800100,316413,2081,10028,10028,'0',0,0,0,-1,1683.76,483.56,202.2,0,0,0,0,1,7200,255,1,'',NULL,40593);

DELETE FROM `spell_target_position` WHERE `ID` = 288150;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`VerifiedBuild`) VALUES
(288150,0,0,-8195.65,776.15,70.9,0,40593);
