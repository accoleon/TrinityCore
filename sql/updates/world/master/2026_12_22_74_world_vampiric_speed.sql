-- Vampiric Speed 434028: the casts of Death's Advance 48265 and Wraith Walk 212552 (the family mask of its effect 0) give 434029 to up to four nearby allies.
DELETE FROM `spell_proc` WHERE `SpellId`=434028;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(434028,0,15,0,1,0,134217728,0,4,0,1,0,0,1,0,100,100,0);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dk_vampiric_speed';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(434029,'spell_dk_vampiric_speed');
