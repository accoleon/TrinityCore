-- The Twin Fangs (Vexhul 257361, Ithraz 257368): CREATURE_STATIC_FLAG_FLOATING (0x20000000) disables gravity at spawn/reset.
-- The spawns stand at z 464.553 over the venom pool, whose floor is 444.761; with gravity the client drops each twin to the floor
-- and only its frills show above the venom. Without gravity the client keeps the spawn height and the twins stand risen.

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (257361, 257368);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`, `StaticFlags1`) VALUES
(257361, 0, 0, 700, 1, 340429, 2097260, 128, 0, 536870912),
(257361, 14, 7359, 699.99896, 1, 340429, 2097260, 128, 0, 536870912),
(257361, 15, 7363, 774.9993, 1, 340429, 2097260, 128, 0, 536870912),
(257361, 16, 7362, 789.9994, 1, 340429, 2097260, 128, 0, 536870912),
(257361, 17, 7360, 1441.9979, 33, 340429, 2097260, 128, 0, 536870912),
(257368, 0, 0, 700, 1, 340436, 2097260, 128, 257368, 536870912),
(257368, 14, 7359, 699.99896, 1, 340436, 2097260, 128, 257368, 536870912),
(257368, 15, 7363, 774.9993, 1, 340436, 2097260, 128, 257368, 536870912),
(257368, 16, 7362, 789.9994, 1, 340436, 2097260, 128, 257368, 536870912),
(257368, 17, 7360, 1441.9979, 33, 340436, 2097260, 128, 257368, 536870912);
