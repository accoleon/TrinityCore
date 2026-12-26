-- fix 12: fork-owned spell 1325707 'Teleport' with a 1.5 s cast (client 4801 and hotfix 1318523 are instant). Ids are above the client max
-- spell id (1325706); the SpellMisc/SpellEffect row ids use the 2325707 block, no higher:
-- the server holds one pointer for every id up to the largest. Effect: DUMMY on the caster, handled by spell_telogrus_teleport.
-- CastingTimeIndex 16 = SpellCastTimes 1500/1500; RangeIndex 1 (self); icon 135736 as 4801
-- Effect 3 = SPELL_EFFECT_DUMMY, ImplicitTarget1 1 = TARGET_UNIT_CASTER
-- Spell (0xE111669E): the client needs the description record too (hotfixes carry it as hotfix_blob rows, three NUL-terminated strings:
-- NameSubtext, Description, AuraDescription; the fork has no spell table). Without it the client treats the spell as unknown: no cast bar, no UNIT_SPELLCAST_START.
-- push rows: SpellName 0x46C66698, Spell 0xE111669E (blob), SpellMisc 0xC603EE28, SpellEffect 0xF04238A5 (Status 1 = valid)

DELETE FROM `hotfix_blob` WHERE `TableHash`=3776013982 AND `RecordId`=1325707 AND `locale` IN ('deDE', 'enUS', 'esES', 'esMX', 'frFR', 'itIT', 'koKR', 'ptBR', 'ruRU', 'zhCN', 'zhTW');
INSERT INTO `hotfix_blob` (`TableHash`, `RecordId`, `locale`, `Blob`) VALUES
(3776013982, 1325707, 'deDE', 0x000000),
(3776013982, 1325707, 'enUS', 0x0054656C65706F72747320746865206361737465722E0000),
(3776013982, 1325707, 'esES', 0x000000),
(3776013982, 1325707, 'esMX', 0x000000),
(3776013982, 1325707, 'frFR', 0x000000),
(3776013982, 1325707, 'itIT', 0x000000),
(3776013982, 1325707, 'koKR', 0x000000),
(3776013982, 1325707, 'ptBR', 0x000000),
(3776013982, 1325707, 'ruRU', 0x000000),
(3776013982, 1325707, 'zhCN', 0x000000),
(3776013982, 1325707, 'zhTW', 0x000000);

DELETE FROM `hotfix_data` WHERE `Id`=1325708;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1325708, 1325708, 1187407512, 1325707, 1, 69497),
(1325708, 1325708, 3322146344, 2325707, 1, 69497),
(1325708, 1325708, 3776013982, 1325707, 1, 69497),
(1325708, 1325708, 4030871717, 2325707, 1, 69497);

DELETE FROM `spell_effect` WHERE `ID` IN (2325707, 9325707);
INSERT INTO `spell_effect` (`ID`, `Effect`, `ImplicitTarget1`, `SpellID`, `VerifiedBuild`) VALUES
(2325707, 3, 1, 1325707, 69497);

DELETE FROM `spell_misc` WHERE `ID` IN (2325707, 9325707);
INSERT INTO `spell_misc` (`ID`, `CastingTimeIndex`, `RangeIndex`, `SchoolMask`, `SpellIconFileDataID`, `SpellID`, `VerifiedBuild`) VALUES
(2325707, 16, 1, 1, 135736, 1325707, 69497);

DELETE FROM `spell_name` WHERE `ID`=1325707;
INSERT INTO `spell_name` (`ID`, `Name`, `VerifiedBuild`) VALUES
(1325707, 'Teleport', 69497);
