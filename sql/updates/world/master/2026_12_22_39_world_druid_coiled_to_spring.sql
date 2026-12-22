-- Feral Druid: Coiled to Spring 449538 is spent by the Ferocious Bite or Primal Wrath its modifier raised.
DELETE FROM `spell_proc` WHERE `SpellId` = 449538;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(449538,0x00,7,0x00000000,0x00000000,0x20000000,0x00001000,0x0,0x0,0x1,0x4,0x0,0x8,0x0,0,0,0,1);
