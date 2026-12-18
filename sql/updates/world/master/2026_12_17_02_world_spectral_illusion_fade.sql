-- Spectral Illusion 1250378 (Priest class talent, TraitDefinition 139616): "Fade creates an illusion of you". Its DB2 proc
-- options (ProcTypeMask 0x4000 DEAL_HELPFUL_SPELL, chance 101) carry no class mask, so every helpful spell the priest cast
-- (Power Word: Shield, an equip spell at login, a mount) summoned 250373 through 1250385. Only Fade 586 / 219668
-- (SpellFamilyName 6, SpellFamilyFlags[0] 0x4000) does: hit phase, chance 100, ProcFlags 0 keeps the DB2 flags.
DELETE FROM `spell_proc` WHERE `SpellId` = 1250378;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1250378,0,6,0x4000,0x0,0x0,0x0,0x0,0x0,0x0,0x2,0x0,0x0,0x0,0,100,0,0);
