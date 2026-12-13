-- Inferno Arc (1259047): Lightning Bolt, Chain Lightning, Elemental Blast and their Overloads deal its percent more
-- damage to a target carrying the shaman's Flame Shock (spell_sha_inferno_arc).
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_inferno_arc';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(188196, 'spell_sha_inferno_arc'),
(45284, 'spell_sha_inferno_arc'),
(188443, 'spell_sha_inferno_arc'),
(45297, 'spell_sha_inferno_arc'),
(117014, 'spell_sha_inferno_arc'),
(120588, 'spell_sha_inferno_arc');
