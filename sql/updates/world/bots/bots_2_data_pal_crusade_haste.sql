-- Crusade 1253598 (Retribution talent): Avenging Wrath 31884 / 454351 effect 10 haste is 0 without the talent, starts at
-- Crusade effect 0 with it and grows by Crusade effect 0 per Holy Power spent during the wings, capped at Crusade effect 1.
-- Crusade procs from its DB2 proc flags (cast successful); no spell_proc row.

DELETE FROM `spell_script_names` WHERE `spell_id`=1253598;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_pal_avenging_wrath_crusade_haste' AND `spell_id` IN (31884, 454351);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(31884, 'spell_pal_avenging_wrath_crusade_haste'),
(454351, 'spell_pal_avenging_wrath_crusade_haste'),
(1253598, 'spell_pal_crusade_haste');
