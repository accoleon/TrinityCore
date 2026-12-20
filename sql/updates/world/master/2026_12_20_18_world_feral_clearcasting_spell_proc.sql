-- Clearcasting 135700 (Omen of Clarity, Feral): its charge goes to the next Shred or Swipe, the spells its EFFECT_0 cost
-- modifier covers (SpellClassMask 0x8000 / 0 / 0x400 / 0x8). Without a spell_proc row the SpellAuraOptions proc mask
-- (any melee or harmful ability) spent the charge on Primal Wrath, Rake or Ferocious Bite. PROC_ATTR_REQ_SPELLMOD (8)
-- spends it only on a cast its modifier applied to.
DELETE FROM `spell_proc` WHERE `SpellId` = 135700;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(135700,0,7,0x8000,0,0x400,0x8,0,0,0,1,0,8,0,0,100,0,0);
