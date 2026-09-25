--
-- Player bots (local/out-of-tree): persisted bot roster + auto-login pool.
--
-- One row per bot character. BotPoolMgr loads the table at startup and
-- reconciles it with the live bot sessions every few seconds:
--
--   enabled = 1 : the pool keeps the bot online. A bot the framework creates
--                 (`.bots create`, the pool itself) is registered as enabled,
--                 and the existing bot characters of the shared Battle.net
--                 account are adopted into the roster at startup.
--   enabled = 0 : the bot is known but parked. The pool logs it out if it is
--                 online and never logs it in again; `.bots logout` persists
--                 exactly this state, `.bots login` sets it back to 1.
--
--   account_id : the game account the bot logs in on (its own account under the
--                shared Battle.net account, see BotMgr::EnsureBotGameAccount)
--   last_login / last_logout : observability for logins the pool had to retry
--
-- Read by BotPoolMgr (CHAR_SEL_BOT_ROSTER) and written by BotMgr/BotPoolMgr
-- (CHAR_UPS_BOT_ROSTER plus the two timestamp updates). Not part of upstream
-- TrinityCore; the file is carried by the local C++ patch series in
-- local_sql_fixes/cpp/patches/.
--

CREATE TABLE IF NOT EXISTS `character_bot_roster`
(
    `guid` BIGINT UNSIGNED NOT NULL,
    `account_id` INT UNSIGNED NOT NULL DEFAULT 0,
    `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `last_login` TIMESTAMP NULL DEFAULT NULL,
    `last_logout` TIMESTAMP NULL DEFAULT NULL,
    PRIMARY KEY (`guid`),
    KEY `idx_enabled` (`enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
