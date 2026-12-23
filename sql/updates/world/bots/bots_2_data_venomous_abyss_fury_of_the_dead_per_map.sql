-- Fury of the Dead's percent (world state 31740) is kept per instance map of The Venomous Abyss (3004), so a staged
-- raid can run at its own buff level; each map starts at the default 6. The script recalculates the aura on a change.

DELETE FROM `world_state` WHERE `ID`=31740;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `ScriptName`, `Comment`) VALUES
(31740, 6, '3004', 'worldstate_gen_fury_of_the_dead', 'The Venomous Abyss - Fury of the Dead - damage and healing percent');
