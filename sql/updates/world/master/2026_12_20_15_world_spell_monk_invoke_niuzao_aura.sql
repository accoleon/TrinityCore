-- Invoke Niuzao, the Black Ox 132578: the monk's aura holds its 25 s and shares the Stagger ticks with Niuzao.
DELETE FROM `spell_script_names` WHERE `spell_id` = 132578 AND `ScriptName` = 'spell_monk_invoke_niuzao_aura';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(132578, 'spell_monk_invoke_niuzao_aura');
