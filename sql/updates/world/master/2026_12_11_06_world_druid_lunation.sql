-- Lunation (429539): Balance's Arcane casts reduce the cooldowns of Fury of Elune and the moons.
DELETE FROM `spell_script_names` WHERE `spell_id` = 429539 AND `ScriptName` = 'spell_dru_lunation';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(429539, 'spell_dru_lunation');
