-- Starvation Effigy 245567 (summoned by Spirit of Hunger 245855, Den of Nalorakk) only casts: CREATURE_STATIC_FLAG_NO_MELEE_FLEE
-- (0x00100000), which Creature::CanMelee reads. In stored Mythic Keystone logs none swings at anyone. It is sessile, so it flees nowhere.

DELETE FROM `creature_template_difficulty` WHERE `Entry`=245567;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `StaticFlags1`) VALUES
(245567, 0, 0.65, 324969, 18874440, 16, 1048832);
