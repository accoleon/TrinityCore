# Raw windows of the i1748i set

Archived under `stacks/evidence-archive-2026-12-12/docs/evidence/i1748i/` (not in the tree). Each side is five raid
finder groups of `docs/evidence/i1748a/nekzali.stage` staged at once (`scripts/multi_suffix.py`, one stage file per
side: `before.stage` suffixes ia..ie, `after.stage` ja..je, `after2.stage` ka..ke), each pulling Nek'zali on its own
instance via `defaults goal raiding`. Slice bots.conf: Bot.Raid.Enabled=1, Bot.Raid.PartiesPerWing=5,
Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1, Bot.Debug.SpellHits=1, AutoLogin Min/Max 2/2. Between
sides the previous side's bots were logged out (`logout-before.stage`, `logout-after1.stage`) before the restart.

| side | binary | file | md5 |
|---|---|---|---|
| before | 8cd21631c089 (bots tip) | before/Server.log | b77a80d6662c4ca772e5c2c5982a6bae |
| before | 8cd21631c089 | before/bots-events.sqlite (`VACUUM INTO`) | e08972ed6a225f7e52209c64780303a9 |
| after1 | 46d1776163b4 (planner, board, executor, rows) | after1/Server.log | d4ee03896986ea9a36d3232e0dba8909 |
| after1 | 46d1776163b4 | after1/bots-events.sqlite | f3bae3eeae9dc23f463bfb388f2e8ac7 |
| after2 | 538d6089fd0f (+ charge recovery ranking) | after2/Server.log | 88fd88a22e884a144138ccee78e911d9 |
| after2 | 538d6089fd0f | after2/bots-events.sqlite | cad1f719c4beed220ab5cf076e61be5c |

Pulls counted (encounter id -> instance): before 1->i3, 2->i2, 3->i1, 4->i5, 5->i4; after1 11->i8, 12->i6, 13->i9,
14->i7, 15->i10; after2 16->i12, 17->i15, 18->i14, 19->i11, 20->i13. Not counted: encounters 6-10 (The Twin Fangs, the
before groups' next boss, logged out mid-pull). The after1 and after2 databases hold the earlier sides' rows too (one
file per slice); the encounter ids select each side.

`scripts/externals.py <bots-events.sqlite> --encounters <ids> --label <side> --json <side>/externals.json` writes
`<side>/externals.{txt,json}`.
