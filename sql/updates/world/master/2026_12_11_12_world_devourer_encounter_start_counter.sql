-- Devourer Void Metamorphosis passive: at the start of a raid encounter (which removes the form, Can Metamorphosis and the
-- soul counter through their StartOfRaidEncounter interrupt flag) the counter comes back holding Entropy's out-of-combat souls
DELETE FROM `spell_proc` WHERE `SpellId` = 471306;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(471306,0,0,0,0,0,0,0x10000000,0,0,0,0,0,0,0,100,0,0);
