-- 164812: a Guardian Druid's Moonfire ticks. 213708: Galactic Guardian ends with the Moonfire the druid casts, not with a proc.

DELETE FROM `spell_script_names` WHERE `spell_id`=213708;
DELETE FROM `spell_script_names` WHERE `spell_id`=164812 AND `ScriptName`='spell_dru_moonfire_guardian_tick';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(164812, 'spell_dru_moonfire_guardian_tick'),
(213708, 'spell_dru_galactic_guardian_buff');
