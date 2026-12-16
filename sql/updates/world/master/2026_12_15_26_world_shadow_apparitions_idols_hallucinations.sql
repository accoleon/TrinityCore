-- Shadow Priest: Tormented Spirits and Idol of N'Zoth scripts; Hallucinations procs from its four named spells only.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_tormented_spirits','spell_pri_idol_of_nzoth');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(391284,'spell_pri_tormented_spirits'),
(373280,'spell_pri_idol_of_nzoth');

-- Hallucinations (280752): Dispel Magic (528), Mass Dispel (32375), Purify Disease (213634) and Power Word: Shield (17)
-- casts generate Insanity; the client data proc has no class mask, so every successful cast procced it.
-- Tormented Spirits (391284): Shadow Word: Pain damage, its impact and its ticks.
-- Idol of N'Zoth (373280): successful casts and periodic damage ticks; the script counts the spells that add stacks.
DELETE FROM `spell_proc` WHERE `SpellId` IN (280752,391284,373280);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(280752,0,6,0x02000001,0x81,0,0,0x0,0x4,0x0,0x1,0x0,0x0,0,0,0,0,0),
(391284,0,6,0x8000,0,0,0,0x50000,0x0,0x1,0x2,0x0,0x0,0,0,100,0,0),
(373280,0,0,0,0,0,0,0x40000,0x4,0x7,0x3,0x0,0x0,0,0,100,0,0);
