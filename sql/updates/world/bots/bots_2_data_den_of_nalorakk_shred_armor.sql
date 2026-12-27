-- Den of Nalorakk (map 2825): a Loyal Saberfang 245190 wears down the tank's armor. Its passive Shred Armor 1311692 puts 1311695 on the
-- target of a melee swing that lands, at most once in 6 s (ProcCategoryRecovery) for each Saberfang: 10 % less armor a stack for 5 s, up to 3,
-- the stacks of several Saberfangs in one aura.
-- The core makes the passive's proc entry from the spell data: it needs no spell_proc row.

DELETE FROM `creature_template_addon` WHERE `entry`=245190;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(245190, '1311692');
