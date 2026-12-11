-- Templar Higher Calling 431687 extends Shake the Heavens; Zul'jin's Guillotine Technique 1291728 casts Guillotine 1306604
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_higher_calling', 'spell_item_zuljins_guillotine_technique');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(431687, 'spell_pal_higher_calling'),
(1291728, 'spell_item_zuljins_guillotine_technique');

-- 431687 procs on a successful cast (DB2 ProcTypeMask2 4), triggered casts included: the Crusading Strikes swing and the
-- Divine Toll Hammer of Wrath are triggered
DELETE FROM `spell_proc` WHERE `SpellId` = 431687;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(431687, 0, 10, 0, 0, 0, 0, 0, 0x4, 0x7, 0x1, 0, 0x2, 0, 0, 100, 0, 0);
