-- 14212 Sacrifices: Crowley's Horse (35231) is a controllable vehicle (seat 5106 CAN_CONTROL), so boarding it
-- charms it (CHARM_TYPE_VEHICLE). SmartScript::ProcessEvent skips every event without SMART_EVENT_FLAG_WHILE_CHARMED
-- on a charmed creature, so the ride's script never ran: no path, no jumps, no eject at WP 33. Flag every row of the
-- horse and of its actionlist so the ride runs for its rider.

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((35231, 0), (3523100, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `target_x`, `target_y`, `target_z`, `comment`) VALUES
(35231, 0, 0, 0, 54, 512, 0, 0, 80, 3523100, 0, 1, 0, 0, 0, 0, 0, 'Crowley\'s Horse - On Just Summoned - Run Script'),
(35231, 0, 2, 0, 40, 512, 1, 0, 97, 25, 10, 8, 0, 0, -1712.26, 1670.87, 20.6324, 'Crowley\'s Horse - On WP 1 Reached - Jump To Pos'),
(35231, 0, 3, 0, 40, 512, 5, 0, 1, 1, 0, 11, 35230, 10, 0, 0, 0, 'Crowley\'s Horse - On WP 5 Reached - Crowley Say Line 1'),
(35231, 0, 4, 0, 40, 512, 18, 0, 97, 25, 10, 8, 0, 0, -1565.22, 1708.6, 20.4852, 'Crowley\'s Horse - On WP 18 Reached - Jump To Pos'),
(35231, 0, 5, 0, 40, 512, 20, 0, 1, 1, 0, 11, 35230, 10, 0, 0, 0, 'Crowley\'s Horse - On WP 20 Reached - Crowley Say Line 1'),
(35231, 0, 6, 7, 40, 512, 33, 0, 28, 46598, 0, 1, 0, 0, 0, 0, 0, 'Crowley\'s Horse - On WP 33 Reached - Remove Ride Vehicle'),
(35231, 0, 7, 9, 61, 512, 0, 0, 41, 2000, 0, 11, 35230, 10, 0, 0, 0, 'Crowley\'s Horse - Linked - Despawn Crowley'),
(35231, 0, 9, 0, 61, 512, 0, 0, 41, 2500, 0, 1, 0, 0, 0, 0, 0, 'Crowley\'s Horse - Linked - Despawn Self (ejects the rider)'),
(3523100, 9, 0, 0, 0, 512, 1, 1, 11, 67003, 0, 1, 0, 0, 0, 0, 0, 'Crowley\'s Horse - Script - Cast Summon Crowley (Mounted)'),
(3523100, 9, 1, 0, 0, 512, 5000, 5000, 53, 1, 35231, 1, 0, 0, 0, 0, 0, 'Crowley\'s Horse - Script - Start WP Movement');
