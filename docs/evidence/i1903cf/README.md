# i1903cf: the first gather's pack, stops in the kick lane, Rotten Ground on the melee (item 1903)

Base: slice/i1903cd (on bots 65058ba4010). Staging: i1903cd's `den-key24.stage` / `den-key2.stage` as is (copies here),
fresh suffixes, 9 +24 parties and one +2 copy per wave, no GM command. Baseline: i1903cd wave 3 (run_id 4 of its
archive, +24 la-li).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 5 | dcb4c23ed14: one Tender and four Yearlings in the first gather; Kidney Shot, Maim, Shockwave stops, danger first; melee ground turn at the contact ring | ma-mi | mj |
| 2 | 6 | bcf74cbf905: + the ground turn's second ring at the edge of melee reach | na-ni | nj |

## The first gather's pack

Pooled retail runs (`$RUNTIME_ROOT/evidence/i1903al/units-all.json.zst`, 54 Warcraft Logs runs +2..+25, a unit's first own
position at its first damage taken):

- Earthwhisper Tender at the stand spot: one per run in all 14 runs that engaged it, always at (4299.3,-5045.4) =
  11000528. Our second Tender 11000539 (4298.3,-5039.4), 6 yd from it and from the party's stand (4303,-5033), is never
  seen; the reference party stood beside it for 30 s. It is taken off Mythic and Mythic Keystone (difficulties 8, 23).
- Territorial Matriarch 11000542 pack: two Curious Yearlings in 16 runs, (4320.0,-5114.6) = 11000543 and (4314.7,-5113.6),
  which our map lacked; the second, engaged with the Matriarch in 12 of 12 runs, is 12197020 in its formation.
- The guide's chain 12 and route pulls 5/6 list the reference's creatures (root guide patch `root-guide.patch`).

Readers: `pack.py` (creatures the party fights from chain 12 'begin' to 'stand' +30 s, per name), `kicks.py` (i1903cd's,
plus the stop lane's orders on Tender casts), `ground.py` (Rotten Ground 1297701 ticks per member, stand window and whole
run, ground turns, deaths), i1903cd `arms_recap.py`, i1903ca `extract_by.py` / `stand24.py` / `audit24.py`.
Tables: `pack-*.txt`, `kicks-*.txt`, `ground-*.txt`, `arms-recap-*.txt`, `stand24-*.txt`, `audit-*/` (`-cd-w3` =
the i1903cd baseline). `setup.check`: the spawn, formation, chain and route rows and the two migrations' updates rows.
