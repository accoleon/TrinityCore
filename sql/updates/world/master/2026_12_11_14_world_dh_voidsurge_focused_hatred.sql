-- Focused Hatred (452405): Voidsurge (1246160) deals more damage the fewer targets it strikes
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dh_voidsurge_focused_hatred';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1246160,'spell_dh_voidsurge_focused_hatred');
