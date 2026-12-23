-- Devourer class set 2 piece (1296615) Soulburst: a Reap, Cull or Eradicate gathering enough souls readies 1297433, and the
-- next Consume or Devour explodes in 1297432 (with the 4 piece 1296616: soul fragments and Moment of Craving).

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dh_devourer_soulburst' AND `spell_id` IN (473662, 1217610);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(473662, 'spell_dh_devourer_soulburst'),
(1217610, 'spell_dh_devourer_soulburst');
