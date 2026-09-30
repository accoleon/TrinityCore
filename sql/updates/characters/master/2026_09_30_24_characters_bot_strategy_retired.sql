-- Retire `bot_strategy` (roadmap item 267's cutover, follow-up).
--
-- `bot_strategy` was item 221's combat-policy table: created by
-- `local_sql_fixes/characters/2026_09_25_00_characters_bot_rotation.sql` (`CREATE TABLE IF NOT
-- EXISTS`) and populated by `2026_09_29_89`/`_90`. Item 267 moved that role into
-- `bot_rotation_strategies` (the policy columns *and* the `ladder`, PRIMARY KEY `(name, spec_id)`)
-- and replaced `CHAR_SEL_BOT_STRATEGY` with `CHAR_SEL_BOT_ROTATION_STRATEGIES`, which
-- `2026_09_30_22` created and `2026_09_30_23` filled - so nothing reads `bot_strategy` any more and
-- dropping it here is behaviour-neutral. This name sorts after `2026_09_25_00`/`_89`/`_90`, so their
-- definitions are inert (they were applied long ago and an applied migration never re-runs).
--
-- `bot_rotation_spec` is deliberately **kept**: it is the class -> default spec mapping the
-- resolution fallback reads, not a ladder.

DROP TABLE IF EXISTS `bot_strategy`;
