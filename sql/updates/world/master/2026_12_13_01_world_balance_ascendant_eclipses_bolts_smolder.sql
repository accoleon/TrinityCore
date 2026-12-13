-- Balance: Ascendant Eclipses 1261566's Solar Bolt 1261573 and Lunar Bolt 1263137 always critically strike; Ascendant
-- Eclipses 1261565 turns the druid's critical strikes during an Eclipse into Astral Smolder 1263250.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_ascendant_eclipses_bolt', 'spell_dru_ascendant_eclipses_smolder');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1261573, 'spell_dru_ascendant_eclipses_bolt'),
(1263137, 'spell_dru_ascendant_eclipses_bolt'),
(1261565, 'spell_dru_ascendant_eclipses_smolder');
