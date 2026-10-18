-- item 688: LibRover walk-graph schema for BotRouter (generated from tools/travel-compiler characters_bot_travel_schema.sql).
-- Idempotent: columns are added only when missing; tables use IF NOT EXISTS.

DROP PROCEDURE IF EXISTS `bot_travel_walkgraph_cols`;
DELIMITER $$
CREATE PROCEDURE `bot_travel_walkgraph_cols`()
BEGIN
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='content_key') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `content_key` CHAR(16) NOT NULL DEFAULT '';
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='taxi_src_node') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `taxi_src_node` INT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='taxi_dst_node') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `taxi_dst_node` INT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='src_uimap') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `src_uimap` INT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='src_floor') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `src_floor` TINYINT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='dst_uimap') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `dst_uimap` INT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='dst_floor') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `dst_floor` TINYINT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='title_btoa') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `title_btoa` VARCHAR(255) NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='src_radius') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `src_radius` FLOAT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='dst_radius') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `dst_radius` FLOAT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='src_indoors') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `src_indoors` TINYINT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='dst_indoors') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `dst_indoors` TINYINT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='src_regionradius') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `src_regionradius` FLOAT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='dst_regionradius') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `dst_regionradius` FLOAT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='walk_mode') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `walk_mode` VARCHAR(16) NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='region_tag') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `region_tag` VARCHAR(64) NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND COLUMN_NAME='walk_extra') THEN
    ALTER TABLE `bot_travel_edge` ADD COLUMN `walk_extra` TEXT NULL;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.STATISTICS WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='bot_travel_edge' AND INDEX_NAME='idx_content_key') THEN
    ALTER TABLE `bot_travel_edge` ADD KEY `idx_content_key` (`content_key`);
  END IF;
END$$
DELIMITER ;
CALL `bot_travel_walkgraph_cols`();
DROP PROCEDURE `bot_travel_walkgraph_cols`;

CREATE TABLE IF NOT EXISTS `bot_travel_region` (
  `id` INT NOT NULL, `name` VARCHAR(64) NOT NULL,
  `center_uimap` INT NULL, `center_floor` TINYINT NULL, `center_map` INT NULL, `center_x` FLOAT NULL, `center_y` FLOAT NULL,
  `radius` FLOAT NULL, `minimapzone` VARCHAR(128) NULL, `mapzone_uimap` INT NULL, `zonematch` VARCHAR(255) NULL,
  `polygon` TEXT NULL, `nofly` TINYINT NULL, `dark` TINYINT NULL, `in_flight` TINYINT NULL, `indoors` TINYINT NULL,
  `greenborders` TEXT NULL, `extra` TEXT NULL, `content_key` CHAR(16) NOT NULL, `src_line` VARCHAR(64) NOT NULL,
  PRIMARY KEY (`id`), KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `bot_travel_greenborder` (
  `id` INT NOT NULL, `uimap_a` INT NOT NULL, `uimap_b` INT NOT NULL, `two_way` TINYINT NOT NULL, `gate_id` INT NULL,
  `content_key` CHAR(16) NOT NULL, `src_line` VARCHAR(64) NOT NULL,
  PRIMARY KEY (`id`), KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `bot_travel_wall` (
  `id` INT NOT NULL, `uimap` INT NOT NULL, `map` INT NOT NULL, `points` TEXT NOT NULL, `is_loop` TINYINT NOT NULL,
  `gate_id` INT NULL, `content_key` CHAR(16) NOT NULL, `src_line` VARCHAR(64) NOT NULL,
  PRIMARY KEY (`id`), KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `bot_travel_zone_meta` (
  `id` INT NOT NULL, `scope` VARCHAR(16) NOT NULL, `uimap` INT NOT NULL, `dark` TINYINT NULL, `flyable` TINYINT NULL,
  `hostile` TINYINT NULL, `ms` TEXT NULL, `runspeed` FLOAT NULL, `flyspeed` FLOAT NULL, `raw` TEXT NULL,
  `content_key` CHAR(16) NOT NULL, `src_line` VARCHAR(64) NOT NULL,
  PRIMARY KEY (`id`), KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `bot_travel_floor` (
  `id` INT NOT NULL, `uimap` INT NOT NULL, `name` VARCHAR(128) NOT NULL, `floor` SMALLINT NOT NULL, `is_default` TINYINT NOT NULL,
  `content_key` CHAR(16) NOT NULL, `src_line` VARCHAR(64) NOT NULL,
  PRIMARY KEY (`id`), KEY `idx_uimap` (`uimap`), KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `bot_travel_inn` (
  `id` INT NOT NULL, `uimap` INT NOT NULL, `floor` SMALLINT NULL, `map` INT NOT NULL, `x` FLOAT NOT NULL, `y` FLOAT NOT NULL,
  `faction` TINYINT NOT NULL, `npcid` INT NOT NULL, `name` VARCHAR(128) NOT NULL, `npc` VARCHAR(128) NOT NULL,
  `spawn_found` TINYINT NULL, `content_key` CHAR(16) NOT NULL, `src_line` VARCHAR(64) NOT NULL,
  PRIMARY KEY (`id`), KEY `idx_uimap` (`uimap`), KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
