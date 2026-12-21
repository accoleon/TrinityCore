# i1903cf: the first gather's pack, stops in the kick lane, Rotten Ground on the melee (item 1903)

Base: slice/i1903cd (on bots 65058ba4010). Staging: i1903cd's `den-key24.stage` / `den-key2.stage` as is (copies here),
fresh suffixes, 9 +24 parties and one +2 copy per wave, no GM command. Baseline: i1903cd wave 3 (run_id 4 of its
archive, +24 la-li).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 5 | dcb4c23ed14: one Tender and four Yearlings in the first gather; Kidney Shot, Maim, Shockwave stops, danger first; melee ground turn at the contact ring | ma-mi | mj |
| 2 | 6 | bcf74cbf905: + the ground turn's second ring at the edge of melee reach | na-ni | nj |
| 3 | 7 | 16d2de80309: + a rogue with a ranged tag as the stand tagger (reverted after this wave) | oa-oi | oj |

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

## Results (stand window = the tank's chain 12 'stand' -5 s to +30 s)

| | i1903cd w3 | w1 | w2 | w3 | reference |
|---|---|---|---|---|---|
| parties reaching the stand (of 9) | 5 | 6 | 7 | 5 | - |
| Earthwhisper Tenders in the gather | 2.0 | 1.0 | 1.0 | 1.0 | 1 |
| Curious Yearlings in the gather (`pack.py`) | 1.4 | 1.7 | 2.7 | 2.2 | 4 |
| Tender casts begun / interrupted / completed per party | 14.2 / 48% / 6.6 | 7.2 / 70% / 2.0 | 6.3 / 61% / 2.0 | 7.2 / 47% / 3.4 | 5 / 100% / 0 |
| stops ordered on Tender casts (stand windows) | 4 (2 parties) | 4 | 11 | 5 | - |
| whole run: Tender casts begun, interrupted, Earth Bolt on the party | 239, 43%, 45.3M | 114, 61%, 14.9M | 112, 44%, 29.5M | 91, 36%, 19.6M | 93% |
| Rotten Ground at the stand per party, Arms / Outlaw / Feral (k/s) | 31.1 / 25.0 / 17.4 | 13.3 / 0 / 11.1 | 7.3 / 18.9 / 7.1 | 17.9 / 17.3 / 7.4 | 0 / - / 16 |
| Arms deaths in the stand window | 4 of 5 | 3 of 6 | 4 of 7 | 4 of 5 | 0 |
| party damage into the stand, median (ratio to 7.17M/s) | 1.89M (0.26); i1903cd w1-w2 3.00M, 1.57M | 2.33M (0.33) | 3.28M (0.46) | 1.44M (0.20) | 7.17M |
| audit24 party ratio /cs, all parties | 0.44 / 0.35 / 0.42 (i1903cd waves) | 0.35 | 0.56 | 0.38 | 1 |

- No +24 party reaches route pull 10: every one wipes in route pull 1's gather (`extract_by.py` lines). The +2 copies
  reach route pull 18 (mj) and 13 (nj, cut by the wave 2 restart) with no death.
- The gather's pack is still short of the reference's route pull 5 pack (Territorial Matriarch 11000542, two Keen-Eyed
  Strikers, two Curious Yearlings): the tank's chain stops on `tank_health` in 26 of 27 gathers (i1903cd: 27 of 27), at
  leg 3-5 of 7-8, before it draws that pack.
- Arms deaths are the Keen-Eyed Striker's Razor Dive 1238439 (wave 3: 76.9k/s per alive second, 1214k in the last 8 s
  per death); the Outlaw as tagger (wave 3) leaves them unchanged.
- Rotten Ground on the melee halves but stays above 0: the ground turn keeps the chase out (ground_turn rows 49-61 per
  member in waves 1-2); the remaining ticks come from grounds landing under the bot (the first tick 1.0 s after the
  area appears, the escape needs 5.5 yd) and from the stack carpeted with 6-7 grounds (the escape walks into the next).
