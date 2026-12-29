-- Teleport: Stormwind (3561) and the portal spell 89157 end in the portal room of the Wizard's Sanctum, at the point
-- the other Stormwind portals (121857, 370477) use; the older point is 36 yd below the room's floor.
UPDATE `spell_target_position` SET `PositionX` = -9041.61, `PositionY` = 917.32, `PositionZ` = 66.69 WHERE `ID` IN (3561, 89157) AND `MapID` = 0;
