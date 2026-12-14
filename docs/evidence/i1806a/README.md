# item 1806 server half: the learned output model in the walking-add strategy (raid finder Nek'zali 3470)

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (reference YrXcwT3CxzbGtPQg#1's roster), five concurrent raid
copies per wave (`--suffix`), the previous wave's bots parked first (`park-*.stage`).

| set | build | encounters | what |
|---|---|---|---|
| `before/` | 12a596e2e9 (bots tip) | 1-5 | before side: hard-coded per-spec prior |
| `after-v1/` | 6be950a462 | 6-10 | model prior (Nek'zali-only rate against Nek'zali + Echo work: kill_eta 45-73% long) |
| `after-v2/` | 36f05c362d | 11-15 | model prior scaled to the encounter's units, spec slope outside a build row's range |
| `lowgear-forced-boss/` | 36f05c362d | 16 | same wave: `3470-raid-finder-nekzali-lowgear.stage` (gear `provision <role> raid`, ilvl 292) with `.bots controller strategy boss 18` |
| `after-2/` | 36f05c362d | 17-21 | second after wave |
| `before-2/` | 12a596e2e9 (worktree checked out at the tip for this wave, then back) | 22-27 | second before wave (suffixes v-z: 23-27); 22 is the unsuffixed first raid, back online at that boot, its second organic run in a fresh instance |

Files:
- `analyze.py` -> `*/analysis.txt`: per pull kill time, deaths, Nek'zali damage a second (what `bot_dps_model` fits)
  against the summed `Group.controller.bot_projection` rows, every player damage a second, damage taken and healing a second;
  then the pull's first `Group.controller.strategy` row (raid_dps, kill_eta against the kill, taken_ps against the
  measured, heal_ps, stacks, margin, choice) and every strategy change. The bots tip's pulls carry `target_strategy` rows.
- `choice_follows.py` -> `choice-follows.txt`: every strategy row recomputed from its own fields.
- `per_bot.py` -> `after-v2/per-spec.txt`: per spec, the projection against the bots' own Nek'zali damage
  (`Encounter.pull.target_damage`).
- `kill-times.txt`: pooled kill times, before (1-5, 23-27) against after (11-15, 17-21), with a Mann-Whitney test.
- `rites-vs-taken.txt`: Soulcoil Rite count and damage per pull (the taken-per-second spread is the rite count: 6 or 12).
- `model.check` -> `model-check.txt`: the model's rows, its migration row, the load line, no crash (`observe check --since-boot`).
- `unit-tests.txt`: `[bottarget]` and the whole suite on 36f05c362d.
- `3470-raid-finder-nekzali-lowgear.stage`: the roster with `gear provision <role> raid` for every exact set.
- `park-*.stage`: `.bots logout` of the previous wave's raids.
- `*/encounter-N-ref.{txt,json}`: `telemetry i1806a encounter N --ref`.
- Raw windows: `RAW-WINDOWS.md`.
