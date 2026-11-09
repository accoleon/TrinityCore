-- item 640: Undisputed Ruling 432626 (Templar). DB2 SpellAuraOptions gives ProcTypeMask2=4 (cast successful), chance 100,
-- ProcCategoryRecovery 1000 and no class mask, so its eff0 (aura 42 PROC_TRIGGER_SPELL -> 432629, +12% Haste for 6 s)
-- fired on every non-triggered cast. The tooltip names Hammer of Light only.
-- SpellFamilyMask0 0x20000000 is set only by Hammer of Light 427453 among the SpellClassSet=10 rows (the same bit the
-- 427441/1246643 rows use). ProcFlags/Chance/Cooldown/Charges 0 = DB2 defaults (cast successful, 100%, 1 s, none).
-- SpellTypeMask 0x7, SpellPhaseMask 1 = cast.
DELETE FROM `spell_proc` WHERE `SpellId`=432626;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(432626,0,10,0x20000000,0,0,0,0,0,0x7,0x1,0,0,0,0,0,0,0); -- Undisputed Ruling: Hammer of Light only
