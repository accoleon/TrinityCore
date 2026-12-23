-- Celestial Harmony 343655: Invoke Yu'lon, the Jade Serpent 322118 applies Chi Cocoons 406139, as Invoke Chi-Ji 325197 does.

DELETE FROM `spell_script_names` WHERE `spell_id`=322118 AND `ScriptName`='spell_monk_invoke_yulon_celestial_harmony';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(322118, 'spell_monk_invoke_yulon_celestial_harmony');
