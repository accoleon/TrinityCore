DELETE FROM `spell_script_names` WHERE `spell_id` IN (375576, 386731);
DELETE FROM `spell_script_names` WHERE `spell_id`=406957 AND `ScriptName` IN ('spell_pal_judgment', 'spell_pal_judgment_of_justice');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(375576, 'spell_pal_divine_toll'),
(386731, 'spell_pal_divine_toll'),
(406957, 'spell_pal_judgment'),
(406957, 'spell_pal_judgment_of_justice');
