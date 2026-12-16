-- Shadow Priest: Tormented Spirits, Idol of N'Zoth, Shadowy Apparition Shadeburst and Screams of the Void scripts;
-- Hallucinations procs from its four named spells only.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_tormented_spirits','spell_pri_idol_of_nzoth','spell_pri_shadowy_apparition_shadeburst','spell_pri_screams_of_the_void','spell_pri_screams_of_the_void_buff');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(391284,'spell_pri_tormented_spirits'),
(373280,'spell_pri_idol_of_nzoth'),
(148859,'spell_pri_shadowy_apparition_shadeburst'),
(1264175,'spell_pri_shadowy_apparition_shadeburst'),
(375767,'spell_pri_screams_of_the_void'),
(393919,'spell_pri_screams_of_the_void_buff');

-- Void Apparition (1264175) carries the Shadowy Apparition missile's Auspicious Spirits Insanity rule.
DELETE FROM `spell_script_names` WHERE `spell_id`=1264175 AND `ScriptName`='spell_pri_auspicious_spirits';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1264175,'spell_pri_auspicious_spirits');

-- Hallucinations (280752): Dispel Magic (528), Mass Dispel (32375), Purify Disease (213634) and Power Word: Shield (17)
-- casts generate Insanity; the client data proc has no class mask, so every successful cast procced it.
-- Tormented Spirits (391284): Shadow Word: Pain damage, its impact and its ticks.
-- Idol of N'Zoth (373280): successful casts and periodic damage ticks; the script counts the spells that add stacks.
-- Screams of the Void (375767): successful Shadow Word: Madness casts.
DELETE FROM `spell_proc` WHERE `SpellId` IN (280752,391284,373280,375767);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(280752,0,6,0x02000001,0x81,0,0,0x0,0x4,0x0,0x1,0x0,0x0,0,0,0,0,0),
(391284,0,6,0x8000,0,0,0,0x50000,0x0,0x1,0x2,0x0,0x0,0,0,100,0,0),
(373280,0,0,0,0,0,0,0x40000,0x4,0x7,0x3,0x0,0x0,0,0,100,0,0),
(375767,0,6,0,0,0x800000,0,0x0,0x4,0x0,0x1,0x0,0x0,0,0,100,0,0);
