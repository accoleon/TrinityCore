# Goldshire zig-zag near Marshal Dughan - vendor detours

## Cause

`BotVendorMgr::Update` (called every quest tick from `BotQuestMgr.cpp`, between
`StartStepTravel` and `UpdateTravelPlan`, so also mid-trip) picked, every 10 s, the
nearest vendor inside `Bot.Vendor.DetourRange` (60 yd) - the nearest *repair* vendor when
any worn item was under `RepairBelowPct` - with no regard to where the bot was going.
Goldshire has 11 vendor spawns between y=0 and y=136; the three repair NPCs (Andrew
Krighton 2046, Corina Steele 54, Kurran Steele 74) stand together at the smithy
(y=88..100), north of William Pestle (y=32) and Marshal Dughan (y=74). A bot on a short
guide walk between Pestle, Remy and Dughan was pulled north to the smithy and back, then a
sell detour pulled it to the nearest sell vendor (Erma, y=48), whichever direction: the
north/south zig-zag.

Two more defects on the same path:
- Patrolling vendors are indexed by their spawn row: Kira Songshine (entry 3937,
  MovementType 2, a 92-node road patrol through Goldshire) was picked at "43 yd" from its
  spawn point and the visit re-targeted her current position each time the POINT move
  ended - a chase north while the trip went south-east (`before-berniy-*`).
- An unaffordable repair still counts as repair work; the revisit guard is per spawn, so
  each repair spawn in range draws its own walk, and the same one again after 10 minutes.

## Files

| file | what |
|---|---|
| `live-replay.sql`, `live-replay.txt` | every live vendor leg near Goldshire (live event log `bots-events.sqlite.v2.20261102T212302Z`, read-only), scored by the new rule: 16 of 20 cost more than 20 yd over the straight walk (up to 103 yd on a 5 yd walk) |
| `stage.sh` | staging: quests 106/111 rewarded, 107 complete, teleport west of Goldshire, 2 grey items, guide step 32; position at 1 Hz |
| `pestle-maybell.sh` | staging: at William Pestle, guide step 37 (Maybell Maclure, west) |
| `before-berniy-*` | pre-fix: Kira Songshine chase, (-9537,60) -> (-9482,114) -> Pestle |
| `before-capp-*` | pre-fix, same staging as `stage.sh`: Erma, then Homer Stonefield (sold 0: the AutoSell sweep had sold the item during the walk) |
| `after-galthis-*` | fix (first wording of the passes line), same staging: one on-the-way stop (Erma, 8 yd off), then Pestle -> Remy -> Dughan -> murlocs; later Pestle -> Maybell "passes vendor 2046 (45 yd): 64 yd off its way" |
| `counterfactual-prefix-galthis-*` | pre-fix sources rebuilt, `pestle-maybell.sh` with repair work due: the bot turns north-east at (-9487,50) to Andrew Krighton (-9461,82), repairs, walks back west |
| `after-galthis-pestle-maybell-*` | fix, `pestle-maybell.sh`: straight west to Maybell, then Maybell -> Dughan -> the flight hop, no vendor walk |
| `vendor-lines.txt` | every vendor decision line of the runs, with the archived Bots.log file and line |
| `acceptance.check` | `observe <slice> check --since-boot` on the fixed build: 4 PASS |
| `RAW-WINDOWS.md` | the archived raw Bots.log windows and event log, with md5 |
