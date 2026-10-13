--
-- Player bots (local/out-of-tree), roadmap item 485: one row per guide-route EXIT, so guide
-- efficiency can be ranked with SQL across sessions (`State::FinishedRoutes` is session-only).
-- Written asynchronously by BotQuestMgr at every route exit. exit_reason: reselect (no
-- successor, another guide chosen), next_chain (Zygor `next`), park (finished, nothing else
-- fits), fatal_leave (item 118), travel_reselect (cross-map arrival re-selected an on-map
-- guide), logout, goal_change. 'reselect' and 'park' rows seed FinishedRoutes at the next login.
--
CREATE TABLE IF NOT EXISTS `bot_route_history` (
  `id` int unsigned NOT NULL AUTO_INCREMENT,
  `guid` bigint unsigned NOT NULL,
  `name` varchar(24) NOT NULL DEFAULT '',
  `race` tinyint unsigned NOT NULL DEFAULT 0,
  `class` tinyint unsigned NOT NULL DEFAULT 0,
  `route_key` varchar(255) NOT NULL,
  `map_id` int unsigned NOT NULL DEFAULT 0,
  `entered_at` datetime NOT NULL,
  `exited_at` datetime NOT NULL,
  `active_ms` bigint unsigned NOT NULL DEFAULT 0,
  `level_entry` tinyint unsigned NOT NULL DEFAULT 0,
  `xp_entry` bigint unsigned NOT NULL DEFAULT 0,
  `level_exit` tinyint unsigned NOT NULL DEFAULT 0,
  `xp_exit` bigint unsigned NOT NULL DEFAULT 0,
  `steps_total` int unsigned NOT NULL DEFAULT 0,
  `steps_executed` int unsigned NOT NULL DEFAULT 0,
  `steps_skipped` int unsigned NOT NULL DEFAULT 0,
  `quests_accepted` int unsigned NOT NULL DEFAULT 0,
  `quests_completed` int unsigned NOT NULL DEFAULT 0,
  `quests_given_up_fatal` int unsigned NOT NULL DEFAULT 0,
  `quests_given_up_other` int unsigned NOT NULL DEFAULT 0,
  `deaths` int unsigned NOT NULL DEFAULT 0,
  `travel_ms` bigint unsigned NOT NULL DEFAULT 0,
  `exit_reason` varchar(24) NOT NULL,
  `successor_key` varchar(255) DEFAULT NULL,
  `route_transitions` int unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `idx_guid` (`guid`),
  KEY `idx_route_key` (`route_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
