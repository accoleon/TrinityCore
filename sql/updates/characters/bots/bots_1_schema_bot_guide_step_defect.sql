CREATE TABLE IF NOT EXISTS `bot_guide_step_defect` (
  `owner` varchar(16) NOT NULL COMMENT 'guide = bot_guide_step.id, travel = bot_travel_edge.id',
  `ref_id` int unsigned NOT NULL,
  `kind` varchar(32) NOT NULL,
  `quest_id` int unsigned DEFAULT NULL,
  `entry` int unsigned DEFAULT NULL,
  `src_line` varchar(255) NOT NULL,
  `detail` varchar(255) NOT NULL,
  PRIMARY KEY (`owner`,`ref_id`,`kind`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='compiler-found dead targets (tools/tc-probe)';
