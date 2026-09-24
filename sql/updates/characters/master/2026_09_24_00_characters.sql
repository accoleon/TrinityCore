--
-- Player bots (local/out-of-tree): persisted per-character goal.
--
-- Read and written by BotMgr (loaded on bot login, updated by `.bots goal`).
-- Goal values match `enum class BotGoal` in src/server/game/Bots/BotMgr.h:
--   0 = none, 1 = leveling, 2 = raiding, 3 = dungeoning, 4 = pvping
--
-- Not part of upstream TrinityCore; the file is carried by the local C++ patch
-- series (local_sql_fixes/cpp/patches/).
--

CREATE TABLE IF NOT EXISTS `character_bot_goal`
(
    `guid` BIGINT UNSIGNED NOT NULL,
    `goal` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
