-- Lead the Charge 469780 (Paladin class talent): "Divine Steed reduces the cooldown of 4 nearby allies' major movement
-- ability by 3 sec. Your movement speed is increased by 3%."
-- Spell.db2 procs it on every successful cast; the spell_proc row (same shape as Steed of Liberty 469304) limits it to
-- Divine Steed 190784 (SpellClassMask[1] 0x10), and spell_pal_lead_the_charge applies the reduction.
DELETE FROM `spell_proc` WHERE `SpellId`=469780;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(469780,0,10,0,16,0,0,0,0,0,0,0,0,0,0,0,0,0);
DELETE FROM `spell_script_names` WHERE `spell_id`=469780 AND `ScriptName`='spell_pal_lead_the_charge';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (469780,'spell_pal_lead_the_charge');
