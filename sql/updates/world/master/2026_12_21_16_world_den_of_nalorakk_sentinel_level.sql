-- Sentinel of Winter 244100 is two levels above the player, as The Hoardmonger 241812 and Nalorakk 246404 are
-- (LevelScalingDelta 2 on their rows): retail players are never missed by it (docs/evidence/i1903ea).
-- Mythic (23) and Mythic Keystone (8). Its health and damage do not change: the ExpectedStat rows of levels 90 and 92
-- are equal and creature_classlevelstats gives class 4 no attack power or mana at either level.
UPDATE `creature_template_difficulty` SET `LevelScalingDeltaMin`=2, `LevelScalingDeltaMax`=2 WHERE `Entry`=244100 AND `DifficultyID` IN (8,23);
