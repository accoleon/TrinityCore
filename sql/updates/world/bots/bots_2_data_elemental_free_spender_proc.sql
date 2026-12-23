-- Flowing Elements (cost) 1300222 (Elemental 4pc): Earthquake deals no damage of its own, so the core counts its cast as a helpful
-- one. ProcFlags 0x14000 takes helpful and harmful casts.

DELETE FROM `spell_proc` WHERE `SpellId`=1300222;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(1300222, 11, 81920, 7, 1, 8);
