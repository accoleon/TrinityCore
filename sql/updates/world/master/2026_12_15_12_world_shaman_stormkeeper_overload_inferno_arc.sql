-- Lightning Bolt 188196 and Chain Lightning 188443 record at the cast whether Stormkeeper empowered them, for the
-- Overloads the mastery triggers at the hit (spell_sha_stormkeeper_empowered).
-- Inferno Arc 1259047 also raises Earth Shock 8042, Earthquake's damage 77478 and Tempest 452201 against a target
-- carrying the shaman's Flame Shock (spell_sha_inferno_arc).
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_stormkeeper_empowered';
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_inferno_arc' AND `spell_id` IN (8042,77478,452201);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(188196, 'spell_sha_stormkeeper_empowered'),
(188443, 'spell_sha_stormkeeper_empowered'),
(8042, 'spell_sha_inferno_arc'),
(77478, 'spell_sha_inferno_arc'),
(452201, 'spell_sha_inferno_arc');
