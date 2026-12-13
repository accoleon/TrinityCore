-- Stormsurge 201845: only Stormstrike 17364 (and Windstrike 115356, its Ascendance form) rolls the Stormstrike reset; Windfury Attack, Crash Lightning and Lava Lash no longer do.
UPDATE `spell_proc` SET `SpellFamilyMask0`=0, `SpellFamilyMask1`=0x10, `SpellFamilyMask2`=0, `SpellFamilyMask3`=0x10000 WHERE `SpellId`=201845;

-- Ashen Catalyst 390370: Lava Lash 60103 hitting a target (the script checks the shaman's Flame Shock on it) shortens Lava Lash's cooldown.
DELETE FROM `spell_proc` WHERE `SpellId`=390370;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(390370,0,11,0x0,0x0,0x4,0x0,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0);
