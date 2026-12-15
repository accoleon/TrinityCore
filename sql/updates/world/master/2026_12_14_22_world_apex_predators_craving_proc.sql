-- Druid: Apex Predator's Craving 391881 procs its free Ferocious Bite 391882 only from Rip's damage (SpellFamilyMask2
-- 0x200000, Rip 1079 and Primal Wrath's Rip), at the talent's EFFECT_0 / 10 percent (4) per tick. With no row the
-- client data's ProcChance 100 on every periodic tick kept 391882 up for the whole fight.
DELETE FROM `spell_proc` WHERE `SpellId`=391881;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(391881,0,7,0x0,0x0,0x200000,0x0,0x40000,0x0,0x1,0x2,0x0,0x0,0x0,0,4,0,0);
