-- Frost talents that are dummies in the client data.
-- Gathering Storm 194912: no proc data; it procs on the cast phase of a harmful or helpful spell or ability, and its script reads the
-- Runes the cast spent. Hyperpyrexia 456238: Frost Strike's, Glacial Advance's and Breath of Sindragosa's hits roll its chance; most of
-- them are triggered spells (AttributesMask 2). Remorseless Winter 196770 and 1233152 release Cryogenic Chamber.

DELETE FROM `spell_proc` WHERE `SpellId` IN (194912, 456238);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(194912, 15, 2446352, 4, 0, 1, 0, 100),
(456238, 15, 69648, 0, 1, 2, 2, 35);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (155166, 194912, 456238);
DELETE FROM `spell_script_names` WHERE `spell_id` IN (196770, 1233152) AND `ScriptName`='spell_dk_remorseless_winter_cryogenic_chamber';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(155166, 'spell_dk_breath_of_sindragosa_tick'),
(194912, 'spell_dk_gathering_storm'),
(196770, 'spell_dk_remorseless_winter_cryogenic_chamber'),
(456238, 'spell_dk_hyperpyrexia'),
(1233152, 'spell_dk_remorseless_winter_cryogenic_chamber');
