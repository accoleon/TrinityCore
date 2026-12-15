# Item 1712: The Twin Fangs 40-60 s window (Venomous Emergence, Corrosive Spit, Coiling Ichor)

Slice `i1712w`, on the bots tip a19690c4f9 (slice i1712t landed). Rosters per wave: vNkXcCVTYx2p8BZD#1 twice and
YrXcwT3CxzbGtPQg#6 (`worldstate 31740 5`), raid finder, auto strategy, three raids at once, each wave a fresh roster
(`composed.stage` from `stage-library compose`; `wave.py` suffixes every name and points every copy's `.bots give` lines
at the copy, so every copy gets its flasks); each wave logged out with its `park-*.stage` before the next restart
(except the first wave: the restart for the second build ran with it online).

Builds: before = base source a19690c4f9 (built in the worktree); after1 = f4924fa216; after2 = 3fa8beb19f;
after3 = 95102b17d8; after4, after5 = 786c9c871c; after6 = ecabb28476 (the branch).

## Per-window table (mean raid k/s of three pulls; ratio to vNkX#1) - `windows-summary.txt`

| window | vNkX#1 | before | after3 | after6 (branch) |
|---|---|---|---|---|
| 30-40 | 3418 | 3424 (1.00) | 3351 (0.98) | 3171 (0.93) |
| 40-50 | 4110 | 2879 (0.70) | 2702 (0.66) | 2665 (0.65) |
| 50-60 | 3392 | 1543 (0.45) | 1901 (0.56) | 1666 (0.49) |
| 60-70 | 3050 | 2862 (0.94) | 2773 (0.91) | 2546 (0.83) |
| 0-60 total | 228 M | 213 M (0.94) | 213 M (0.93) | 209 M (0.92) |
| 40-60 total | 75 M | 44 M (0.59) | 46 M (0.61) | 43 M (0.58) |
| 0-160 total | 547 M | 485 M (0.89) | 495 M (0.90) | 483 M (0.88) |

No side moves the 40-60 s window beyond the spread between waves of one build (after4 and after5 run the same build:
0.62 / 0.56).

## Causes found (retail against ours)

1. **Corrosive Spit missed its target** (boss script). `at_venomous_abyss_ground::OnCreate` moved the spell's areatrigger
   42733 to the Spawn of Vexhul with `RelocateStationaryPosition`, but a stationary areatrigger's rotation is its
   `Facing` field, set at creation from the spell's destination (the caster, its facing when the cast began): the line
   ran along the spawn's own facing (east, through the raid's middle), not at the target. `spithits.py`: after2 hit
   its target on 5 of 26 casts (the count includes casts whose spawn died first); vNkX#1 hits the target on 6 of 6 (`wcl-ref events 3421 --ability 1291478,1293295`).
   Fix: the spell's areatrigger ends before its first target search and a second one is laid from the caster toward
   the unit the spell was cast at (`boss_the_venomous_abyss.cpp` `at_venomous_abyss_ground::OnCreate`). After: every
   spit that lands hits its target.
2. **The spit's target fled its own line** (bots). `BotHazardMgr.cpp` scan of cast_line rows: the line runs toward the
   target, so a target that runs drags the line over the others (the whole melee pack moved 13-20 yd south at 47-50 s,
   `after3-enc14-why.txt` of i1712t). Fix: the target of a line aimed at a unit is exempt (`SharedCone::Exempt`), as
   Icy Veins tells the targeted player to plant.
3. **A landed line was a 60 yd circle** (bots). The areatrigger's hazard was its bounding circle (`GetMaxSearchRadius`):
   the struck units ran (`least_bad`, radius 60) and the walks back crossed the line, entering it again (after4/after5:
   21-32 spit hits a pull against the reference's 13). Fix: a landed cast_line areatrigger is the same line for its life,
   the units inside stay (`SharedCone::Landed`). after6: 5-9 hits.
4. **Ranged held off the Spawns by the threat ceiling** (bots). `AssistHoldsForThreat`: 14 dealers of pull 5 stopped at
   80% of the tank's threat on a Spawn of Vexhul. Fix: no hold on an add that holds its ground (combat movement off,
   not a boss) out of the bot's melee reach. after3: no hold on a Spawn.
5. **The ranged band round adds** (bots). `UpdateStandSpot`: a boss encounter's ranged band (no nearer than 0.8 of
   reach, 32 yd) applied to the Spawns too: casts cancelled (`cancel_cast:boss_band`) and a walk out to 32 yd. Retail
   ranged stand at x 649-662, 16-28 yd from the spawns (`wclpos.py`). Fix: `KeepsCombatBand` - the band is kept round the
   encounter's bosses only, and the hazard escape's preferred distance likewise.
6. **Spit timing** (boss script): the three spawns start their first spit 1.2/2.3/3.2 s after rising as in vNkX#1
   (45.2/46.3/47.2 s); ours were all at 47.0 s.

Spawn place (636, 0) and lifetime match retail (`wclpos.py`: (633.5,-6.3), (635.9,0.6), (633.0,7.0); retail median 9.9 s,
ours 8.3 s, `enc4-ref.txt`).

## What the window gap is

`specwin.py` over the twelve vNkX-roster pulls, 40-60 s (ours / vNkX#1 k/s): Arcane Mage 199 / 749, Retribution 447 /
803, Beast Mastery 133 / 341, Frost 83 / 238, Feral 94 / 212. The reference players hold their cooldowns to this window:
Arcane Surge at 35.1 / 36.2 s and Touch of the Magi at 36.8 / 38.2 s, a Retribution's Avenging Wrath at 43.2 s
(`wcl-ref events --ability 365350,321507,31884`); ours cast them at the pull (Arcane Surge 3.1 s; the 0-10 s window
is 2.05 of the reference in every side). The first 60 s sum to 0.92-0.94 of the reference on every side; the
40-60 s shortfall is chiefly where the cooldowns fall, not movement. Coiling Ichor bearers lose no more than the
others: after4 54-66 s against 30-40 s, bearers 0.48-0.89, others 0.62-0.66 (`loss.py` of i1712t).

## Pulls - `pulls.txt` (kill, raid k/s and ratio to vNkX#1, Corrosive Spit hits against 13)

| side | kills (s) | raid ratio | spit hits | deaths |
|---|---|---|---|---|
| before | 202.3, 196.3, 203.4 | 0.79-0.82 | 15, 5, 2 | 0, 0, 2 (Toxic Fumes 186 s, Eternal Venom overload 201 s) |
| after1 | 204.0, 199.7, 196.6 | 0.79-0.82 | 17, 13, 3 | 1, 1, 0 (overload 183 s, Stone Breaker 108 s) |
| after2 | 190.3, 203.8, 198.8 | 0.79-0.84 | 2, 10, 12 | 0, 0, 1 (overload 90 s) |
| after3 | 199.3, 188.9, 194.7 | 0.81-0.85 | 6, 1, 13 | 1, 0, 0 (overload 184 s) |
| after4 | 196.2, 203.6, 202.1 | 0.79-0.82 | 27, 32, 8 | 2, 2, 2 (overload 183-185 s, 91-93 s) |
| after5 | 204.5, 199.0, 177.7 | 0.78-0.90 | 24, 21, 6 | 0, 1, 0 (overload 183 s) |
| after6 | 195.7, 200.8, 201.4 | 0.80-0.82 | 5, 9, 7 | 0, 1, 0 (tank: overload at 121 s, then melee) |

Before: median 202.3 s, worst 203.4 s. After6 (branch): median 200.8 s, worst 201.4 s. No death from Corrosive Spit.

## Nek'zali (after builds)

| build | enc | roster | kill s | raid k/s | deaths |
|---|---|---|---|---|---|
| 3fa8beb19f | 7 | YrXc#1 | 154.0 | 2308 | 0 |
| 3fa8beb19f | 8 | vNkX#3 | 145.4 | 2125 | 0 |
| 95102b17d8 | 12 | vNkX#3 | 145.4 | 2125 | 0 |
| 95102b17d8 | 13 | YrXc#1 | 152.5 | 2028 | 0 |

The Corrosive Spit areatrigger and the landed-line hazard touch only cast_line rows (Corrosive Spit, Vile Flood's wedge
is excluded).

## Files

`windows-summary.txt`, `pulls.txt`, `enc*-ref.txt` (`telemetry encounter N --ref`), scripts `sides.py`, `targets.py`,
`perplayer.py`, `ourpos.py`, `specwin.py`, `spithits.py`, `refsum.py`, `wcltargets.py`, `wclpos.py`, `wave.py`;
stage files `composed.stage`, `nekzali-composed.stage`, `*-wave.stage`, `park-*.stage`. Raw windows: `RAW-WINDOWS.md`.
