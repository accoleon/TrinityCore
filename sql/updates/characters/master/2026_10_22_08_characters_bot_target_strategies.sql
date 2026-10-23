-- Roadmap item 810: the `bot_target_strategies` table - the target layer's mapping, and nothing
-- else.
--
-- One row per (strategy, spec, situation): the target block that strategy plays in that situation
-- of the target layer (`BotTargetMgr`, `travelling` / `objective_area` / `grinding`), its name and
-- its compiled rules - one rule per line, `when <expr> -> engage|rest|noop`, first match wins, `#` a
-- comment. A spec without a row of its own plays the strategy's spec 0 row, then the default
-- strategy's (`Bot.Rotation.Strategy`). Every row is generated from `bot_rotations_dsl/` (the
-- blocks in `_targeting/`, the mappings as `target <situation> <block>` directives) by
-- `tools/rotation-dsl/compile_dsl.py` and lands in the next migration; this file is DDL only.

CREATE TABLE IF NOT EXISTS `bot_target_strategies` (
  `strategy`   varchar(32)  NOT NULL,
  `spec_id`    int unsigned NOT NULL DEFAULT 0,   -- 0 = the strategy's "any" row
  `situation`  varchar(32)  NOT NULL,
  `block`      varchar(64)  NOT NULL,
  `rules`      mediumtext   NOT NULL,             -- the compiled block, one rule per line
  PRIMARY KEY (`strategy`, `spec_id`, `situation`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
