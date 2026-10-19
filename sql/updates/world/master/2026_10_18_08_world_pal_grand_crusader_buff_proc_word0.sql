-- item 664 run 7: AS (31935) SpellClassMask is {0x4000,0,0x2,0}: the 0x4000 bit is flag128 word 0 (spell_proc.SpellFamilyMask0), not word 1.
UPDATE `spell_proc` SET `SpellFamilyMask0` = 0x4000, `SpellFamilyMask1` = 0 WHERE `SpellId` = 85416;
