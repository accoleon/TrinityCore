--
-- Player bots (local/out-of-tree): persisted per-character guide route cursor.
--
-- Written by BotQuestMgr (on guide step/branch changes, throttled) and read by
-- BotMgr on login, so a bot resumes at the frontier of its route instead of
-- re-walking it from step 0. Rows are ignored when the stored goal no longer
-- matches `character_bot_goal` (a goal change reselects the route from scratch).
--
--   guide_key = characters.bot_guide_step.guide key (e.g.
--               'Leveling Guides\Starter Guides\Human Starter')
--   step      = index into that guide's ordered steps; the step the bot was
--               executing when it was persisted (== step count means "route
--               finished", so the route-end handling - quest rewind / Zygor
--               `next` chaining - runs instead of a re-walk)
--   goal      = BotGoal value the cursor was recorded under
--
-- Not part of upstream TrinityCore; the file is carried by the local C++ patch
-- series (local_sql_fixes/cpp/patches/).
--

CREATE TABLE IF NOT EXISTS `character_bot_route`
(
    `guid` BIGINT UNSIGNED NOT NULL,
    `guide_key` VARCHAR(255) NOT NULL DEFAULT '',
    `step` INT UNSIGNED NOT NULL DEFAULT 0,
    `goal` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
