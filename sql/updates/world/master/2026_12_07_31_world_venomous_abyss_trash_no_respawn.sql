-- The Venomous Abyss (map 3004): a raid's killed trash stays dead for the instance's lifetime. The spawns carried the
-- 300 s respawn of an open-world creature, so on a long raid the packs behind the raid came back and a member running
-- back from the entrance after a death pulled them into the boss fight.
UPDATE `creature` SET `spawntimesecs` = 604800 WHERE `map` = 3004 AND `spawntimesecs` = 300;
