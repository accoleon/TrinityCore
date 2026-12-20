-- Midnight item effects of the Den of Nalorakk reference gear that did nothing:
--   1310082 Call the Swarm (Band of the Swarmcaller), 1310208 Void Eruption (armor), 1298023 Zatha'tek, Breath of
--   Corruption: item-level scaled damage procs (spell_item.cpp).
--   Brewmaster 12.1 class set: 2pc Hot Potato / Fiery Shrapnel, 4pc Scorched and In Flames (area trigger 43497).
--   Feral 12.1 class set 2pc: Halazzi's Fury after Incarnation / Berserk, by the combo points spent during it.
--   1258209 Powerful / 1258210 Telluric Eversong Diamond meta gems: amounts per unique gem color.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_item_call_the_swarm','spell_item_void_eruption',
  'spell_item_zathatek_breath_of_corruption','spell_monk_brewmaster_12_1_2pc_breath_of_fire',
  'spell_monk_brewmaster_12_1_2pc_keg_smash','spell_monk_fiery_shrapnel','spell_dru_feral_12_1_2pc',
  'spell_dru_feral_12_1_2pc_cooldown');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1310082, 'spell_item_call_the_swarm'),
(1310208, 'spell_item_void_eruption'),
(1298023, 'spell_item_zathatek_breath_of_corruption'),
(115181, 'spell_monk_brewmaster_12_1_2pc_breath_of_fire'),
(121253, 'spell_monk_brewmaster_12_1_2pc_keg_smash'),
(1301619, 'spell_monk_fiery_shrapnel'),
(1296605, 'spell_dru_feral_12_1_2pc'),
(102543, 'spell_dru_feral_12_1_2pc_cooldown'),
(106951, 'spell_dru_feral_12_1_2pc_cooldown');

-- 1296605: counts the combo points of every finisher cast (melee ability or harmful spell, cast phase); its script never procs
DELETE FROM `spell_proc` WHERE `SpellId`=1296605;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1296605, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x10010, 0x0, 0x7, 0x1, 0x0, 0x0, 0x0, 0, 100, 0, 0);

-- 43497 In Flames (1301417): an 8 yd sphere for the spell's 5 s; at_monk_in_flames casts Aflame 1301418 every second
DELETE FROM `areatrigger_template` WHERE `Id`=43497 AND `IsCustom`=0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(43497, 0, 0, 0, 0, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id`=43497 AND `IsCustom`=0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `MaxSummons`, `MaxUnits`, `PositionalSoundKitId`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `Roll`, `Pitch`, `Yaw`, `TargetRoll`, `TargetPitch`, `TargetYaw`, `ScriptName`, `VerifiedBuild`) VALUES
(43497, 0, 43497, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, 'at_monk_in_flames', 0);

-- 1258209 Powerful / 1258210 Telluric Eversong Diamond: per unique Midnight gem color socketed
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_item_eversong_diamond';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1258209, 'spell_item_eversong_diamond'),
(1258210, 'spell_item_eversong_diamond');
