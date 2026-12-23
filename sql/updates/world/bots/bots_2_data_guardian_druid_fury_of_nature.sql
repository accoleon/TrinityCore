-- Fury of Nature 370701 takes its value from the talent's rank.

DELETE FROM `spell_script_names` WHERE `spell_id`=370701;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(370701, 'spell_dru_fury_of_nature');
