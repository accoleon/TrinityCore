# Walk hop into the Azure Span cave (step 234, Toejam the Terrible 193733)

Events: `tools/telemetry/telemetry slice-i1838 timeline Kalvin --attempt <a> --full` (slice telemetry file).

## Before (binary ef29963b5f, mouth.stage) - attempt 21, trip 1
- 660 walk_blocked partial_path, island_from_bot off_island (31 nodes), fly true
- 665 Travel.flight.leg launched, end open_sky (-4589.9, 3727.5, 16.7) (CutBackToOpenSky: 171 yd of walk from the point)
- 667 Travel.flight.leg landed at its planned end (LandedAtEnd)
- 668 fly_blocked repend (the hop point is 99 yd away, > FLIGHT_CUT_SHORT_YD)
- 669 fly_blocked refused: TryFlyTo returns false with no row (same target, leg Done, LandedAtEnd)
- flyBlockedGiveUp backdated WalkBestMs (FlyBlockedOffIsland from the launch spot)
- 672 watchdog fired best_age_ms 45001, island reached (180 nodes) from the landing: the walk was open
- 673 trip_close hop_failed, ms 3755

## After (cebd773c51, mouth.stage) - attempt 57, trip 3
- 1513 walk_blocked partial_path off_island; 1519 fly_blocked launched
- 1540 fly_blocked landed_walk (new outcome); 1542/1552 move path_type 1 into the cave
- 1578 watchdog held at d2 11.7: Toejam (faction 14) attacked the bot (1577 engage started_by attacked)
- 1880 died to Toejam; 1907 trip_close teleported (the death revive offset), no hop_failed

## After (cebd773c51, cliff.stage from (-4527.7, 3667.9, 138.3)) - attempts 100, 101
- 2228 trip_close arrived ("Enter the cave", step 432) after the drop from z 138
- 2240 launched, 2245 landed_walk, 2263 watchdog held at d2 8.0: 2261 engage started_by attacked (Toejam)

## Remaining defect (not travel)
creature_template 193733 faction 14 (aggressive), set by
sql/updates/world/master/2026_11_15_01_world_dragon_isles_creature_faction.sql:1424 from LoreWalkerTDB1215
(no CreatureDifficulty.db2 row). The Zygor step talks to him through gossip 55904..55911 and "Slay"s him in quotes;
his SmartAI gives the kill credit on gossip hello (event 64). Faction 14 attacks the bot before any gossip.
