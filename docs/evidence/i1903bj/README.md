# i1903bj: route pulls carried into The Hoardmonger, as an instance-controller lane (items 1903, 1918)

Base: slice/i1903bf (c0afd4985f2) rebased linear onto slice/i1903bg a3edfed3c83 (the head the merge queue lands into `bots`;
conflicts in `BotPullApproachOrders.cpp` / `BotDungeonMgr.h` resolved keeping both the gather stand/collapse and the carry).
Staging: `../i1903bf/den-key5.stage` (+5), `../i1903bf/den-key15.stage` (+15), `../i1903ai/den-key2.stage` (+2),
`../i1903ai/den-key24.stage` (+24), concurrent party copies per build (`--suffix`). Readers: `ref_carry.py` (every stored
Den of Nalorakk run: the carried creatures' first hit and death against the boss pull), `carry_rows.py` (the carry lane's
rows per party from the slice telemetry). Raw windows: `RAW-WINDOWS.md`.

## 1. Reference (`ref-carry.txt`, 24 stored runs)

- Route 14 (Territorial Matriarch, 2 Curious Yearlings) fights with the boss at +4, +5 and +11..+25, its first hit 0-40 s
  before the boss pull (+4/+5 2.6-14 s, +11..+19 9-25 s, +21..+25 23-40 s).
- Route 13 (Earthwhisper Tender, Thornclaw Gatherers) fights with the boss at +21..+25 only; +15..+19 kill it 60-120 s
  before the boss pull. The guide's `keys 15` for route 13 was wrong: it is now `keys 20` (between +19 and +21).
- Kill order in the boss fight: Curious Yearlings first (2-22 s), the Earthwhisper Tender next (40-94 s at +21..+25), the
  Thornclaw Gatherers and the Territorial Matriarch last with the boss's cleave (30-104 s). The i1903bf note "the +24 kills
  the Tender last" read a second Tender (route 15's 11000591, first hit 56 s into the fight), not the carried one.

## 2. Design

- **`BotCarryOrders`** (new instance-controller lane, ticked before the pull walk, deciding every 500 ms): per run, which
  creatures wait walked past for a carry boss (`Run::CarryState`): the carried pulls of a boss that cannot be pulled yet
  (alive, out of combat, not immune), every creature within 10 yd of one (its pull would wake the carried pack: route
  15's Earthwhisper Tender 11000591 stands 3.5 yd from route 13's 11000592), and route pulls deferred behind the carry. The
  boss state (`boss_ready`, `boss_waits`, `boss_done` once it fights the party or dies) and the dragged creatures the
  members hold their damage on (farther than 30 yd from the boss) are its decisions; a waiting creature that fights the
  party before its boss is ready is named (`pull carry woken`, with `carried` and the nearest member).
- **BotDungeonMgr only reads it**: `RouteWalksPast` reads `BotCarryOrders::Waits` (the route, walk-clear and below-sight
  pickers walk past), the puller lets go of a pack whose living creatures all wait (`pull pull gave_up reason
  carry_waits`), `BotAIAssist` reads `HoldsDamage`. `CarryOf`, `CarryBossReady`, `CarryHoldsDamage` and the
  `commit_before_ready` diagnostic left BotDungeonMgr.
- **Pull walk** (`BotPullApproachOrders`, already a controller lane): the carry gather reads `IntoOf`/`ReadyBoss`; a leg
  with no way round whose straight walk enters a waiting creature's disk no longer walks straight: a single pull is
  deferred behind the carry (`pull carry defer`, the walk plan ends `carry_blocked`), a gather leg holds and is left at
  its bound.
- **Members' own walks**: the recovery run back (`BotRecoveryOrders`) and the nav-link approach read
  `BotCarryOrders::WaypointRound`, a rim waypoint round a waiting creature (aggro radius + 5 yd) when the straight walk
  crosses one.
- **Kill order from the guide**: `carry_kill BOSS ENTRY [ENTRY...] | comment` (table `bot_dungeon_carry_kill`, loaded by
  `BotInstanceController::LoadCarryKill`); the target lane ranks the carried creatures by it (listed entries first, then
  the rest), replacing the max-health sort. Den: `carry_kill 241812 241809 241814` (Curious Yearling, Earthwhisper Tender).
- **Guide/compiler** (root, `root-guide-compiler-patch.txt`, a `git apply` patch against root main c51006c4, which has the
  `lust` lines): i1903bf's `route ... into BOSS [keys MIN[-MAX]]` plus `carry_kill`, route 13 `keys 20`, README; 138
  compiler tests pass (`uv run --script tools/dungeon-guide/tests/test_dungeon_guide.py` on a copy with the patch).
  Migrations: `2026_12_18_02_characters_bot_encounter_guides_generated.sql` recompiled in place (route 13 key_min 20),
  `2026_12_20_05_characters_bot_dungeon_guide_den_carry_kill.sql` (the guide compile with `bot_dungeon_carry_kill`).
- **Offline tests**: `tests/game/BotDungeonRoute.cpp` built and run in the slice builder with a Catch2 stand-in
  (`BUILD_TESTING=0`): 8 cases, 51 assertions, 0 failed.

## 3. Check

WAVE4
