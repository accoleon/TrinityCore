-- Bring Me Another 1265138: "Gaining an Empty Barrel resets the cooldown of Keg Smash". The talent has no proc or trigger
-- effect; the Empty Barrel 1265307 cast (from Bring Me Another 1265129's Brew proc or 1265141's Celestial Infusion,
-- Celestial Brew and Fortifying Brew) gives Keg Smash a charge back.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_monk_empty_barrel_keg_reset';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1265307,'spell_monk_empty_barrel_keg_reset');
