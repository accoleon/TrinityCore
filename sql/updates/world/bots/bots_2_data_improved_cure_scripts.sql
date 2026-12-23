-- Improved cure talents complete their cure's 0-point dispel effects (Purify Spirit, Nature's Cure, Cleanse, Purify, Detox)

DELETE FROM `spell_script_names` WHERE `spell_id` IN (527, 4987, 77130, 88423, 115450);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(527, 'spell_pri_purify'),
(4987, 'spell_pal_cleanse'),
(77130, 'spell_sha_purify_spirit'),
(88423, 'spell_dru_natures_cure'),
(115450, 'spell_monk_detox');
