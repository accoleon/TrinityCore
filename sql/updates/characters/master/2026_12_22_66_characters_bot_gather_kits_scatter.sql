-- The measured rows of a gather's projection, each pooled by seconds of fighting over several parties, keys and logs of the specialization:
-- how the loss of the members beside a Holy Paladin scatters, what reaches a Blood Death Knight behind its shields and what it heals itself,
-- and what a Keen-Eyed Striker does to the members beside the tank. The healers' others_reach is over the entry rows, so it moves with them.
-- The learned rows go: a hit that shields took whole was no part of the learned damage on a tank.
DELETE FROM `bot_gather_incoming` WHERE `source` = 'learned' AND `updated_at` < '2026-12-30';
UPDATE `bot_gather_incoming` SET `other_dps` = 80000 WHERE `entry` IN (241816, 245752) AND `key_level` = 24 AND `source` <> 'learned';
DELETE FROM `bot_gather_tank` WHERE `source` = 'learned';
DELETE FROM `bot_gather_healer` WHERE `source` = 'learned';
REPLACE INTO `bot_gather_tank` (`spec`, `key_level`, `source`, `raw_share`, `reach`, `heal_taken`, `heal_dealt`, `heal_health`, `spread`, `weight_s`) VALUES
(250, 24, 'measured', 0.55, 0.22, 0.28, 0.020, 0, 1.15, 3600),
(268, 24, 'measured', 1.60, 0.33, 0.30, 0.041, 0, 0.58, 3600),
(66, 24, 'spells', 0.66, 0.66, 0, 0, 0, 0.90, 60),
(73, 24, 'spells', 0.66, 0.33, 0, 0, 0, 0.90, 60),
(104, 24, 'spells', 0.66, 0.66, 0, 0, 0.0067, 0.90, 60),
(581, 24, 'spells', 0.66, 0.66, 0, 0, 0, 0.90, 60);
REPLACE INTO `bot_gather_healer` (`spec`, `key_level`, `source`, `heal_health`, `others_reach`, `others_spread`, `weight_s`) VALUES
(65, 24, 'measured', 0.25, 0.64, 1.22, 3600),
(264, 24, 'measured', 0.27, 0.75, 0.99, 3600);
