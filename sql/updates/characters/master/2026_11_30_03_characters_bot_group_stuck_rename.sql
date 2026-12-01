-- Player bots (local/out-of-tree): the group stuck ledger's table is named
-- `bot_group_stuck`. A database that still holds the table under its earlier name
-- `bot_group_wedge` (created by 2026_10_08_01) gets it renamed, rows and keys kept.
-- Idempotent: a no-op when the old table is absent or the new one already exists.
SET @rename_sql = IF(
    EXISTS (SELECT 1 FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_group_wedge')
    AND NOT EXISTS (SELECT 1 FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_group_stuck'),
    'RENAME TABLE `bot_group_wedge` TO `bot_group_stuck`',
    'DO 0');
PREPARE rename_stmt FROM @rename_sql;
EXECUTE rename_stmt;
DEALLOCATE PREPARE rename_stmt;
