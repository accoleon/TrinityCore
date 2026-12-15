-- The Twin Fangs (DungeonEncounter 3421): Deadly Venom 1297338, the venom pool's aura, strikes for a share of maximum health.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_twin_fangs_deadly_venom';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1297338,'spell_twin_fangs_deadly_venom');
