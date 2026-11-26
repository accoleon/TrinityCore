-- Den of Nalorakk (map 2825): "Offerings Acquired: %28803w/6" (world state 28803) is each instance's own count.
-- A world state with no world_state row is realm-wide: one instance's offerings showed as 6/6 in every later
-- instance. MapIDs makes it a map world state, held per instance (WorldStateMgr).
DELETE FROM `world_state` WHERE `ID` = 28803;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `AreaIDs`, `ScriptName`, `Comment`) VALUES
(28803, 0, '2825', NULL, '', 'Den of Nalorakk - Offerings Acquired');
