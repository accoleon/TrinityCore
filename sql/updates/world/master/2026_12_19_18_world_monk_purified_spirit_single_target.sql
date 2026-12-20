-- Purified Spirit 450820: the expelled share lands on the enemy each cast names, not on every enemy within 40 yd
DELETE FROM `spell_script_names` WHERE `spell_id`=450820 AND `ScriptName`='spell_monk_residual_single_target';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(450820,'spell_monk_residual_single_target');
