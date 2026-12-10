-- Devourer: Devour (1217610) grants 1288123's Fury and Reap (1226019) grants 1261679's Fury on cast, as Consume grants 1261710's
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dh_devour_energize','spell_dh_reap_energize');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1217610,'spell_dh_devour_energize'),
(1226019,'spell_dh_reap_energize');
