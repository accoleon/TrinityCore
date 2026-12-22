-- Exacerbating Wounds 1271839, Strike for the Heart 441845 and Barbaric Training 383082 hold the amounts of several specializations:
-- the scripts keep the owner's own
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1271839, 441845) AND `ScriptName`='spell_dru_spec_split_passive';
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warr_barbaric_training';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1271839, 'spell_dru_spec_split_passive'),
(441845, 'spell_dru_spec_split_passive'),
(383082, 'spell_warr_barbaric_training');
