-- 1297761 Voracious Heart of Ula'tek: the buff carries client proc flags and procs per minute but only Modify Stat
-- effects, so no proc entry is generated for it; this row makes it proc with the client's flags, chance and procs per
-- minute, and spell_item_voracious_heart_of_ulatek devours a morsel on each proc (Devour Morsel 1305374 and a stack of
-- Devoured Strength 1305376).
DELETE FROM `spell_proc` WHERE `SpellId`=1297761;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1297761, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x0, 0x1, 0x2, 0x0, 0x0, 0x0, 0, 0, 0, 0);
