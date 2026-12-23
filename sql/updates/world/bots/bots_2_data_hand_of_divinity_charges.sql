-- Hand of Divinity 414273: "Your next Holy Light is instant cast" - the Holy Light 82326 it empowers (family mask 0x400 in the third field, as its two spell
-- modifiers have) takes one of its two stacks when it is cast. Without a row the buff made every Holy Light of its 20 seconds instant and half as expensive.

DELETE FROM `spell_proc` WHERE `SpellId`=414273;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask2`, `SpellPhaseMask`, `AttributesMask`) VALUES
(414273, 10, 1024, 1, 24);
