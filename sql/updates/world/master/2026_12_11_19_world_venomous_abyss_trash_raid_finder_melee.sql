-- The Venomous Abyss raid finder trash melee: a swing before the player's mitigation is the retail raid finder swing.
-- Retail (Warcraft Logs report Qd8PDF6ZC7MtLWXG, fight 21, the Soulcoilers trash before Nek'zali, unmitigatedAmount of
-- the landed melee hits on players): Venomfang Juggernaut 348.6 k (49 hits), Venomfang Seer 188.8 k (18),
-- Venomfang Assassin 47.2 k (311). At DamageModifier 1 the same swings land here at 18.0 k, 13.5 k and 16.8 k before
-- armor and block (the bots' damage-taken rows, original plus CleanDamage less the blocked part); at these values they
-- land at 325.6 k, 205.5 k and 54.9 k.
-- DamageModifier scales the creature's weapon damage only (Creature::CalculateMinMaxDamage); its spells keep their
-- SpellEffect values.
UPDATE `creature_template_difficulty` SET `DamageModifier` = 29.4 WHERE `Entry` = 261477 AND `DifficultyID` = 17;
UPDATE `creature_template_difficulty` SET `DamageModifier` = 25.6 WHERE `Entry` = 261490 AND `DifficultyID` = 17;
UPDATE `creature_template_difficulty` SET `DamageModifier` = 4.5 WHERE `Entry` = 263039 AND `DifficultyID` = 17;
