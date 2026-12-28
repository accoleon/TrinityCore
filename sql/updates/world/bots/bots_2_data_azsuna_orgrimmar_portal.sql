-- Portal to Orgrimmar in the Crumbled Palace of Azsuna, beside the Portal to Stormwind (325979): without it a Horde player has no portal out
-- of the Broken Isles. The place is LibRover's data_transit.lua row "Azsuna/0 46.67,41.30 -to- @org_tp_dst {fac:H}".
DELETE FROM `gameobject` WHERE `guid`=99604102;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99604102, 325978, 1220, -9.5, 6756.6, 53.52, 0, 0, 1, 120, 255, 1);
