-- Shadow Priest: Voidform (228260) applies its buff, fires a Void Volley and grants Void Volley charges;
-- Voidform's end grants Crushing Void charges; Tentacle Slam rolls the Priest Shadow 12.1 Class Set 4pc.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_voidform','spell_pri_voidform_buff','spell_pri_tentacle_slam_class_set');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(228260,'spell_pri_voidform'),
(194249,'spell_pri_voidform_buff'),
(1227280,'spell_pri_tentacle_slam_class_set');
