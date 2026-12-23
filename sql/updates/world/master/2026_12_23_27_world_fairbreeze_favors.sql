-- A village quest's creatures, objects and credits: the neutral and hostile strays, the citizens to help and the dropped books
DELETE FROM `creature` WHERE `guid` BETWEEN 99870000 AND 99870069;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99870000, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7277.13, -3998.67, 88.5507, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870001, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7176.7, -3998.67, 103.092, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870002, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7390.12, -4036.32, 64.1322, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870003, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7339.9, -4055.15, 64.3628, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870004, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7176.7, -4055.15, 108.552, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870005, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7402.68, -4073.98, 64.5017, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870006, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7239.47, -4111.64, 101.165, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870007, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7277.13, -4130.47, 88.9969, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870008, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7377.57, -4149.3, 68.4897, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870009, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7302.24, -4186.96, 89.0922, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870010, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7340.26, -4254.71, 82.1331, 0.190671, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870011, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7226.92, -4224.62, 92.0664, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870012, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7314.8, -4299.93, 90.0071, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870013, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7264.58, -4299.93, 88.4531, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870014, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7252.03, -4356.42, 112.16, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870015, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7239.47, -4375.25, 112.965, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870016, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7429.53, -4095.62, 61.0935, 4.64397, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870017, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7442.38, -4120.3, 59.3673, 4.14796, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870018, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7383.48, -4191.15, 70.6208, 4.0972, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870019, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7286.4, -4277.84, 87.0889, 4.44972, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870020, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7253.56, -4254.67, 88.3464, 2.43439, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870021, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7207.78, -4230.87, 99.6561, 2.56362, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870022, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7193.24, -4176.1, 104.686, 0.391451, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870023, 237399, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7245.43, -4119.2, 95.9826, 2.25919, 300, 25, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870024, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7440.34, -4073.98, 54.7604, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870025, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7359.65, -4068.64, 64.4109, 0.140074, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870026, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7302.24, -4092.81, 90.0379, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870027, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7390.12, -4130.47, 66.0545, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870028, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7239.47, -4130.47, 92.8779, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870029, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7390.12, -4149.3, 67.2743, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870030, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7318.02, -4165.57, 89.0957, 2.2044, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870031, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7239.14, -4161.83, 84.4022, 4.03468, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870032, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7289.69, -4186.96, 88.8764, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870033, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7252.03, -4243.44, 87.1146, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870034, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7314.8, -4299.93, 90.0071, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870035, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7239.47, -4299.93, 87.9329, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870036, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7252.03, -4356.42, 112.16, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870037, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7214.36, -4356.42, 118.021, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870038, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7231.11, -4178.96, 84.4091, 1.04781, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870039, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7332.27, -4126.65, 89.0963, 3.95348, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870040, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7333.97, -4180, 89.0963, 4.52616, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870041, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7325, -4061.25, 88.3126, 5.42466, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870042, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7309.35, -4232.2, 84.6079, 3.85326, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870043, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7246.15, -4239.12, 96.7021, 2.4843, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870044, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7315.07, -4166.66, 89.0957, 1.20526, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870045, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7313.17, -4163.27, 89.0963, 0.016294, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870046, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7255.75, -4150.31, 84.4191, 6.27151, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870047, 237400, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7260.59, -4152.84, 84.478, 2.15113, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870048, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7390.12, -4017.49, 64.1322, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870049, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7390.12, -4073.98, 64.1322, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870050, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7329.43, -4131.36, 89.0956, 1.29866, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870051, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7377.57, -4168.13, 69.6564, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870052, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7303.96, -4225.29, 85.2559, 0.272219, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870053, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7214.36, -4205.79, 95.2526, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870054, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7327.35, -4243.44, 81.752, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870055, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7269.27, -4262.11, 86.2584, 0.748155, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870056, 237407, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7214.36, -4318.76, 117.316, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870057, 242512, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7331.04, -3998.9, 71.3949, 3.23388, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870058, 242512, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7257, -4153.42, 84.4401, 0.549184, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870059, 242512, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7304.52, -4203.17, 86.5577, 2.42268, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870060, 242513, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7390.12, -4017.49, 64.1322, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870061, 242513, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7358.39, -4045.89, 64.4121, 5.08658, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870062, 242513, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7402.68, -4111.64, 64.078, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870063, 242513, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7258.11, -4169.22, 84.5669, 4.30297, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870064, 242513, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7327.35, -4168.13, 89.0922, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870065, 243958, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7284.56, -4237.08, 87.3282, 1.64454, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870066, 243960, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7283.86, -4235.81, 87.2037, 4.84975, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870067, 244042, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7313.61, -4150.1, 100.291, 1.76802, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870068, 244060, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7277.13, -4130.47, 88.9969, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99870069, 244060, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7289.69, -4149.3, 89.0922, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99870000 AND 99870004;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99870000, 536899, 0, 0, 0, '0', 0, 0, 0, -1, 7343.6, -4069.88, 88.3522, 5.26495, 0, 0, -0.487407, 0.873175, 300, 255, 1, '', NULL, 0),
(99870001, 536899, 0, 0, 0, '0', 0, 0, 0, -1, 7344.56, -4067.67, 88.3522, 3.6054, 0, 0, -0.97323, 0.229832, 300, 255, 1, '', NULL, 0),
(99870002, 536899, 0, 0, 0, '0', 0, 0, 0, -1, 7340.75, -4069.79, 88.3522, 5.88856, 0, 0, -0.196037, 0.980597, 300, 255, 1, '', NULL, 0),
(99870003, 536899, 0, 0, 0, '0', 0, 0, 0, -1, 7341.87, -4067.53, 88.3522, 4.12219, 0, 0, -0.882191, 0.470891, 300, 255, 1, '', NULL, 0),
(99870004, 536899, 0, 0, 0, '0', 0, 0, 0, -1, 7339.48, -4068.63, 88.3522, 4.12219, 0, 0, -0.882191, 0.470891, 300, 255, 1, '', NULL, 0);

-- Hostile wyrms and hawkstriders, neutral lynxes
UPDATE `creature_template` SET `faction` = 190 WHERE `entry` IN (237399, 237407, 242513, 244060);
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (237400, 242512);

-- Level scaling and combat values
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.06, `ManaModifier` = 0.4, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 237399 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.075, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 237400 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 237407 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.075, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 242512 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 242513 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.12, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 243958 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.06, `ManaModifier` = 0.4, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 243960 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.06, `ManaModifier` = 0.4, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 244042 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 244060 AND `DifficultyID` = 0;

-- The two citizens helped by a word: each counts once, towards the citizens helped and its own optional objective
UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` IN (243960, 244042);
DELETE FROM `creature_template_addon` WHERE `entry` = 243960;
INSERT INTO `creature_template_addon` (`entry`, `StandState`, `SheathState`) VALUES (243960, 7, 1);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (243960, 244042) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(243960, 0, 0, 1, 64, 100, 33, 237406, 7, 'Injured Pet - On Gossip Hello - Credit Citizen Helped'),
(243960, 0, 1, 2, 61, 100, 33, 243958, 7, 'Injured Pet - Linked - Credit Own Objective'),
(243960, 0, 2, 0, 61, 100, 72, 0, 7, 'Injured Pet - Linked - Close Gossip'),
(244042, 0, 0, 1, 64, 100, 33, 237406, 7, 'Mr. Fluff - On Gossip Hello - Credit Citizen Helped'),
(244042, 0, 1, 2, 61, 100, 33, 244042, 7, 'Mr. Fluff - Linked - Credit Own Objective'),
(244042, 0, 2, 0, 61, 100, 72, 0, 7, 'Mr. Fluff - Linked - Close Gossip');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` IN (243960, 244042) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 243960, 0, 0, 48, 0, 461538, 0, 0, 'Injured Pet - Gossip Hello while not yet helped'),
(22, 1, 244042, 0, 0, 48, 0, 461566, 0, 0, 'Mr. Fluff - Gossip Hello while not yet helped');

-- The books: the fifth one counts one citizen helped, from the quest's own script
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES (86739, 'SmartQuest') ON DUPLICATE KEY UPDATE `ScriptName` = 'SmartQuest';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 86739 AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(86739, 5, 0, 0, 48, 100, 461548, 33, 237406, 7, 'Fairbreeze Favors - On All Books Collected - Credit Citizen Helped');
