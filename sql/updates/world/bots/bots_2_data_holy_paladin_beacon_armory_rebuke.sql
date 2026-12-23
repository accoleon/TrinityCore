-- Holy Paladin: the beacons of Faith and the Savior follow the same talents as Beacon of Light, Saved by the Light shields their bearers, Armory of
-- Light blocks spells, Authoritative Rebuke shortens Cleanse and Rebuke.
-- The beacons on damage taken, a second apart (the client data's flags and recovery); the talent on an interrupt or a dispel (hit mask 20480), helpful spells included for Cleanse.

DELETE FROM `spell_proc` WHERE `SpellId`=469886;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`) VALUES
(469886, 10, 87312, 7, 2, 20480, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (156910, 157128, 469886, 1244893, 1277443);
DELETE FROM `spell_script_names` WHERE `spell_id`=53563 AND `ScriptName`='spell_pal_saved_by_the_light';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(53563, 'spell_pal_saved_by_the_light'),
(156910, 'spell_pal_holy_beacon_talents'),
(156910, 'spell_pal_saved_by_the_light'),
(157128, 'spell_pal_saved_by_the_light_absorb'),
(469886, 'spell_pal_authoritative_rebuke'),
(1244893, 'spell_pal_holy_beacon_talents'),
(1244893, 'spell_pal_saved_by_the_light'),
(1277443, 'spell_pal_armory_of_light');
