-- Roadmap item 267: the `bot_rotation_strategies` **table**, and nothing else.
--
-- The port's unit is one row per (strategy, spec): the strategy's combat policy (on its own
-- `spec_id = 0` row) plus a `ladder` column holding the format's text - one rule per line,
-- `when <expr> -> <action>`, first match wins, `#` a comment. The grammar is
-- `tools/voidspark-compiler/dslcheck.py` (the reference parser, run over every published rule) and
-- the gate vocabulary is `tools/voidspark-compiler/aplmap.py`; the engine reads the text with
-- `BotRotationDsl` (`src/server/game/Bots/BotRotationDsl.h`, item 267).
--
-- This file is DDL only. **Every row** of the table - the two policy rows and all 53 ladders - is
-- generated from `bot_rotations_dsl/` (the committed source of the strategies; see its README) by
-- `tools/rotation-dsl/compile_dsl.py`, and lands in the next migration
-- (`2026_09_30_23_characters_bot_rotation_strategies_rows.sql`). Nothing is hand-copied here or
-- there: to change a strategy, edit its `.dsl` and recompile.
--
-- `bot_rotation_spec` (the class -> default spec map) stays: it is a mapping, not a ladder. The
-- retired ladder tables (`bot_rotation`, `bot_rotation_condition`) are dropped at the tail of the
-- rows migration, once the DSL ladders are in the table - the engine has exactly one loader left.

CREATE TABLE IF NOT EXISTS `bot_rotation_strategies` (
  `name`                varchar(32)      NOT NULL,
  `spec_id`             int unsigned     NOT NULL DEFAULT 0,  -- 0 = the strategy's policy ("any") row
  `comment`             varchar(255)     NOT NULL,
  `threat_ceiling`      float            DEFAULT NULL,
  `threat_ceiling_aoe`  float            DEFAULT NULL,
  `hold_tank_swing`     tinyint unsigned NOT NULL DEFAULT 0,
  `wait_for_attack_ms`  int              DEFAULT NULL,
  `peel_taunt`          tinyint unsigned NOT NULL DEFAULT 0,
  `out_of_melee_ladder` tinyint unsigned NOT NULL DEFAULT 0,
  `ladder`              mediumtext       NOT NULL,            -- the compiled DSL, one rule per line
  PRIMARY KEY (`name`, `spec_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
