# Raw windows of the i1775 set

Archived under `stacks/evidence-archive-2026-12-12/docs/evidence/i1775/` (not in the tree). Each side is five raid
finder groups of `docs/evidence/i1748i/before.stage` (suffixes ia..ie) and `after.stage` (ja..je). Slice bots.conf:
Bot.Raid.Enabled=1, Bot.Raid.PartiesPerWing=5, Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1,
Bot.Debug.SpellHits=1. The before side is the base binary c7d119b6a0, the after side c24b9a657a83. One
bots-events.sqlite holds both sides: encounters 1-5 are before, 6-10 after.

| file | md5 |
|---|---|
| before/bots-events.sqlite | 378fa236397222cdbed29f3d701efa42 |
| before/Server.log | 537d78e4d89b5a5b5329093b82882f8b |
| after/bots-events.sqlite | cce7a27f9f53ecb537e6a1ca0d131ddb |
| after/Server.log | 78b26a12b9d78372b71e32a6e35d21d6 |

`scripts/echo_melee.py <bots-events.sqlite> --encounters 1,2,3,4,5 --label before` writes `before.txt`; `--encounters 6,7,8,9,10` writes `after.txt`.
