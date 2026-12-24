-- The bots' quest problem ledger. `fixed` is set only when a shipped fix removed the defect; the row then stays as history.
-- `Decision` is what triage says of an open row (BotMgr::GetProblemDecisions owns the vocabulary, `.bots problems decide` sets it for
-- every race and class variant of a defect):
--   undecided       not judged yet
--   not_a_defect    correct behaviour, a decline by design or a gate the guide lists for another class or race
--   bot_gap         our code blocks the quest
--   data_gap        the world database has no way to run it: no starter, no drop source, no spawn
--   route_artifact  the guide reaches a step ahead of the content's own order
--   needs_recheck   seen but not judged; check it against the running code
--   wont_fix        understood and not fixed in this dataset
CREATE TABLE IF NOT EXISTS `bot_problematic_quests` (
  `quest_id` int unsigned NOT NULL,
  `reason` varchar(64) NOT NULL,
  `problem_type` varchar(16) NOT NULL DEFAULT 'quest',
  `race` tinyint unsigned NOT NULL DEFAULT '0',
  `class` tinyint unsigned NOT NULL DEFAULT '0',
  `detail` text NOT NULL,
  `guide_key` varchar(255) NOT NULL DEFAULT '',
  `step_index` int unsigned NOT NULL DEFAULT '0',
  `occurrences` int unsigned NOT NULL DEFAULT '1',
  `first_seen` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `last_seen` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `fixed` tinyint unsigned NOT NULL DEFAULT '0',
  `Decision` varchar(32) NOT NULL DEFAULT 'undecided',
  `proof` text,
  PRIMARY KEY (`quest_id`,`reason`,`race`,`class`),
  KEY `idx_last_seen` (`last_seen`),
  KEY `idx_fixed` (`fixed`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
