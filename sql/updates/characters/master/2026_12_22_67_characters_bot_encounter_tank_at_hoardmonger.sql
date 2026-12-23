-- The Hoardmonger 241812 leaps to the nearest unused pile at 90, 70 and 40 percent and to the middle of the room (4246.5, -5240.9) for each slam. From the
-- middle the piles are nearest in the order bone, meat, mushroom, so the tank keeps him there: both spots lie in melee reach of a boss in the middle.
UPDATE `bot_encounter_tank_at` SET `x` = 4251.5, `y` = -5245.5, `comment` = 'the Bone Pile is the nearest pile at 90 percent; in reach of the middle' WHERE `dungeon_encounter_id` = 3207 AND `idx` = 0;
UPDATE `bot_encounter_tank_at` SET `x` = 4252.5, `y` = -5238, `comment` = 'the Meat Pile is the nearest unused pile at 70 percent, so the Mushroom Pile is the last; in reach of the middle' WHERE `dungeon_encounter_id` = 3207 AND `idx` = 1;
