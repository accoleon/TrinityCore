-- Surging Totem 444995 (Restoration shaman Totemic, replaces Healing Rain): the cast puts a Healing Rain at the totem.
DELETE FROM `spell_script_names` WHERE `spell_id` = 444995 AND `ScriptName` = 'spell_sha_surging_totem';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (444995, 'spell_sha_surging_totem');
