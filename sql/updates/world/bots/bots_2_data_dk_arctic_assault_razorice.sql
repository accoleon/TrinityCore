-- Glacial Advance (194913, a dummy) fires its damage 195975.
-- Glacial Advance (195975, damage): applies Razorice (51714) to each enemy struck; Arctic Assault (456230) fires it with
-- its effectiveness when Killing Machine is consumed

DELETE FROM `spell_script_names` WHERE `spell_id` IN (194913, 195975);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(194913, 'spell_dk_glacial_advance'),
(195975, 'spell_dk_glacial_advance_damage');
