-- Inundate 378776: its Maelstrom 378777 comes from Purge, Greater Purge, Cleanse Spirit, Healing Stream Totem, Hex and Wind Shear
-- casts in combat only; the DB2 proc data alone fires it on every spell.
DELETE FROM `spell_script_names` WHERE `spell_id` = 378776 AND `ScriptName` = 'spell_sha_inundate';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(378776, 'spell_sha_inundate');
