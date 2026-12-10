-- Mountain Thane Lightning Strikes 434969: the keystone's spell script, and the melee ability damage proc flags the spell lacks.
DELETE FROM `spell_script_names` WHERE `spell_id` = 434969 AND `ScriptName` = 'spell_warr_lightning_strikes';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(434969, 'spell_warr_lightning_strikes');

DELETE FROM `spell_proc` WHERE `SpellId` = 434969;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(434969, 0, 0, 0, 0, 0, 0, 16, 0, 1, 2, 0, 0, 0, 0, 100, 0, 0);
