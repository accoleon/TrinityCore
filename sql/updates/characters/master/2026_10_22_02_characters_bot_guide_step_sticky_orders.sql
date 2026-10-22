-- Roadmap item 798: Zygor's `stickystart "L"` windows. The guide compiler lists, on every row of a step
-- inside an open window, the step_order of the later step labelled L (Parser.lua:2028-2085). The
-- questing controller kills those steps' kill targets within Bot.Questing.StickyKillRadius while it
-- works the current step.
--   sticky_orders - comma-separated step_order values of the step's sticky steps (NULL = none).
ALTER TABLE `bot_guide_step`
    ADD COLUMN `sticky_orders` VARCHAR(255) NULL DEFAULT NULL;
