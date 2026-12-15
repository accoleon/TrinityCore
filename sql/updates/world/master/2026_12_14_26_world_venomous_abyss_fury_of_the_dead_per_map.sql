-- Fury of the Dead's percent (world state 31740) is kept per instance map of The Venomous Abyss (3004), so a staged
-- raid can run at its own buff level; each map starts at the default 6. The script recalculates the aura on a change.
UPDATE `world_state` SET `MapIDs`='3004', `ScriptName`='worldstate_gen_fury_of_the_dead' WHERE `ID`=31740;
