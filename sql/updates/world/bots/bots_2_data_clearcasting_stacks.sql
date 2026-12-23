-- Clearcasting 263725 stacks up to 3 times with Improved Clearcasting 321420, and each Arcane Missiles cast spends one stack.
-- The aura carries one proc charge (SpellAuraOptions ProcCharges 1): without PROC_ATTR_USE_STACKS_FOR_CHARGES the Arcane
-- Missiles cast that used its spellmod dropped that charge and removed the aura with every stack on it.
-- AttributesMask 24 = PROC_ATTR_REQ_SPELLMOD (0x8) | PROC_ATTR_USE_STACKS_FOR_CHARGES (0x10).

DELETE FROM `spell_proc` WHERE `SpellId`=263725;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(263725, 3, 2048, 65536, 4, 7, 1, 24);
