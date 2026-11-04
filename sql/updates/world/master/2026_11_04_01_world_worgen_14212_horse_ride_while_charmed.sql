-- 14212 Sacrifices: Crowley's Horse (35231) is a controllable vehicle (seat 5106 CAN_CONTROL), so boarding it
-- charms it (CHARM_TYPE_VEHICLE). SmartScript::ProcessEvent skips every event without SMART_EVENT_FLAG_WHILE_CHARMED
-- on a charmed creature, so the ride's script never ran: no path, no jumps, no eject at WP 33. Flag every row of the
-- horse and of its actionlist so the ride runs for its rider.
UPDATE `smart_scripts` SET `event_flags` = `event_flags` | 0x200 WHERE `source_type` = 0 AND `entryorguid` = 35231;
UPDATE `smart_scripts` SET `event_flags` = `event_flags` | 0x200 WHERE `source_type` = 9 AND `entryorguid` = 3523100;
