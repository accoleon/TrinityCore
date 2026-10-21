-- Roadmap item 775: a bot that cannot complete a guide step stops with a traceable reason.
--
-- `bot_stopped`: one row per stopped bot. The pool does not log a bot with a row back in, and
-- `.bots resume <name|all>` deletes the row (the bot then retries the same step with a fresh
-- budget). Rows whose `build` is not the running binary's revision hash are deleted at boot.
-- `kind` 'route' is reserved for travel stops (item 748); this item writes 'quest' only.
CREATE TABLE IF NOT EXISTS `bot_stopped`
(
    `guid` BIGINT UNSIGNED NOT NULL,
    `kind` ENUM('quest','route') NOT NULL DEFAULT 'quest',
    `guide_key` VARCHAR(255) NOT NULL DEFAULT '',
    `step` INT UNSIGNED NOT NULL DEFAULT 0,
    `quest_id` INT UNSIGNED NOT NULL DEFAULT 0,
    `reason` VARCHAR(64) NOT NULL DEFAULT '',
    `detail` TEXT NULL,
    `attempts` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `build` VARCHAR(64) NOT NULL DEFAULT '',
    `stopped_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- The failed attempts of the cursor's current step (0 = none yet, 1 = relogged once to retry it).
-- It belongs to (guide_key, step) of the same row and survives the relog the retry is.
ALTER TABLE `character_bot_route`
    ADD COLUMN `step_attempts` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `step_played_s`;

-- Zygor `|ding N` level gates compiled as `action='ding'` steps (item 777's compiler).
ALTER TABLE `bot_guide_step`
    ADD COLUMN `ding_level` SMALLINT UNSIGNED NULL DEFAULT NULL;
