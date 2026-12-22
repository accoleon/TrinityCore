-- Anger Management 152278: the cooldown reduction counts the Rage a cast spends, so it procs once per cast, not once per
-- enemy an area ability (Cleave, Whirlwind, Revenge) hits.
DELETE FROM `spell_proc` WHERE `SpellId` = 152278;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(152278,0,0,0,0,0,0,0,0,0,1,0,0,0,0,100,0,0);
