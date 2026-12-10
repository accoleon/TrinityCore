-- Hunter: Cobra Shot 193455 shortens Kill Command's recharge (effect 2) and refunds Serpentine Strikes Focus on a critical hit
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_hun_cobra_shot';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(193455,'spell_hun_cobra_shot');
