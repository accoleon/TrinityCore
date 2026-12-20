-- Healing Stream 5672 and Stormstream Totem 1267765 (the totems' periodic auras) heal at the owning shaman's casting speed.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_stream_totem_periodic';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(5672, 'spell_sha_stream_totem_periodic'),
(1267765, 'spell_sha_stream_totem_periodic');
