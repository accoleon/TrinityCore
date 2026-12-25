-- Grand Crusader (85043) never procd. eff0 is APPLY_AURA DUMMY (amount 15 = the chance), no script row, no spell_proc row.
-- Avoid path: spell_proc HitMask MISS|DODGE|PARRY (0x4|0x10|0x20), Chance 0 = spell's own 100 (the script rolls the amount), ICD from the DB2 ProcCategoryRecovery.
-- Cast path: Blessed Hammer 204019 / Crusader Strike 35395 roll once per cast (Hammer of the Righteous 53595 is rolled in its existing script).

DELETE FROM `spell_proc` WHERE `SpellId`=85043;
INSERT INTO `spell_proc` (`SpellId`, `HitMask`) VALUES
(85043, 52);

-- Crusader Strike 35395 also strikes Blessed Champion's targets.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_blessed_champion_strike', 'spell_pal_grand_crusader_cast', 'spell_pal_grand_crusader') AND `spell_id` IN (35395, 85043, 204019);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(35395, 'spell_pal_blessed_champion_strike'),
(35395, 'spell_pal_grand_crusader_cast'),
(85043, 'spell_pal_grand_crusader'),
(204019, 'spell_pal_grand_crusader_cast');
