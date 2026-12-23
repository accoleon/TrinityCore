-- Power Siphon 264130: sacrifices up to 2 Wild Imps, one Demonic Core 264173 each
-- Demonic Core 264173 (cast time -100% on Demonbolt 264178, up to 4 stacks): a Demonbolt that took the modifier spends one stack
-- (ProcFlags/Chance from DB2: cast successful, 101; SpellPhaseMask 1 cast; AttributesMask 24 = REQ_SPELLMOD | USE_STACKS_FOR_CHARGES)

DELETE FROM `spell_proc` WHERE `SpellId`=264173;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellPhaseMask`, `AttributesMask`) VALUES
(264173, 5, 1, 24);

DELETE FROM `spell_script_names` WHERE `spell_id`=264130;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(264130, 'spell_warl_power_siphon');
