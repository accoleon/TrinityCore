-- Roadmap item 861: Zygor's intra-guide jumps and `|or` accept groups (tools/guide-compiler, routes_jumps.sql).
-- bot_guide_step_jump: a step's `|next "<label>"` / `|next "<guide>"` lines, on the step's first row.
--   step_id      - bot_guide_step.id of the host step's first row
--   ord          - the jump's order within its step (the first jump that fires wins)
--   on_complete  - 0: checked on step entry and every skip pass (a `|complete <expr> |or |next` line);
--                  1: fires when the step completes (a standalone `|next`, a goal line's `|next`)
--   cond_id      - bot_condition id (owner guide) the jump needs; NULL = unconditional
--   target_order - step_order in the same guide (65535 = past the guide's last step), or NULL
--   target_guide - another guide's key, or NULL
--   label        - the Zygor label or guide key the line names (audit)
CREATE TABLE IF NOT EXISTS `bot_guide_step_jump` (
  `step_id` INT UNSIGNED NOT NULL,
  `ord` TINYINT UNSIGNED NOT NULL,
  `on_complete` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `cond_id` INT UNSIGNED NULL DEFAULT NULL,
  `target_order` INT UNSIGNED NULL DEFAULT NULL,
  `target_guide` VARCHAR(255) NULL DEFAULT NULL,
  `label` VARCHAR(255) NULL DEFAULT NULL,
  PRIMARY KEY (`step_id`, `ord`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- accept_or: 1 = this accept row is one alternative of its step's `|or` accept group (every accept row of the
-- same step_order with accept_or = 1); the step is satisfied when any one of the group's quests is held or done.
ALTER TABLE `bot_guide_step`
    ADD COLUMN `accept_or` TINYINT UNSIGNED NOT NULL DEFAULT 0;
