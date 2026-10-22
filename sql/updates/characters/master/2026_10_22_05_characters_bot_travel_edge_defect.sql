-- Item 748: the global travel-edge ban (docs/librover-port.md section 8) and the gossip option columns the
-- regenerated travel edges carry (kind 4 = gossip teleport).
--
-- bot_travel_edge_defect: one row per content key whose hop failed deterministically. The first failure
-- inserts banned = 1, count = 1; a later one counts. `.bots travel unban <key|all>` sets banned = 0 (row kept);
-- a source-row change gives the edge a new content key, which is not banned.
CREATE TABLE IF NOT EXISTS `bot_travel_edge_defect` (
  `content_key`   CHAR(16) NOT NULL,
  `edge_id`       INT UNSIGNED NOT NULL,
  `reason`        ENUM('no_spawned_object','no_click_spell','spellclick_refused','condition_refused',
                       'spell_unavailable','no_spell_on_object','no_gossip_option','areatrigger_no_teleport',
                       'transport_never_arrives') NOT NULL,
  `first_seen`    DATETIME NOT NULL,
  `last_seen`     DATETIME NOT NULL,
  `count`         INT UNSIGNED NOT NULL DEFAULT 1,
  `last_bot_guid` INT UNSIGNED NOT NULL DEFAULT 0,
  `last_map`      SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `last_detail`   VARCHAR(255) NOT NULL DEFAULT '',
  `banned`        TINYINT(1) NOT NULL DEFAULT 1,
  PRIMARY KEY (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

ALTER TABLE `bot_travel_edge`
  ADD COLUMN `gossip_menu_id` INT UNSIGNED NULL AFTER `walk_extra`,
  ADD COLUMN `gossip_option_id` INT UNSIGNED NULL AFTER `gossip_menu_id`;
