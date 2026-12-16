-- 414613 Lunar Beam: the area damage skips the beam's own target (it takes 1270292) and hits up to 5 other enemies
DELETE FROM `spell_script_names` WHERE `spell_id`=414613 AND `ScriptName`='spell_dru_lunar_beam_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(414613, 'spell_dru_lunar_beam_damage');
