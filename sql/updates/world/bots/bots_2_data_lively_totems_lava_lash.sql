-- Lively Totems 445034: only Lava Lash (60103, 1249149; SpellFamilyMask2 0x4) has a chance to summon the Searing Totem 458101.
-- The DB2 proc is PROC_FLAG_2_CAST_SUCCESSFUL at 101% with no SpellClassMask, so every cast, triggered ones included, summoned a totem.

DELETE FROM `spell_proc` WHERE `SpellId`=445034;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask2`, `ProcFlags2`, `SpellPhaseMask`, `Chance`) VALUES
(445034, 11, 4, 4, 1, 15);
