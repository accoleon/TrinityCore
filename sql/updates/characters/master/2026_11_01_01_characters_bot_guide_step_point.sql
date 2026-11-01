-- Hunt points of a bound guide row: where else its targets stand (tools/guide-compiler, routes_points.sql).
-- step_id is bot_guide_step.id; z NULL = the runtime takes the ground height.
CREATE TABLE IF NOT EXISTS `bot_guide_step_point` (
  `step_id` INT UNSIGNED NOT NULL,
  `idx` TINYINT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `x` FLOAT NOT NULL,
  `y` FLOAT NOT NULL,
  `z` FLOAT NULL,
  `source` ENUM('zygor','spawns') NOT NULL,
  PRIMARY KEY (`step_id`, `idx`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
