-- Devourer: Devour (1217610) grants 1288123's Fury on cast, as Consume grants 1261710's. Reap grants 1261679's Fury only through
-- Scythe's Embrace (spell_dh_scythes_embrace), so no unconditional Reap energize row.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dh_devour_energize','spell_dh_reap_energize');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1217610,'spell_dh_devour_energize');
