-- Stormwind Stockade (map 34): the entrance target moved onto the corridor floor the instance's
-- own spawns stand on. Roadmap item 245.
--
-- `world_safe_locs` 3599 "Stormwind Jail Entrance Target" is read by three consumers: the LFG
-- entry teleport (patch 0225's `areatrigger_teleport` fallback), the wipe cascade's re-form point
-- (`Death.DungeonReviveAtEntrance`, patch 0214) and any bot that walks from the door. Item 241
-- measured a run whose every pack probe from the old point (56.6821, 0.62376, -19.2691) logged
-- "the pathfinder finds no walk", and inferred the point had no navmesh polygon.
--
-- The replacement point is the near spawn of creature 53488 (Summon Enabler Stalker) at
-- (66.8395, 0.820416, -22.9799): 10.16 yd from the old row, the nearest same-map spawn, on the
-- floor the corridor's own creatures stand on (46417 at z -25.523, 46406 at z -25.523, 46408/46405
-- at z -26.44 - all of them tile 31,31, the real 82 988-byte mmap).
--
-- MEASURED IN SLICE `entrancez245` (2026-09-29) - and the measurement CONTRADICTS the premise:
--   * at the OLD point a navmesh polygon exists. A probe of the pathfinder's own search boxes
--     (`PathGenerator::GetPolyByLocation`) reports box 3x5x3 FOUND dist=0.374, closest point
--     (56.68, 0.62, -18.90) - 0.37 yd ABOVE the row, i.e. the row's z is a 0.37-yd slip, not a hole;
--   * the reproduced run's 659 "finds no walk" lines (all from that one coordinate) are
--     `FindSmoothPath` returning DT_FAILURE after filling its 74-point budget - the function's own
--     comment for that exit is "this is most likely a loop" - not the "no start polygon" branch
--     (`startPoly == 0 || endPoly == 0` never logged once in the run).
-- So this row move is NOT a measured fix for the no-walk failures. It is kept because the point is
-- the instance's own walkable corridor floor, closer to where the packs live; whether it changes
-- the outcome is the A/B in docs/evidence/245-entrance-z-stockade/EVIDENCE.md. Do not integrate
-- this migration as a fix for item 245 on the strength of the old premise.
UPDATE `world_safe_locs`
SET `LocX` = 66.8395,
    `LocY` = 0.820416,
    `LocZ` = -22.9799,
    `Comment` = 'Stormwind Jail Entrance Target - creature 53488''s floor, 10.2 yd inside; the old (56.6821, 0.62376, -19.2691) is the point item 241 measured the pack probes failing from'
WHERE `ID` = 3599;
