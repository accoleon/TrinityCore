-- Righteous Judgment 414113: Hammer of Wrath 1241413, which replaces Holy Paladin's Judgment 275773 in the wings, casts Consecration 26573 at
-- its target too.
DELETE FROM `spell_script_names` WHERE `spell_id` = 1241413 AND `ScriptName` = 'spell_pal_righteous_judgment';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1241413, 'spell_pal_righteous_judgment');
