-- Empyreal Ward (387791) grants its armor (387792) on Lay on Hands only: the paladin family mask 0x8000
-- of Lay on Hands 633 and its Empyreal Ward override 471195.

DELETE FROM `spell_proc` WHERE `SpellId`=387791;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(387791, 10, 32768, 7, 2);
