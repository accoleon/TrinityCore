-- Icy Death Torrent (435010): auto attack critical strikes send the torrent 439539; the class set 1296652 raises it only through
-- Remorseless Winter's damage

DELETE FROM `spell_script_names` WHERE `spell_id` IN (435010, 1296652);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(435010, 'spell_dk_icy_death_torrent'),
(1296652, 'spell_dk_freezing_tempest');
