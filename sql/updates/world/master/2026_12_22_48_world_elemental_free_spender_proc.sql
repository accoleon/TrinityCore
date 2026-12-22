-- Flowing Elements (cost) 1300222 (Elemental 4pc): Earthquake deals no damage of its own, so the core counts its cast as a helpful
-- one. ProcFlags 0x14000 takes helpful and harmful casts.
UPDATE `spell_proc` SET `ProcFlags`=0x14000 WHERE `SpellId`=1300222;
