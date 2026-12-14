Major cooldowns wait for the boss fight inside an instance: slice i1716cd2 (branch slice/i1716cd2, base bots 812d960be8).

Staging: docs/evidence/i1716/remeasure6/cx.stage (Qd8PDF6ZC7MtLWXG#22 roster) and p.stage (YrXcwT3CxzbGtPQg#1 roster), bots.conf
Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1. Before: base build, cx + p (encounters 1, 2, previous worldserver run).
After: build with characters 2026_12_14_20, cx-g + p-g (encounters 7, 8), then cx-h + p-h (second copies). Each raid enters the
raid finder wing and pulls trash before Nek'zali. Encounters 3-6 and 10+ are the earlier rosters re-queued after the restart
(Twin Fangs, or Nek'zali with 22-23 players): not counted.

Files
- db2-cooldowns-per-rotation.txt (cds.py): every cast in each spec's rotation with a DB2 cooldown, category cooldown or charge recovery of 45 s or more.
- refcds.py: the same for the reference players' cast_counts (both references).
- ref-first-casts.txt (refsum.py over `wcl-ref events 3470 --difficulty raid-finder --ref <code#fight> --type cast --limit 0 --json`): every cast time of each candidate cooldown per reference player.
- before-/after-<roster>-cooldowns.json (firstcast.py SQLITE ENCOUNTER spells.json): per bot and cooldown, the Combat.rotation cast_verified/cast_unverified events inside the instance before the pull (trash, seconds relative to the pull) and the first cast after the pull.
- cooldown-table.txt (compare.py): spec, cooldown, gate, reference first cast, before and after (trash casts / first boss cast s).
- before-/after-<roster>-ref.txt: `telemetry i1716cd2 encounter <id> --ref <code#fight>`.
- dps-table.txt: DPS per spec (median k/s) before and after against the reference.
- kills.check: the after kills and the migration rows (observe check).
- cooldown-table-h.txt: the same table with the h copies as "after" (after2-<roster>-cooldowns.json, after2-<roster>-ref.txt; cx-h = encounter 11, p-h = encounter 9).

Retribution in the p roster (0.83 before, 0.72 / 0.64 after): Avenging Wrath's first boss cast is unchanged (0.7 s before, 0.5-0.6 s after;
the bots and the reference recast it about every 61 s, so the gate only drops its trash casts). The loss follows active time
(before 75-84 %, after g 76-83 %, after h 64-71 %; after-p-ref.txt / after2-p-ref.txt Damage done) in a longer intermission (h: 0:41-1:48),
and in copy g the ungated Execution Sentence (60 s) spent on the last trash pull (first boss cast 47-51 s; 3.10 M -> 0.72 M).
Frost Death Knight in cx (1.03 before, 0.74 / 0.86 after): active 71.6 % before, 63.7 % after g; Melee 1.65 M -> 1.30 M.
Frostwyrm's Fury needs Pillar of Frost's aura and Pillar (45 s) stays ungated, so Frostwyrm's Fury waits for the next Pillar (first boss cast 21-34 s).
