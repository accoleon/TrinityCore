-- Violent Euphoria 1270717: Bladestorm's end grants 15% haste (1270731) for 8 sec.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warr_bladestorm_violent_euphoria';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(227847, 'spell_warr_bladestorm_violent_euphoria'),
(446035, 'spell_warr_bladestorm_violent_euphoria');

-- Skyfury 462854: an auto attack has a 20% chance (SpellAuraOptions ProcChance, ProcTypeMask 4) to strike again,
-- 100 ms proc recovery.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_skyfury';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(462854, 'spell_sha_skyfury');
DELETE FROM `spell_proc` WHERE `SpellId`=462854;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(462854, 0, 0, 0, 0, 0, 0, 0x4, 0, 0, 0, 0, 0, 0, 0, 20, 100, 0);
