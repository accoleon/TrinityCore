-- Item 1091: Quel'Danas intro stage C (86806 Luminous Wings, 86807 The Gate, 91274 Severing the Void, 86834 Voidborn
-- Banishing, 86811 Ethereal Eradication, 86848 Light's Arsenal), stage C of item 1046.
-- creature guids 99400850..99400893, areatrigger ids 99401101 and 99401102.
-- Heights (.bots walkprobe, Quel'Danas ADT terrain, no WMO at these points): the Silver Landing 17.69, North Gate
-- 19.1, sentinels and the Pylon on the terrain, the sentinel 246239 under the bridge on the terrain (4.36, the bridge
-- deck is the vmap 18.40). The Void invaders, the civilians and the sea: the Thalassian Strait terrain is -37..-42
-- (sea floor); the invaders hover at 20/8 and the civilians at 1 with the floating static flag set (no map
-- liquid height was read: lift them if the client shows them under the surface).
-- Vehicle 240226: VehicleId 8831 is the Vehicle.db2 row with one seat 25037 (no gravity, CAN_CONTROL, CAN_ATTACK, CAN_CAST, exit, ride
-- anim 91). No source holds the retail creature_template.VehicleId; 8831 is the row whose seat has CAN_CAST and VehicleAbilityDisplay 1 (every spell-bearing controllable TDB vehicle has both; 8918 and 8911 lack ability display).
SET @CGUID := 99400850;

-- ---------------------------------------------------------------- phases
-- 26780: stage C and D content (sniff rows) from A Safe Path 89012 rewarded on (the end is stage D's).
-- 26783: Lor'themar (86806 giver/ender) and Arator (86807 giver) on the Silver Landing: 89012 rewarded and 86806 not
-- rewarded, or 86806 rewarded and 86807 not yet taken.
-- 26784: Turalyon 236974 (86807 ender) and Arator 236964 (91274/86834 giver) at the North Gate.
DELETE FROM `phase_area` WHERE `PhaseId` IN (26780,26783,26784) AND `AreaId` = 16182;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16182, 26780, 'Quel''Danas stage C and D content: A Safe Path 89012 rewarded'),
(16182, 26783, 'Silver Landing, Luminous Wings 86806 and The Gate 86807 givers'),
(16182, 26784, 'North Gate, The Gate 86807 ender and Severing the Void 91274 / Voidborn Banishing 86834 giver');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` IN (26780,26783,26784) AND `SourceEntry` = 16182;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 26780, 16182, 0, 0, 47, 0, 89012, 64, 0, '', 0, 0, 0, '', 'Apply Phase 26780 if quest 89012 state mask 64'),
(26, 26783, 16182, 0, 0, 47, 0, 89012, 64, 0, '', 0, 0, 0, '', 'Apply Phase 26783 if quest 89012 state mask 64'),
(26, 26783, 16182, 0, 0, 47, 0, 86806, 43, 0, '', 0, 0, 0, '', 'Apply Phase 26783 if quest 86806 state mask 43 (not rewarded)'),
(26, 26783, 16182, 0, 1, 47, 0, 86806, 64, 0, '', 0, 0, 0, '', 'Apply Phase 26783 if quest 86806 state mask 64'),
(26, 26783, 16182, 0, 1, 47, 0, 86807, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26783 if quest 86807 state mask 1'),
(26, 26784, 16182, 0, 0, 47, 0, 86807, 10, 0, '', 0, 0, 0, '', 'Apply Phase 26784 if quest 86807 state mask 10'),
(26, 26784, 16182, 0, 1, 47, 0, 86807, 64, 0, '', 0, 0, 0, '', 'Apply Phase 26784 if quest 86807 state mask 64'),
(26, 26784, 16182, 0, 1, 47, 0, 91274, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26784 if quest 91274 state mask 1'),
(26, 26784, 16182, 0, 2, 47, 0, 86807, 64, 0, '', 0, 0, 0, '', 'Apply Phase 26784 if quest 86807 state mask 64'),
(26, 26784, 16182, 0, 2, 47, 0, 86834, 1, 0, '', 0, 0, 0, '', 'Apply Phase 26784 if quest 86834 state mask 1');

-- ---------------------------------------------------------------- spawns
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND 99400999;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `VerifiedBuild`) VALUES
(99400850, 236961, 2858, 16182, 0, '0', 26783, 0, 0, 0, 10754.73, -4255.57, 17.69, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lor'themar Theron, Silver Landing (86806 giver and ender)
(99400851, 243091, 2858, 16182, 0, '0', 26783, 0, 0, 0, 10757.50, -4252.50, 17.69, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Arator (86807 giver)
(99400852, 237221, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10726.00, -4246.00, 17.69, 0.0000, 15, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Empowered Dragonhawk (86806 spellclick)
(99400853, 237221, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10722.00, -4250.00, 17.69, 0.0000, 15, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Empowered Dragonhawk (86806 spellclick)
(99400854, 237221, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10722.00, -4242.00, 17.69, 0.0000, 15, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Empowered Dragonhawk (86806 spellclick)
(99400855, 236974, 2858, 16182, 0, '0', 26784, 0, 0, 0, 11127.50, -4252.50, 19.17, 5.5000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- High Exarch Turalyon at the North Gate (86807 ender)
(99400856, 236964, 2858, 16182, 0, '0', 26784, 0, 0, 0, 11134.00, -4258.00, 19.09, 2.3000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Arator at the North Gate (91274 and 86834 giver)
(99400857, 246245, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11204.00, -4304.00, 16.85, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Quel'Danas Sentinel (91274 spellclick)
(99400858, 246255, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11286.00, -4177.00, 5.61, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Quel'Danas Sentinel (91274 spellclick)
(99400859, 246251, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11422.00, -4292.00, 7.62, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Quel'Danas Sentinel (91274 spellclick)
(99400860, 246239, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11337.00, -4318.00, 4.36, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Quel'Danas Sentinel (91274 spellclick)
(99400861, 246227, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11210.00, -4355.00, 6.27, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Quel'Danas Sentinel (91274 spellclick)
(99400862, 246317, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11212.00, -4352.00, 6.48, 0.0000, 120, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Void-Breach Pylon (91274 destroy)
(99400863, 240598, 2858, 16182, 0, '0', 26780, 0, 0, 0, 11332.00, -4116.00, 4.78, 0.0000, 120, 8, 0, 1, NULL, NULL, NULL, NULL, 0), -- Latrunculon (86834 kill)
(99400864, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10310.00, -4015.00, 20.00, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400865, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10310.00, -3987.00, 8.00, 0.7000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400866, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10310.00, -3959.00, 20.00, 1.4000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400867, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10310.00, -3931.00, 8.00, 2.1000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400868, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10310.00, -3903.00, 20.00, 2.8000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400869, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10338.00, -4015.00, 8.00, 3.5000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400870, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10338.00, -3987.00, 20.00, 4.2000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400871, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10338.00, -3959.00, 8.00, 4.9000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400872, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10338.00, -3931.00, 20.00, 5.6000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400873, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10338.00, -3903.00, 8.00, 0.0200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400874, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10366.00, -4015.00, 20.00, 0.7200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400875, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10366.00, -3987.00, 8.00, 1.4200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400876, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10366.00, -3959.00, 20.00, 2.1200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400877, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10366.00, -3931.00, 8.00, 2.8200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400878, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10366.00, -3903.00, 20.00, 3.5200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400879, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10394.00, -4015.00, 8.00, 4.2200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400880, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10394.00, -3987.00, 20.00, 4.9200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400881, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10394.00, -3959.00, 8.00, 5.6200, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400882, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10394.00, -3931.00, 20.00, 0.0400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400883, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10394.00, -3903.00, 8.00, 0.7400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400884, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10422.00, -4015.00, 20.00, 1.4400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400885, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10422.00, -3987.00, 8.00, 2.1400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400886, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10422.00, -3959.00, 20.00, 2.8400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400887, 241807, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10422.00, -3931.00, 8.00, 3.5400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Umbral Slickette (86806 Void Invader)
(99400888, 240263, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10422.00, -3903.00, 20.00, 4.2400, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Voidborn Soarling (86806 Void Invader)
(99400889, 241790, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10406.00, -3959.00, 1.00, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Distressed civilian (86806 Grappling Rope)
(99400890, 241810, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10378.38, -3920.97, 1.00, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Distressed civilian (86806 Grappling Rope)
(99400891, 241817, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10333.67, -3935.45, 1.00, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Distressed civilian (86806 Grappling Rope)
(99400892, 241818, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10333.59, -3982.45, 1.00, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Distressed civilian (86806 Grappling Rope)
(99400893, 241819, 2858, 16182, 0, '0', 26780, 0, 0, 0, 10378.26, -3997.07, 1.00, 0.0000, 60, 0, 0, 0, NULL, NULL, NULL, NULL, 0); -- Distressed civilian (86806 Grappling Rope)
-- The sniff's second The Wasting (next to Turalyon in the harbor) is not a stage C fight: move it to the stage D phase.
UPDATE `creature` SET `PhaseId` = 26781 WHERE `guid` = 99400113 AND `id` = 240600;

-- ---------------------------------------------------------------- creature templates
-- hostile mobs (stage B's pattern: faction 14, level scaling 2718)
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (238186,245706,245707,240892,240598,240600,240601,240263,241807,246317);
-- the Void-Breach Pylon is not attackable until the 5th sentinel is activated (91274 order)
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 0x100 WHERE `entry` = 246317;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2718 WHERE `DifficultyID` = 0 AND `ContentTuningID` = 0 AND `Entry` IN (238186,245706,245707,240892,240598,240600,240601,240263,241807,246317);
-- the Void invaders (credit 242505) and the Distressed civilians hover (static flag floating)
UPDATE `creature_template` SET `KillCredit1` = 242505 WHERE `entry` IN (240263,241807);
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x20000000 WHERE `DifficultyID` = 0 AND `Entry` IN (240263,241807,241790,241810,241817,241818,241819);
-- quest givers and enders
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (236961,243091,236964,236974,236978,237253);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (246227,246239,246245,246251,246255);
-- spellclick: dragonhawk 237221 (86806) and the five sentinels (91274)
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN (237221,246227,246239,246245,246251,246255);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (237221,246227,246239,246245,246251,246255);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (237221, 1224696, 1, 0), (246227, 1224587, 1, 0), (246239, 1224587, 1, 0), (246245, 1224587, 1, 0), (246251, 1224587, 1, 0), (246255, 1224587, 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (237221,246227,246239,246245,246251,246255);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 237221, 1224696, 0, 0, 47, 0, 86806, 8, 0, '', 0, 0, 0, '', 'Spellclick only with Luminous Wings 86806 in progress'),
(18, 246227, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 0, 0, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246239, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 0, 0, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246245, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 0, 0, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246251, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 0, 0, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246255, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 0, 0, 0, '', 'Spellclick only with Severing the Void 91274 in progress');
-- the vehicle: Empowered Dragonhawk 240226 (summoned by spell 1224705 with SummonProperties 6285)
UPDATE `creature_template` SET `VehicleId` = 8831, `ScriptName` = 'npc_quel_danas_empowered_dragonhawk' WHERE `entry` = 240226;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2718 WHERE `DifficultyID` = 0 AND `Entry` = 240226 AND `ContentTuningID` = 0;
DELETE FROM `creature_template_spell` WHERE `CreatureID` = 240226;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES (240226, 0, 1224774, 0), (240226, 1, 1227927, 0), (240226, 2, 1227878, 0);
-- Summon Sunwell Dragonhawk 1224705 (SUMMON, dest target 17 = spell_target_position): the dragonhawk appears in the air
-- above the Silver Landing dragonhawks; spell 173426 (Ride Vehicle, from the effect value) seats the clicker.
-- SummonProperties 6285: the effect value 173426 is the ride spell (Ride Vehicle), so the summoner is seated in the vehicle.
DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId` = 6285;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES (6285, 4);
DELETE FROM `spell_target_position` WHERE `ID` = 1224705 AND `EffectIndex` = 0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES (1224705, 0, 0, 2858, 10726.0, -4246.0, 22.0, 2.4260, 0);

-- ---------------------------------------------------------------- Grappling Rope 1227927 (vehicle spell)
-- target 8 (units around the destination) takes the Distressed civilians; the script credits 241823 and the civilian
DELETE FROM `spell_script_names` WHERE `spell_id` = 1227927;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (1227927, 'spell_quel_danas_grappling_rope');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 1227927;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 1227927, 0, 0, 31, 0, 3, 241790, 0, '', 0, 0, 0, '', 'Grappling Rope target: Distressed civilian 241790'),
(13, 1, 1227927, 0, 1, 31, 0, 3, 241810, 0, '', 0, 0, 0, '', 'Grappling Rope target: Distressed civilian 241810'),
(13, 1, 1227927, 0, 2, 31, 0, 3, 241817, 0, '', 0, 0, 0, '', 'Grappling Rope target: Distressed civilian 241817'),
(13, 1, 1227927, 0, 3, 31, 0, 3, 241818, 0, '', 0, 0, 0, '', 'Grappling Rope target: Distressed civilian 241818'),
(13, 1, 1227927, 0, 4, 31, 0, 3, 241819, 0, '', 0, 0, 0, '', 'Grappling Rope target: Distressed civilian 241819');

-- ---------------------------------------------------------------- quest chain (QuestLineXQuest line 5811 order)
-- 89012 -> 86806 -> 86807 -> 91274 and 86834 (both) -> 86811 -> 86848 taken while 86811 is taken or done
DELETE FROM `quest_template_addon` WHERE `ID` IN (86806,86807,91274,86834);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (86806, 89012), (86807, 86806), (91274, 86807), (86834, 86807);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` IN (86811, 86848);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(19, 0, 86811, 0, 0, 8, 0, 91274, 0, 0, '', 0, 0, 0, '', 'Ethereal Eradication: Severing the Void rewarded'),
(19, 0, 86811, 0, 0, 8, 0, 86834, 0, 0, '', 0, 0, 0, '', 'Ethereal Eradication: Voidborn Banishing rewarded'),
(19, 0, 86848, 0, 0, 47, 0, 86811, 74, 0, '', 0, 0, 0, '', 'Light''s Arsenal: Ethereal Eradication taken or rewarded');
DELETE FROM `creature_queststarter` WHERE `quest` IN (86806,86807,91274,86834,86811,86848);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES (236961, 86806, 0), (243091, 86807, 0), (236964, 91274, 0), (236964, 86834, 0), (236978, 86811, 0), (237253, 86848, 0);

-- ---------------------------------------------------------------- Light's Arsenal: the weapon pickups (86848)
-- The floating weapon creature is the click target (retail: its tooltip names the weapon and the cursor is the interact
-- cursor; the creature catches the mouse, so a client never reaches the plaque beneath it). Each weapon is a spellclick:
-- the clicker casts the weapon ability (aura-4 self dummy) on itself, and the creature's SmartAI on spellclick (the
-- invoker is the clicker) casts 1226382 (credit 240919, Weapons collected) and gives the weapon item (the hidden
-- 86848 item objective). The item objectives carry QUEST_OBJECTIVE_FLAG_2_QUEST_BOUND_ITEM (Flags2 1): the item only
-- counts the objective and is never stored in the bags, so the click conditions read that objective (progress 0)
-- rather than the item: 86848 in progress and the weapon's item objective not yet counted.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216, `AIName` = 'SmartAI' WHERE `entry` IN (240915,240921,240950,240958,240963,240965,241012);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (240915,240921,240950,240958,240963,240965,241012);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (240915, 1226216, 3, 0), (240921, 1226232, 3, 0), (240950, 1226304, 3, 0), (240958, 1226316, 3, 0), (240963, 1226342, 3, 0), (240965, 1226351, 3, 0), (241012, 1226491, 3, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (240915,240921,240950,240958,240963,240965,241012);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 240915, 1226216, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Infinity Blades: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 240915, 1226216, 0, 0, 48, 0, 459773, 0, 0, '', 0, 0, 0, '', 'Infinity Blades: spellclick only while objective 459773 (weapon item 238844) is 0'),
(18, 240921, 1226232, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Cosmic Infuser: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 240921, 1226232, 0, 0, 48, 0, 459774, 0, 0, '', 0, 0, 0, '', 'Cosmic Infuser: spellclick only while objective 459774 (weapon item 238842) is 0'),
(18, 240950, 1226304, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Devastation: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 240950, 1226304, 0, 0, 48, 0, 459777, 0, 0, '', 0, 0, 0, '', 'Devastation: spellclick only while objective 459777 (weapon item 238843) is 0'),
(18, 240958, 1226316, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Netherstrand Longbow: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 240958, 1226316, 0, 0, 48, 0, 459771, 0, 0, '', 0, 0, 0, '', 'Netherstrand Longbow: spellclick only while objective 459771 (weapon item 238846) is 0'),
(18, 240963, 1226342, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Staff of Disintegration: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 240963, 1226342, 0, 0, 48, 0, 459772, 0, 0, '', 0, 0, 0, '', 'Staff of Disintegration: spellclick only while objective 459772 (weapon item 238845) is 0'),
(18, 240965, 1226351, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Warp Slicer: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 240965, 1226351, 0, 0, 48, 0, 459758, 0, 0, '', 0, 0, 0, '', 'Warp Slicer: spellclick only while objective 459758 (weapon item 238807) is 0'),
(18, 241012, 1226491, 0, 0, 47, 0, 86848, 8, 0, '', 0, 0, 0, '', 'Scourgebane: spellclick only with Light''s Arsenal 86848 in progress'),
(18, 241012, 1226491, 0, 0, 48, 0, 459781, 0, 0, '', 0, 0, 0, '', 'Scourgebane: spellclick only while objective 459781 (weapon item 238890) is 0');
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (240915,240921,240950,240958,240963,240965,241012);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `comment`) VALUES
(240915, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Infinity Blades: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240915, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238844, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Infinity Blades: linked - the clicker gets the weapon item 238844 (86848 item objective)'),
(240921, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Cosmic Infuser: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240921, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238842, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Cosmic Infuser: linked - the clicker gets the weapon item 238842 (86848 item objective)'),
(240950, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Devastation: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240950, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238843, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Devastation: linked - the clicker gets the weapon item 238843 (86848 item objective)'),
(240958, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Netherstrand Longbow: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240958, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238846, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Netherstrand Longbow: linked - the clicker gets the weapon item 238846 (86848 item objective)'),
(240963, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Staff of Disintegration: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240963, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238845, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Staff of Disintegration: linked - the clicker gets the weapon item 238845 (86848 item objective)'),
(240965, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Warp Slicer: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240965, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238807, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Warp Slicer: linked - the clicker gets the weapon item 238807 (86848 item objective)'),
(241012, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 85, 1226382, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scourgebane: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(241012, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 56, 238890, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scourgebane: linked - the clicker gets the weapon item 238890 (86848 item objective)');
-- The plaques beneath the weapons (display 19468, lore plaque) are not a click path: their sniff template (type 9
-- text, page Data0, material 5) is restored, and GO_FLAG_NOT_SELECTABLE keeps the client from picking them.
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10012, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553835; -- Infinity Blades
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10014, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553839; -- Devastation
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10015, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553846; -- Warp Slicer
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10016, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553848; -- Staff of Disintegration
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10013, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553851; -- Scourgebane
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10017, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553852; -- Cosmic Infuser
UPDATE `gameobject_template` SET `type` = 9, `Data0` = 10019, `Data1` = 0, `Data2` = 5, `Data3` = 0, `Data4` = 0, `Data5` = 0, `Data6` = 0, `Data7` = 0, `Data8` = 0, `Data9` = 0, `Data10` = 0, `AIName` = '' WHERE `entry` = 553910; -- Netherstrand Longbow
UPDATE `gameobject` SET `spawntimesecs` = 7200 WHERE `guid` BETWEEN 99401025 AND 99401067 AND `id` IN (553835,553839,553846,553848,553851,553852,553910);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (553835,553839,553846,553848,553851,553852,553910);
DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN (553835,553839,553846,553848,553851,553852,553910);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (553835,553839,553846,553848,553851,553852,553910) AND `SourceId` = 1;
DELETE FROM `gameobject_template_addon` WHERE `entry` IN (553835,553839,553846,553848,553851,553852,553910);
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES (553835, 0, 16), (553839, 0, 16), (553846, 0, 16), (553848, 0, 16), (553851, 0, 16), (553852, 0, 16), (553910, 0, 16);
-- Translocation Portals 540373 (middle floor to the top floor) and 540376 (top floor back), spells 1235253 / 1235254
-- (Effect 252 teleport, target 17 = spell_target_position). The destinations are the portal GO's own landing spot.
-- 1235253 lands on the top floor 3 yd west of the down portal 540376, where the floor's collision, the Orb of
-- Translocation's floor and the navmesh are (vmap 48.33, gameobject floor 48.13, a polygon at 48.5); the top floor's
-- edge lies at x ~11462, and a landing at (11461.5, -4371.0) is over the open well, whose ground is z 19.7 (item 1150).
DELETE FROM `spell_target_position` WHERE (`ID` = 1235253 AND `EffectIndex` = 1) OR (`ID` = 1235254 AND `EffectIndex` = 0);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(1235253, 1, 0, 2858, 11464.6, -4371.4, 48.34, 4.0516, 0),
(1235254, 0, 0, 2858, 11456.0, -4364.5, 29.4, 0.4637, 0);

-- ---------------------------------------------------------------- sentinels (91274)
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (246227,246239,246245,246251,246255);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `comment`) VALUES
(246227, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246247, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'On spellclick - credit 246247 (Sentinels activated)'),
(246227, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246227, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Linked - credit of the sentinel itself'),
(246227, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Linked - despawn, respawn after 60 s'),
(246227, 0, 3, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 144, 0, 0, 0, 0, 0, 0, 9, 246317, 0, 300, 0, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246239, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246247, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'On spellclick - credit 246247 (Sentinels activated)'),
(246239, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246239, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Linked - credit of the sentinel itself'),
(246239, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Linked - despawn, respawn after 60 s'),
(246239, 0, 3, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 144, 0, 0, 0, 0, 0, 0, 9, 246317, 0, 300, 0, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246245, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246247, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'On spellclick - credit 246247 (Sentinels activated)'),
(246245, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246245, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Linked - credit of the sentinel itself'),
(246245, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Linked - despawn, respawn after 60 s'),
(246245, 0, 3, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 144, 0, 0, 0, 0, 0, 0, 9, 246317, 0, 300, 0, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246251, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246247, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'On spellclick - credit 246247 (Sentinels activated)'),
(246251, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246251, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Linked - credit of the sentinel itself'),
(246251, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Linked - despawn, respawn after 60 s'),
(246251, 0, 3, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 144, 0, 0, 0, 0, 0, 0, 9, 246317, 0, 300, 0, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246255, 0, 0, 1, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246247, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'On spellclick - credit 246247 (Sentinels activated)'),
(246255, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 246255, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Linked - credit of the sentinel itself'),
(246255, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2500, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Linked - despawn, respawn after 60 s'),
(246255, 0, 3, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 144, 0, 0, 0, 0, 0, 0, 9, 246317, 0, 300, 0, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceGroup` IN (3,4) AND `SourceEntry` IN (246227,246239,246245,246251,246255);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 4, 246227, 0, 0, 48, 0, 462352, 0, 5, '', 0, 0, 0, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246239, 0, 0, 48, 0, 462352, 0, 5, '', 0, 0, 0, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246245, 0, 0, 48, 0, 462352, 0, 5, '', 0, 0, 0, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246251, 0, 0, 48, 0, 462352, 0, 5, '', 0, 0, 0, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246255, 0, 0, 48, 0, 462352, 0, 5, '', 0, 0, 0, '', 'Pylon unlock: the 5th sentinel credit is in');
-- ---------------------------------------------------------------- areatriggers
-- 99401101: the North Gate, credit 240587 while The Gate 86807 is in progress.
-- 99401102: the Silver Landing, credit 258837 (Return to Silvermoon Landing) while Luminous Wings 86806 has both
-- the Void Invaders (objective 459267) and the Distressed civilians (460275) done.
DELETE FROM `areatrigger_template` WHERE `Id` IN (99401101,99401102) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `VerifiedBuild`) VALUES (99401101, 1, 1, 0), (99401102, 1, 1, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99401101,99401102) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(99401101, 1, 99401101, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 14, 14, 0, 0, 0, 0, 0, 0, '', 0),
(99401102, 1, 99401102, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 16, 16, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99401101,99401102);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99401101, 99401101, 1, 2858, '0', 11130.00, -4255.00, 19.17, 0, 0, 0, 0, 'SmartAreaTriggerAI', 'North Gate - credit 240587 for 86807', 0),
(99401102, 99401102, 1, 2858, '0', 10745.00, -4247.00, 17.70, 0, 0, 0, 0, 'SmartAreaTriggerAI', 'Silver Landing - credit 258837 for 86806', 0);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (99401101,99401102) AND `source_type` = 12;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(99401101, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 240587, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'On AreaTrigger enter - credit 240587 (Reach the North Gate)'),
(99401102, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 85, 1261505, 2, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'On AreaTrigger enter - invoker casts 1261505 (credit 258837, Return to Silvermoon Landing)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 28 AND `SourceGroup` IN (99401101,99401102) AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(28, 99401101, 1, 0, 0, 47, 0, 86807, 8, 0, '', 0, 0, 0, '', 'Only trigger the North Gate areatrigger while 86807 is in progress'),
(28, 99401102, 1, 0, 0, 47, 0, 86806, 8, 0, '', 0, 0, 0, '', 'Only trigger the Silver Landing areatrigger while 86806 is in progress'),
(28, 99401102, 1, 0, 0, 48, 0, 459267, 0, 16, '', 0, 0, 0, '', 'Void Invaders objective complete'),
(28, 99401102, 1, 0, 0, 48, 0, 460275, 0, 3, '', 0, 0, 0, '', 'Distressed Civilian objective complete');
