-- Clearcasting 263725 stacks up to 3 times with Improved Clearcasting 321420, and each Arcane Missiles cast spends one stack.
-- The aura carries one proc charge (SpellAuraOptions ProcCharges 1): without PROC_ATTR_USE_STACKS_FOR_CHARGES the Arcane
-- Missiles cast that used its spellmod dropped that charge and removed the aura with every stack on it.
-- AttributesMask 24 = PROC_ATTR_REQ_SPELLMOD (0x8) | PROC_ATTR_USE_STACKS_FOR_CHARGES (0x10).
DELETE FROM `spell_proc` WHERE `SpellId` = 263725;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(263725, 0, 3, 2048, 0, 0, 0, 65536, 4, 7, 1, 0, 24, 0, 0, 0, 0, 0);
