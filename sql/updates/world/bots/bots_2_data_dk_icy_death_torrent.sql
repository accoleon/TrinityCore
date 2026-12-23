-- Icy Death Torrent (435010): auto attack critical strikes send the torrent 439539

DELETE FROM `spell_script_names` WHERE `spell_id`=435010;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(435010, 'spell_dk_icy_death_torrent');
