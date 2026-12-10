-- Empower Rune Weapon (1230959): its modifiers (Obliteration's free Runes, Rune Carved Weapon's lost Runic Power) last for the
-- next Obliterate or Frostscythe only; one charge, dropped by the first successful cast its modifiers touch
DELETE FROM `spell_proc` WHERE `SpellId` = 1230959;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1230959,0,15,0,0,0,0,0,4,0,0,0,8,0,0,100,0,1);
