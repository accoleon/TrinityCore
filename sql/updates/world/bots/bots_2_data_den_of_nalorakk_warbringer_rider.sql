-- Den of Nalorakk: the Grizzled Warbringer rider 245148 (UNIT_FLAG_UNINTERACTIBLE) on the Grizzled Warbringer vehicle
-- 245146 is a minion accessory, so it dies with the vehicle (Unit::_ExitVehicle, UNIT_MASK_ACCESSORY). As a
-- non-minion accessory it outlived the vehicle, could not be attacked and held the players it fought in combat.

DELETE FROM `vehicle_template_accessory` WHERE `entry`=245146;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(245146, 245148, 0, 1, 'Grizzled Warbringer - Grizzled Warbringer', 8, 0);
