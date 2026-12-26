# Circles that strike a point: who is struck, which way out, who walks in

28 parties of route `blood` at +21 a wave: 14 begin before The Hoardmonger (pulls 1-7 dead), 14 before Sentinel of Winter (pulls 1-28 dead); each is read
from the boss's first blow to its death. Archives beside it: the same two fights of the whole keys of i1903wj, i1903wa and i1903vx (14 each).
The slice's world ran with `MapUpdate.Threads = 8`. Result of the last wave (a80e1a48de6): **pass**.

| check | wave 1 (4440f74a2bb) | wave 2 (147fb79e9e6) | wave 3 (a80e1a48de6) | archives (42 + 42 fights) |
|---|---|---|---|---|
| bosses killed | 28 of 28 | 27 of 28 | 28 of 28 | 84 of 84 |
| deaths to the boss's death | 0 | 6, one party: a wipe and two after it | 0 | 2 |
| struck by Shattering Frostspike / Raging Squall | 0 / 0 | 0 / 4 | 0 / 0 | 2 / 0 |
| entries into a flagged circle in its last second (`last-*`) | 0 | 1, at the edge | 0 | 6 |
| walks out without a step in 0.5 s (`step-*`) | 12 of 1435 | 9 of 1351 | 3 of 1445, each finishes a cast | 49 of 4966 (p = 0.002) |
| The Hoardmonger, median s | 201 | - | 212.5 | 226, 222, 213; 19 logs 212 |
| Sentinel of Winter, median s | 195 | - | 199.0 | 207, 209, 205; 19 logs 191 |
| world update by `server info`, mean / largest ms | 9 / 68 | 18 / 304 | 21 / 157 | |

With 2 deaths in 84 archive fights, no death in 28 proves nothing by itself (p = 1.0); the proof is the cause of each and the counts of walks.

## The logs and the radius

- **Shattering Frostspike 1235795** (`logs-frostspike.txt`, 63 casts): the blow comes 1.0 s after the cast ends. The 4 players struck stood 3.0-3.5 yd from the
  centre, everyone from 4.0 yd on was spared (10 stood at 4.0-5.5 yd). With what was absorbed it took 12, 17 and 17 % of a Guardian's maximum health and 111 % of a Brewmaster's.
- **Poison Spear Volley 1247030** (`logs-volley-squall.txt`, 143 casts): 1 struck at 3.8 yd; 41 of 41 at 4-5 yd and 197 of 197 at 5-6 yd spared.
- **Rotten Ground**: 4 yd to the centre as well, from 24 logged fights (comment of `bots_2_data_den_of_nalorakk_rotten_ground_reach.sql`).
- DB2 gives 4 yd (SpellRadius 26). The core's area search adds the player's combat reach (1.5 yd) and 2 yd more when the caster moves, so it struck to 5.5 or
  7.5 yd. Both strikes now go by the player's centre within 4 yd, as Cryo Surge and Echoing Maul do, and the bots flag the same circle.
- Raging Squall 1235635: nobody was struck in the logs and one player stood at 4-5 yd; its radius stays as it was.
- In i1903wj, i1903wa and i1903vx nobody was struck outside the flagged circle plus the reach: the bots knew the core's circle. The Warrior of jk stood 4.98 yd
  from the centre; a player there is spared in the logs.

## The three deaths of i1903wj

1. **jk 1073.6, Shattering Frostspike.** It stood 2.8 yd from the centre with 0.99 s left and was sent 10.3 yd through the centre. An announced impact was no
   "strike at a point" for the escape: 0.5 s reaction instead of 0.2, no shortest way when every way is late, no strike time in the shape.
2. **ji 558.0, Rotten Ground.** The walk was sent 3.56 s before the death. A point walk is launched by the next world update, and the server stood still for 2.2 s
   just then: about four updates in 3.6 s. The walk is now launched in the update that orders it.
3. **jf 1315.8, Poison Spear Volley.** A place order of the hazard layer, no gap closer: issued 1.45 s before, taken up 0.64 s before after a `strike_hold`, through
   the circle under Sprint. `WalkMeetsLateImpact` of i1903wf is asked only as the order is planned and would not have stopped it. An order's way is now asked
   again as it is taken up, and a walk from outside is never in a circle in its last second.

## Found by the waves

- **Wave 1**: a member within 1.5 yd of its spot counted as arrived while an older walk carried it on into the circle (`escape_again` without a leg: 27 of 158).
  It is stopped there (`halt_at_spot`, 83 times in wave 2).
- **Wave 2, second 302.5 of party `ti`**: Raging Squall struck four standing members for 115 to 156 % of their health. Its circles were never announced to them
  (`unseen.txt`: 1 of 45 casts; 0 of 44 after the correction). The snapshot of a cast was looked up by the cast's guid alone, and each copy of a map counts these guids from
  one: two other parties had an open Raging Squall. The guids are not logged, so that they were equal is read from the code, not from a row. All four deaths fall
  outside a server stall. The two later deaths (349.1 Holy Paladin, 377.7 Blood Death Knight) follow the wipe.

## Not proved, and left

- Rotten Ground pools that already lie are still crossed: an order's way costs a lasting pool no more than 6 yd (`CROSS_COST`). It takes 5 to 44 % of a member's
  health a time on the trash after The Hoardmonger. One Holy Paladin died so in wave 2 (`pg` 408.4, 114 s after the boss), in the loop of `RunAftercare`.
- After The Hoardmonger's death two Arms Warriors of wave 3 came back to the edge of a circle in its last 0.2 s; neither was struck.
- The boss windows hold no Poison Spear Volley. The parties that went on after Sentinel of Winter met 132 in the three waves (106 of them in wave 2): all flagged with one
  radius, nobody struck. They are no staged measurement.
- The steering refuses a way out of more than 3 times the distance and 6 yd (the 151 yd way of i1903wa zl); no such case came up.
- 1.1 s stalls: one in wave 2 (14:01:53 PST, 10 parties, second 9 of their keys), none in the waves 1 and 3. No death in one. Wave 3's launch in the same update was
  therefore not tried under a stall.

Readers run as `python3 -I readers/NAME.py ARCHIVE`, `FIGHT="The Hoardmonger"` limits `lastsecond.py` and `nostep.py` to that fight; those that import `logbase` run under
`uv run --with click python`. `set.stage` is the last wave's, the others have other name suffixes.
