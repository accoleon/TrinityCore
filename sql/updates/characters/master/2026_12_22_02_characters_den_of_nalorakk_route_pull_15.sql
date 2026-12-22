-- Den of Nalorakk (map 2825), Mythic Keystone route pull 15: the reference's Earthwhisper Tender (first hit 326 s) is the one that
-- stands at (4350,-5170) = 11000566 until it joins the party's fight; 11000591 is not spawned on a keystone.
UPDATE `bot_dungeon_route_pull` SET `spawn_id`=11000566 WHERE `map_id`=2825 AND `difficulty_id`=8 AND `pull`=15 AND `spawn_id`=11000591;
