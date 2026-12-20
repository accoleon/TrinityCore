-- Improved cure talents complete their cure's 0-point dispel effects (Purify Spirit, Nature's Cure, Cleanse, Purify, Detox)
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_purify_spirit','spell_dru_natures_cure','spell_pal_cleanse','spell_pri_purify','spell_monk_detox');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77130,'spell_sha_purify_spirit'),
(88423,'spell_dru_natures_cure'),
(4987,'spell_pal_cleanse'),
(527,'spell_pri_purify'),
(115450,'spell_monk_detox');
