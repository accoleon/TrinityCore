-- Lively Totems 445034: only Lava Lash (60103, 1249149; SpellFamilyMask2 0x4) has a chance to summon the Searing Totem 458101.
-- The DB2 proc is PROC_FLAG_2_CAST_SUCCESSFUL at 101% with no SpellClassMask, so every cast, triggered ones included, summoned a totem.
DELETE FROM `spell_proc` WHERE `SpellId`=445034;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(445034,0,11,0,0,0x4,0,0,0x4,0,0x1,0,0,0,0,15,0,0);
