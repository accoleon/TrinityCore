-- Den of Nalorakk: scenario (dungeon objectives) and the Offerings Acquired widget's shown-state world states.
DELETE FROM `scenarios` WHERE `map` = 2825;
INSERT INTO `scenarios` (`map`, `difficulty`, `scenario_A`, `scenario_H`) VALUES
(2825, 1, 3118, 3118),
(2825, 2, 3118, 3118),
(2825, 23, 3118, 3118),
(2825, 205, 3118, 3118),
(2825, 8, 3371, 3371);

DELETE FROM `world_state` WHERE `ID` IN (28802, 29058);
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `AreaIDs`, `ScriptName`, `Comment`) VALUES
(28802, 0, '2825', NULL, '', 'Den of Nalorakk - The Hoardmonger engaged (hides Offerings Acquired)'),
(29058, 0, '2825', NULL, '', 'Den of Nalorakk - Offerings Acquired shown');
