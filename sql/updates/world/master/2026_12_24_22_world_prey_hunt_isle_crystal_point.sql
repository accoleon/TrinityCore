-- The first of the two Hard crystal points on the Coiled Isle: 5996.94, -10943.7 is under a rock top that no path leaves.
-- This one, 19 yards north, is on the ground around it. It is an estimate like the point it replaces.
UPDATE `prey_hunt_target` SET `CrystalX` = 6000, `CrystalY` = -10925, `CrystalZ` = 173.88
WHERE `Zone` = 5 AND `Difficulty` = 2 AND `CrystalX` BETWEEN 5996 AND 5998 AND `CrystalY` BETWEEN -10945 AND -10943;
