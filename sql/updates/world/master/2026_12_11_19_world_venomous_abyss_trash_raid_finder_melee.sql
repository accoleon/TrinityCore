-- The Venomous Abyss raid finder trash melee: a swing before armor is the retail raid finder swing.
-- Retail (Warcraft Logs report Qd8PDF6ZC7MtLWXG, fight 21, the Soulcoilers trash before Nek'zali, unmitigatedAmount of
-- the landed melee hits on players): Venomfang Juggernaut 348.6 k (49 hits), Venomfang Seer 188.8 k (18),
-- Venomfang Assassin 47.2 k (311). The same creatures here at DamageModifier 1 swing for 11.9 k, 7.4 k and 10.5 k before
-- armor (the bots' damage-taken CleanDamage), so each takes the ratio as its raid finder DamageModifier.
-- DamageModifier scales the creature's weapon damage only (Creature::CalculateMinMaxDamage); its spells keep their
-- SpellEffect values.
UPDATE `creature_template_difficulty` SET `DamageModifier` = 29.4 WHERE `Entry` = 261477 AND `DifficultyID` = 17;
UPDATE `creature_template_difficulty` SET `DamageModifier` = 25.6 WHERE `Entry` = 261490 AND `DifficultyID` = 17;
UPDATE `creature_template_difficulty` SET `DamageModifier` = 4.5 WHERE `Entry` = 263039 AND `DifficultyID` = 17;
