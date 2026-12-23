-- 157319 Primal Storm Elemental, 462990 Lesser Primal Storm Elemental: Wind Gust's haste 263806 ends with the elemental
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_sha_storm_elemental_wind_gust';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(157319, 'spell_sha_storm_elemental_wind_gust'),
(462990, 'spell_sha_storm_elemental_wind_gust');
