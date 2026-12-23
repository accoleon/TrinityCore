-- Righteous Judgment 414113: Holy Paladin's Judgment 275773 and Hammer of Wrath 1241413 (its override in the wings) cast
-- Consecration 26573 at their target.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (275773, 1241413) AND `ScriptName` = 'spell_pal_righteous_judgment';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(275773, 'spell_pal_righteous_judgment'),
(1241413, 'spell_pal_righteous_judgment');
