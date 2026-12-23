-- Devourer Void Metamorphosis passive: at the start of a raid encounter (which removes the form, Can Metamorphosis and the
-- soul counter through their StartOfRaidEncounter interrupt flag) the counter comes back holding Entropy's out-of-combat souls

DELETE FROM `spell_proc` WHERE `SpellId`=471306;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `Chance`) VALUES
(471306, 268435456, 100);
