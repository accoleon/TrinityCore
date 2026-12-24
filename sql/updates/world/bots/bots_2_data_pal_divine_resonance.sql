-- Divine Resonance (386738 -> hidden proc aura 386732 -> buff 386730). DB2 gives 386732 a proc mask of
-- "any helpful/harmful ability or spell hit" with SpellClassSet 10 and every class mask 0, so any paladin spell
-- (Judgment, Blessed Hammer, ...) applied 386730. SpellFamilyMask2 0x10000000 (DB2 SpellClassMask3 = array index 2) is set only by Divine Toll
-- 375576 (+ 304971 old, 386731/387896 Divine Resonance auras, 314590/314594 NPC): restrict the proc to it.
-- Other columns 0 = DB2 defaults (ProcFlags, 101% chance, 3000 ms ProcCategoryRecovery -> one proc per Divine Toll).
-- SpellPhaseMask 2 = hit (the DB2 flags are hit flags).
-- Divine Resonance: Divine Toll only

DELETE FROM `spell_proc` WHERE `SpellId`=386732;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask2`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(386732, 10, 268435456, 7, 2);

-- Divine Resonance 1266308 (Retribution): each Judgment 20271 or Hammer of Wrath 24275 cast spends one of its three stacks and is cast again.
-- The aura has one proc charge in DB2: AttributesMask 16 = PROC_ATTR_USE_STACKS_FOR_CHARGES. SpellPhaseMask 1 = cast; the script names the spells.
DELETE FROM `spell_proc` WHERE `SpellId`=1266308;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `ProcFlags2`, `SpellPhaseMask`, `AttributesMask`) VALUES
(1266308, 10, 2446352, 4, 1, 16);
DELETE FROM `spell_script_names` WHERE `spell_id`=1266308;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1266308, 'spell_pal_divine_resonance_judgments');
