-- Mistweaver Rushing Wind Kick 467307 triggers its heal 1269159 once; the heal keeps up to 5 allies carrying the monk's heals over time.
DELETE FROM `spell_script_names` WHERE (`spell_id` = 467307 AND `ScriptName` = 'spell_monk_rushing_wind_kick_heal') OR (`spell_id` = 1269159 AND `ScriptName` = 'spell_monk_rushing_wind_kick_heal_targets');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(467307, 'spell_monk_rushing_wind_kick_heal'),
(1269159, 'spell_monk_rushing_wind_kick_heal_targets');
