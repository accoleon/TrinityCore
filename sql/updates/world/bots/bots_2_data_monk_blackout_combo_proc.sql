-- Blackout Combo 196736: "Blackout Kick also empowers your next ability". The client proc data (SpellAuraOptions
-- ProcTypeMask 0x10, every melee ability) has no spell filter, so without a row every Tiger Palm, Keg Smash and
-- Breath of Fire granted 228563 again. The row limits the proc to Blackout Kick 205523 (class mask word 0 0x10).

DELETE FROM `spell_proc` WHERE `SpellId`=196736;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(196736, 53, 16, 16, 1, 2);
