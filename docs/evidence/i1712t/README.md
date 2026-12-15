# Item 1712: The Twin Fangs raid damage per 10 s window against the reference, and the Coiling Ichor movement

Slice `i1712t`. Rosters: vNkXcCVTYx2p8BZD#1 twice and YrXcwT3CxzbGtPQg#6 (`worldstate 31740 5`), three raids at once per wave,
each wave a fresh roster composed with `stage-library compose` (`before-wave.stage`, `after-wave.stage`, `after2-wave.stage`,
`after3-wave.stage`, `after4-wave.stage`, `final-wave.stage`); each wave logged out with its `park-*.stage` before the next
restart. Flasks: the composed files name the base bot in their `.bots give` lines; the before wave's second vNkX copy got
none (its six flasks went to the first copy), and every later wave mirrors that (`after-flasks.stage`, and the second vNkX
copy of each later wave keeps the base names).

Builds: before = bots 5b4190a378; after1 = bb2e1d05a9; after2 = ef80715e53; after3 and final = 0754bd0c7e (the branch's
code); after4 = 1e2d3d0dad (reverted in a81ee1c158).

## Method

- `ref-vNkX.json`, `ref-YrXc.json`: the Warcraft Logs DamageDone table per 10 s window of each reference
  (`wclwin.py`, through `tools/lib/wcl.py`, cached under `$RUNTIME_ROOT/cache/warcraftlogs`); totals 3420 k/s
  over 160.2 s and 2743 k/s over 200.0 s, the stored references' own.
- `windows.py`: our raid damage per 10 s window (`Combat.damage.done` of the pull's players), the damage dealers' active
  share, yards moved per dealer, hazard orders by source and the boss casts of the pull's instance.
- `carriers.py`, `loss.py`, `why.py`: per player in a window: Coiling Ichor bearer or not, yards moved, damage, the move
  callers and rotation refusals. `wclplayers.py`: the reference's per-player damage in the same windows
  (`ref-vNkX-players-ichor.txt`).

## Per-window table (mean raid k/s of three pulls; ratio to vNkX#1)

`windows-summary.txt` (all sides); the boss abilities active in each window are in `*-windows.txt`.

| window | vNkX#1 | before | final (0754bd0c7e) | mechanic |
|---|---|---|---|---|
| 0-10 | 2039 | 4235 (2.08) | 4103 (2.01) | pull, Time Warp |
| 10-20 | 5357 | 4872 (0.91) | 5057 (0.94) | Caustic Deluge |
| 20-30 | 4450 | 3813 (0.86) | 3696 (0.83) | Stone Breaker |
| 30-40 | 3418 | 3147 (0.92) | 3191 (0.93) | Stone Breaker |
| 40-50 | 4110 | 2664 (0.65) | 2575 (0.63) | Venomous Emergence, Corrosive Spit lines (every dealer dodges), ranged to the spawns |
| 50-60 | 3392 | 1486 (0.44) | 1515 (0.45) | Coiling Ichor (54 s), Corrosive Spit, spawns die, Stir the Depths 58.5 s |
| 60-70 | 3050 | 2248 (0.74) | 2368 (0.78) | Coiling Ichor ends, Congealed Gore pools |
| 70-80 | 3880 | 2543 (0.66) | 2580 (0.66) | Ravenous Feast |
| 120-130 | 3020 | 2506 (0.83) | 2788 (0.92) | Venomous Emergence, Corrosive Spit |
| 130-140 | 3385 | 2236 (0.66) | 2794 (0.83) | Coiling Ichor (130 s) |
| 140-150 | 3155 | 1771 (0.56) | 2421 (0.77) | Coiling Ichor ends, Congealed Gore pools |
| 160-170 | 2191 | 1874 (0.86) | 2290 (1.05) | Submerge (162.5 s) |
| 170-190 | - | 971-1175 | 1082-1242 | Vile Flood intermission (retail kills end before it) |

First 170 s (the reference's length): before 459 M, after1-after4 476-484 M. The Coiling Ichor and Congealed Gore windows
(60-70 and 130-150 s) gain 0.04-0.21 of the reference; the 50-60 s window, the worst, stays at 0.41-0.48.

## Cause (before)

Coiling Ichor (1290814) puts an areatrigger (42488, an 8 yd sphere) attached to each of seven players for 12 s; it deals
1290878 every second to the players inside (`at_venomous_abyss_ground`) and leaves a Congealed Gore pool where the bearer
stands at expiry. `BotHazard::ApplyToBot` reported the trigger to its own bearer as a ground hazard it stands inside
(`hazard_yd` 0.0): the bearer's escape could never leave a shape that moves with it, so it ran for the whole 12 s, and every
member within 8 yd of a running bearer fled in turn. `before-enc1-ichor-movers.txt`: the seven bearers moved 72-108 yd in
53-67 s, the other dealers 20-92 yd; the dealers' raid damage fell to 0.41-0.49 of vNkX#1 in 50-60 s and 0.47-0.63 in
140-150 s. The retail bearers keep their damage (`ref-vNkX-players-ichor.txt`: Paladin-Retribution#5 301 -> 475 k/s,
Mage-Frost#18 240 -> 214 k/s, Warrior-Arms#7 295 -> 482 k/s) and the raid's damage does not dip.

## Changes

1. `BotHazardMgr.cpp` `ApplyToBot`: an area trigger attached to a unit (`AreaTriggerFieldFlags::Attached`) is no hazard
   for its bearer; when the bearer carries the aura as a `bot_hazard_spell_area` aura row, the others keep it as a shape
   only. `sql/updates/characters/master/2026_12_15_04_characters_bot_hazard_spell_area_coiling_ichor.sql`: the row
   (1290814, aura, 1290878, area_yd 8), so the bearer takes it out of the raid (the controller's spread order).
2. `BotPositionPlanner.cpp` `ChooseSpreadSpot`, `BotPositionOrders.cpp`: the snapshot records each dealer's victim and
   reach; a ring round the victim is added and, among the clear spots, one from which the bearer still reaches its victim
   (a ranged dealer the boss as well) ranks first.
3. `BotAI.cpp` `RefreshCarriedTarget`: a bearer standing at its carried spot takes the assist's pick when its target died
   or the controller ordered another (the hazard layer owns the tick before the assist: Kiazothoe stood 9 s with a dead
   Spawn as target).
4. Tried and reverted: a ranged dealer on a priority add counted the engaged bosses as soft needs of its stand
   (1e2d3d0dad): after4 against after3 inside the spread (40-50 s 0.64 / 0.62, median kill 216.3 / 211.0 s).

Coiling Ichor bearers' damage in 54-66 s against their own 30-40 s rate (`ichor-loss.txt`): before 0.20-0.55, final
0.35-0.60; the other dealers before 0.47-0.66, final 0.55-0.68. Damage taken from Coiling Ichor 1290878 unchanged
(`ichor-damage-taken.txt`: before 263-392 hits / 4.6-7.0 M, final 266-402 / 4.6-6.6 M; retail 332 / 8.3 M).

## Pulls (vNkX#1 3418 k/s)

| side | enc | roster | kill s | raid k/s | vs vNkX | deaths (ability) |
|---|---|---|---|---|---|---|
| before | 1 | vNkX | 229.2 | 2394 | 0.70 | 0 |
| before | 2 | vNkX a (no flask x6) | 219.4 | 2501 | 0.73 | 1 (Eternal Venom overload) |
| before | 3 | YrXc | 210.4 | 2607 | 0.76 | 1 (Vile Flood) |
| after1 | 6 | vNkX b | 221.8 | 2474 | 0.72 | 1 (Eternal Venom overload) |
| after1 | 4 | vNkX c (no flask x6) | 219.9 | 2494 | 0.73 | 1 (Eternal Venom overload) |
| after1 | 5 | YrXc a | 204.6 | 2681 | 0.78 | 0 |
| after2 | 9 | vNkX d | 212.2 | 2586 | 0.76 | 2 (Eternal Venom overload, Stone Breaker) |
| after2 | 7 | vNkX e (no flask x6) | 213.4 | 2571 | 0.75 | 0 |
| after2 | 8 | YrXc b | 200.5 | 2736 | 0.80 | 0 |
| after3 | 12 | vNkX f | 211.0 | 2601 | 0.76 | 0 |
| after3 | 13 | vNkX g (no flask x6) | 207.8 | 2642 | 0.77 | 0 |
| after3 | 14 | YrXc c | 214.5 | 2560 | 0.75 | 2 (Vile Flood, Eternal Venom overload) |
| after4 | 18 | vNkX h | 216.4 | 2535 | 0.74 | 0 |
| after4 | 17 | vNkX i (no flask x6) | 216.3 | 2536 | 0.74 | 0 |
| after4 | 19 | YrXc d | 206.9 | 2652 | 0.78 | 0 |
| final | 25 | vNkX j | 215.2 | 2549 | 0.75 | 3 (Eternal Venom overload, 183-199 s, the Vile Flood intermission) |
| final | 24 | vNkX k (no flask x6) | 217.9 | 2518 | 0.74 | 1 (Caustic Deluge) |
| final | 26 | YrXc e | 209.9 | 2613 | 0.76 | 0 |

Before: median 219.4 s / 2501 k/s (0.73), worst 229.2 s. The branch's code (after3 + final, six pulls): median 212.8 s /
2580 k/s (0.75), worst 217.9 s. No death is from Coiling Ichor, Congealed Gore or Corrosive Spit.

## Nek'zali (no regression)

| build | enc | roster | kill s | raid k/s | deaths |
|---|---|---|---|---|---|
| base 5b4190a378 src | 22 | YrXc#1 c | 138.0 | 2224 | 0 |
| base 5b4190a378 src | 23 | vNkX#3 c | 173.0 | 1866 | 0 |
| ef80715e53 | 11 | YrXc#1 | 150.5 | 2066 | 0 |
| ef80715e53 | 10 | vNkX#3 | 164.9 | 1920 | 0 |
| 0754bd0c7e | 15 | YrXc#1 a | 142.8 | 2163 | 0 |
| 0754bd0c7e | 16 | vNkX#3 a | 162.7 | 1981 | 0 |
| 1e2d3d0dad | 21 | YrXc#1 b | 142.7 | 2166 | 0 |
| 1e2d3d0dad | 20 | vNkX#3 b | 161.5 | 1919 | 0 |

The base pulls ran the base source on the branch's database (the Coiling Ichor row is a Twin Fangs aura only).

## Left

The 50-60 s window (0.45): Corrosive Spit lines from the Spawns of Vexhul at the healers cross the melee stack (every dealer
on the line dodges, `front_arc:Spawn of Vexhul` 40-65 orders a pull in 40-50 s), the ranged walk 20-60 yd from the spawns'
band back to the twins when the spawns die (`after3-enc14-why.txt`: Vuvlaexc at (636, 33), 59-61 yd from Vexhul), and the
bearers still lose 0.4-0.65 of their rate. The 170-190 s Vile Flood intermission runs at 1.0-1.2 M/s and is reached because
the kill is slow.
