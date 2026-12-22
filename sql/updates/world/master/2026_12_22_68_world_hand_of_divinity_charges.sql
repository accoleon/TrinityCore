-- Hand of Divinity 414273: "Your next Holy Light is instant cast" - the Holy Light 82326 it empowers (family mask 0x400 in the third field, as its two spell
-- modifiers have) takes one of its two stacks when it is cast. Without a row the buff made every Holy Light of its 20 seconds instant and half as expensive.
DELETE FROM `spell_proc` WHERE `SpellId`=414273;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(414273,0x00,10,0x00000000,0x00000000,0x00000400,0x00000000,0x0,0x0,0x0,0x1,0x0,0x18,0x0,0,0,0,0);
