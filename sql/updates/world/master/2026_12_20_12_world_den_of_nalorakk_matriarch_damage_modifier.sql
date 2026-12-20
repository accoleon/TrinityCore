-- Territorial Matriarch 241808 melee on Mythic (23) and Mythic Keystone (8): DamageModifier 4.48.
-- The reference's swing before armor without Mother's Wrath 1238053 (Rq8vjW6TXLaMwYPA#1, 115 swings at 0 stacks) is 1.72M,
-- the Spirit of Hunger's 1.72M (DamageModifier 4.63) and 1.67x the Thornclaw Gatherer's 1.03M (2.67); 4.48 is the median of
-- 220578 x DamageModifier / reference swing over Thornclaw Gatherer, Earthwhisper Tender, Keen-Eyed Striker and Spirit of
-- Hunger (docs/evidence/i1903p/derivation-table.txt). The earlier 1.71 divided by our swing at DamageModifier 1 sampled
-- with Mother's Wrath stacks (128620 against 48-50k for every other creature).
UPDATE `creature_template_difficulty` SET `DamageModifier`=4.48 WHERE `Entry`=241808 AND `DifficultyID` IN (8,23);
