--
-- The port's unit is one row per (strategy, spec): the strategy's combat policy (on its own
-- `spec_id = 0` row) plus a `ladder` column holding the format's text - one rule per line,
-- `when <expr> -> <action>`, first match wins, `#` a comment. The grammar is
-- `tools/voidspark-compiler/dslcheck.py` (the reference parser, run over every published rule) and
-- the gate vocabulary is `tools/voidspark-compiler/aplmap.py`; the engine reads the text with
-- `BotRotationDsl` (`src/server/game/Bots/BotRotationDsl.h`, item 267).
--
--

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
