-- Echo of Jawae (263050) raid finder melee: in the retail raid finder reference kill its landed swing equals Nek'zali's
-- (mean before mitigation 322 k against 315 k, taken 73 k against 61 k); both share ContentTuning 7360 and their base
-- swing, so the Echo takes Nek'zali's raid finder DamageModifier.
UPDATE `creature_template_difficulty` SET `DamageModifier` = 23.5 WHERE `Entry` = 263050 AND `DifficultyID` = 17;
