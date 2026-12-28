-- Field Dressing 1271926: the self-healing percent of effect 1 is added to effect 0's for the warrior's own heals

DELETE FROM `spell_script_names` WHERE `spell_id`=1271926;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1271926, 'spell_warr_field_dressing');
