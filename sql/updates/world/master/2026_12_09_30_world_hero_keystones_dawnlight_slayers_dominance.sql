-- Herald of the Sun Dawnlight charges 431522 and Slayer's Dominance 444767: the hero tree keystones' spell scripts.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (431522, 444767) AND `ScriptName` IN ('spell_pal_dawnlight_charges', 'spell_warr_slayers_dominance');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(431522, 'spell_pal_dawnlight_charges'),
(444767, 'spell_warr_slayers_dominance');
