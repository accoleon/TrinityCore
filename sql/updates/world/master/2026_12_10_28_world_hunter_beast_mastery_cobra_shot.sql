-- Hunter: Cobra Shot 193455 shortens Kill Command's recharge (effect 2) and refunds Serpentine Strikes Focus on a critical hit
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_hun_cobra_shot';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(193455,'spell_hun_cobra_shot');
-- Hunter: the pet's Kill Command 83381 adds a Howl of the Pack Leader Kill Command's bonus
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_hun_kill_command_damage';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(83381,'spell_hun_kill_command_damage');
