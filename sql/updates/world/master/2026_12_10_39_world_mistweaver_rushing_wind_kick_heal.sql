-- Mistweaver Rushing Wind Kick 467307 heals up to 5 allies carrying the monk's heals over time through 1269159.
DELETE FROM `spell_script_names` WHERE `spell_id` = 467307 AND `ScriptName` = 'spell_monk_rushing_wind_kick_heal';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(467307, 'spell_monk_rushing_wind_kick_heal');
