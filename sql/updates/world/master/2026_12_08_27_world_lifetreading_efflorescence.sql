-- Efflorescence 1232285, the one Lifetreading grows beneath the Lifebloom target, runs the Efflorescence script
-- (replaces the druid's earlier area and gives the summon its periodic heal aura 81262).
DELETE FROM `spell_script_names` WHERE `spell_id` = 1232285 AND `ScriptName` = 'spell_dru_efflorescence';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1232285, 'spell_dru_efflorescence');
