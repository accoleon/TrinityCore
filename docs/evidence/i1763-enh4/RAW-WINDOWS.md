# Raw windows (archived outside the tree)

| path | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-12/docs/evidence/i1763-enh4/bots-events-kills.sqlite | 121f61a9a0bbc73dd17ede4b1c8dfa7c | slice i1763enh4 event log (sqlite `.backup`): the solo windows of Brebroularx guid 91 at Rak'tul 248605 (`enh-solo-target.stage` from i1763-enh3) and five raid finder Nek'zali encounters of `docs/reference/wcl/3470-raid-finder-nekzali.stage` |

Windows in that log:

| window (t ms) | build | file in this set |
|---|---|---|
| solo 1797144100376-1797144160376 | 900790eb58 (bots head, before) | `solo-before.txt` |
| solo 1797145469337-1797145529337 | e498c44149 (totemic fixes + Splitstream target) | `solo-after.txt` |
| solo 1797146214616-1797146274616 | 1647ff1052 (+ no Overflowing Maelstrom 384669) | `solo-after-overflow.txt` |
| encounter 1, 1797145696903-1797145900629, suffix a (Brebroularxa guid 105) | e498c44149 | `kill-1-spell-mix.txt`, `encounter-1-ref.txt/.json` |
| encounter 2, 1797145786969-1797145999993, suffix b (Brebroularxb guid 130) | e498c44149 | `kill-2-spell-mix.txt`, `encounter-2-ref.txt/.json` |
| encounter 4, 1797146511230-1797146727372, suffix d (Brebroularxd guid 180) | 1647ff1052 | `kill-4-spell-mix.txt`, `encounter-4-ref.txt/.json` |
| encounter 5, 1797146517055-1797146732857, suffix c (Brebroularxc guid 155) | 1647ff1052 | `kill-5-spell-mix.txt`, `encounter-5-ref.txt/.json` |
| encounter 3, 1797146462494-1797146754140, raid b again (21 players) | 1647ff1052 | `kill-3-spell-mix.txt`, `encounter-3-ref.txt/.json` - not a clean run: the worldserver restarted while raid b stood in its instance after its kill, and the restored instance pulled Nek'zali again |

`solo-*.txt` are `measure.py <sqlite> Brebroularx <engage t> 60000`; `kill-N-spell-mix.txt` is
`killmix.py <sqlite> N <bot>` (per-spell damage, M per minute and hits per minute against the retail Enhancement
player of YrXcwT3CxzbGtPQg#1, its totems included; Searing Volley 458147 added from `wcl-ref events 3470
--difficulty raid-finder --ability 458147 --type damage --json`: 57 hits, 1125975); `encounter-N-ref.txt` / `.json` are
`tools/telemetry/telemetry i1763enh4 encounter N --ref [--json]`; `enh-fix.check` is the scripts', proc row's and
migration's read-back (`observe i1763enh4 check`).
