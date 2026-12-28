-- Travel Form's land form 165961: the speed Travel Form (Rank 2) 159456 adds to a form taken out of combat.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_travel_form_speed';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(165961, 'spell_dru_travel_form_speed');
