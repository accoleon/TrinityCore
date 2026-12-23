-- Quel'Danas intro stage C (86806 Luminous Wings, 86807 The Gate, 91274 Severing the Void, 86834 Voidborn

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99401101, 99401102);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99401101, 99401101, 1, 2858, 11130, -4255, 19.17, 0, 'SmartAreaTriggerAI', 'North Gate - credit 240587 for 86807'),
(99401102, 99401102, 1, 2858, 10745, -4247, 17.7, 0, 'SmartAreaTriggerAI', 'Silver Landing - credit 258837 for 86806');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99401101, 99401102);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99401101, 1, 99401101, 1, 14, 14),
(99401102, 1, 99401102, 1, 16, 16);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99401101, 99401102);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99401101, 1, 1),
(99401102, 1, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((13, 1, 1227927), (18, 237221, 1224696), (18, 240915, 1226216), (18, 240921, 1226232), (18, 240950, 1226304), (18, 240958, 1226316), (18, 240963, 1226342), (18, 240965, 1226351), (18, 241012, 1226491), (19, 0, 86811), (19, 0, 86848), (22, 4, 246227), (22, 4, 246239), (22, 4, 246245), (22, 4, 246251), (22, 4, 246255), (26, 26780, 16182), (26, 26783, 16182), (26, 26784, 16182), (28, 99401101, 1), (28, 99401102, 1));
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceEntry`=1224587 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=91274 AND `ConditionValue2`=8 AND `ConditionValue3`=0 AND `ConditionStringValue1`='' AND `SourceGroup` IN (246227, 246239, 246245, 246251, 246255);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 1227927, 0, 0, 31, 0, 3, 241790, 0, '', 'Grappling Rope target: Distressed civilian 241790'),
(13, 1, 1227927, 0, 1, 31, 0, 3, 241810, 0, '', 'Grappling Rope target: Distressed civilian 241810'),
(13, 1, 1227927, 0, 2, 31, 0, 3, 241817, 0, '', 'Grappling Rope target: Distressed civilian 241817'),
(13, 1, 1227927, 0, 3, 31, 0, 3, 241818, 0, '', 'Grappling Rope target: Distressed civilian 241818'),
(13, 1, 1227927, 0, 4, 31, 0, 3, 241819, 0, '', 'Grappling Rope target: Distressed civilian 241819'),
(18, 237221, 1224696, 0, 0, 47, 0, 86806, 8, 0, '', 'Spellclick only with Luminous Wings 86806 in progress'),
(18, 240915, 1226216, 0, 0, 47, 0, 86848, 8, 0, '', 'Infinity Blades: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 240915, 1226216, 0, 0, 48, 0, 459773, 0, 0, '', 'Infinity Blades: spellclick only while objective 459773 (weapon item 238844) is 0'),
(18, 240921, 1226232, 0, 0, 47, 0, 86848, 8, 0, '', 'Cosmic Infuser: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 240921, 1226232, 0, 0, 48, 0, 459774, 0, 0, '', 'Cosmic Infuser: spellclick only while objective 459774 (weapon item 238842) is 0'),
(18, 240950, 1226304, 0, 0, 47, 0, 86848, 8, 0, '', 'Devastation: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 240950, 1226304, 0, 0, 48, 0, 459777, 0, 0, '', 'Devastation: spellclick only while objective 459777 (weapon item 238843) is 0'),
(18, 240958, 1226316, 0, 0, 47, 0, 86848, 8, 0, '', 'Netherstrand Longbow: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 240958, 1226316, 0, 0, 48, 0, 459771, 0, 0, '', 'Netherstrand Longbow: spellclick only while objective 459771 (weapon item 238846) is 0'),
(18, 240963, 1226342, 0, 0, 47, 0, 86848, 8, 0, '', 'Staff of Disintegration: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 240963, 1226342, 0, 0, 48, 0, 459772, 0, 0, '', 'Staff of Disintegration: spellclick only while objective 459772 (weapon item 238845) is 0'),
(18, 240965, 1226351, 0, 0, 47, 0, 86848, 8, 0, '', 'Warp Slicer: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 240965, 1226351, 0, 0, 48, 0, 459758, 0, 0, '', 'Warp Slicer: spellclick only while objective 459758 (weapon item 238807) is 0'),
(18, 241012, 1226491, 0, 0, 47, 0, 86848, 8, 0, '', 'Scourgebane: spellclick only with Light\'s Arsenal 86848 in progress'),
(18, 241012, 1226491, 0, 0, 48, 0, 459781, 0, 0, '', 'Scourgebane: spellclick only while objective 459781 (weapon item 238890) is 0'),
(18, 246227, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246239, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246245, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246251, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(18, 246255, 1224587, 0, 0, 47, 0, 91274, 8, 0, '', 'Spellclick only with Severing the Void 91274 in progress'),
(19, 0, 86811, 0, 0, 8, 0, 86834, 0, 0, '', 'Ethereal Eradication: Voidborn Banishing rewarded'),
(19, 0, 86811, 0, 0, 8, 0, 91274, 0, 0, '', 'Ethereal Eradication: Severing the Void rewarded'),
(19, 0, 86848, 0, 0, 47, 0, 86811, 74, 0, '', 'Light\'s Arsenal: Ethereal Eradication taken or rewarded'),
(22, 4, 246227, 0, 0, 48, 0, 462352, 0, 5, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246239, 0, 0, 48, 0, 462352, 0, 5, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246245, 0, 0, 48, 0, 462352, 0, 5, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246251, 0, 0, 48, 0, 462352, 0, 5, '', 'Pylon unlock: the 5th sentinel credit is in'),
(22, 4, 246255, 0, 0, 48, 0, 462352, 0, 5, '', 'Pylon unlock: the 5th sentinel credit is in'),
(26, 26780, 16182, 0, 0, 47, 0, 89012, 64, 0, '', 'Apply Phase 26780 if quest 89012 state mask 64'),
(26, 26783, 16182, 0, 0, 47, 0, 86806, 43, 0, '', 'Apply Phase 26783 if quest 86806 state mask 43 (not rewarded)'),
(26, 26783, 16182, 0, 0, 47, 0, 89012, 64, 0, '', 'Apply Phase 26783 if quest 89012 state mask 64'),
(26, 26783, 16182, 0, 1, 47, 0, 86806, 64, 0, '', 'Apply Phase 26783 if quest 86806 state mask 64'),
(26, 26783, 16182, 0, 1, 47, 0, 86807, 1, 0, '', 'Apply Phase 26783 if quest 86807 state mask 1'),
(26, 26784, 16182, 0, 0, 47, 0, 86807, 10, 0, '', 'Apply Phase 26784 if quest 86807 state mask 10'),
(26, 26784, 16182, 0, 1, 47, 0, 86807, 64, 0, '', 'Apply Phase 26784 if quest 86807 state mask 64'),
(26, 26784, 16182, 0, 1, 47, 0, 91274, 1, 0, '', 'Apply Phase 26784 if quest 91274 state mask 1'),
(26, 26784, 16182, 0, 2, 47, 0, 86807, 64, 0, '', 'Apply Phase 26784 if quest 86807 state mask 64'),
(26, 26784, 16182, 0, 2, 47, 0, 86834, 1, 0, '', 'Apply Phase 26784 if quest 86834 state mask 1'),
(28, 99401101, 1, 0, 0, 47, 0, 86807, 8, 0, '', 'Only trigger the North Gate areatrigger while 86807 is in progress'),
(28, 99401102, 1, 0, 0, 47, 0, 86806, 8, 0, '', 'Only trigger the Silver Landing areatrigger while 86806 is in progress'),
(28, 99401102, 1, 0, 0, 48, 0, 459267, 0, 16, '', 'Void Invaders objective complete'),
(28, 99401102, 1, 0, 0, 48, 0, 460275, 0, 3, '', 'Distressed Civilian objective complete');

DELETE FROM `creature` WHERE `guid` IN (99400850, 99400851, 99400852, 99400853, 99400854, 99400855, 99400856, 99400857, 99400858, 99400859, 99400860, 99400861, 99400864, 99400865, 99400866, 99400867, 99400868, 99400869, 99400870, 99400871, 99400872, 99400873, 99400874, 99400875, 99400876, 99400877, 99400878, 99400879, 99400880, 99400881, 99400882, 99400883, 99400884, 99400885, 99400886, 99400887, 99400888, 99400889, 99400890, 99400891, 99400892, 99400893);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99400850, 236961, 2858, 16182, 26783, 10754.73, -4255.57, 17.69, 0, 300),
(99400851, 243091, 2858, 16182, 26783, 10757.5, -4252.5, 17.69, 0, 300),
(99400852, 237221, 2858, 16182, 26780, 10726, -4246, 17.69, 0, 15),
(99400853, 237221, 2858, 16182, 26780, 10722, -4250, 17.69, 0, 15),
(99400854, 237221, 2858, 16182, 26780, 10722, -4242, 17.69, 0, 15),
(99400855, 236974, 2858, 16182, 26784, 11127.5, -4252.5, 19.17, 5.5, 300),
(99400856, 236964, 2858, 16182, 26784, 11134, -4258, 19.09, 2.3, 300),
(99400857, 246245, 2858, 16182, 26780, 11204, -4304, 16.85, 0, 60),
(99400858, 246255, 2858, 16182, 26780, 11286, -4177, 5.61, 0, 60),
(99400859, 246251, 2858, 16182, 26780, 11422, -4292, 7.62, 0, 60),
(99400860, 246239, 2858, 16182, 26780, 11337, -4318, 4.36, 0, 60),
(99400861, 246227, 2858, 16182, 26780, 11210, -4355, 6.27, 0, 60),
(99400864, 240263, 2858, 16182, 26780, 10310, -4015, 20, 0, 60),
(99400865, 241807, 2858, 16182, 26780, 10310, -3987, 8, 0.7, 60),
(99400866, 240263, 2858, 16182, 26780, 10310, -3959, 20, 1.4, 60),
(99400867, 241807, 2858, 16182, 26780, 10310, -3931, 8, 2.1, 60),
(99400868, 240263, 2858, 16182, 26780, 10310, -3903, 20, 2.8, 60),
(99400869, 241807, 2858, 16182, 26780, 10338, -4015, 8, 3.5, 60),
(99400870, 240263, 2858, 16182, 26780, 10338, -3987, 20, 4.2, 60),
(99400871, 241807, 2858, 16182, 26780, 10338, -3959, 8, 4.9, 60),
(99400872, 240263, 2858, 16182, 26780, 10338, -3931, 20, 5.6, 60),
(99400873, 241807, 2858, 16182, 26780, 10338, -3903, 8, 0.02, 60),
(99400874, 240263, 2858, 16182, 26780, 10366, -4015, 20, 0.72, 60),
(99400875, 241807, 2858, 16182, 26780, 10366, -3987, 8, 1.42, 60),
(99400876, 240263, 2858, 16182, 26780, 10366, -3959, 20, 2.12, 60),
(99400877, 241807, 2858, 16182, 26780, 10366, -3931, 8, 2.82, 60),
(99400878, 240263, 2858, 16182, 26780, 10366, -3903, 20, 3.52, 60),
(99400879, 241807, 2858, 16182, 26780, 10394, -4015, 8, 4.22, 60),
(99400880, 240263, 2858, 16182, 26780, 10394, -3987, 20, 4.92, 60),
(99400881, 241807, 2858, 16182, 26780, 10394, -3959, 8, 5.62, 60),
(99400882, 240263, 2858, 16182, 26780, 10394, -3931, 20, 0.04, 60),
(99400883, 241807, 2858, 16182, 26780, 10394, -3903, 8, 0.74, 60),
(99400884, 240263, 2858, 16182, 26780, 10422, -4015, 20, 1.44, 60),
(99400885, 241807, 2858, 16182, 26780, 10422, -3987, 8, 2.14, 60),
(99400886, 240263, 2858, 16182, 26780, 10422, -3959, 20, 2.84, 60),
(99400887, 241807, 2858, 16182, 26780, 10422, -3931, 8, 3.54, 60),
(99400888, 240263, 2858, 16182, 26780, 10422, -3903, 20, 4.24, 60),
(99400889, 241790, 2858, 16182, 26780, 10406, -3959, 1, 0, 60),
(99400890, 241810, 2858, 16182, 26780, 10378.38, -3920.97, 1, 0, 60),
(99400891, 241817, 2858, 16182, 26780, 10333.67, -3935.45, 1, 0, 60),
(99400892, 241818, 2858, 16182, 26780, 10333.59, -3982.45, 1, 0, 60),
(99400893, 241819, 2858, 16182, 26780, 10378.26, -3997.07, 1, 0, 60);

DELETE FROM `creature_queststarter` WHERE `id` IN (236961, 236964, 237253);
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((236978, 86811), (243091, 86807));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(236961, 86806),
(236964, 86834),
(236964, 91274),
(236978, 86811),
(237253, 86848),
(243091, 86807);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (236961, 236964, 236974, 236978, 237253, 243091);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=237221;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (238186, 240598, 240600, 240601, 240892, 245706, 245707);
UPDATE `creature_template` SET `faction`=35, `VehicleId`=8831, `ScriptName`='npc_quel_danas_empowered_dragonhawk' WHERE `entry`=240226;
UPDATE `creature_template` SET `KillCredit1`=242505, `faction`=14 WHERE `entry` IN (240263, 241807);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (240915, 240921, 240950, 240958, 240963, 240965, 241012, 246227, 246239, 246245, 246251, 246255);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (238186, 240226, 240263, 240598, 240600, 240601, 240892, 241790, 241807, 241810, 241817, 241818, 241819, 245707, 246317);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `StaticFlags1`) VALUES
(238186, 0, 2718, 11, 1, 317153, 0, 0, 0),
(240226, 0, 2718, 11, 25, 319392, 0, 8388608, 0),
(240263, 0, 2718, 11, 1, 319429, 524288, 512, 536870912),
(240598, 0, 2718, 11, 8, 319802, 2147483720, 0, 0),
(240600, 0, 2718, 11, 7, 319804, 2147483720, 0, 0),
(240601, 0, 2718, 11, 8, 319805, 2147483720, 0, 0),
(240892, 0, 2718, 11, 6, 320111, 2147483720, 0, 0),
(241790, 0, 0, 11, 0.5, 321054, 0, 0, 536870912),
(241807, 0, 2718, 11, 1, 321075, 524288, 0, 536870912),
(241810, 0, 0, 11, 1, 321078, 0, 0, 536870912),
(241817, 0, 0, 11, 1, 321085, 0, 0, 536870912),
(241818, 0, 0, 11, 1, 321086, 0, 0, 536870912),
(241819, 0, 0, 11, 1, 321087, 0, 0, 536870912),
(245707, 0, 2718, 11, 1.3, 325141, 0, 0, 0),
(246317, 0, 2718, 8, 1, 325812, 0, 0, 0);

DELETE FROM `creature_template_spell` WHERE `CreatureID`=240226;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(240226, 0, 1224774),
(240226, 1, 1227927),
(240226, 2, 1227878);

DELETE FROM `gameobject` WHERE `guid` IN (99401025, 99401027, 99401028, 99401032, 99401034, 99401046, 99401067);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(99401025, 553852, 2858, 16182, 16209, 26780, 11462.998, -4376.9272, 47.197365, 1.6261257, 0.7263956, 0.6872768, 7200, 255, 1, 66263),
(99401027, 553848, 2858, 16182, 16209, 26780, 11451.614, -4367.462, 19.947956, 5.965863, -0.15799618, 0.98743975, 7200, 255, 1, 66263),
(99401028, 553851, 2858, 16182, 16209, 26780, 11349.691, -4461.283, 30.886915, 0.8439021, 0.40954113, 0.91229165, 7200, 255, 1, 66263),
(99401032, 553839, 2858, 16182, 16209, 26780, 11348.993, -4473.3613, 45.877045, 1.2000126, 0.5646477, 0.82533205, 7200, 255, 1, 66263),
(99401034, 553835, 2858, 16182, 16209, 26780, 11354.171, -4467.9966, 20.94023, 1.6383595, 0.73058605, 0.6828207, 7200, 255, 1, 66263),
(99401046, 553910, 2858, 16182, 16209, 26780, 11354.471, -4446.4653, 45.993183, 4.6314845, -0.7351246, 0.677932, 7200, 255, 1, 66263),
(99401067, 553846, 2858, 16182, 16209, 26780, 11469.286, -4507.151, 52.892544, 6.206772, -0.038197517, 0.9992702, 7200, 255, 1, 66263);

DELETE FROM `gameobject_template_addon` WHERE `entry` IN (553835, 553839, 553846, 553848, 553851, 553852, 553910);
INSERT INTO `gameobject_template_addon` (`entry`, `flags`) VALUES
(553835, 16),
(553839, 16),
(553846, 16),
(553848, 16),
(553851, 16),
(553852, 16),
(553910, 16);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (237221, 240915, 240921, 240950, 240958, 240963, 240965, 241012, 246227, 246239, 246245, 246251, 246255);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(237221, 1224696, 1),
(240915, 1226216, 3),
(240921, 1226232, 3),
(240950, 1226304, 3),
(240958, 1226316, 3),
(240963, 1226342, 3),
(240965, 1226351, 3),
(241012, 1226491, 3),
(246227, 1224587, 1),
(246239, 1224587, 1),
(246245, 1224587, 1),
(246251, 1224587, 1),
(246255, 1224587, 1);

DELETE FROM `phase_area` WHERE `AreaId`=16182 AND `PhaseId` IN (26780, 26783, 26784);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16182, 26780, 'Quel\'Danas stage C and D content: A Safe Path 89012 rewarded'),
(16182, 26783, 'Silver Landing, Luminous Wings 86806 and The Gate 86807 givers'),
(16182, 26784, 'North Gate, The Gate 86807 ender and Severing the Void 91274 / Voidborn Banishing 86834 giver');

DELETE FROM `quest_template_addon` WHERE `ID` IN (86806, 86807, 86834, 91274);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(86806, 89012),
(86807, 86806),
(86834, 86807),
(91274, 86807);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((240915, 0), (240921, 0), (240950, 0), (240958, 0), (240963, 0), (240965, 0), (241012, 0), (246227, 0), (246239, 0), (246245, 0), (246251, 0), (246255, 0), (99401101, 12), (99401102, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `action_param_string`, `target_type`, `target_param1`, `target_param3`, `target_param_string`, `comment`) VALUES
(240915, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Infinity Blades: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240915, 0, 1, 0, 61, 56, 238844, 1, NULL, 7, 0, 0, NULL, 'Infinity Blades: linked - the clicker gets the weapon item 238844 (86848 item objective)'),
(240921, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Cosmic Infuser: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240921, 0, 1, 0, 61, 56, 238842, 1, NULL, 7, 0, 0, NULL, 'Cosmic Infuser: linked - the clicker gets the weapon item 238842 (86848 item objective)'),
(240950, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Devastation: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240950, 0, 1, 0, 61, 56, 238843, 1, NULL, 7, 0, 0, NULL, 'Devastation: linked - the clicker gets the weapon item 238843 (86848 item objective)'),
(240958, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Netherstrand Longbow: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240958, 0, 1, 0, 61, 56, 238846, 1, NULL, 7, 0, 0, NULL, 'Netherstrand Longbow: linked - the clicker gets the weapon item 238846 (86848 item objective)'),
(240963, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Staff of Disintegration: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240963, 0, 1, 0, 61, 56, 238845, 1, NULL, 7, 0, 0, NULL, 'Staff of Disintegration: linked - the clicker gets the weapon item 238845 (86848 item objective)'),
(240965, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Warp Slicer: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(240965, 0, 1, 0, 61, 56, 238807, 1, NULL, 7, 0, 0, NULL, 'Warp Slicer: linked - the clicker gets the weapon item 238807 (86848 item objective)'),
(241012, 0, 0, 1, 73, 85, 1226382, 2, NULL, 7, 0, 0, NULL, 'Scourgebane: on spellclick - the clicker casts 1226382 (credit 240919, Weapons collected)'),
(241012, 0, 1, 0, 61, 56, 238890, 1, NULL, 7, 0, 0, NULL, 'Scourgebane: linked - the clicker gets the weapon item 238890 (86848 item objective)'),
(246227, 0, 0, 1, 73, 33, 246247, 0, NULL, 7, 0, 0, NULL, 'On spellclick - credit 246247 (Sentinels activated)'),
(246227, 0, 1, 2, 61, 33, 246227, 0, NULL, 7, 0, 0, NULL, 'Linked - credit of the sentinel itself'),
(246227, 0, 2, 0, 61, 41, 2500, 60, NULL, 1, 0, 0, NULL, 'Linked - despawn, respawn after 60 s'),
(246227, 0, 3, 0, 73, 144, 0, 0, NULL, 9, 246317, 300, NULL, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246239, 0, 0, 1, 73, 33, 246247, 0, NULL, 7, 0, 0, NULL, 'On spellclick - credit 246247 (Sentinels activated)'),
(246239, 0, 1, 2, 61, 33, 246239, 0, NULL, 7, 0, 0, NULL, 'Linked - credit of the sentinel itself'),
(246239, 0, 2, 0, 61, 41, 2500, 60, NULL, 1, 0, 0, NULL, 'Linked - despawn, respawn after 60 s'),
(246239, 0, 3, 0, 73, 144, 0, 0, NULL, 9, 246317, 300, NULL, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246245, 0, 0, 1, 73, 33, 246247, 0, NULL, 7, 0, 0, NULL, 'On spellclick - credit 246247 (Sentinels activated)'),
(246245, 0, 1, 2, 61, 33, 246245, 0, NULL, 7, 0, 0, NULL, 'Linked - credit of the sentinel itself'),
(246245, 0, 2, 0, 61, 41, 2500, 60, NULL, 1, 0, 0, NULL, 'Linked - despawn, respawn after 60 s'),
(246245, 0, 3, 0, 73, 144, 0, 0, NULL, 9, 246317, 300, NULL, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246251, 0, 0, 1, 73, 33, 246247, 0, NULL, 7, 0, 0, NULL, 'On spellclick - credit 246247 (Sentinels activated)'),
(246251, 0, 1, 2, 61, 33, 246251, 0, NULL, 7, 0, 0, NULL, 'Linked - credit of the sentinel itself'),
(246251, 0, 2, 0, 61, 41, 2500, 60, NULL, 1, 0, 0, NULL, 'Linked - despawn, respawn after 60 s'),
(246251, 0, 3, 0, 73, 144, 0, 0, NULL, 9, 246317, 300, NULL, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(246255, 0, 0, 1, 73, 33, 246247, 0, NULL, 7, 0, 0, NULL, 'On spellclick - credit 246247 (Sentinels activated)'),
(246255, 0, 1, 2, 61, 33, 246255, 0, NULL, 7, 0, 0, NULL, 'Linked - credit of the sentinel itself'),
(246255, 0, 2, 0, 61, 41, 2500, 60, NULL, 1, 0, 0, NULL, 'Linked - despawn, respawn after 60 s'),
(246255, 0, 3, 0, 73, 144, 0, 0, NULL, 9, 246317, 300, NULL, 'On spellclick (after the credit rows) - with 5 sentinels activated: the Pylon becomes attackable'),
(99401101, 12, 0, 0, 46, 33, 240587, 0, '', 7, 0, 0, '', 'On AreaTrigger enter - credit 240587 (Reach the North Gate)'),
(99401102, 12, 0, 0, 46, 85, 1261505, 2, '', 7, 0, 0, '', 'On AreaTrigger enter - invoker casts 1261505 (credit 258837, Return to Silvermoon Landing)');

DELETE FROM `spell_script_names` WHERE `spell_id`=1227927;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1227927, 'spell_quel_danas_grappling_rope');

DELETE FROM `spell_target_position` WHERE `ID` IN (1224705, 1235253, 1235254);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1224705, 0, 0, 2858, 10726, -4246, 22, 2.426),
(1235253, 1, 0, 2858, 11464.6, -4371.4, 48.34, 4.0516),
(1235254, 0, 0, 2858, 11456, -4364.5, 29.4, 0.4637);

DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId`=6285;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES
(6285, 4);
