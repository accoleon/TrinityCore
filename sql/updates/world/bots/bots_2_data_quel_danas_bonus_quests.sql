-- the Isle of Quel'Danas stage C bonus objectives (task quests, QuestType 3, no quest giver or ender):
-- 90849 Light Show (Dawnstar Village, area 16210) and 89440 Protecting the Flank (the south-western shore).
-- areatrigger ids 99401104 and 99401105; creature guids 99401500..99401599; gameobject guids 99401500..99401519.
-- ---------------------------------------------------------------- area task quests
-- An areatrigger with ScriptName at_task_quest_area adds the quest of its template on entry and removes it, progress
-- saved, on exit (scripts/World/areatrigger_scripts.cpp). One row per areatrigger template.
-- The polygons are the quests' quest_poi_points (90849 Idx1 1, 89440 Idx1 0) relative to the areatrigger position,
-- 50 yards up and down. ActionSetFlags 0x18 (AllowWhileGhost | AllowWhileDead): a player who dies in the area stays in it.
-- 90849, origin (11452, -4159)
-- 89440, origin (11204, -4923)
-- ---------------------------------------------------------------- objective creatures
-- No sniff holds these four: faction 35 (friendly placeholder) becomes 14, the stage C Void invaders' faction, and
-- ContentTuning 2718 (level 80) like the stage C invaders; health and damage stay the creature_template_difficulty rows.
-- Spawns (Wowhead g_mapperData on UiMap 2432 through UiMapAssignment 68736; z from `.bots floors`: the village's wooden
-- deck (WMO 16412, about 3-4) where there is one, else the terrain). Phase 26780 (stage C and D, 89012 rewarded).
-- Squallfin: the Wowhead points inside the quest_poi polygon plus seven more on its shore, 30 s respawn; the Void
-- Manifestation (no Wowhead point) stands among them where the retail video shows it.
-- Twilight Wrecker
-- Twilight Saboteur
-- Corrupted Squallfin
-- Void Manifestation
-- ---------------------------------------------------------------- Luminescent Wards (90849, credit 244520 x6)
-- Nine wards (the Wowhead points, near-duplicate pairs merged); go_quel_danas_luminescent_ward gives the credit once per
-- player per ward.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99401104, 99401105);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseId`, `ScriptName`, `Comment`) VALUES
(99401104, 99401104, 1, 2858, 11452, -4159, 5, 0, 26780, 'at_task_quest_area', 'Dawnstar Village - adds Light Show 90849'),
(99401105, 99401105, 1, 2858, 11204, -4923, 10, 0, 26780, 'at_task_quest_area', 'Quel\'Danas south-western shore - adds Protecting the Flank 89440');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99401104, 99401105);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`) VALUES
(99401104, 1, 99401104, 1, 3, 50, 50),
(99401105, 1, 99401105, 1, 3, 50, 50);

DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `AreaTriggerCreatePropertiesId` IN (99401104, 99401105);
INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `Idx`, `VerticeX`, `VerticeY`) VALUES
(99401104, 1, 0, 61, -56),
(99401104, 1, 1, 62, -25),
(99401104, 1, 2, 62, -7),
(99401104, 1, 3, 61, 29),
(99401104, 1, 4, 45, 55),
(99401104, 1, 5, -30, 85),
(99401104, 1, 6, -51, 72),
(99401104, 1, 7, -63, 24),
(99401104, 1, 8, -56, 1),
(99401104, 1, 9, -25, -60),
(99401104, 1, 10, -15, -68),
(99401104, 1, 11, 35, -85),
(99401105, 1, 0, 23, -129),
(99401105, 1, 1, 139, 56),
(99401105, 1, 2, 168, 110),
(99401105, 1, 3, 145, 127),
(99401105, 1, 4, 94, 129),
(99401105, 1, 5, -112, 38),
(99401105, 1, 6, -169, -26),
(99401105, 1, 7, -166, -30),
(99401105, 1, 8, -80, -97);

DELETE FROM `areatrigger_task_quest` WHERE `AreaTriggerId` IN (99401104, 99401105);
INSERT INTO `areatrigger_task_quest` (`AreaTriggerId`, `IsCustom`, `QuestId`, `Comment`) VALUES
(99401104, 1, 90849, 'Light Show - Dawnstar Village'),
(99401105, 1, 89440, 'Protecting the Flank - Quel\'Danas south-western shore');

DELETE FROM `areatrigger_template` WHERE `Id` IN (99401104, 99401105);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetFlags`) VALUES
(99401104, 1, 1, 24),
(99401105, 1, 1, 24);

DELETE FROM `creature` WHERE `guid` IN (99401500, 99401501, 99401502, 99401503, 99401504, 99401505, 99401506, 99401507, 99401508, 99401509, 99401510, 99401511, 99401512, 99401513, 99401514, 99401515, 99401516, 99401517, 99401518, 99401519, 99401520, 99401521, 99401522, 99401523, 99401524, 99401525, 99401526, 99401540, 99401541, 99401542, 99401543, 99401544, 99401545, 99401546, 99401547, 99401548, 99401549, 99401550, 99401551, 99401552, 99401553, 99401554, 99401555, 99401556, 99401580);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99401500, 246302, 2858, 16182, 16210, 26780, 11454.7, -4098.1, 0.33, 0, 60, 0, 0),
(99401501, 246302, 2858, 16182, 16210, 26780, 11459, -4104.5, 0.88, 1.7, 60, 0, 0),
(99401502, 246302, 2858, 16182, 16210, 26780, 11471.8, -4123.7, 4.05, 3.4, 60, 0, 0),
(99401503, 246302, 2858, 16182, 16210, 26780, 11488.8, -4162.1, 4.08, 5.1, 60, 0, 0),
(99401504, 246302, 2858, 16182, 16210, 26780, 11484.6, -4162.1, 4.04, 0.52, 60, 0, 0),
(99401505, 246302, 2858, 16182, 16210, 26780, 11454.7, -4162.1, 4.1, 2.22, 60, 0, 0),
(99401506, 246302, 2858, 16182, 16210, 26780, 11463.2, -4181.3, 3, 3.92, 60, 0, 0),
(99401507, 246302, 2858, 16182, 16210, 26780, 11467.5, -4187.7, 3, 5.62, 60, 0, 0),
(99401508, 246302, 2858, 16182, 16210, 26780, 11488.8, -4213.3, 0.04, 1.04, 60, 0, 0),
(99401509, 246302, 2858, 16182, 16210, 26780, 11484.6, -4213.3, 0.04, 2.74, 60, 0, 0),
(99401510, 246280, 2858, 16182, 16210, 26780, 11416.3, -4091.7, 0.04, 5.1, 60, 0, 0),
(99401511, 246280, 2858, 16182, 16210, 26780, 11424.8, -4098.1, 0.04, 0.52, 60, 0, 0),
(99401512, 246280, 2858, 16182, 16210, 26780, 11471.8, -4123.7, 4.05, 2.22, 60, 0, 0),
(99401513, 246280, 2858, 16182, 16210, 26780, 11459, -4123.7, 4.13, 3.92, 60, 0, 0),
(99401514, 246280, 2858, 16182, 16210, 26780, 11437.6, -4123.7, 3, 5.62, 60, 0, 0),
(99401515, 246280, 2858, 16182, 16210, 26780, 11501.6, -4130.1, 0.68, 1.04, 60, 0, 0),
(99401516, 246280, 2858, 16182, 16210, 26780, 11488.8, -4136.5, -0.51, 2.74, 60, 0, 0),
(99401517, 246280, 2858, 16182, 16210, 26780, 11441.9, -4136.5, 3.2, 4.44, 60, 0, 0),
(99401518, 246280, 2858, 16182, 16210, 26780, 11446.2, -4142.9, 4.05, 6.14, 60, 0, 0),
(99401519, 246280, 2858, 16182, 16210, 26780, 11484.6, -4155.7, 4.03, 1.56, 60, 0, 0),
(99401520, 246280, 2858, 16182, 16210, 26780, 11412, -4155.7, 4.22, 3.26, 60, 0, 0),
(99401521, 246280, 2858, 16182, 16210, 26780, 11424.8, -4168.5, 4.02, 4.96, 60, 0, 0),
(99401522, 246280, 2858, 16182, 16210, 26780, 11420.6, -4168.5, 4.02, 0.38, 60, 0, 0),
(99401523, 246280, 2858, 16182, 16210, 26780, 11463.2, -4181.3, 3, 2.08, 60, 0, 0),
(99401524, 246280, 2858, 16182, 16210, 26780, 11471.8, -4187.7, 3.01, 3.78, 60, 0, 0),
(99401525, 246280, 2858, 16182, 16210, 26780, 11488.8, -4206.9, 0.04, 5.48, 60, 0, 0),
(99401526, 246280, 2858, 16182, 16210, 26780, 11484.6, -4213.3, 0.04, 0.9, 60, 0, 0),
(99401540, 244094, 2858, 16182, 0, 26780, 11313.9, -4795.7, 11.45, 2.22, 30, 4, 1),
(99401541, 244094, 2858, 16182, 0, 26780, 11331, -4802.1, 9.69, 3.92, 30, 4, 1),
(99401542, 244094, 2858, 16182, 0, 26780, 11339.5, -4808.5, 8.72, 5.62, 30, 4, 1),
(99401543, 244094, 2858, 16182, 0, 26780, 11360.8, -4821.3, 14.49, 1.04, 30, 4, 1),
(99401544, 244094, 2858, 16182, 0, 26780, 11335.2, -4821.3, 8.35, 2.74, 30, 4, 1),
(99401545, 244094, 2858, 16182, 0, 26780, 11313.9, -4821.3, 11.71, 4.44, 30, 4, 1),
(99401546, 244094, 2858, 16182, 0, 26780, 11339.5, -4840.5, 10.72, 6.14, 30, 4, 1),
(99401547, 244094, 2858, 16182, 0, 26780, 11326.7, -4840.5, 8.82, 1.56, 30, 4, 1),
(99401548, 244094, 2858, 16182, 0, 26780, 11305.4, -4853.3, 8.91, 3.26, 30, 4, 1),
(99401549, 244094, 2858, 16182, 0, 26780, 11318.2, -4898.1, 14.54, 4.96, 30, 4, 1),
(99401550, 244094, 2858, 16182, 0, 26780, 11345, -4805, 9.27, 0.38, 30, 4, 1),
(99401551, 244094, 2858, 16182, 0, 26780, 11320, -4810, 12.24, 2.08, 30, 4, 1),
(99401552, 244094, 2858, 16182, 0, 26780, 11310, -4870, 8.56, 3.78, 30, 4, 1),
(99401553, 244094, 2858, 16182, 0, 26780, 11335, -4860, 14.1, 5.48, 30, 4, 1),
(99401554, 244094, 2858, 16182, 0, 26780, 11280, -4885, 7.35, 0.9, 30, 4, 1),
(99401555, 244094, 2858, 16182, 0, 26780, 11320, -4825, 10.62, 2.6, 30, 4, 1),
(99401556, 244094, 2858, 16182, 0, 26780, 11350, -4830, 11.32, 4.3, 30, 4, 1),
(99401580, 244096, 2858, 16182, 0, 26780, 11329, -4848, 9.79, 1.57, 60, 0, 0);

UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (244094, 244096, 246280, 246302);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (244094, 244096, 246280);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`) VALUES
(244094, 0, 2718, 11, 0.7, 323522, 0, 0),
(244096, 0, 2718, 11, 6, 323524, 2149580872, 65536),
(246280, 0, 2718, 11, 1, 325775, 0, 0);

DELETE FROM `gameobject` WHERE `guid` IN (99401500, 99401501, 99401502, 99401503, 99401504, 99401505, 99401506, 99401507, 99401508);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99401500, 553747, 2858, 16182, 16210, 26780, 11407.8, -4091.7, 0.1, 3.4, 0.991665, -0.128844, 30, 255, 1),
(99401501, 553747, 2858, 16182, 16210, 26780, 11412, -4101.3, 0.05, 5.1, 0.557684, -0.830054, 30, 255, 1),
(99401502, 553747, 2858, 16182, 16210, 26780, 11497.4, -4130.1, -0.22, 0.52, 0.257081, 0.96639, 30, 255, 1),
(99401503, 553747, 2858, 16182, 16210, 26780, 11471.8, -4130.1, 4.03, 2.22, 0.895699, 0.444662, 30, 255, 1),
(99401504, 553747, 2858, 16182, 16210, 26780, 11435.5, -4130.1, 3, 3.92, 0.925212, -0.379452, 30, 255, 1),
(99401505, 553747, 2858, 16182, 16210, 26780, 11403.5, -4158.9, 1.84, 5.62, 0.325549, -0.945525, 30, 255, 1),
(99401506, 553747, 2858, 16182, 16210, 26780, 11409.9, -4165.3, 4.8, 1.04, 0.49688, 0.867819, 30, 255, 1),
(99401507, 553747, 2858, 16182, 16210, 26780, 11427, -4178.1, 4.27, 2.74, 0.979908, 0.19945, 30, 255, 1),
(99401508, 553747, 2858, 16182, 16210, 26780, 11486.7, -4213.3, 0.04, 4.44, 0.796565, -0.604552, 30, 255, 1);

UPDATE `gameobject_template` SET `ScriptName`='go_quel_danas_luminescent_ward' WHERE `entry`=553747;
