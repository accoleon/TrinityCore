-- Restoration Druid: Everbloom (Lifebloom refresh bloom, Swiftmend Blooming Frenzy, bloom splash), Wildstalker Thriving Growth
-- Symbiotic Blooms with Implant, Twin Sprouts, Rampancy and Bursting Growth.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (740, 33778, 439528, 439530, 440121);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((774, 'spell_dru_rejuvenation_bursting_growth'), (18562, 'spell_dru_swiftmend_blooms'), (33763, 'spell_dru_lifebloom_refresh'), (48438, 'spell_dru_wild_growth_implant'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(740, 'spell_dru_tranquility_aura'),
(774, 'spell_dru_rejuvenation_bursting_growth'),
(18562, 'spell_dru_swiftmend_blooms'),
(33763, 'spell_dru_lifebloom_refresh'),
(33778, 'spell_dru_lifebloom_bloom_everbloom'),
(48438, 'spell_dru_wild_growth_implant'),
(439528, 'spell_dru_thriving_growth'),
(439530, 'spell_dru_symbiotic_blooms'),
(440121, 'spell_dru_bursting_growth_heal');
