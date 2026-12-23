CREATE TABLE IF NOT EXISTS `instance_event_summoned` (
  `map` smallint unsigned NOT NULL COMMENT 'instance map id (Map.db2)',
  `entry` int unsigned NOT NULL COMMENT 'creature entry of the boss the instance script summons (world.creature_template)',
  `source_script` varchar(200) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'what summons it (script path and class, smart_scripts row, or the reason it cannot be reached at all)',
  PRIMARY KEY (`map`,`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Bosses a bot dungeon run''s full clear excludes: the instance script summons them, no static spawn places them (roadmap items 205/210)';
