-- Roadmap item 484: the route cursor names its Zygor step, not a row index.
--
-- `step` is an index into the in-memory route (rows of the guide for the bot's faction, ORDER BY
-- step_order, id), so a re-import that adds or drops rows moves every bot to another step.
-- `step_order` is the cursor's `bot_guide_step.step_order` (4294967294 = the route was finished);
-- the bot resumes at the first row of that step. NULL = a cursor written before this column: the
-- worldserver's boot pass (BotQuestMgr::ConvertRouteCursors) fills it from `step` against the routes
-- that boot loads, so the binary carrying this migration must boot once on the routes the cursors
-- were written against, before new routes are imported. `step` stays as the fallback.
ALTER TABLE `character_bot_route`
    ADD COLUMN `step_order` INT UNSIGNED NULL DEFAULT NULL AFTER `step`;
