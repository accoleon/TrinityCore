-- The Many Images of Kalecgos (65689): the Crystal Pylon 376570 plays scene 2898 (371237); its end casts
-- Teleport to Azure Archives 398517, which lands on the archives ledge 5 yd east of the "Azure Archives reached"
-- areatrigger (navmesh surface, walkable to the trigger and to Kalecgos 185622).
UPDATE `scene_template` SET `ScriptName`='scene_azure_span_transport_to_archive' WHERE `SceneId`=2898;

DELETE FROM `spell_target_position` WHERE `ID`=398517 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(398517, 0, 2444, -5118.13, 1012.46, 784.75, 3.3749, 0);

-- Areatrigger 25800 (spawn 99450311): the archives floor under the guide point is z 784.6 on the navmesh; the
-- 10 yd sphere centred at z 811 sat 26 yd above it, out of reach of a unit on the floor.
UPDATE `areatrigger` SET `PosZ`=785.60 WHERE `SpawnId`=99450311;
