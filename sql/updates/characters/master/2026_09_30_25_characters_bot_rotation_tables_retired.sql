-- Retire the rotation tables the item-267 cutover dropped, once more and for good.
--
-- WHY THIS FILE EXISTS IN ADDITION TO `2026_09_30_24`. That file drops `bot_strategy` and
-- `2026_09_30_23`'s tail drops `bot_rotation`/`bot_rotation_condition`, and both did their job - but
-- this tree's updater **re-applies an already-applied migration whose file content changed** (it
-- compares the recorded hash, measured 2026-09-30: annotating the three shaping files in
-- `local_sql_fixes/characters/` re-ran them at the next boot, `updates.timestamp = 17:28:09`, and
-- their `CREATE TABLE IF NOT EXISTS` + INSERTs brought `bot_rotation` (24 rows) and
-- `bot_rotation_condition` (29 rows) back while the 575 imported rows stayed gone). A drop that ran
-- in a *later-sorted* file is therefore not durable against a re-apply of an earlier one, and the
-- session that measured it left the annotations in place (their hashes are now the recorded ones, so
-- they will not run again) but has to drop the revived pair under a **new** name.
--
-- Net rule for the next reader: a migration that drops a table another, older migration creates is
-- only safe while no one edits that older file. Here that is now recorded in `AGENTS.md`'s traps.
--
-- `bot_rotation_spec` is deliberately **kept**: the class -> default spec mapping the resolution
-- fallback reads, not a ladder, and `bot_rotation_strategies` is the table the engine plays from.

DROP TABLE IF EXISTS `bot_rotation`;
DROP TABLE IF EXISTS `bot_rotation_condition`;
DROP TABLE IF EXISTS `bot_strategy`;
