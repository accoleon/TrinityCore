-- Item 1117: named bot talent builds stored as the client's loadout export string (version 2), decoded by
-- BotTalentMgr::Load against the spec's class tree, and the per-character choice of one (`.bots talents`).
CREATE TABLE IF NOT EXISTS `bot_talent_named_build` (
  `name` varchar(64) NOT NULL,
  `spec_id` int unsigned NOT NULL,
  `export_string` varchar(1024) NOT NULL,
  `source` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `bot_talent_override` (
  `guid` bigint unsigned NOT NULL,
  `build_name` varchar(64) NOT NULL,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

DELETE FROM `bot_talent_named_build` WHERE `name` IN ('holy-herald-mplus','holy-lightsmith-mplus');
INSERT INTO `bot_talent_named_build` (`name`,`spec_id`,`export_string`,`source`) VALUES
('holy-herald-mplus',65,'CEEAAAAAAAAAAAAAAAAAAAAAAAAAALAwMAADWGzMzMjZmZBGDLjNzsY0EDjZmhxslBgBgNwGLzMzsMbzMzWDAAAwCLMzwmHAmxgZAAMzwMGjGA','Method Holy Paladin Mythic+ build, patch 12.1.5'),
('holy-lightsmith-mplus',65,'CEEAAAAAAAAAAAAAAAAAAAAAAAAAALAwMAAwyAmZWmZmlZMjhFzmZWMTTMLzYmZGjZLDADAbgN2MzAAAAzMLLLWmZYjthBbAzsNAAzMAMjxoB','Archon Holy Paladin Mythic+ build');
