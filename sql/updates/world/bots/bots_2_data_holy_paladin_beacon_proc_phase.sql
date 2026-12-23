-- Beacons' damage taken procs carry no spell phase: the client data's flags are hits already.

DELETE FROM `spell_proc` WHERE `SpellId` IN (53563, 156910, 1244893);
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `Chance`, `Cooldown`) VALUES
(53563, 1, 100, 1000),
(156910, 1, 100, 1000),
(1244893, 1, 100, 1000);
