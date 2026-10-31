-- Item 888: phase 5077 ("Cryptic Hollow NPCs inside cave for quest Hidden No More") belongs to Cryptic Hollow (area 7754).
-- Phase.db2 gives 5077 flags 0x4 (not Cosmetic), and the phase_area row bound it to the whole of Mardum (zone 7705)
-- under quest 39495 incomplete/complete/rewarded: from 39495 on, a player outside the cave held a non-cosmetic phase
-- and saw no phase-0 spawn anywhere on Mardum (the cause of stefalwow's "forced always visible due to missing/unknown
-- phase ids" list). Every phase-5077 spawn (61 creatures, 1 gameobject) is in area 7754.
DELETE FROM `phase_area` WHERE `PhaseId` = 5077 AND `AreaId` IN (7705, 7754);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(7754, 5077, 'Cryptic Hollow NPCs inside cave for quest Hidden No More');
