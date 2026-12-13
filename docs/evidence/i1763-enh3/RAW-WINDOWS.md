# Raw windows (archived outside the tree)

| path | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-12/docs/evidence/i1763-enh3/bots-events-kill.sqlite | 174b4448b683fc3750a1b336e871ad16 | slice i1763enh3 event log (sqlite `.backup`) at e48ff756b6 (Crash Lightning, Primordial Storm, Fire Nova, Surging Bolt fixes; Windfury main hand only): solo window of Brebroularx guid 91 at Rak'tul 248605 from `enh-solo-target.stage` (t 1797141017480-1797141077480), and encounter 1 = raid finder Nek'zali kill (t 1797141510800-1797141738948) of `docs/reference/wcl/3470-raid-finder-nekzali.stage` with suffix k (Brebroularxk guid 105) |
| stacks/evidence-archive-2026-12-12/docs/evidence/i1763-enh3/bots-events-kill2.sqlite | 4ae1266d3e9e4b490b142fe3491f53dc | the same log at 998b533ff4 (Windfury once per damaging main-hand strike no aura triggered): encounter 2 = raid finder Nek'zali kill (t 1797142257993-1797142467455), suffix m (Brebroularxm guid 130) |

`solo-after.txt` is `measure.py` over the solo window; `kill-1-spell-mix.txt` / `kill-2-spell-mix.txt` are
`killmix.py <sqlite> <encounter> <bot>` (per-spell damage, M per minute and hits per minute against the retail
Enhancement player of YrXcwT3CxzbGtPQg#1, summed from `wcl-ref events 3470 --difficulty raid-finder --json`, the
totems' rows included); `encounter-N-ref.txt` / `.json` are `tools/telemetry/telemetry i1763enh3 encounter N --ref [--json]`;
`enh-fix.check` is the migrations', scripts', proc row's and rotation row's read-back (`observe i1763enh3 check`).
