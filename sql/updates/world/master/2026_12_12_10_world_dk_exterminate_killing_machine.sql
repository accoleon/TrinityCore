-- Exterminate (441424, first scythe): for Frost it grants Killing Machine at the Exterminate talent's (441378) effect 5 chance
DELETE FROM `spell_script_names` WHERE `spell_id` = 441424 AND `ScriptName` = 'spell_dk_exterminate_killing_machine';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(441424, 'spell_dk_exterminate_killing_machine');
