# Item 1712 slice i1712ai: Twin Fangs submerge, Vile Flood and the sets after it (3421, raid finder)

Staging: docs/reference/wcl/3421-raid-finder-twin-fangs.stage (vNkXcCVTYx2p8BZD#1, `worldstate 31740 5`), three concurrent
copies per side (the i1712ag composed files, RAW-WINDOWS.md), raid finder, auto strategy; two Nek'zali raids after
(the i1712ag wave's Nek'zali blocks). Before = cd75ad5d24 (bots tip), pulls 1-3; after = 6cb9ec5ea4, pulls 4-6, Nek'zali 7-8.
Each wave's bots were logged out before the next restart or wave.

## Retail timing (every stored 3421 raid finder reference; `wcl-ref events 3421 --ref R --ability 1294293,1306872,1308556` and 1294605)

| reference | kill s | Vexhul / Ithraz death | Vile Flood begincast | Sanguine Storm | Vile Flood first tick (1294605) | flood ends | third set (Caustic Deluge cast / Stone Breaker 1288538) |
|---|---|---|---|---|---|---|---|
| vNkXcCVTYx2p8BZD#1 (default) | 160.2 | Vexhul 144.6 | - | - | - (no 1294605 row in the kill) | - | - |
| 9YMvchz32nfwg7qX#6 | 122.4 | Vexhul 122.0 | - | - | - | - | - |
| 4FPYv9xTKHgcLfrM#6 | 204.7 | Ithraz 196.4 | 168.5 | 168.5 | 172.6 | 186.5 | 198.5 / - |
| YrXcwT3CxzbGtPQg#6 | 200.0 | Vexhul 186.0 | 168.5 | 168.5 | 172.5 | 186.0 | - (Vexhul dead) |
| vA1kCT6mPNJVq8yc#9 | 233.2 | Ithraz 220.5 | 168.6 | 168.6 | 172.6 | 186.6 | 198.6 / 216.6, 220.1 |
| c8N64RMyFKbCwGJD#7 | 283.1 | Ithraz 268.1 | 168.6 | 168.5 | 172.6 | 186.6 | 198.5 / 216.6, 220.1, 223.6 |

- The submerge (1308556) has no Warcraft Logs event in any kill. Sanguine Storm and the Vile Flood cast begin at 168.5 s in all four
  kills that reach it (kill lengths 200-283 s, raid damage 1.96-2.74 M/s): the timing is the pull clock, not boss health or abilities.
  Our 162.5 s fill + 6 s submerge gives the same 168.5 s; the flood's 4 s cast puts its first tick at 172.5 s, as retail.
- The default reference vNkX#1 never reaches Vile Flood (Vexhul dies at 144.6 s, the kill ends at 160.2 s before the 162.5 s submerge):
  its Eternal Venom stacks at 154-158 s are not Vile Flood's.
- Third set: every ability of it is the first set's time + 187.5-187.6 s (Caustic Deluge 11.0 -> 198.5, Stone Breaker 29.0 -> 216.6,
  Venomous Emergence 44.3 -> 231.8, Coiling Ichor 53.0 -> 240.6, Stir the Depths 58.8 -> 246.4, Ravenous Feast 75.5 -> 263.1):
  1 s after the 18 s Sanguine Storm and the flood end (186.5 s).

## Ours before (cd75ad5d24) and the cause

Submerge 162.5 s, rise + Vile Flood cast + Sanguine Storm 168.5-168.6 s, first flood tick 172.5-172.6 s, flood end 186.5-186.6 s in all
three pulls (before-Server.log) - already retail's. The defect is the sets after it: EVENT_SUBMERGE_END ran `ScheduleSet(1s, 2)`
(boss_the_venomous_abyss.cpp, EVENT_SUBMERGE_END), so the third set began at 169.5 s, 18 s before retail's; only Vexhul's set
was pushed by `events.DelayEvents(14 s, GROUP_SET)` at the first flood tick (to 183.5 s). Ithraz's Stone Breaker began at
197.0-197.1 s in all three pulls (7 casts before 215 s), retail 215.1 s (216.6 s cast end).

## Fix (6cb9ec5ea4)

`SetsAfterSubmerge = 19s`: the two sets after the submerge begin 1 s after Sanguine Storm and the flood end (187.5 s from the pull);
the DelayEvents at the first flood tick is gone (no set event falls inside the torrent now). Energy fill, submerge, Vile Flood,
Sanguine Storm unchanged.

After: submerge 162.5 s, Vile Flood cast 168.5 s, first tick 172.5-172.6 s, end 186.6 s; Caustic Deluge begins 197.5 s (i6; retail
cast end 198.5 s, our first set begins 10.0 s against retail's 11.0 s cast end); no Stone Breaker before 215 s; the kills end
198-208 s, before the third set's Stone Breaker, as in retail's 200-205 s kills. timing.check(.out): 7 PASS on the after boot.

The telemetry boss cast timing table (`*-enc*.txt`, "Boss cast timing against the reference") cuts both sides at 160.2 s, the
default reference's kill, so it shows sets 1-2 only (unchanged: Caustic Deluge 10.0/86.0 vs 11.0/87.2, Stone Breaker 27.5..110.5
vs 29.0..112.2, Venomous Emergence 41.0/117.0 vs 44.3/120.5, Coiling Ichor 50.0/126.0 vs 53.0/129.2, Stir the Depths 58.5/134.5 vs
58.8/135.0, Ravenous Feast 71.0/147.0 vs 75.5/151.7); the post-submerge timing is the table above against the four long kills.

## Per pull (telemetry encounter N --ref; vNkX#1 160.2 s, 3418.1 k/s)

| side | pull (inst) | kill s | raid k/s (vs vNkX 3418.1) | deaths |
|---|---|---|---|---|
| before | 1 (i3) | 201.3 | 2725.5 (0.80) | 0  |
| before | 2 (i1) | 204.4 | 2683.8 (0.79) | 0  |
| before | 3 (i2) | 201.1 | 2727.3 (0.80) | 0  |
| after | 4 (i5) | 207.9 | 2638.7 (0.77) | 0  |
| after | 5 (i4) | 198.0 | 2770.2 (0.81) | 0  |
| after | 6 (i6) | 203.5 | 2695.9 (0.79) | 0  |

| spell | ability | ref k/s | before 1/2/3 | after 4/5/6 |
|---|---|---|---|---|
| 1294976 | Toxic Fumes | 356.3 | 326.6/321.8/320.6 | 322.8/326.2/328.6 |
| 1290480 | Eternal Venom | 160.8 | 161.9/143.6/116.1 | 138.3/106.5/109.5 |
| 1290878 | Coiling Ichor | 51.5 | 22.6/27.9/20.2 | 17.9/23.8/25.3 |
| 1292806 | Stir the Depths | 45.9 | 31.7/29.5/30.8 | 29.8/32.3/30.5 |
| 1290662 | Ravenous Feast | 33.9 | 6.2/8.1/8.1 | 9.2/9.1/9.1 |
| 1289153 | Stone Breaker | 16.5 | 0.0/0.0/0.0 | 0.0/0.0/0.0 |
| 1289237 | Caustic Deluge | 14.6 | 4.3/5.0/5.5 | 6.2/6.3/5.5 |
| 1289201 | Caustic Globule | 13.1 | 8.6/7.6/8.1 | 8.2/8.3/7.7 |
| 1308122 | Venomous Emergence | 12.0 | 8.4/8.8/8.7 | 8.4/9.1/8.9 |
| 1310371 | Stone Breaker | 7.8 | 6.2/5.5/5.6 | 4.8/5.4/5.8 |
| 1292807 | Stir the Depths | 5.1 | 0.4/0.2/3.7 | 8.0/0.2/0.4 |
| 1308556 | Submerge | 0.0 | 14.8/17.4/19.5 | 18.3/24.3/22.2 |
| 1306876 | Sanguine Storm | 0.0 | 13.9/3.9/0.0 | 4.6/8.2/6.3 |
| 1294605 | Vile Flood | 0.0 | 11.6/0.0/0.4 | 14.5/1.2/7.6 |

Nek'zali after-pulls (after build): 7: 143.8 s, 2172.8 k/s (1.06), 0 deaths; 8: 146.9 s, 2103.6 k/s (1.03), 0 deaths
(nekzali-enc7/8; "faster than the reference" as before this change - the Nek'zali script is not touched).
