-- Devourer (Void-Scarred) Burning Blades 452408: Voidblade 1245414 and Hungering Slash 1239127 deal the talent's percent of
-- their damage again over 1245654.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dh_burning_blades_devourer';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1245414,'spell_dh_burning_blades_devourer'),
(1239127,'spell_dh_burning_blades_devourer');
