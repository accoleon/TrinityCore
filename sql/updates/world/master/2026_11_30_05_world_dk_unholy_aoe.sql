-- Unholy Death Knight: Epidemic 207317 / Graveyard 383269 (plagued targets take 212739 / 383313), their damage spells (no splash on the infected target),
-- Necrotic Coil 1242174 (Shadowstrike 1242172 / Shadow 1242178 in a band; the area triggers have no create-properties rows).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_epidemic_graveyard','spell_dk_epidemic_graveyard_damage','spell_dk_necrotic_coil');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(207317,'spell_dk_epidemic_graveyard'),
(383269,'spell_dk_epidemic_graveyard'),
(212739,'spell_dk_epidemic_graveyard_damage'),
(383313,'spell_dk_epidemic_graveyard_damage'),
(1242174,'spell_dk_necrotic_coil');

-- Vampiric Strike 433901: the generated proc entry lacks PROC_ATTR_TRIGGERED_CAN_PROC (it is set only for taken-hit flags), so Epidemic / Graveyard / Necrotic
-- Coil / Death Coil damage spells, all cast triggered, never reach CheckProc. Same DBC proc flags (0x10010) and hit phase, plus AttributesMask 2.
DELETE FROM `spell_proc` WHERE `SpellId` = 433901;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`)
VALUES (433901,0,0,0,0,0,0,65552,0,0,2,0,2,0,0,0,0,0);
