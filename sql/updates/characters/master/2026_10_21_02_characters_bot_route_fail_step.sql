-- Roadmap item 775: the step a bot's relog retry belongs to. `step_attempts` counts the failures of
-- this step (not of the cursor's `step`): a resumed cursor can land before it (a turn-in's failure
-- rewinds to its objective steps), and the retry must still be that step's second and last attempt.
ALTER TABLE `character_bot_route`
    ADD COLUMN `fail_step` INT UNSIGNED NULL DEFAULT NULL AFTER `step_attempts`;
