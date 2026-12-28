-- 414613 Lunar Beam: the area damage hits up to 5 enemies in the beam, its own target among them

DELETE FROM `spell_script_names` WHERE `spell_id`=414613;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(414613, 'spell_dru_lunar_beam_damage');
