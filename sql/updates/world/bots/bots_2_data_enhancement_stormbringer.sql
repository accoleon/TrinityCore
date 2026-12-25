-- Enhancement Stormbringer: Lightning Rods (Conductive Energy 455123), Arc Discharge 455096, Lightning Strikes 384450, Overcharge 1251026,
-- the share Tempest 452201 and its overload 463351 deal to the enemies around the target

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_arc_discharge', 'spell_sha_conductive_energy', 'spell_sha_conductive_energy_trigger',
 'spell_sha_lightning_rod_damage', 'spell_sha_lightning_strikes', 'spell_sha_lightning_strikes_spend', 'spell_sha_overcharge',
 'spell_sha_tempest_secondary_targets');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(188443, 'spell_sha_arc_discharge'),
(452201, 'spell_sha_arc_discharge'),
(455123, 'spell_sha_conductive_energy'),
(188196, 'spell_sha_conductive_energy_trigger'),
(188443, 'spell_sha_conductive_energy_trigger'),
(211094, 'spell_sha_conductive_energy_trigger'),
(452201, 'spell_sha_conductive_energy_trigger'),
(197568, 'spell_sha_lightning_rod_damage'),
(384450, 'spell_sha_lightning_strikes'),
(17364, 'spell_sha_lightning_strikes_spend'),
(60103, 'spell_sha_lightning_strikes_spend'),
(115356, 'spell_sha_lightning_strikes_spend'),
(1251026, 'spell_sha_overcharge'),
(452201, 'spell_sha_tempest_secondary_targets'),
(463351, 'spell_sha_tempest_secondary_targets');
