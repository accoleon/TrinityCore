-- Art of War 406064 and Crusading Strikes 408385 scripts (its energize and Blessed Champion's targets); 267344 is taken by no build

DELETE FROM `spell_script_names` WHERE `spell_id` IN (406064, 406833, 408385);
DELETE FROM `spell_script_names` WHERE `spell_id`=267344 AND `ScriptName`='spell_pal_art_of_war';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(406064, 'spell_pal_art_of_war'),
(406833, 'spell_pal_crusading_strikes_marker'),
(408385, 'spell_pal_blessed_champion_strike'),
(408385, 'spell_pal_crusading_strikes');
