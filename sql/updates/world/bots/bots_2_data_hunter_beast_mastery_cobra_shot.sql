-- Hunter: Cobra Shot 193455 shortens Kill Command's recharge (effect 2) and refunds Serpentine Strikes Focus on a critical hit
-- Hunter: the pet's Kill Command 83381 adds a Howl of the Pack Leader Kill Command's bonus

DELETE FROM `spell_script_names` WHERE `spell_id`=83381;
DELETE FROM `spell_script_names` WHERE `spell_id`=193455 AND `ScriptName`='spell_hun_cobra_shot';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(83381, 'spell_hun_kill_command_damage'),
(193455, 'spell_hun_cobra_shot');
