-- Shadow Priest: Tormented Spirits, Idol of N'Zoth, Shadowy Apparition Shadeburst and Screams of the Void scripts;
-- Hallucinations procs from its four named spells only.
-- Void Apparition (1264175) carries the Shadowy Apparition missile's Auspicious Spirits Insanity rule.
-- Hallucinations (280752): Dispel Magic (528), Mass Dispel (32375), Purify Disease (213634) and Power Word: Shield (17)
-- casts generate Insanity; the client data proc has no class mask, so every successful cast procced it.
-- Tormented Spirits (391284): Shadow Word: Pain damage, its impact and its ticks.
-- Idol of N'Zoth (373280): successful casts and periodic damage ticks; the script counts the spells that add stacks.
-- Screams of the Void (375767): successful Shadow Word: Madness casts.

DELETE FROM `spell_proc` WHERE `SpellId` IN (280752, 373280, 375767, 391284);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(280752, 6, 33554433, 129, 0, 0, 4, 0, 1, 0),
(373280, 0, 0, 0, 0, 262144, 4, 7, 3, 100),
(375767, 6, 0, 0, 8388608, 0, 4, 0, 1, 100),
(391284, 6, 32768, 0, 0, 327680, 0, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (373280, 375767, 391284, 393919, 1264175);
DELETE FROM `spell_script_names` WHERE `spell_id`=148859 AND `ScriptName`='spell_pri_shadowy_apparition_shadeburst';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(148859, 'spell_pri_shadowy_apparition_shadeburst'),
(373280, 'spell_pri_idol_of_nzoth'),
(375767, 'spell_pri_screams_of_the_void'),
(391284, 'spell_pri_tormented_spirits'),
(393919, 'spell_pri_screams_of_the_void_buff'),
(1264175, 'spell_pri_auspicious_spirits'),
(1264175, 'spell_pri_shadowy_apparition_shadeburst');
