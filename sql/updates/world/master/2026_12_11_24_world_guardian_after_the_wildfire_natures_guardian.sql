-- Guardian Druid: After the Wildfire heals allies near the druid for each effect 1 Rage spent; Mastery: Nature's Guardian
-- raises the healing the druid receives as a separate Nature's Guardian heal (227034); the burst (371982) heals the
-- injured allies in reach first
DELETE FROM `spell_script_names` WHERE `spell_id`=371905 AND `ScriptName`='spell_dru_after_the_wildfire';
DELETE FROM `spell_script_names` WHERE `spell_id`=371982 AND `ScriptName`='spell_dru_after_the_wildfire_heal';
DELETE FROM `spell_script_names` WHERE `spell_id`=155783 AND `ScriptName`='spell_dru_natures_guardian';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(371905,'spell_dru_after_the_wildfire'),
(371982,'spell_dru_after_the_wildfire_heal'),
(155783,'spell_dru_natures_guardian');

-- ProcFlags 0 keeps the DB2 proc type mask: Rage spenders (melee and helpful abilities) for After the Wildfire,
-- heals taken for the mastery
DELETE FROM `spell_proc` WHERE `SpellId` IN (371905,155783);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(371905,0x0,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x7,0x1,0x0,0x0,0x0,0,100,0,0),
(155783,0x0,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x2,0x2,0x0,0x2,0x0,0,100,0,0);
