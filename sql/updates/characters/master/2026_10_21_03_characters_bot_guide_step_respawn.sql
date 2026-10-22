-- Roadmap item 484: Zygor step-unit binding. The guide compiler binds a step's action line(s) to
-- the step's `|q quest/obj` completion line: the action row carries the objective, its completion
-- condition and these two columns.
--   respawn_s - the spawntimesecs of the action's target (NULL = unknown/none); the controller waits
--               up to 1.5x this for a respawn when no living target is in range.
--   bound     - 1 on a bound row: the row is done only when its complete condition holds (or the quest
--               is finished), and the bound rows of one step loop until then.
ALTER TABLE `bot_guide_step`
    ADD COLUMN `respawn_s` INT NULL DEFAULT NULL,
    ADD COLUMN `bound` TINYINT UNSIGNED NOT NULL DEFAULT 0;
