-- 14401 "Grandma's Cat" asks for Chance the Cat 49281, which nothing dropped: Lucius the Cruel 36461,
-- who grabs the cat, drops it (LoA-Pandaria v1.0.4 creature_loot_template 36461: 49281, quest drop 100%).
-- LoA summons Lucius per player when the cat is picked up; the static spawn here comes back for the next
-- player in 60 s instead of 7200 s (derived: the Forsaken Invader respawn LoA uses in the same phase).

UPDATE `creature` SET `spawntimesecs`=60 WHERE `guid`=255956;

DELETE FROM `creature_loot_template` WHERE `Entry`=36461;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(36461, 0, 49281, 1, 'Lucius the Cruel - Chance the Cat (14401)');

DELETE FROM `creature_template_difficulty` WHERE `Entry`=36461;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `StaticFlags1`, `VerifiedBuild`) VALUES
(36461, 0, 78, 3, 2, 44532, 2147483648, 36461, 524288, 42010),
(36461, 1, 78, 3, 2, 44532, 2147483648, 36461, 524288, 45745);
