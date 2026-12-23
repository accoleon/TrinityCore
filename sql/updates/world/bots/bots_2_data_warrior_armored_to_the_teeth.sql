-- Armored to the Teeth: Strength equal to a percent of armor

DELETE FROM `spell_script_names` WHERE `spell_id`=384124;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(384124, 'spell_warr_armored_to_the_teeth');
