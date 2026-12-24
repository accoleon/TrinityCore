-- Frost talents that are dummies in the client data.
-- Gathering Storm 194912: no proc data; it procs on the cast phase of a harmful or helpful spell or ability, and its script reads the
-- Rune cost of the spell, paid or not. Hyperpyrexia 456238: Frost Strike's, Glacial Advance's and Breath of Sindragosa's hits roll its chance; most of
-- them are triggered spells (AttributesMask 2). Remorseless Winter 196770 releases Cryogenic Chamber and grants Rime for
-- Biting Cold 377056 once its damage 196771 has struck its number of enemies (Frozen Dominion's 1233152:
-- `bots_2_data_frozen_dominion_guardian_elune_procs`).
-- Rime 59057 and Obliteration 207256 roll once per cast: the cast phase of the spells their scripts name (Frost Strike, Glacial Advance;
-- for Obliteration Howling Blast too). Killing Machine 51128: auto attack critical strikes, the chance is its script's.

DELETE FROM `spell_proc` WHERE `SpellId` IN (51128, 59057, 194912, 207256, 456238);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `Chance`) VALUES
(51128, 0, 4, 0, 0, 0, 2, 0, 0, 100),
(59057, 15, 2446352, 4, 0, 1, 0, 0, 2, 100),
(194912, 15, 2446352, 4, 0, 1, 0, 0, 0, 100),
(207256, 15, 2446352, 4, 0, 1, 0, 0, 0, 100),
(456238, 15, 69648, 0, 1, 2, 0, 2, 0, 35);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (155166, 194912, 456238);
DELETE FROM `spell_script_names` WHERE `spell_id`=196770 AND `ScriptName` IN ('spell_dk_remorseless_winter_biting_cold', 'spell_dk_remorseless_winter_cryogenic_chamber');
DELETE FROM `spell_script_names` WHERE `spell_id`=196771 AND `ScriptName`='spell_dk_remorseless_winter_biting_cold_hit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(155166, 'spell_dk_breath_of_sindragosa_tick'),
(194912, 'spell_dk_gathering_storm'),
(196770, 'spell_dk_remorseless_winter_biting_cold'),
(196770, 'spell_dk_remorseless_winter_cryogenic_chamber'),
(196771, 'spell_dk_remorseless_winter_biting_cold_hit'),
(456238, 'spell_dk_hyperpyrexia');
