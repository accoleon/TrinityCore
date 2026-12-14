-- Restoration Druid: Everbloom (Lifebloom refresh bloom, Swiftmend Blooming Frenzy, bloom splash), Wildstalker Thriving Growth
-- Symbiotic Blooms with Implant, Twin Sprouts, Rampancy and Bursting Growth.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_lifebloom_refresh','spell_dru_lifebloom_bloom_everbloom','spell_dru_thriving_growth','spell_dru_symbiotic_blooms','spell_dru_bursting_growth_heal','spell_dru_rejuvenation_bursting_growth','spell_dru_swiftmend_blooms','spell_dru_wild_growth_implant');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(33763, 'spell_dru_lifebloom_refresh'),
(33778, 'spell_dru_lifebloom_bloom_everbloom'),
(439528, 'spell_dru_thriving_growth'),
(439530, 'spell_dru_symbiotic_blooms'),
(440121, 'spell_dru_bursting_growth_heal'),
(774, 'spell_dru_rejuvenation_bursting_growth'),
(18562, 'spell_dru_swiftmend_blooms'),
(48438, 'spell_dru_wild_growth_implant');
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_tranquility_aura';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (740, 'spell_dru_tranquility_aura');
