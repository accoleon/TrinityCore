-- Ohn'ahran Plains (map 2444): drop the saved respawn times of the two creature spawns that
-- 2026_12_06_17_world_ohnahran_himia_waves.sql deletes (the static Earth Elemental and Primal Fire Elemental).
-- A respawn row for a spawn that no longer exists is ignored at map load with an ERROR line and never removed.
DELETE FROM `respawn` WHERE `type` = 0 AND `mapId` = 2444 AND `spawnId` IN (99008509, 99032084);
