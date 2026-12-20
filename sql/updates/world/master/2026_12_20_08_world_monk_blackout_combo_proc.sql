-- Blackout Combo 196736: "Blackout Kick also empowers your next ability". The client proc data (SpellAuraOptions
-- ProcTypeMask 0x10, every melee ability) has no spell filter, so without a row every Tiger Palm, Keg Smash and
-- Breath of Fire granted 228563 again. The row limits the proc to Blackout Kick 205523 (class mask word 0 0x10).
DELETE FROM `spell_proc` WHERE `SpellId`=196736;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(196736,0,53,0x10,0x0,0x0,0x0,0x10,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0);
