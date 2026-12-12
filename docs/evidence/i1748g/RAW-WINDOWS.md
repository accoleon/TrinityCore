# Raw windows of the i1748g set

Archived under `stacks/evidence-archive-2026-12-11/docs/evidence/i1748g/` (not in the tree). Each side is five raid
finder groups of `docs/evidence/i1748a/nekzali.stage` staged at once (`scripts/multi_suffix.py`, one stage file per side:
`before.stage`, `before2.stage`, `after.stage` (after1), `after2.stage`, `after3.stage`), each pulling Nek'zali on its own
instance. Slice bots.conf: Bot.Raid.Enabled=1, Bot.Raid.PartiesPerWing=5, Bot.Stage.SkipFinderItemLevel=1,
Bot.Debug.CombatMetrics=1, Bot.Debug.SpellHits=1, AutoLogin Min/Max 2/2.

| side | binary | file | md5 |
|---|---|---|---|
| before | fe217d3e7ff7 (bots) | before/Server.log (the boot's two files, joined at the `reload config` rotation) | cf50142010df726b1d06ecc5b18b8a2c |
| before | fe217d3e7ff7 | before/bots-events.sqlite (`VACUUM INTO`) | 17acba74c617d4c8aa46738dc7b6d193 |
| before2 | 2c574ff71f (fe217d3e7ff7 + the Combat.encounter.raid_cooldown_cast row, branch i1748g-before-obs) | before2/Server.log | e6114a99e01e42f0f9ac2e63f685cd26 |
| before2 | 2c574ff71f | before2/bots-events.sqlite | 23c9820df106be4d70bf318e707ccbac |
| after1 | 3e87461732 (planner, board, executor) | after1/Server.log | c39bc151c8e74507b54282c181ddf7c3 |
| after1 | 3e87461732 | after1/bots-events.sqlite | 4479b5eb0f3a7259b0889a9f4028c58d |
| after2 | e656398266 (+ raid_cooldown_cast row, Barrier outcome, policy anchor) | after2/Server.log | 0921383ff4bc346a17bdde54de403e9d |
| after2 | e656398266 | after2/bots-events.sqlite | 1845867ced50910b48c99bf34798e8d3 |
| after3 | 744422171491 (+ last-cast stamps keyed by instance) | after3/Server.log | 5a298594d6b3ec36d00c68d409b376b9 |
| after3 | 744422171491 | after3/bots-events.sqlite | 49bd4927ccb8dccd24cabfdbbf269885 |

Pulls counted (encounter id -> instance; a party is the encounter_player rows of its encounter, the raid finder mixes
suffixes): before 1->i1, 2->i3, 3->i4, 4->i5, 5->i2; before2 18->i6, 19->i9, 20->i8, 21->i10, 22->i7; after1 10->i14,
11->i11, 12->i15, 13->i13, 14->i12; after2 23->i17, 24->i16, 25->i19, 26->i20, 27->i21 (the jc group lost its Holy Paladin
at login, `shares game account 467 with 'Dunoubreljc'`; it was logged out and replaced by a jf group); after3 30->i24,
31->i23, 32->i22, 33->i18, 34->i25. Not counted: encounters 6-9, 15-17, 28-29 (the previous side's groups pulling again
after a restart and logged out mid-pull: wipe/interrupted).

`scripts/gcd_windows.py <Server.log> <bots-events.sqlite> --encounters <ids> --json <side>/gcd-windows.json` writes
`<side>/gcd-windows.{txt,json}` (windows, casts per window, lowest member health, ready-but-unused cooldowns, the gate
trace per cast, order states); `scripts/summary.py side=<json> ...` writes `summary.txt`. The raid_cooldown windows come
from the Combat.encounter.raid_cooldown_cast rows where the side has them (before2, after2, after3) and from the
Server.log cast lines otherwise (before, after1: the logged cast start, so Ritual of Awakening and Invoke windows start
1.5 s and 5 s early there).
