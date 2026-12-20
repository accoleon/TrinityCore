# i1903bc: The Hoardmonger's movement against the retail fights (item 1903)

Base: slice/i1903ba 553ccb2f8d6 (not yet on bots). Staging: `../i1903ai/den-key2.stage` (+2), organic keystone run through
The Hoardmonger, two concurrent party copies per wave (`--suffix`). Wave 1 (build 538d2c1e8c7): parties g, h = encounters
1, 2. Wave 2 (build 3f0bbbcf64b): parties i, j = encounters 3, 4. Check `i1903bc.check`. Raw windows: `RAW-WINDOWS.md`.

Readers: `ref_positions.py` (boss x/y from Warcraft Logs `includeResources` on the boss's damage-taken events, 2 s buckets;
a move = a bucket more than 4 yd from the held spot; the boss's casts with x/y; the enemies the party hit in the window),
`ref_hp_timeline.py` (boss health % and casts per second), `ref_ability_damage.py` (damage the party took per boss ability),
`slice_moves.py` (the same move rule over the boss script's 2 s position lines in Server.log).
Warcraft Logs x = -game y, y = game x (the +2 boss's first reading 5250.1, 4242.7 is the spawn 4242.4, -5250.7).

## 1. Reference reconstruction

Fights: +24 Rq8vjW6TXLaMwYPA#1 (270-507 s, `ref-positions-24.txt`), +2 2AhFmPGyctndH8JY#35, +3 BKmLRjCTyhGfntd3#1,
+4 QN2hGZJcCbpRAjDr#2, +5 cnCZBPXW96R3bQ4z#7 (`ref-positions-2-5.txt`, `ref-hp-timeline-2.txt`, `ref-ability-damage-2-5.txt`).

- **The boss moves to fixed points, not after its target.** Every Resourceful Measures cast in all five fights is at one of
  three points, whatever pile came first: Bone 1235075 at (4261.8, -5261.9), Meat 1235072 at (4263.7, -5218.5), Mushroom
  1235076 at (4217.9, -5235.4) (5.6-6.6 yd short of each pile spawn). Every Earthshatter Slam 1234021 / Bonespike Slam 1235129
  (6 in the +24, 1-2 per low key) starts at (4246.5, -5240.9), 10 yd north of the spawn.
- **The moves take about a second**: 18 yd in 0.8 s, 28 yd in 1.0 s, 41 yd in 1.1 s to a pile (+24 292.2-293.0 s,
  412.5-413.5 s; +2 13.2-14.3 s); 8-28 yd in 0.45-0.92 s to the slam spot (+24 329.6-330.3, 417.1-418.0, 454.8-455.4 s).
  Our script walked at run speed (8 yd/s, 3-5 s a pile) and froze its ability timers for the walk.
- **The trigger is health (90/70/40 %)**, so the pile runs bunch up in a short fight: +2 (42.5 s) 90 % at 4.1 s -> Bone at
  5.8 s; 70 % at 9.8 s, the Ravenous Bellow cast (9.3-12.3 s) first, then Meat at 14.3 s; the slam at 18.7 s from the slam
  spot; 40 % at 22.5 s during the slam -> Mushroom at 24.0 s; the boss then stays at the Mushroom point until it dies.
- **After a pile or a slam the boss stays on the point while the tank comes**: +2 stays at the Bone point 6.8-13.2 s and at
  the Mushroom point 25-42 s; +24 at the Meat point 344-356 s. Its other moves are the tank's: after each Hearty Bellow
  1235125 knockback (+24 366.5, 406.7, 446.8, 486.8 s) the boss follows the knocked tank 5-12 yd within 2 s.
- **The empowered ability keeps the 40 s cycle**: Bonespike Slam / Hearty Bellow come on the slam / bellow cycle (+24 slam
  330.4 after the 287.9 one; +4 Hearty 53.7 s after the 10.0 s bellow; +5 53.9 s). Our script brought the replaced ability
  back 5 s after the pile.
- **Move cadence**: 7.5-8.7 moves/min in every fight (+2 7.8, +3 8.7, +4 7.5, +5 8.7, +24 8.6), median hold 3-6 s. The
  +24's long holds (12-22 s) are between the three pile runs of a 236 s fight; there is no other timed move. The task's
  "reference holds 12-16 s" was the +24 read in 4 s buckets.
- **Trash with the boss**: the +24 pulls route keystone 13 (Earthwhisper Tender 11000592, Thornclaw Gatherer 11000562/564)
  and 14 (Territorial Matriarch 11000551, Curious Yearling 11000557/567) at 235-239 s, 95-106 yd north of the boss, brings
  them to the room and pulls the boss at 270 s with them alive (Gatherer to 347.9 s, Matriarch 349.0, Tender 390.1, Yearling
  277.6). +4 and +5 fight a Territorial Matriarch and Curious Yearling with the boss (to 284.7 / 335.5 s); +3 a Keen-Eyed
  Striker; +2 none.
- Video (Twitch 2942510403, file `mplus-26582959-shaman-restoration-...mp4`): the stored offset (fight + 2.1 s) is off by
  several seconds at this pull (the Hearty Bellow bar ends at file 415.2 s, fight 406.7 s). Frames at file 420.6-422.2 s
  show the boss crossing from the top left through the party in about 1 s with the DBM Earthshatter Slam bar at 1.4 -> 0.4 s:
  the slam-spot move. Frames in `$RUNTIME_ROOT/evidence/i1903bc/i1903bc-frames.tar.zst`.

## 2. Causes in our script (`boss_the_hoardmonger.cpp`)

- Resourceful Measures walked to the pile spawn with `MovePoint` at run speed and the event timers stood still for the walk:
  in i1903ba encounter 3 (30.8 s) the boss walked pile to pile from 3 s to about 20 s and cast one slam and no bellow.
- The slam was cast at the victim from wherever the boss stood; retail moves to the slam spot first.
- After a pile the boss went straight back to its victim (`AttackStart`), a second walk of 20-40 yd per pile.
- `ApplyEmpowerment` brought the replaced slam / bellow back 5 s after the pile (an extra Hearty Bellow per short pull).

## 3. Changes

- Pile and slam moves are `MoveJump` leaps of 0.4-1.1 s (33 ms per yd) to the logged points; the slam event leaps first
  (when more than 3 yd away) and casts on landing.
- After a landing (pile cast done or kicked, slam started) the boss stays on the point until its target is in melee reach,
  at most 6 s, then chases.
- No reschedule after a pile: the empowered ability keeps its 40 s cycle.
- INFO lines `leaps to <point> D yd from (x, y) in T ms` and `at (x, y) health H% victim V D yd` every 2 s (scripts.nalorakk).
- `2026_11_14_02_characters_bot_boss_event_cast.sql` regenerated (file:line of the bellow and slam casts).

## 4. Check (+2, two copies per wave)

`slice-moves-w1.txt`, `slice-moves-w2.txt`, `encounter-1..4.txt|json`, `check.txt` (6/6, wave 2 boot).

| pull | kill s | leaps (pile x3 + slam) | moves/min | hold median s | Ravenous Bellow (hits) | Hearty Bellow | Spoiled Supplies (hits) | Acid Rain hits / amount |
|---|---|---|---|---|---|---|---|---|
| w1 g (enc 1) | 36.2 | 4.0, 9.7, 20.6 + 11.7 | 8.3 | 4 | 1,346k (55) | 1,396k (5 s reschedule) | 233k (3) | 9 / 172k |
| w1 h (enc 2) | 33.5 | 4.1, 9.7, 17.4 + 11.8 | 11.2 | 3 | 1,345k (55) | 1,374k (5 s reschedule) | 157k (2) | 7 / 179k |
| w2 j (enc 3) | 33.5 | 4.2, 9.7, 17.5 + 20.8 | 11.2 | 3 | 1,365k (55) | - | 162k (2) | 7 / 147k |
| w2 i (enc 4) | 33.4 | 4.0, 9.7, 18.4 + 20.8 | 9.4 | 4 | 1,381k (55) | - | 174k (2) | 2 / 30k |
| retail +2 | 42.5 | 5.8, 14.3, 24.0 + 18.7 | 7.8 | 4 | 1,810k (55) | - | 744k (9) | - |
| retail +3/+4/+5 | 72-79 | | 8.7 / 7.5 / 8.7 | 4 / 4 / 3 | 1.63-2.25M | 1.79-2.28M at 54 s | 0.76-1.82M (9-18) | - |

- Movement: the boss now moves only to the logged points, each in about a second, and stays there while the tank walks
  over (victim 50.9 -> 6.7 yd over 6 s on the Mushroom point, enc 1; the boss does not move). Moves/min 8.3-11.2 (median
  10.3) against 7.5-8.7 retail; the 2 s readings catch some leaps mid-air (one leap read as two moves: enc 1 at 10.0 and
  12.0 s). Hold median 3-4 s against 3-6 retail.
- Order: our pulls cross 40 % at 17.5-20.6 s (retail +2 22.5 s), so the Mushroom leap comes before the 18 s slam in wave 2 and
  the boss then leaves the Mushroom point for the slam spot (retail +2: slam first, then Mushroom).
- Ravenous Bellow 0.74-0.76 of the +2 per pull (55 hits each); wave 2 has no extra Hearty Bellow, as the +2.
- Kill time 33.4-36.2 s = 0.79-0.85 of the +2's 42.5 s.
- Acid Rain: 9, 7, 7, 2 hits per pull (i1903ba encounter 3: 3 hits, 46.8k); enc 4's 2 hits: the shaman's totem stood
  away from the points (not traced in this run).

## 5. Still open

- **Spoiled Supplies 0.21-0.31 of the +2** (2-3 hits per cast against 8-9): our aura throws a hit only on odd ticks (3 per
  6.6 s channel); the +24 shows 8 hits in 6 s at 1.5-6.0 s after the cast, 1-2 players per tick. Our kill also ends the
  channel early (cast at 28.8 s, kill 33.4 s). Not changed here.
- **Trash with the boss** (guide, not patched): the reference route pulls keystone 13 and 14 and brings them to The
  Hoardmonger's room before the boss (+24), +4/+5 fight a Territorial Matriarch pack with it. Our guide kills route 13/14 first
  and pulls the boss alone. The guide has no step that pulls a boss while a route pull still lives (`pull`/`route` chains
  are trash only); this needs a guide mechanism, then route 13 + 14 + `kill 241812` as one pull. With trash alive, Acid Rain
  and Unseen Swipe get their extra targets (the i1903ba gaps).
- **Slam target**: guides call it a random-target frontal; ours casts at the victim from the slam spot; the reference slams hit
  no one, so the target rule is not read from the logs.
