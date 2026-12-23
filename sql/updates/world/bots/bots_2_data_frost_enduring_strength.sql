-- Frost Death Knight: Pillar of Frost's expiry grants Enduring Strength

DELETE FROM `spell_script_names` WHERE `spell_id`=51271 AND `ScriptName`='spell_dk_pillar_of_frost_enduring_strength';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(51271, 'spell_dk_pillar_of_frost_enduring_strength');
