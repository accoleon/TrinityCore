-- Starweaver 393940: Starsurge rolls Starweaver's Warp 393942 (a free Starfall), Starfall rolls Starweaver's Weft 393944 (a free Starsurge).

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_starweaver' AND `spell_id` IN (78674, 191034);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(78674, 'spell_dru_starweaver'),
(191034, 'spell_dru_starweaver');
