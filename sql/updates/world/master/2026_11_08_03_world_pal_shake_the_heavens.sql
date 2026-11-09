-- item 641: Shake the Heavens 431533 (Templar). DB2 SpellAuraOptions gives ProcTypeMask2=4 (cast successful), chance 100
-- and no class mask, and eff0 (aura 42 PROC_TRIGGER_SPELL) has no trigger spell, so it procked on every non-triggered
-- cast and did nothing. The tooltip names Hammer of Light only: SpellFamilyMask0 0x20000000 is set only by Hammer of
-- Light 427453 among the SpellClassSet=10 rows. ProcFlags/Chance/Cooldown/Charges 0 = DB2 defaults.
-- SpellTypeMask 0x7, SpellPhaseMask 1 = cast. The scripts apply 431536 and call down Empyrean Hammer 431398 per tick.
DELETE FROM `spell_proc` WHERE `SpellId`=431533;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(431533,0,10,0x20000000,0,0,0,0,0,0x7,0x1,0,0,0,0,0,0,0); -- Shake the Heavens: Hammer of Light only

DELETE FROM `spell_script_names` WHERE `spell_id` IN (431533,431536);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(431533,'spell_pal_shake_the_heavens'),
(431536,'spell_pal_shake_the_heavens_periodic');
