-- Brewmaster Mastery: Elusive Brawler: 195630 is removed on a dodge (script); 117906 grants stacks from melee taken and Blackout Kick only (script)
DELETE FROM `spell_proc` WHERE `SpellId` IN (195630);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(195630,0,0,0,0,0,0,0x28,0,0,0,0x10,0,0,0,0,0,0);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_elusive_brawler','spell_monk_mastery_elusive_brawler');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(195630,'spell_monk_elusive_brawler'),
(117906,'spell_monk_mastery_elusive_brawler');
