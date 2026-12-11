-- Empyreal Ward (387791) grants its armor (387792) on Lay on Hands only: the paladin family mask 0x8000
-- of Lay on Hands 633 and its Empyreal Ward override 471195.
DELETE FROM `spell_proc` WHERE `SpellId` IN (387791);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(387791,0x00,10,0x00008000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x7,0x2,0x0,0x0,0x0,0,0,0,0);
