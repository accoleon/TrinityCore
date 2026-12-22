-- Den of Nalorakk (map 2825): one Earthwhisper Tender stands with the two Thornclaw Gatherers at (4309,-5173), not two.
-- Pooled retail keystone runs (+2..+25, a creature's first own position at its first damage taken): 11000592 (4306.6,-5177.7)
-- is engaged there, 11000591 (4307.0,-5181.2), 3.5 yd from it, in none of 54 runs. It stays on Normal, Heroic and
-- Follower. Mythic goes with Mythic Keystone: the instance a key starts in is made at Mythic.
UPDATE `creature` SET `spawnDifficulties`='1,2,205' WHERE `guid`=11000591 AND `id`=241814;
