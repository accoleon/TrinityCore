-- What a member does about creatures that come at it, beside its stuns: 'drop' gives the caster's threat to the party's next
-- member (BotAfterTankOrders), 'push' is an area strike round the caster that throws them back (BotRotationMgr::PlanLooseStops).

DELETE FROM `bot_peel_spell` WHERE `spell_id` IN (586, 1856, 5384, 51490, 58984);
INSERT INTO `bot_peel_spell` (`spell_id`, `kind`, `comment`) VALUES
(586, 'drop', 'Fade'),
(1856, 'drop', 'Vanish'),
(5384, 'drop', 'Feign Death'),
(51490, 'push', 'Thunderstorm'),
(58984, 'drop', 'Shadowmeld');
