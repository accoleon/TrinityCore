-- Anger Management 152278: the cooldown reduction counts the Rage a cast spends, so it procs once per cast, not once per
-- enemy an area ability (Cleave, Whirlwind, Revenge) hits.

DELETE FROM `spell_proc` WHERE `SpellId`=152278;
INSERT INTO `spell_proc` (`SpellId`, `SpellPhaseMask`, `Chance`) VALUES
(152278, 1, 100);
