-- Den of Nalorakk (map 2825): the walk-in entrance in Zul'Aman.
-- Retail enters the dungeon through the Instance Portal at the end of a cave under the building at Zul'Aman
-- (UiMap 2437) 29.79,84.51 (LibRover data_dungeons.lua:546-548 'Enter the building' 31.30,83.97, then 'Enter the
-- Portal to the Den of Nalorakk' 29.79,84.51 <dark:1>). The client data holds no AreaTrigger.db2 row near it, so the
-- entrance is a static server-side areatrigger (template Flags 1 = IsServerSide) whose TELEPORT action ports the
-- entering unit to world_safe_locs 912190 (Den of Nalorakk - Entrance, Instance Portal), the same pattern as the
-- custom entrances 524001-524012.
-- Position: UiMapAssignment 68757 (UiMap 2437 on map 0, x 2333.33..8300, y -12591.67..-3641.67) turns 29.79,84.51
-- into (3257.57, -6307.87); z 370.04 is the navmesh floor there (dev-tools/nav-links: a 32-polygon, 183.75 yd corridor
-- from the building floor at (3289.79, -6443.02, 389.96)). Shape: cylinder radius 5, from z-5 to z+10.
-- Idempotent: DELETE then INSERT on the one custom id.

DELETE FROM `areatrigger` WHERE `SpawnId`=524013;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `Comment`) VALUES
(524013, 524013, 1, 0, 3257.57, -6307.87, 370.04, 0, 1, 'Den of Nalorakk - Entrance (map 2825; LibRover data_dungeons.lua:547)');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=524013;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`) VALUES
(524013, 1, 524013, 1, 4, 5, 5, 15, 15, -5, -5);

DELETE FROM `areatrigger_template` WHERE `Id`=524013;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(524013, 1, 1);

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=524013;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(524013, 1, 2, 912190, 5);
