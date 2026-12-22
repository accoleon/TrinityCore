-- The rate of an entry that others strengthen when they die is its own without the enrage: BotGatherProjection counts the stacks, and the
-- lane learns a rate divided by the enrage its creatures carried. The Territorial Matriarch 241808 fought at a mean of 1.35 times her own
-- damage (Mother's Wrath 1238053) in the recordings the seed at +24 stands for.
UPDATE `bot_gather_incoming` SET `tank_dps` = 122700 WHERE `entry` = 241808 AND `key_level` = 24 AND `source` <> 'learned';
-- Her learned rows hold the enrage: they are learned again from the seed.
DELETE FROM `bot_gather_incoming` WHERE `entry` = 241808 AND `source` = 'learned' AND `updated_at` < '2026-12-23';
