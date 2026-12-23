-- Counterstrike 383785: "Each time you dodge or an enemy misses you" - the client proc flags (taken melee/ranged attacks)
-- without a row fall back to normal and critical hits; the row limits it to dodges and misses (HitMask PROC_HIT_MISS |
-- PROC_HIT_DODGE), keeping the client flags, chance and 1 s recovery (0 = from the spell data).
-- Counterstrike 383800: its charge belongs to Tiger Palm (effect 0's class mask word 0 0x400); without a row the generated
-- entry has no class mask (effect 1 is a dummy with none) and any melee ability hit (Keg Smash, Blackout Kick, Spinning
-- Crane Kick pulses) consumed the charge before Tiger Palm.

DELETE FROM `spell_proc` WHERE `SpellId` IN (383785, 383800);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`) VALUES
(383785, 0, 0, 0, 0, 0, 20, 2),
(383800, 53, 1024, 16, 1, 2, 0, 0);
