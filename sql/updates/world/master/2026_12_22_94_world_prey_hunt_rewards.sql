-- Prey hunts: what turning a hunt in gives beside the quest's own reward spell (PreyHuntMgr::GiveRewards).

DROP TABLE IF EXISTS `prey_hunt_reward`;
CREATE TABLE `prey_hunt_reward` (
  `Difficulty` tinyint unsigned NOT NULL,
  `Type` tinyint unsigned NOT NULL COMMENT '0 item, 1 currency',
  `Entry` int unsigned NOT NULL,
  `Amount` int unsigned NOT NULL,
  `Comment` varchar(64) NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`,`Type`,`Entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Ten Adventurer crests and 1,000 journey progress are the guide's; the Coffer Key Shard and Remnant amounts are estimates.
INSERT INTO `prey_hunt_reward` (`Difficulty`,`Type`,`Entry`,`Amount`,`Comment`) VALUES
(1,0,257023,1,'Preyseeker''s Adventurer Chest'),
(1,1,3442,10,'Adventurer Mistcrest'),
(1,1,3515,1000,'Preyseeker''s Journey'),
(1,1,3310,25,'Coffer Key Shards (estimate)'),
(1,1,3392,15,'Remnant of Anguish (estimate)');
