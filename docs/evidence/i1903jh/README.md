# i1903jh: the members' way to the gather's stand

Den of Nalorakk (map 2825), party runs 8 and 9 read from the key's start to route pull 12 dead (at most 1100 s), then six corrections in three
waves of six +20 and six +24 parties. Each party is cut where route pull 12 and every pull before it are dead; a party that never got there counts
to the end of its read (run 8 and 9: none; wave 1: zd; wave 2: xc, xe; wave 3: yd, ye, yf).

| read | build | parties |
|---|---|---|
| run 8 | archive i1903it, run_id 6 | va-vf +20, wa-wf +24 |
| run 9 | merge round G, archive i1903jb, run_id 2 | va-vf, wa-wf |
| wave 1 | 4ed245b2143b (corrections 1 to 3), run_id 4 | ga-gf +20, za-zf +24 |
| wave 2 | 0f97a93df826 (1 to 5), run_id 6 | ha-hf +20, xa-xf +24 |
| wave 3 | 208293be240e (1 to 6), run_id 7 | ka-kf +20, ya-yf +24 |

No build without the corrections was run here: runs 8 and 9 are other builds (without i1903iw and the later merges), so a difference is that of
the whole branch, not of one correction alone.

## The three healer deaths of run 9 (`out/healer-deaths.txt`)

All three at the `tank` stand of route pull 11. The tank drew the pack of the Territorial Matriarch 11000619 with one Provoke on a Curious Yearling
(11000608) from range and left for the next pack at once. The rest of the pack (11000611, 11000613, 11000618, 11000619) joined with no threat on
the tank and went for the healer.

| party | draw | the healer | who could have struck |
|---|---|---|---|
| ve | -7 s | hit from -2 s (Matriarch 55 and 56 %, Yearlings 20 and 40 %), dead at +0 | the tank 3 yd off at -6 s, 52 yd off at the death; the three dealers beside the healer did not strike |
| wb | -7 s | hit from -2 s, dead at +0 | the tank 47 yd off; the three dealers beside the healer |
| we | -1 s | hit from +3 s, dead at +5 | the tank 15 yd off, a dealer had more threat than it |

In ve and wb the way lane held all four members before the patrol 11000565 (reach 19.5 yd) while the pack was on the healer.

## Causes, ranked

Seconds are member-seconds, run 8 / run 9 (`out/ends.txt`, `out/away.txt`, `out/back.txt`, `out/loose.txt`, `out/deaths.txt`; each member's way in each
gather with the creatures, their reach and the seconds until they were drawn: `out/members-8-9.txt`).

| cause | count | seconds | deaths |
|---|---|---|---|
| 1. A drawn creature goes for a member, the tank walks on, the dealers do not strike it | 0 / 3 gathers with a death | - | members killed by melee while the tank lived 2 / 5 |
| 2. Route pulls 10 and 11 drawn together: members with no clear way walk straight at the stand and stand before the pair of Keen-Eyed Strikers 11000579, 11000585 (they stand, reach 18.5 yd, no pull of the route), let go one at a time | 3 / 3 gathers, all of that kind | 862 / 924 | none at the pair; the party fights 74 to 84 yd away without them |
| 3. `round` leads back to where the member set out from | 34 / 31 stays | 316 / 307 (partly in 2) | 0 |
| 4. The way lane before patrols (11000565, 11000504, 11000485), with the walk back and forth before one | - | 166 / 298 | 0 |
| 5. The shared wait point stays behind while the tank's walk leads round to a far stand | the gathers of 2 | `out/waitlag.txt`; read in wave 1, party zc: the first wait point 13 s after the begin, the tank 60 yd ahead | 0 |
| 6. Other standing creatures (11000518, 11000528) | - | 54 / 112 | 0 |

`turned back` (95 / 101 times, 1366 / 1376 yd in this stretch) is mostly not a matter of the way: hazard escapes 38 / 49, posture 23 / 19,
`UpdateCasterEscort` 17 / 14 (14 / 11 of them away from the tank), move abilities 6 / 10, way lane 2 / 0 to 1.

## Corrections

1. `ad7facd1bce` a member leaves for the stand only with a way: its own clear one, or the tank's trail.
2. `158743eca80` a member a drawn creature is on goes to the puller; the puller secures a creature on a member; dealers strike it (`GatherStrikesOn`); the way lane does not hold such a member.
3. `4ed245b2143` a member held by a standing creature goes back to the tank's walk and up it; all creatures on the way are let go together.
4. `e71f181e258` a way round never leads back to where the member set out from in that stay.
5. `0f97a93df82` the wait point follows a tank walk that leads round to a far stand; `stays` needs a way.
6. `208293be240` a member that stepped back before a patrol goes on only where it does not come.

## The waves beside runs 8 and 9

| | run 8 | run 9 | wave 1 | wave 2 | wave 3 |
|---|---|---|---|---|---|
| first stand, members' median yd from the tank +0 / +5 / +10 | 28 / 8 / 11 | 35 / 10 / 9 | 18 / 9 / 8 | 17 / 8 / 10 | 16 / 12 / 11 |
| second stand | 20 / 9 / 9 | 18 / 9 / 10 | 11 / 8 / 12 | 9 / 9 / 9 | 16 / 11 / 8 |
| route pulls 10 and 11 together (gathers) | 77 / 74 / 74 (3) | 84 / 82 / 81 (3) | 88 / 65 / 40 (5) | 46 / 15 / 20 (1) | 42 / 11 / 11 (3) |
| route pull 11 alone (gathers) | 35 / 14 / 8 (10) | 37 / 13 / 7 (11) | 36 / 8 / 12 (7) | 45 / 9 / 10 (12) | 36 / 11 / 9 (8) |
| before the pair of Strikers, s | 862 | 924 | 6 | 0 | 4 |
| before patrols, s | 166 | 298 | 183 | 146 | 105 |
| stays that lead back, s | 316 | 307 | 96 | 49 | 12 |
| melee on members from the begin to +5 s, % of health, healer | 172 | 511 | 68 | 147 | 136 |
| members killed by melee while the tank lived | 2 | 5 | 1 | 1 | 2 |
| turned back, times / yd | 95 / 1366 | 101 / 1376 | 111 / 1386 | 110 / 1458 | 120 / 1683 |
| healer deaths +20 / +24 | 0 / 5 | 1 / 6 | 0 / 5 | 1 / 3 | 1 / 5 |
| route pull 5 dead, median s +20 / +24 | 125 / 184 | 137 / 181 | 128 / 185 | 139 / 209 | 124 / 262 |
| route pull 12 dead, median s +20 | 350 | 344 | 345 | 351 | 348 |
| +24 parties with route pull 12 dead in the read | 6 | 6 | 5 | 4 | 3 |
| deaths to it +20 | 0 0 0 0 0 1 | 0 0 0 0 1 1 | 0 0 0 0 0 0 | 0 0 0 0 0 1 | 0 0 0 0 1 1 |
| deaths to it +24 | 0 1 1 5 11 12 | 0 1 2 4 7 8 | 0 2 5 6 6 7 | 0 0 1 2 5 7 | 0 1 5 5 6 6 |

The +24 parties of the waves were read for about 600 to 700 s, those of runs 8 and 9 for 1100 s: a party not at route pull 12 may still have got there,
and the +24 medians of route pull 12 are not comparable.

- The members' lateness at the gathers of route pulls 10 and 11 is gone in the four gathers after correction 5; four gathers are few.
- With correction 5 the wait point follows 12 to 15 yd behind the tank from the first second in those gathers (wave 3, kd). `out/waitlag.txt` over all gathers did not fall
  (57 / 56 s, waves 82 / 37 / 84): what is left are walks out to a pack and back (route pulls 5 to 8), where the members wait beside the stand.
- `turned back` did not fall. Hazard escapes make up 39, 51 and 65 of the waves' counts.
- The +24 parties die as often as before, and route pull 5 is dead no earlier (wave 3: 262 s). Of the waves' 67 deaths 25 are Feast of Misery (Spirit of Hunger,
  1238725: 60 to 120 % of each member's health in 5 s, every 26 s) and 17 Razor Dive (Keen-Eyed Striker, 1238439), with the members beside the tank.

## Remaining

- An errand's walk (`dungeon_gate_use` to the Salmon Pool 11000458) passes undrawn creatures: wave 3, kd, 157 s, the rogue 4.7 yd from 11000518 as its errand was withdrawn, one blow, dead.
- Hazard escapes and `UpdateCasterEscort` in `turned back`.
- The first stand at +0: 16 to 18 yd, the reference's 7. Route pull 11 alone: 36 to 45 yd at +0; the members leave 4 to 5 s after the tank.
- The tagger takes 379 to 508 % of its health from the Thornclaw Gatherer it tags, over twelve parties (runs 8 and 9: 467, 628).
- wave 3, yf: `SecureDrawn` ended with `bound` and one creature unheld; the healer died of Feast of Misery, Razor Dive and that creature together.

## Files

`readers/` (pickles by `ext.py OUT DB:RUN`; `PICKLES` names their directory), `out/` their output, `delete.stage` the staged bots, deleted. Raw data: `RAW-WINDOWS.md`.
