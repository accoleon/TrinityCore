-- Power Siphon 264130: sacrifices up to 2 Wild Imps, one Demonic Core 264173 each
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warl_power_siphon';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(264130,'spell_warl_power_siphon');

-- Demonic Core 264173 (cast time -100% on Demonbolt 264178, up to 4 stacks): a Demonbolt that took the modifier spends one stack
-- (ProcFlags/Chance from DB2: cast successful, 101; SpellPhaseMask 1 cast; AttributesMask 24 = REQ_SPELLMOD | USE_STACKS_FOR_CHARGES)
DELETE FROM `spell_proc` WHERE `SpellId`=264173;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(264173,0,5,0,0,0,0,0,0,0,1,0,24,0,0,0,0,0);
