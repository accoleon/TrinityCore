-- Roadmap item 799: scripted-event steps. A step whose quest credit comes through a scripted event (an item
-- use that seats the player in a scene vehicle, an areatrigger that starts a dialogue, ...) carries the event
-- the guide compiler resolved from the world DB / SmartAI / C++ scripts. The questing controller starts it,
-- holds until the end signal (or the hold + a margin), then does the step's action (BotQuestMgr scripted event).
-- NULL on every row outside the resolved scope: those keep the plain step behaviour.
--   event_trigger    use | areatrigger | talk | click
--   event_trigger_id the item / areatrigger / creature / gameobject id
--   event_hold_ms    how long the scene runs before the bot may act (NULL = not known)
--   event_hold_src   smartai | conversation | cpp | none - where the hold was read from
--   event_end        vehicle_exit | targets_attackable | credit - the signal that ends the hold
--   event_ref        the smart list / file:line the hold came from (diagnostic)
ALTER TABLE `bot_guide_step`
    ADD COLUMN `event_trigger` VARCHAR(16) NULL DEFAULT NULL,
    ADD COLUMN `event_trigger_id` INT UNSIGNED NULL DEFAULT NULL,
    ADD COLUMN `event_hold_ms` INT UNSIGNED NULL DEFAULT NULL,
    ADD COLUMN `event_hold_src` VARCHAR(16) NULL DEFAULT NULL,
    ADD COLUMN `event_end` VARCHAR(24) NULL DEFAULT NULL,
    ADD COLUMN `event_ref` VARCHAR(128) NULL DEFAULT NULL;
