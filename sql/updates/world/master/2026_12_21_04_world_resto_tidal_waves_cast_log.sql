-- Restoration Shaman: a cast-time line for Healing Wave 77472 and Chain Heal 1064 (Tidal Waves 53390 up or not).
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_sha_resto_cast_time_log';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(77472, 'spell_sha_resto_cast_time_log'),
(1064, 'spell_sha_resto_cast_time_log');
