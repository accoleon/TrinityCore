-- The weights are imported, so import-gear.sh applies this file after an import.
-- Havoc Demon Hunter secondary stat weights: each is the damage gained per rating point on the scale of the Agility weight.
-- The mastery raises every Chaos hit, First Blood, Soulscar and Wounded Quarry included; a critical strike deals more than
-- double damage (Know Your Enemy).
UPDATE `bot_gear_stat_weight` SET `weight` = 1.18 WHERE `spec_id` = 577 AND `stat_key` = 'MASTERY';
UPDATE `bot_gear_stat_weight` SET `weight` = 1.15 WHERE `spec_id` = 577 AND `stat_key` = 'CRIT';
UPDATE `bot_gear_stat_weight` SET `weight` = 1.00 WHERE `spec_id` = 577 AND `stat_key` = 'VERSATILITY';
UPDATE `bot_gear_stat_weight` SET `weight` = 0.80 WHERE `spec_id` = 577 AND `stat_key` = 'HASTE';
