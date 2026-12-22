-- What a member does about creatures that come at it, beside its stuns: 'drop' gives the caster's threat to the party's next member
-- (`BotAfterTankOrders`, once another member holds the creatures of a dead tank), 'push' is an area strike round the caster that throws them back
-- (`BotRotationMgr::PlanLooseStops`).
CREATE TABLE IF NOT EXISTS `bot_peel_spell` (
  `spell_id` int unsigned NOT NULL,
  `kind` enum('drop','push') NOT NULL,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
DELETE FROM `bot_peel_spell` WHERE `spell_id` IN (586,1856,5384,58984,51490);
INSERT INTO `bot_peel_spell` (`spell_id`,`kind`,`comment`) VALUES
(586,'drop','Fade'),
(1856,'drop','Vanish'),
(5384,'drop','Feign Death'),
(58984,'drop','Shadowmeld'),
(51490,'push','Thunderstorm');
