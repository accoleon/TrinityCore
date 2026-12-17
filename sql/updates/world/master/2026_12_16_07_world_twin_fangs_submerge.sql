-- The Twin Fangs (DungeonEncounter 3421): Submerge 1308556 strikes no player and lays its Noxious Slick when the venom
-- lands (boss_twin_fangs), not at the cast.
DELETE FROM `spell_script_names` WHERE `spell_id`=1308556 AND `ScriptName`='spell_twin_fangs_submerge';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1308556,'spell_twin_fangs_submerge');
