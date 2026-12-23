-- 1297761 Voracious Heart of Ula'tek: the buff carries client proc flags and procs per minute but only Modify Stat
-- effects, so no proc entry is generated for it; this row makes it proc with the client's flags, chance and procs per
-- minute, and spell_item_voracious_heart_of_ulatek devours a morsel on each proc (Devour Morsel 1305374 and a stack of
-- Devoured Strength 1305376).

DELETE FROM `spell_proc` WHERE `SpellId`=1297761;
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(1297761, 1, 2);
