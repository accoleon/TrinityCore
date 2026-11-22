-- Item 1162: the Zygor `path` waypoints of a dungeon guide step (tools/guide-compiler, routes_paths.sql), walked in idx
-- order before the step's own point. step_id is bot_guide_step.id (the step's first located non-tip row); loc_uimap is
-- the floor's UiMap the waypoint's z is resolved on (NULL = none).
CREATE TABLE IF NOT EXISTS `bot_guide_step_path` (
  `step_id` INT UNSIGNED NOT NULL, `idx` SMALLINT UNSIGNED NOT NULL, `map_id` SMALLINT UNSIGNED NOT NULL,
  `x` FLOAT NOT NULL, `y` FLOAT NOT NULL, `loc_uimap` INT UNSIGNED NULL,
  PRIMARY KEY (`step_id`, `idx`)) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
