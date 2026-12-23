-- Devourer Voidsurge from Pierce the Veil and Predator's Wake strikes where the charge lands: Voidblade 1245414 and
-- The Hunt 1246169 are the strikes each charge triggers on landing.

DELETE FROM `spell_script_names` WHERE `spell_id`=1246169;
DELETE FROM `spell_script_names` WHERE `spell_id`=1245414 AND `ScriptName`='spell_dh_voidsurge_arrival';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1245414, 'spell_dh_voidsurge_arrival'),
(1246169, 'spell_dh_voidsurge_arrival');
