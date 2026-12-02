-- Item 1102: the Isle of Quel'Danas stage C bonus objectives (task quests, QuestType 3, no quest giver or ender):
-- 90849 Light Show (Dawnstar Village, area 16210) and 89440 Protecting the Flank (the south-western shore).
-- areatrigger ids 99401104 and 99401105; creature guids 99401500..99401599; gameobject guids 99401500..99401519.

-- ---------------------------------------------------------------- area task quests
-- An areatrigger with ScriptName at_task_quest_area adds the quest of its template on entry and removes it, progress
-- saved, on exit (scripts/World/areatrigger_scripts.cpp). One row per areatrigger template.
CREATE TABLE IF NOT EXISTS `areatrigger_task_quest` (
  `AreaTriggerId` int unsigned NOT NULL,
  `IsCustom` tinyint unsigned NOT NULL,
  `QuestId` int unsigned NOT NULL,
  `Comment` varchar(255) DEFAULT NULL,
  PRIMARY KEY (`AreaTriggerId`,`IsCustom`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `areatrigger_task_quest` WHERE `AreaTriggerId` IN (99401104,99401105) AND `IsCustom` = 1;
INSERT INTO `areatrigger_task_quest` (`AreaTriggerId`, `IsCustom`, `QuestId`, `Comment`) VALUES
(99401104, 1, 90849, 'Light Show - Dawnstar Village'),
(99401105, 1, 89440, 'Protecting the Flank - Quel''Danas south-western shore');

-- The polygons are the quests' quest_poi_points (90849 Idx1 1, 89440 Idx1 0) relative to the areatrigger position,
-- 50 yards up and down. ActionSetFlags 0x18 (AllowWhileGhost | AllowWhileDead): a player who dies in the area stays in it.
DELETE FROM `areatrigger_template` WHERE `Id` IN (99401104,99401105) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99401104, 1, 1, 0, 24, 0),
(99401105, 1, 1, 0, 24, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99401104,99401105) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(99401104, 1, 99401104, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 3, 50, 50, 0, 0, 0, 0, 0, 0, '', 0),
(99401105, 1, 99401105, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 3, 50, 50, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `AreaTriggerCreatePropertiesId` IN (99401104,99401105) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `Idx`, `VerticeX`, `VerticeY`, `VerticeTargetX`, `VerticeTargetY`, `VerifiedBuild`) VALUES
-- 90849, origin (11452, -4159)
(99401104, 1, 0, 61, -56, NULL, NULL, 0),
(99401104, 1, 1, 62, -25, NULL, NULL, 0),
(99401104, 1, 2, 62, -7, NULL, NULL, 0),
(99401104, 1, 3, 61, 29, NULL, NULL, 0),
(99401104, 1, 4, 45, 55, NULL, NULL, 0),
(99401104, 1, 5, -30, 85, NULL, NULL, 0),
(99401104, 1, 6, -51, 72, NULL, NULL, 0),
(99401104, 1, 7, -63, 24, NULL, NULL, 0),
(99401104, 1, 8, -56, 1, NULL, NULL, 0),
(99401104, 1, 9, -25, -60, NULL, NULL, 0),
(99401104, 1, 10, -15, -68, NULL, NULL, 0),
(99401104, 1, 11, 35, -85, NULL, NULL, 0),
-- 89440, origin (11204, -4923)
(99401105, 1, 0, 23, -129, NULL, NULL, 0),
(99401105, 1, 1, 139, 56, NULL, NULL, 0),
(99401105, 1, 2, 168, 110, NULL, NULL, 0),
(99401105, 1, 3, 145, 127, NULL, NULL, 0),
(99401105, 1, 4, 94, 129, NULL, NULL, 0),
(99401105, 1, 5, -112, 38, NULL, NULL, 0),
(99401105, 1, 6, -169, -26, NULL, NULL, 0),
(99401105, 1, 7, -166, -30, NULL, NULL, 0),
(99401105, 1, 8, -80, -97, NULL, NULL, 0);
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99401104,99401105);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99401104, 99401104, 1, 2858, '0', 11452, -4159, 5, 0, 0, 26780, 0, 'at_task_quest_area', 'Dawnstar Village - adds Light Show 90849', 0),
(99401105, 99401105, 1, 2858, '0', 11204, -4923, 10, 0, 0, 26780, 0, 'at_task_quest_area', 'Quel''Danas south-western shore - adds Protecting the Flank 89440', 0);

-- ---------------------------------------------------------------- objective creatures
-- No sniff holds these four: faction 35 (friendly placeholder) becomes 14, the stage C Void invaders' faction, and
-- ContentTuning 2718 (level 80) like the stage C invaders; health and damage stay the creature_template_difficulty rows.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (246280, 246302, 244094, 244096);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2718 WHERE `DifficultyID` = 0 AND `ContentTuningID` = 0 AND `Entry` IN (246280, 246302, 244094, 244096);

-- Spawns (Wowhead g_mapperData on UiMap 2432 through UiMapAssignment 68736; z from `.bots floors`: the village's wooden
-- deck (WMO 16412, about 3-4) where there is one, else the terrain). Phase 26780 (stage C and D, 89012 rewarded).
-- Squallfin: the Wowhead points inside the quest_poi polygon plus seven more on its shore, 30 s respawn; the Void
-- Manifestation (no Wowhead point) stands among them where the retail video shows it.
DELETE FROM `creature` WHERE `guid` BETWEEN 99401500 AND 99401599;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `VerifiedBuild`) VALUES
(99401500, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11454.70, -4098.10, 0.33, 0.0, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401501, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11459.00, -4104.50, 0.88, 1.7, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401502, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11471.80, -4123.70, 4.05, 3.4, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401503, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11488.80, -4162.10, 4.08, 5.1, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401504, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11484.60, -4162.10, 4.04, 0.52, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401505, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11454.70, -4162.10, 4.10, 2.22, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401506, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11463.20, -4181.30, 3.00, 3.92, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401507, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11467.50, -4187.70, 3.00, 5.62, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401508, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11488.80, -4213.30, 0.04, 1.04, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401509, 246302, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11484.60, -4213.30, 0.04, 2.74, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Wrecker
(99401510, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11416.30, -4091.70, 0.04, 5.1, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401511, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11424.80, -4098.10, 0.04, 0.52, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401512, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11471.80, -4123.70, 4.05, 2.22, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401513, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11459.00, -4123.70, 4.13, 3.92, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401514, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11437.60, -4123.70, 3.00, 5.62, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401515, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11501.60, -4130.10, 0.68, 1.04, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401516, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11488.80, -4136.50, -0.51, 2.74, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401517, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11441.90, -4136.50, 3.20, 4.44, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401518, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11446.20, -4142.90, 4.05, 6.14, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401519, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11484.60, -4155.70, 4.03, 1.56, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401520, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11412.00, -4155.70, 4.22, 3.26, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401521, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11424.80, -4168.50, 4.02, 4.96, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401522, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11420.60, -4168.50, 4.02, 0.38, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401523, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11463.20, -4181.30, 3.00, 2.08, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401524, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11471.80, -4187.70, 3.01, 3.78, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401525, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11488.80, -4206.90, 0.04, 5.48, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401526, 246280, 2858, 16182, 16210, '0', 26780, 0, 0, 0, 11484.60, -4213.30, 0.04, 0.9, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Twilight Saboteur
(99401540, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11313.90, -4795.70, 11.45, 2.22, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401541, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11331.00, -4802.10, 9.69, 3.92, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401542, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11339.50, -4808.50, 8.72, 5.62, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401543, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11360.80, -4821.30, 14.49, 1.04, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401544, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11335.20, -4821.30, 8.35, 2.74, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401545, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11313.90, -4821.30, 11.71, 4.44, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401546, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11339.50, -4840.50, 10.72, 6.14, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401547, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11326.70, -4840.50, 8.82, 1.56, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401548, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11305.40, -4853.30, 8.91, 3.26, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401549, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11318.20, -4898.10, 14.54, 4.96, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401550, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11345.00, -4805.00, 9.27, 0.38, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401551, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11320.00, -4810.00, 12.24, 2.08, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401552, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11310.00, -4870.00, 8.56, 3.78, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401553, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11335.00, -4860.00, 14.10, 5.48, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401554, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11280.00, -4885.00, 7.35, 0.9, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401555, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11320.00, -4825.00, 10.62, 2.6, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401556, 244094, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11350.00, -4830.00, 11.32, 4.3, 30, 4, 0, 1, NULL, NULL, NULL, NULL, 0), -- Corrupted Squallfin
(99401580, 244096, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11329.00, -4848.00, 9.79, 1.5700, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0); -- Void Manifestation

-- ---------------------------------------------------------------- Luminescent Wards (90849, credit 244520 x6)
-- Nine wards (the Wowhead points, near-duplicate pairs merged); go_quel_danas_luminescent_ward gives the credit once per
-- player per ward.
UPDATE `gameobject_template` SET `ScriptName` = 'go_quel_danas_luminescent_ward' WHERE `entry` = 553747;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99401500 AND 99401519;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401500, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11407.80, -4091.70, 0.10, 3.4, 0, 0, 0.991665, -0.128844, 30, 255, 1, '', NULL, 0),
(99401501, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11412.00, -4101.30, 0.05, 5.1, 0, 0, 0.557684, -0.830054, 30, 255, 1, '', NULL, 0),
(99401502, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11497.40, -4130.10, -0.22, 0.52, 0, 0, 0.257081, 0.966390, 30, 255, 1, '', NULL, 0),
(99401503, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11471.80, -4130.10, 4.03, 2.22, 0, 0, 0.895699, 0.444662, 30, 255, 1, '', NULL, 0),
(99401504, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11435.50, -4130.10, 3.00, 3.92, 0, 0, 0.925212, -0.379452, 30, 255, 1, '', NULL, 0),
(99401505, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11403.50, -4158.90, 1.84, 5.62, 0, 0, 0.325549, -0.945525, 30, 255, 1, '', NULL, 0),
(99401506, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11409.90, -4165.30, 4.80, 1.04, 0, 0, 0.496880, 0.867819, 30, 255, 1, '', NULL, 0),
(99401507, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11427.00, -4178.10, 4.27, 2.74, 0, 0, 0.979908, 0.199450, 30, 255, 1, '', NULL, 0),
(99401508, 553747, 2858, 16182, 16210, '0', 0, 26780, 0, -1, 11486.70, -4213.30, 0.04, 4.44, 0, 0, 0.796565, -0.604552, 30, 255, 1, '', NULL, 0);
