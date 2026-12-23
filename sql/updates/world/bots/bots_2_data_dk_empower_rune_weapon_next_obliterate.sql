-- Empower Rune Weapon (1230959): its modifiers (Obliteration's free Runes, Rune Carved Weapon's lost Runic Power) last for the
-- next Obliterate or Frostscythe only; one charge, dropped by the first successful cast its modifiers touch

DELETE FROM `spell_proc` WHERE `SpellId`=1230959;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags2`, `AttributesMask`, `Chance`, `Charges`) VALUES
(1230959, 15, 4, 8, 100, 1);
