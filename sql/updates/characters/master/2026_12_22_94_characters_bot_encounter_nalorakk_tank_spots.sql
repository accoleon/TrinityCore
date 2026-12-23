-- Nalorakk 246404: the boss stands ~5.9 yd from its tank, on the far side of the spot. These spots put it where the logged kills have it at each health band; each
-- one, the boss's place, the walk between two of them and the end of the Onslaught's throw are on the arena's floor.
UPDATE `bot_encounter_tank_at` SET `x` = 5006.5, `y` = -4835, `comment` = 'the party pulls Nalorakk to the north-east edge and leaves the first Echoes along the wall behind him' WHERE `dungeon_encounter_id` = 3209 AND `idx` = 0;
UPDATE `bot_encounter_tank_at` SET `x` = 4996.5, `y` = -4843, `comment` = 'a third of the way back to the middle, away from the Echoes that stand' WHERE `dungeon_encounter_id` = 3209 AND `idx` = 1;
UPDATE `bot_encounter_tank_at` SET `x` = 4991.5, `y` = -4849.5, `comment` = 'beside the middle' WHERE `dungeon_encounter_id` = 3209 AND `idx` = 2;
UPDATE `bot_encounter_tank_at` SET `x` = 4985.5, `y` = -4854, `comment` = 'the middle, the Echoes behind him' WHERE `dungeon_encounter_id` = 3209 AND `idx` = 3;
UPDATE `bot_encounter_tank_at` SET `x` = 4980.5, `y` = -4857, `comment` = 'past the middle, away from the Echoes along the first wall' WHERE `dungeon_encounter_id` = 3209 AND `idx` = 4;
