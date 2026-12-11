-- 73325 Leap of Faith: its script effect casts 92833 on the ally, which jumps the ally in front of the priest
DELETE FROM `spell_script_names` WHERE `spell_id`=73325 AND `ScriptName`='spell_pri_leap_of_faith';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(73325, 'spell_pri_leap_of_faith');
