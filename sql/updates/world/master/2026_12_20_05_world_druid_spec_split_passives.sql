-- Circle of the Wild 474530 / Circle of the Heavens 474541 ("$?a137012[$s3][$s1]%") and Patient Custodian 1270592 carry one
-- effect pair per spec; spell_dru_spec_split_passive zeroes the other spec's pair.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_spec_split_passive';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(474530, 'spell_dru_spec_split_passive'),
(474541, 'spell_dru_spec_split_passive'),
(1270592, 'spell_dru_spec_split_passive');
