-- item 643: Sanctification 432977 (Templar). DB2 SpellAuraOptions gives ProcTypeMask2=4 (cast successful), chance 101
-- and no class mask, and eff0 (aura 42 PROC_TRIGGER_SPELL) has no trigger spell, so it procked on every non-triggered
-- cast and did nothing. The tooltip names Judgment only: SpellFamilyMask0 0x00080000 is set only by the Judgment spells
-- 20271, 275773, 275779 and 406957 among the SpellClassSet=10 rows. ProcFlags/Chance/Cooldown/Charges 0 = DB2 defaults.
-- SpellTypeMask 0x7, SpellPhaseMask 1 = cast. spell_pal_sanctification applies one stack of 433671 per Judgment;
-- SpellFamilyMask1 0x00000080 is set only by Hammer of Wrath 24275, 1241413, 1279408 and 1291678; AttributesMask 0x2
-- (PROC_ATTR_TRIGGERED_CAN_PROC) lets the triggered Divine Toll Judgments proc (retail: every Judgment and Hammer of
-- Wrath adds a stack). spell_pal_sanctification_buff logs each stack (the per-stack 10 s timers are SpellMgr's spell info correction).
DELETE FROM `spell_proc` WHERE `SpellId`=432977;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(432977,0,10,0x00080000,0x00000080,0,0,0,0,0x7,0x1,0,0x2,0,0,0,0,0); -- Sanctification: Judgment and Hammer of Wrath, triggered included

DELETE FROM `spell_script_names` WHERE `spell_id` IN (432977,433671);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(432977,'spell_pal_sanctification'),
(433671,'spell_pal_sanctification_buff');
