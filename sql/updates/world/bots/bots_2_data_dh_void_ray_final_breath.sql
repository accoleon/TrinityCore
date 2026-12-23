-- Void Ray's ticks (1213649, 1214595): the Final Breath tick at the end of a full channel deals Final Breath's percent of a tick

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dh_void_ray_final_breath' AND `spell_id` IN (1213649, 1214595);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1213649, 'spell_dh_void_ray_final_breath'),
(1214595, 'spell_dh_void_ray_final_breath');
