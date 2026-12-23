-- Egg Returned to Safety Kill Credit [DNT] 190211 (A Last Hope 66001): the line-of-sight event that credits a player
-- carrying the egg 374160 has no cooldown. Line of sight is evaluated only while the player moves, so a carrier who stops
-- at the safety point during the cooldown another carrier started was never credited. The credit removes the carrier's
-- aura, which ends the event for that player.
UPDATE `smart_scripts` SET `event_param3` = 0, `event_param4` = 0 WHERE `entryorguid` = 190211 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 10;
