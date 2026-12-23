-- A town assault's quest giver, hostile creatures, citizens to rescue and objects to destroy
DELETE FROM `creature` WHERE `guid` BETWEEN 99896000 AND 99896199;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99896000, 236686, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5790.09, -4346.06, 91.89, 0, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896001, 236627, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5942.53, -4372.48, 106.698, 3.77644, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896002, 236627, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 6059.38, -4394.08, 88.86, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896003, 236627, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5996.61, -4394.08, 92.4454, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896004, 236627, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5829.07, -4420.4, 97.0017, 3.35998, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896005, 236627, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5812.43, -4434.46, 94.1114, 5.68771, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896006, 236627, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5914.65, -4461.05, 112.321, 4.3197, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896007, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 6089.96, -4332.17, 77.0281, 5.98766, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896008, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 6066.06, -4340.05, 79.6634, 2.69423, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896009, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 6046.82, -4356.42, 77.0257, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896010, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5873.36, -4366.42, 107.377, 5.77974, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896011, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5821.13, -4376.28, 94.5786, 3.5088, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896012, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5927.02, -4354.9, 106.797, 4.10281, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896013, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5980.92, -4445.41, 98.4477, 5.39634, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896014, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5840.32, -4412.45, 98.9949, 4.64075, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896015, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 6034.99, -4443.52, 91.0468, 4.83861, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896016, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5806.56, -4442.87, 94.327, 4.0297, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896017, 236628, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5897.38, -4471.43, 113.674, 4.59488, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896018, 236631, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 6071.88, -4343.92, 79.5581, 4.45982, 60, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896019, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5871.06, -4318.76, 111.105, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896020, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5858.51, -4318.76, 111.105, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896021, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6016.06, -4357.71, 77.1706, 0.645958, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896022, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5813.59, -4352.87, 92.1295, 0.870779, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896023, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5946.39, -4375.25, 106.694, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896024, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5874.55, -4425.7, 104.014, 2.45936, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896025, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5946.39, -4450.57, 103.162, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896026, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6082.23, -4372.49, 77.3018, 2.11725, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896027, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6082.57, -4369.82, 77.5648, 4.4064, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896028, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6051, -4363.54, 77.7151, 1.51795, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896029, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6049.21, -4360.72, 77.6417, 6.05878, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896030, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6045.15, -4339.72, 77.0284, 0.723511, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896031, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6046.38, -4339.17, 77.0284, 3.56007, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896032, 236683, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6017.55, -4356.59, 76.737, 3.78755, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896033, 236777, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5919.59, -4491.57, 115.904, 2.17332, 60, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896034, 241678, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5833.4, -4394.08, 96.9682, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896035, 241678, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5933.83, -4412.91, 103.878, 5.22713, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896036, 241678, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5978.22, -4448.9, 98.4477, 1.69562, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896037, 241678, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5799.98, -4443.36, 94.291, 4.49319, 300, 15, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896038, 241723, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5924.52, -4343, 107.035, 4.87087, 60, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896039, 245801, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5946.39, -4412.91, 103.192, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896040, 245802, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5985.73, -4454.72, 98.4471, 2.06764, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896041, 245803, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5921.28, -4412.91, 104.07, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896042, 245805, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 5945.78, -4363.17, 108.668, 0.472992, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896043, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5932.26, -4483.76, 113.674, 2.41322, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896044, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5991.37, -4449.05, 98.4535, 2.79625, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896045, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6026.64, -4459.3, 91.0468, 0.714119, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896046, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6067.23, -4348.94, 79.5587, 0.822807, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896047, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6091.56, -4301.24, 80.6878, 4.24261, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896048, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5952.51, -4365.48, 108.668, 3.33445, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896049, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5912.81, -4352.21, 107.57, 5.61289, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896050, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5895.66, -4354.01, 107.376, 3.90102, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896051, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5870.87, -4326.12, 111.183, 0.982295, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896052, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5790.45, -4378.61, 92.6975, 0.72746, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896053, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5811.83, -4345.98, 92.1489, 5.72652, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99896054, 246029, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 5793.35, -4462.37, 94.1828, 1.15369, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99896000 AND 99896199;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99896100, 506623, 0, 0, 0, '0', 0, 0, 0, -1, 5804.37, -4375.22, 92.6366, 1.7506, 0, 0, -0.767736, -0.640767, 300, 255, 1, '', NULL, 0),
(99896101, 506624, 0, 0, 0, '0', 0, 0, 0, -1, 5889.89, -4318.76, 111.107, 4.12203, 0, 0, -0.88223, 0.470819, 300, 255, 1, '', NULL, 0),
(99896102, 506624, 0, 0, 0, '0', 0, 0, 0, -1, 5948.74, -4367.36, 108.669, 4.12203, 0, 0, -0.88223, 0.470819, 300, 255, 1, '', NULL, 0),
(99896103, 506624, 0, 0, 0, '0', 0, 0, 0, -1, 6078.21, -4365.83, 77.0257, 4.12203, 0, 0, -0.88223, 0.470819, 300, 255, 1, '', NULL, 0),
(99896104, 506624, 0, 0, 0, '0', 0, 0, 0, -1, 6034.27, -4450.57, 91.0437, 4.12203, 0, 0, -0.88223, 0.470819, 300, 255, 1, '', NULL, 0),
(99896105, 506624, 0, 0, 0, '0', 0, 0, 0, -1, 5902.45, -4497.64, 113.674, 4.12203, 0, 0, -0.88223, 0.470819, 300, 255, 1, '', NULL, 0),
(99896106, 536306, 0, 0, 0, '0', 0, 0, 0, -1, 5787.75, -4345.89, 92.1033, 5.55633, 0, 0, -0.35548, 0.934684, 300, 255, 1, '', NULL, 0);

-- Hostile attackers
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (236627, 236628, 236631, 236777, 241678, 241723, 245801, 245802, 245803, 245805);

-- Level scaling and combat values
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 236627 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 236628 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.3, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 236631 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.3, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 236777 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.045, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 241678 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.3, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 241723 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 245801 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 245802 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 245803 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.15, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 245805 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.12, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 236683 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthScalingExpansion` = 11, `HealthModifier` = 0.12, `ManaModifier` = 1, `ArmorModifier` = 1, `DamageModifier` = 0.1 WHERE `Entry` = 246029 AND `DifficultyID` = 0;

-- Citizens: a word rescues one, once, only for a player who is rescuing them; the citizen then leaves and returns later
UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` IN (236683, 246029);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (236683, 246029) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(236683, 0, 0, 1, 64, 100, 0, 0, 33, 241693, 0, 7, 'Citizen - On Gossip Hello - Credit Citizen Rescued'),
(236683, 0, 1, 2, 61, 100, 0, 0, 72, 0, 0, 7, 'Citizen - Linked - Close Gossip'),
(236683, 0, 2, 0, 61, 100, 0, 0, 41, 500, 60, 1, 'Citizen - Linked - Despawn And Respawn'),
(246029, 0, 0, 1, 64, 100, 0, 0, 33, 241693, 0, 7, 'Nervous Citizen - On Gossip Hello - Credit Citizen Rescued'),
(246029, 0, 1, 2, 61, 100, 0, 0, 72, 0, 0, 7, 'Nervous Citizen - Linked - Close Gossip'),
(246029, 0, 2, 0, 61, 100, 0, 0, 41, 500, 60, 1, 'Nervous Citizen - Linked - Despawn And Respawn');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` IN (236683, 246029) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 236683, 0, 0, 9, 0, 90493, 0, 0, 'Citizen - Gossip Hello while the rescue quest is incomplete'),
(22, 1, 246029, 0, 0, 9, 0, 90493, 0, 0, 'Nervous Citizen - Gossip Hello while the rescue quest is incomplete');
