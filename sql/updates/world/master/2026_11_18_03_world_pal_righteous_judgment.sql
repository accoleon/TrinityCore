-- Righteous Judgment 414113: Holy Paladin's Judgment 275773 casts Consecration 26573 at its target (item 1073).
DELETE FROM `spell_script_names` WHERE `spell_id` = 275773 AND `ScriptName` = 'spell_pal_righteous_judgment';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(275773, 'spell_pal_righteous_judgment');
