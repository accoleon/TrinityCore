CREATE TABLE IF NOT EXISTS `prey_hunt_line` (
  `TargetIndex` tinyint unsigned NOT NULL COMMENT 'prey_hunt_target, 0: every target',
  `Event` tinyint unsigned NOT NULL COMMENT '0 accepted, 1 target revealed, 2 turned in',
  `ConversationID` int unsigned NOT NULL COMMENT 'conversation_template; one of the rows of an event is said',
  `Comment` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`TargetIndex`,`Event`,`ConversationID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
