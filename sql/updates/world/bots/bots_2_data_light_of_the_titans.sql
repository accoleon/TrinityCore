-- Light of the Titans (Protection Paladin talent) and its heal over time

DELETE FROM `spell_script_names` WHERE `spell_id` IN (378405, 378412);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(378405, 'spell_pal_light_of_the_titans'),
(378412, 'spell_pal_light_of_the_titans_hot');
