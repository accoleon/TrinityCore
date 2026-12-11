-- Convoke the Spirits casts its druid spells; Invoke Yu'lon's Soothing Breath heals three allies at a time
DELETE FROM `spell_script_names` WHERE (`spell_id`=391528 AND `ScriptName`='spell_dru_convoke_the_spirits') OR (`spell_id`=322118 AND `ScriptName`='spell_monk_invoke_yulon') OR (`spell_id`=343737 AND `ScriptName`='spell_monk_soothing_breath');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(391528, 'spell_dru_convoke_the_spirits'),
(322118, 'spell_monk_invoke_yulon'),
(343737, 'spell_monk_soothing_breath');
