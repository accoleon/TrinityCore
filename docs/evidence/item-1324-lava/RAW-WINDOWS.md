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
