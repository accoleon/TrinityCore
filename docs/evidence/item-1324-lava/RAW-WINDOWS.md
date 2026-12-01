# Item 1324 raw windows

Archived outside the tree under `stacks/evidence-archive-2026-12-01/docs/evidence/item-1324-lava/`:

| file | md5 | what |
|---|---|---|
| diag-liquid-recast.log | c892d7939b29137c746178adc9caaa42 | Bots.log lines of the temporary `DIAG liquid` probe in `Unit::UpdateLiquidStatusOnPositionChange` (reverted): every liquid aura change of a bot, with z, liquid level and ZLiquidStatus |
| bots-events.sqlite | 68d470b774d58fa579fe1527411d2796 | the slice's event log at the end of the runs (Hazard.liquid.*, Combat.damage.taken spell 372339, Combat.death.*) |

Curated readings in this set: `organic-runs.txt` (per-bot Lava ticks, deaths, step-outs per run),
`staged-step-out.txt` (the GM-staged pool test, events 18990-19120), `tag-lines.txt` (the tile hook's lines on
map 2444), `acceptance.check` + `acceptance-result.txt`, `events.sql` (the per-bot query).

Tick-rate check at 28b81e0f64 (the !IsUnderWater snap gate), same archive directory:

| file | md5 | what |
|---|---|---|
| diag-liquid-recast-rerun.log | f08a2e429fb708fa2209f2619a316b8d | Bots.log: Keelor's step-out and the temporary `DIAG liquid` probe (re-applied uncommitted, with depth_level, then reverted) |
| tick-check-events.txt | c6b3780af217b1bc31e647a38672c286 | Keelor's events 27960-27978 (first staging, no probe) and 28572-28589 (probe run) |

Tick-rate check at f0d2bce045 and the flight passes at dbdf9c6c7e / 0ac8c36822, same archive directory:

| file | md5 | what |
|---|---|---|
| diag-liquid-f0d2bce045.log | 5fe58e84bd0a1e3390abf397de5d708a | Bots.log: Keelor's two staged lava entries with the `DIAG liquid` probe (uncommitted, reverted) |
| tick-check-f0d2bce045-events.txt | 753d4db9b0481ca1dbe741058656d509 | Keelor's events 30141-30231 (ticks, z jumps, step-out) |
| bots-events-flight.sqlite | 86d7a876ccda57c9c44cdd97d7c9a31c | the slice's event log after the flight passes (events 31796-41700) |
| flight-passes-timeline.txt | baefc8be19131e053aba018c549028be | the three bots' step, flight, walk_blocked, hazard, Lava 372339 and death rows from event 31796 |
