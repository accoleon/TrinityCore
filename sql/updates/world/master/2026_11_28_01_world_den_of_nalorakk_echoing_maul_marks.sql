-- Nalorakk (246404) Echoing Maul as the client data has it: 1242860 marks 3 players with 1242869 (4 s); on expiry an Echo
-- of Nalorakk drops at the bearer and 1242887 lands there; every Echo casts 1242976 when Nalorakk casts 1242860, landing
-- 1242887 around itself. 1242887's script only logs its targets.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_nalorakk_echoing_maul_mark','spell_nalorakk_echo_echoing_maul','spell_nalorakk_echoing_maul_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1242869,'spell_nalorakk_echoing_maul_mark'),
(1242976,'spell_nalorakk_echo_echoing_maul'),
(1242887,'spell_nalorakk_echoing_maul_damage');
