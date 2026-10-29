-- Player bots (item 743): each Zygor guide's own `condition_valid`, compiled.
-- (source, guide) -> the `bot_condition` id (owner 'guide') holding its rows (OR of ANDs). BotGuideMgr::Load reads it;
-- every path that hands a bot a guide asks BotGuideMgr::GuideValidForBot. The rows are written by
-- tools/guide-compiler/import-routes.sh (routes.sql truncates and refills this table).
CREATE TABLE IF NOT EXISTS `bot_guide_valid`
(
    `source`  VARCHAR(16)  NOT NULL,
    `guide`   VARCHAR(255) NOT NULL,
    `cond_id` INT UNSIGNED NOT NULL,
    PRIMARY KEY (`source`, `guide`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
