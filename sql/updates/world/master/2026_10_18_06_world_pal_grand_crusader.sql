-- item 664: Grand Crusader (85043) never procd. eff0 is APPLY_AURA DUMMY (amount 15 = the chance), no script row, no spell_proc row.
-- Avoid path: spell_proc HitMask MISS|DODGE|PARRY (0x4|0x10|0x20), Chance 0 = spell's own 100 (the script rolls the amount), ICD from the DB2 ProcCategoryRecovery.
-- Cast path: Blessed Hammer 204019 / Crusader Strike 35395 roll once per cast (Hammer of the Righteous 53595 is rolled in its existing script).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (85043, -85043, 204019, 35395) AND `ScriptName` IN ('spell_pal_grand_crusader', 'spell_pal_grand_crusader_cast');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(85043, 'spell_pal_grand_crusader'),
(204019, 'spell_pal_grand_crusader_cast'),
(35395, 'spell_pal_grand_crusader_cast');

DELETE FROM `spell_proc` WHERE `SpellId` = 85043;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(85043, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x34, 0, 0, 0, 0, 0, 0);
