-- Territorial Matriarch 241808 melee on Mythic (23) and Mythic Keystone (8): DamageModifier 4.48.
-- The retail swing before armor without Mother's Wrath 1238053 is 1.72M, the Spirit of Hunger's 1.72M (DamageModifier
-- 4.63) and 1.67x the Thornclaw Gatherer's 1.03M (2.67); 4.48 is the median of 220578 x DamageModifier / retail swing over
-- Thornclaw Gatherer, Earthwhisper Tender, Keen-Eyed Striker and Spirit of Hunger, read on swings without Mother's Wrath stacks.
UPDATE `creature_template_difficulty` SET `DamageModifier`=4.48 WHERE `Entry`=241808 AND `DifficultyID` IN (8,23);
