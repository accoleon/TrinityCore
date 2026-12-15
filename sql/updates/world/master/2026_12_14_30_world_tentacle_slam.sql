-- Tentacle Slam 1227280: the slam's damage 1227621 and its Vampiric Touch applications (spell_pri_tentacle_slam).
DELETE FROM `spell_script_names` WHERE `spell_id`=1227280 AND `ScriptName`='spell_pri_tentacle_slam';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1227280, 'spell_pri_tentacle_slam');
