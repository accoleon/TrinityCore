-- Punishment 403530 (Paladin class talent): extra Blessed Hammer / Hammer of the Righteous / Holy Shock / Crusader Strike on a successful interrupt
DELETE FROM `spell_script_names` WHERE `spell_id`=403530;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (403530,'spell_pal_punishment');

-- ProcFlags 0x11110 = DB2 ProcTypeMask1; HIT phase; damage + no-damage spells; PROC_HIT_INTERRUPT 0x1000 only when the interrupt stopped a cast
DELETE FROM `spell_proc` WHERE `SpellId`=403530;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(403530,0,0,0,0,0,0,69904,0,5,2,4096,0,0,0,100,0,0);
