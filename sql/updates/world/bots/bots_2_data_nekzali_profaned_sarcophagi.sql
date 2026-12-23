-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) the Restless Amani rise from.
-- x, y: the Restless Amani's Gravebound Advance (1287533) cast positions at their summon in Warcraft Logs raid finder kills
-- (12 kills, 10 distinct points within 0.1 yd on the inner ring, 52-54 yd from the Soulcoil Well), the lowest ledge.
-- z: the navigation mesh at that point. Orientation: a reconstruction (facing the well), not retail data.
-- A sarcophagus is scenery: not selectable, not attackable, immune to players and creatures.

UPDATE `creature_template` SET `faction`=35, `unit_flags`=33555202 WHERE `entry`=261542;
