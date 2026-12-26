-- Wavecaller's Seastone: each proc of the equip aura 1295058 (the client's proc flags and procs per minute) adds or takes one
-- stack of Tidal Insight 1295057.

DELETE FROM `spell_script_names` WHERE `spell_id`=1295058;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1295058, 'spell_item_wavecallers_seastone');
