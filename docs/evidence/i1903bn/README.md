# i1903bn: members' own walks round the carried route pull 14 (item 1903, lane of item 1918)

Base: slice/i1903bj (0b71499e847), the BotCarryOrders lane, not on `bots` yet. Staging: `../i1903bf/den-key15.stage` (+15),
`../i1903bf/den-key5.stage` (+5), `../i1903ai/den-key2.stage` (+2), concurrent party copies per build (`--suffix`).
Reader: `carry_rows.py <db> [since_ms]` (copied from i1903bj). Raw windows: `RAW-WINDOWS.md`.

## 1. Causes (read from the i1903bj wave 6 telemetry, `$RUNTIME_ROOT/evidence/i1903bj/bots-events.sqlite.zst`)

1. **`WaypointRound` read `clear` while the steer's leg crossed route 14.** The navmesh path it tested was
   `PathGenerator::CalculatePath` to the nav link mouth (4583,-5181), 300 yd away: Detour cuts that corridor at
   `MAX_PATH_LENGTH` (74 polygons) and answers INCOMPLETE (the approach row's `own_path_type 4`). BotSteer does not walk that
   path: in an instance an INCOMPLETE far leg walks the wider search's way (`tryWide`, `SearchLongPath` 8192/65535 nodes;
   the leg rows' `far_plan wide_path`, `tries wide:ok:searched=4607`), which goes south-west through (4266,-5166), past
   route 14 at (4265,-5150). The 36-55 points tested were the capped prefix, a different line. Fix: `BotSteer::WalkedPath`
   returns the path the steer walks (the kept wide way, else the same search, else the production path) and
   `WaypointRound` tests that, per floor (a waiting creature more than 10 yd above or below a stretch is on another floor).
   Wave 1 shows it: the two `before` rows read the 390-point wide way and find the crossing at point 23
   (`nearest_rim_yd -14.6`, spawn 11000551).
2. **Link 480 for a target 100 yd away: the run back's waypoint was behind the member.** The Feral died, was released to
   the entrance (4410,-4919, bottom), and the follow layer took the Ethereal Pyre (link 479, bottom to top) while the
   recovery order's waypoint `RouteAt` stayed on the bottom side of the route's hop: `RunBackNext` stops at a hop and only
   moves past it by reaching its near side. Six seconds later the stall `skip` moved it one point on, still on the bottom,
   so the walk target was (4460,-4913,13.6) at the bottom; from the top the only way down is link 480 (near mouth 330 yd
   off, chain 647 yd), through route 14. Not a nav-link picker fault: the picker found the one way to a target on the
   other floor. Fix: `BotRecoveryRules::RunBackNext` moves the waypoint across a hop when the member stands within
   `ROUTE_HOP_YD` of its far side and nearer it than the near side (tests in `tests/game/BotRecoveryRules.cpp`, 10 cases,
   63 assertions, 0 failed with a Catch2 stand-in).
3. **The tank at route pull 23 (wave 6 instance 2, +15):** after `gate.failed reason timeout` (world state 921911) the
   guide walk (`caller dungeon_guide`) to the boss step (4251.6,-5241.5) went straight south; its legs (4244,-5094) ->
   (4259,-5168) -> (4257,-5185) pass 3 yd from the Curious Yearling. Fix: the guide walk and the gate walk ask
   `WaypointRound` as the run back and nav link approach do (and the far follow, past the steering horizon).
4. **Void Eruption 1310209** is a Midnight armor proc (`spell_item_void_eruption`, `spell_item.cpp`): school damage to every
   enemy within 10 yd (SpellRadius 13) of the player's target. In wave 5 instance d the route 11 Spirit of Hunger (spawn
   11000593) engaged the party at (4249,-5166); the hold spot was clear (29 yd from the yearling), but the fight drifted
   east to the tank at (4254,-5167) and the Feral's proc on the Spirit hit Curious Yearling 11000567 at 08:04:50. The proc
   hits any enemy in its radius on retail too (an area spell, no combat filter), so the retail groups must keep the route 11
   fight more than 10 yd plus reach from route 14 (`ref-carry.txt`: route 14's first hit is the gather, 0-40 s before the
   boss pull, in all 24 stored runs). Not changed in this run: it needs a stand rule for every member in a fight next to a
   waiting creature (see section 3, the totem wake).

## 2. Check

Wave 1 (build ca6356ef080: causes 1-3 without the gate walk): copies a, b, c (+15), d, e (+5), f (+2); `wave1-carry-rows.txt`,
`wave1-round-rows.txt`, encounters 1-4.

| copy | carry outcome | boss |
|---|---|---|
| +15 inst 3 (c) | route 13 deferred, route 14 waits, `boss_ready`, gather, `boss_pulled carried_alive=3` (first +15 copy in any wave) | enc 4 kill 120.8 s, 0 deaths, 4 targets |
| +15 inst 1 (a) | route 14 woken at pull 12 (route 11's Spirit of Hunger at (4249,-5166)): victim **Stormstream Totem**, the healer's totem, placed where her follow stop put her, 8.6-14.7 yd from the pack | - |
| +15 inst 2 (b) | not at the boss when the build changed (restart) | - |
| +5 inst 4 (d) | route 14 waits, gather, `boss_pulled carried_alive=3` | enc 2 kill 51.4 s, 0 deaths, 13 targets |
| +5 inst 5 (e) | route 14 waits, gather, `boss_pull_failed` at boss_yd 11.0 (the tank turned back to its hold spot 109 yd off; the carried pack died before the boss pull) | enc 3 kill 43.8 s, 0 deaths, 1 target |
| +2 inst 6 (f) | no carry | enc 1 kill 34.9 s, 0 deaths |
