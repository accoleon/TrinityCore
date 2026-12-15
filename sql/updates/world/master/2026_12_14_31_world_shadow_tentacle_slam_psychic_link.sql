-- Shadow priest: Tentacle Slam 1227280 and Psychic Link 199484 scripts.
-- Tentacle Slam 1227280: the slam's damage 1227621 and its Vampiric Touch applications (spell_pri_tentacle_slam).
DELETE FROM `spell_script_names` WHERE `spell_id`=1227280 AND `ScriptName`='spell_pri_tentacle_slam';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1227280, 'spell_pri_tentacle_slam');

-- Psychic Link 199484 and its damage 199486 (spell_pri_psychic_link, spell_pri_psychic_link_damage).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_psychic_link','spell_pri_psychic_link_damage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(199484, 'spell_pri_psychic_link'),
(199486, 'spell_pri_psychic_link_damage');
