-- Egg Returned to Safety Kill Credit [DNT] 190211 (A Last Hope 66001): the line-of-sight event that credits a player
-- carrying the egg 374160 has no cooldown. Line of sight is evaluated only while the player moves, so a carrier who stops
-- at the safety point during the cooldown another carrier started was never credited. The credit removes the carrier's
-- aura, which ends the event for that player.

DELETE FROM `smart_scripts` WHERE `entryorguid`=190211 AND `source_type`=0 AND `id`=0 AND `link`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(190211, 0, 0, 1, 10, 2, 15, 134, 373622, 2, 7, 'Egg Returned to Safety Kill Credit - OOC LOS (egg carrier) - Invoker cast Convo Starter [DNT]');
