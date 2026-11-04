-- Item 887: the compiler's dead guide targets (tools/tc-probe/defects.py DDL, verbatim). Rows arrive through
-- tools/guide-compiler/import-routes.sh from the same build as bot_guide_step; BotGuideMgr loads owner 'guide'.
CREATE TABLE IF NOT EXISTS `bot_guide_step_defect` (
  `owner` VARCHAR(16) NOT NULL COMMENT 'guide = bot_guide_step.id, travel = bot_travel_edge.id',
  `ref_id` INT UNSIGNED NOT NULL,
  `kind` VARCHAR(32) NOT NULL,
  `quest_id` INT UNSIGNED NULL,
  `entry` INT UNSIGNED NULL,
  `src_line` VARCHAR(255) NOT NULL,
  `detail` VARCHAR(255) NOT NULL,
  PRIMARY KEY (`owner`, `ref_id`, `kind`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='compiler-found dead targets (tools/tc-probe)';
