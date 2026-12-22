-- Clearcasting 135700 (Omen of Clarity, Feral): Moment of Clarity 236068 lets it stack to 2, and a free Shred or Swipe spends
-- one stack. The client data gives the aura one proc charge, whose use removed both stacks; PROC_ATTR_USE_STACKS_FOR_CHARGES
-- (16) spends a stack instead, beside PROC_ATTR_REQ_SPELLMOD (8).
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 16 WHERE `SpellId` = 135700;
