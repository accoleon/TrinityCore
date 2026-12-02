-- Bestial Wrath (1246860): both dummy effects apply Bestial Wrath 1246865 (spell_den_of_nalorakk_bestial_wrath).
DELETE FROM `spell_script_names` WHERE `spell_id` = 1246860;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (1246860, 'spell_den_of_nalorakk_bestial_wrath');
