# The Twin Fangs (DungeonEncounter 3421): retail twin positions and reach, melee stay on the twins

Slice `i1712`, raid finder wing 3316 (Nek'zali the Soulcoiler then The Twin Fangs), `Bot.Raid.PartiesPerWing = 3`;
rosters `wing1-t?.stage` are `i1385/run59-gear/wing1-sj.stage` under fresh suffixes, `release-t?.stage` release them.

## Retail (Warcraft Logs v2, raid finder)

- `wcl/twinfangs.py` -> `wcl/twinfangs.out`: 228 kills, median 146.7 s; the 10 kills nearest the median, their enemy
  casts (the script's timers match: Caustic Deluge 11.0 s, Stone Breaker 29.0/32.5/36.0 s, Venomous Emergence 44.2 s,
  Coiling Ichor 53.0 s, Stir the Depths 58.8 s, Ravenous Feast 75.5 s, second set +76 s) and the raid's damage taken
  per ability. No median kill reaches the submerge at 162.5 s, so Vile Flood and Sanguine Storm never happen there.
- `wcl/twins_health.py`: each twin 267,146,320 health, separate pools (ours matches).
- `wcl/twins_position.py`: Vexhul stands at (691.6, -16.2) and Ithraz at (691.3, 15.9) for the whole fight (WCL x is
  world Y, y is world X; checked with Nek'zali's spawn); the three Spawn of Vexhul at (636.4, 0.3), (633.8, -6.5),
  (633.0, 7.2), never moving. Our spawn rows held the twins at (712.96, -8.56) and (710.36, 7.28), 20 yd further into
  the venom, and the script raised the spawns 8 yd round Vexhul.
- `wcl/twins_melee_reach.py`: the players' melee swings land on the twins from 13 to 31 yd (10th to 90th percentile);
  the twins' display (140993, 141309) had no `creature_model_info`, so their combat reach was 2.4 yd and every melee
  bot's spot lay over the pool (`melee_gate` `stand`, `ledge_drop`). Melee swings on the spawns are 0-22 per kill
  against about 2000 on the twins: the ranged kill the spawns.

## Changes

1. `2026_12_10_03_world_venomous_abyss_twin_fangs_positions.sql`: the twins' spawn points, `creature_model_info`
   CombatReach 17.5 (x1.6 display scale = 28 yd, melee range 30.8 yd).
2. `boss_twin_fangs`, `npc_twin_fangs_spawn_of_vexhul`: `SetCombatMovement(false)`; the spawns rise at the three
   retail points.
3. `BotAI::ResolvePartyAssistTarget`: a melee damage dealer skips a still priority add standing over no floor (a
   Spawn of Vexhul in the venom) and stays on the boss.

## Pulls (fresh rosters, organic raid finder runs)

| pull | code | roster | encounter | kill | deaths |
|---|---|---|---|---|---|
| baseline | `bots` | ta | 2 | 358.4 s | 1 (Vile Flood) |
| 1 | + positions and reach | tb | 5 | 314.1 s | 0 |
| 2 | + positions and reach | tc/td/te | 9 | 358.3 s (trash pulled in: 2 Venomfang Juggernauts, 2 Seers, 6 Hatchlings) | 0 |
| 3 | + positions and reach | tc/td/te | 10 | 331.3 s | 0 |
| 4 | + positions and reach | tc/td/te | 11 | 331.4 s | 0 |
| 5 | + melee add rule | tf/tg/th | 15 | 330.4 s | 3 (2 Vile Flood, 1 Caustic Deluge) |
| 6 | + melee add rule | tf/tg/th | 16 | 306.5 s | 0 |
| 7 | + melee add rule | tf/tg/th | 17 | 295.8 s | 0 |

Acceptance (pulls 5-7, the final code): median 306.5 s against the target 259 s, no wipes: fail
(`acceptance.check` -> `acceptance.out`). Reports: `baseline-3421.txt/json`, `pull-3421-*.txt/json`
(`telemetry i1712 encounter N --wcl`); damage taken against retail: `taken-3421-*.txt` (`wcl/taken_vs_retail.py`).

## What stands between the kill time and the target

The raid's damage is 0.52-0.56 of the summed Warcraft Logs spec medians of the roster (1.70-1.84 M against 3.29 M); the
target needs about 0.65. The melee specs of item 1716 stay the lowest (Unholy 0.21-0.39, Survival 0.18-0.27,
Beast Mastery 0.34, Arms 0.27-0.56, Windwalker 0.37-0.57). Past 162.5 s the submerge brings Vile Flood (the deaths).

## Missing retail damage (not added; the fight is easier than retail)

- Toxic Fumes (1294975, a 2 s periodic trigger of 1294976 at every player, 300 yd): 358 k/s raid damage in retail
  from the pull, absent here.
- The twins' melee: 0.8 k/s here against 58.7 k/s retail (`BaseAttackTime` 0, hits of 5-7 k).
