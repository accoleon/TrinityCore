-- "I'll Huff, I'll Puff..." (40047) wants five Pufferfish Eggs, one from each Pufferfish 98037. The spawn pack gives the fish a
-- respawn of an hour, so a player who empties a pool waits there with an unfinished quest. The two minutes are an estimate; the fish
-- are neutral, and neither their number nor their places change.
UPDATE `creature` SET `spawntimesecs` = 120 WHERE `id` = 98037 AND `map` = 1220;
