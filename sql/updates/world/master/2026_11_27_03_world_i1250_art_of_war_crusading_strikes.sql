-- Art of War 406064 and Crusading Strikes 408385 scripts (item 1250); 267344 is taken by no build
DELETE FROM `spell_script_names` WHERE `spell_id` IN (267344, 406064, 408385, 406833)
    OR `ScriptName` IN ('spell_pal_art_of_war', 'spell_pal_crusading_strikes', 'spell_pal_crusading_strikes_marker');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(406064, 'spell_pal_art_of_war'),
(408385, 'spell_pal_crusading_strikes'),
(406833, 'spell_pal_crusading_strikes_marker');
