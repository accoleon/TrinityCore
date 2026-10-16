-- Item 553 fix 12: fork-owned spell 1325707 'Teleport' with a 1.5 s cast (client 4801 and hotfix 1318523 are instant). Ids are above the client max
-- spell id (1325706); the SpellMisc/SpellEffect row ids use the 9325707 block. Effect: DUMMY on the caster, handled by spell_telogrus_teleport.
DELETE FROM `spell_name` WHERE `ID` = 1325707;
INSERT INTO `spell_name` (`ID`, `Name`, `VerifiedBuild`) VALUES (1325707, 'Teleport', 69497);
DELETE FROM `spell_misc` WHERE `ID` = 9325707;
-- CastingTimeIndex 16 = SpellCastTimes 1500/1500; RangeIndex 1 (self); icon 135736 as 4801
INSERT INTO `spell_misc` (`ID`, `CastingTimeIndex`, `DurationIndex`, `RangeIndex`, `SchoolMask`, `SpellIconFileDataID`, `SpellID`, `VerifiedBuild`) VALUES
(9325707, 16, 0, 1, 1, 135736, 1325707, 69497);
DELETE FROM `spell_effect` WHERE `ID` = 9325707;
-- Effect 3 = SPELL_EFFECT_DUMMY, ImplicitTarget1 1 = TARGET_UNIT_CASTER
INSERT INTO `spell_effect` (`ID`, `Effect`, `EffectIndex`, `ImplicitTarget1`, `ImplicitTarget2`, `SpellID`, `VerifiedBuild`) VALUES
(9325707, 3, 0, 1, 0, 1325707, 69497);
-- push rows: SpellName 0x46C66698, SpellMisc 0xC603EE28, SpellEffect 0xF04238A5 (Status 1 = valid)
DELETE FROM `hotfix_data` WHERE `Id` = 1325707;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1325707, 1325707, 0x46C66698, 1325707, 1, 69497),
(1325707, 1325707, 0xC603EE28, 9325707, 1, 69497),
(1325707, 1325707, 0xF04238A5, 9325707, 1, 69497);
