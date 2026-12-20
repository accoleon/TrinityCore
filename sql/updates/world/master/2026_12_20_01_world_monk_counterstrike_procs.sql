-- Counterstrike 383785: "Each time you dodge or an enemy misses you" - the client proc flags (taken melee/ranged attacks)
-- without a row fall back to normal and critical hits; the row limits it to dodges and misses (HitMask PROC_HIT_MISS |
-- PROC_HIT_DODGE), keeping the client flags, chance and 1 s recovery (0 = from the spell data).
-- Counterstrike 383800: its charge belongs to Tiger Palm (effect 0's class mask word 0 0x400); without a row the generated
-- entry has no class mask (effect 1 is a dummy with none) and any melee ability hit (Keg Smash, Blackout Kick, Spinning
-- Crane Kick pulses) consumed the charge before Tiger Palm.
DELETE FROM `spell_proc` WHERE `SpellId` IN (383785,383800);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(383785,0,0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14,0x2,0x0,0,0,0,0),
(383800,0,53,0x400,0x0,0x0,0x0,0x10,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0);
