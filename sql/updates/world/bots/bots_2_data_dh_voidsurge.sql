-- Devourer (Void-Scarred) Demonsurge: the first Reaper's Toll, Pierce the Veil and Predator's Wake of each Void Metamorphosis
-- induce a Voidsurge (1246160).

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dh_voidsurge' AND `spell_id` IN (1245470, 1245483, 1259431);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1245470, 'spell_dh_voidsurge'),
(1245483, 'spell_dh_voidsurge'),
(1259431, 'spell_dh_voidsurge');
