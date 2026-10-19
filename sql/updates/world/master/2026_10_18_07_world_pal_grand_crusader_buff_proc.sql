-- item 664 run 5: Grand Crusader buff 85416 (aura 108 ADD_PCT_MODIFIER, 1 DB2 charge) has no spell_proc row and 108 is not auto-generated,
-- so the charge was never dropped and the aura stayed 6 s. Drop it on the Avenger's Shield cast phase: family 10, AS SpellClassMask {0x4000,0,0x2,0} -> the 0x4000 bit is flag128 word 0 (SpellFamilyMask0).
DELETE FROM `spell_script_names` WHERE `spell_id` = 85416 AND `ScriptName` = 'spell_pal_grand_crusader_buff';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (85416, 'spell_pal_grand_crusader_buff');

DELETE FROM `spell_proc` WHERE `SpellId` = 85416;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(85416, 0, 10, 0x4000, 0, 0, 0, 0x10000, 0, 0x7, 0x1, 0, 0, 0, 0, 0, 0, 0);
