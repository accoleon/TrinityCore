CREATE TABLE IF NOT EXISTS `time_event` (
  `ID` int unsigned NOT NULL COMMENT 'TimeEvent id (WorldStateExpression function 38 argument)',
  `StartTime` bigint NOT NULL COMMENT 'Unix time, UTC seconds',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
