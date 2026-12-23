-- Feral Druid: Coiled to Spring 449538 is spent by the Ferocious Bite or Primal Wrath its modifier raised.

DELETE FROM `spell_proc` WHERE `SpellId`=449538;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask2`, `SpellFamilyMask3`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Charges`) VALUES
(449538, 7, 536870912, 4096, 1, 4, 8, 1);
