-- Echo of Jawae (263050) raid finder melee: in the retail raid finder reference kill its landed swing equals Nek'zali's
-- (mean before mitigation 322 k against 315 k, taken 73 k against 61 k); both share ContentTuning 7360 and their base
-- swing, so the Echo takes Nek'zali's raid finder DamageModifier.

DELETE FROM `creature_template_difficulty` WHERE `Entry`=263050 AND `DifficultyID`=17;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`) VALUES
(263050, 17, 7360, 231.74966, 23.5, 346356, 2097256, 2147483776);
