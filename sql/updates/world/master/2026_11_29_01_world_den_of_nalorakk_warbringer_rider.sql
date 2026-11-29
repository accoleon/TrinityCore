-- Den of Nalorakk: the Grizzled Warbringer rider 245148 (UNIT_FLAG_UNINTERACTIBLE) on the Grizzled Warbringer vehicle
-- 245146 is a minion accessory, so it dies with the vehicle (Unit::_ExitVehicle, UNIT_MASK_ACCESSORY). As a
-- non-minion accessory it outlived the vehicle, could not be attacked and held the players it fought in combat.
UPDATE `vehicle_template_accessory` SET `minion`=1 WHERE `entry`=245146 AND `accessory_entry`=245148 AND `seat_id`=0;
