-- item 663: Divine Resonance (386738 -> hidden proc aura 386732 -> buff 386730). DB2 gives 386732 a proc mask of
-- "any helpful/harmful ability or spell hit" with SpellClassSet 10 and every class mask 0, so any paladin spell
-- (Judgment, Blessed Hammer, ...) applied 386730. SpellFamilyMask2 0x10000000 (DB2 SpellClassMask3 = array index 2) is set only by Divine Toll
-- 375576 (+ 304971 old, 386731/387896 Divine Resonance auras, 314590/314594 NPC): restrict the proc to it.
-- Other columns 0 = DB2 defaults (ProcFlags, 101% chance, 3000 ms ProcCategoryRecovery -> one proc per Divine Toll).
-- SpellPhaseMask 2 = hit (the DB2 flags are hit flags).
DELETE FROM `spell_proc` WHERE `SpellId`=386732;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(386732,0,10,0x00000000,0,0x10000000,0,0,0,0x7,0x2,0,0,0,0,0,0,0); -- Divine Resonance: Divine Toll only
