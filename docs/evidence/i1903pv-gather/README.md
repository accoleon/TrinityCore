# The first gather of route 24460440: the stand's time and the party beside the tank

12 parties at +20 from the entrance, played to 150 s, on commit 74592e8ffadd. Compared with the older sets pj and pl (12 keys
each, other builds) and with the logged party. `tables/accept-*.txt` holds each key, `checks.txt` the build's checks.

| check | wanted | pj | pl | this set |
|---|---|---|---|---|
| stand, median (row `stood`) | <= 41 s | 44.3 | 35.9 | 36.6 |
| 10 creatures within 8 yd, median | <= 41 s | 46 | 40 | 40 |
| spread of the stand | <= 6 s | 11.4 | 21.4 | **8.8** |
| dealers and healer within 30 yd at the stand | 12 | 12 | 6 | **8** |
| party damage to 100 s, mean | >= 212M | 238M | 220M | 232M |
| tank alive at 130 s | >= 10 | 7 | 6 | **5** |
| nobody else dead by then | >= 9 | 7 | 6 | **8** |

At the row `stood` itself a median of 5 creatures is within 8 yd; ten are there 1-7 s later. The check is failed.

## What decided 36 or 44 s
A creature just taunted from about 28 yd counted as an obstacle for the next leg, in a valley between two packs. The only way left led
over the hill: 80-95 yd for 57. 10 of 24 older keys took it, 9 of them after a taunt on that leg's pack (`leg4-*.txt`). Now the way past
the drawn creatures is taken when the way round them is over 20 yd longer: 0 of 12 (p 0.015). 6 keys show the row `past the drawn`; in 5 of them the hill was the other way.

## The secure stops
A leg without waypoints is walked as a chase of its creature, and a chase stands while the puller's victim is another one. The
puller now walks to the creature's place (`pull_takes_back`, 18 rows). Longest stop 1.2 s; before, up to 2.0 (pj) and 4.0 s (pl). Stops of about 1 s remain in 7 keys; their cause is open.

## The dealers
- Members walked back to where the tank had dashed from: 15 of 24 older keys, now 2 of 12 (p 0.014).
- Those who trail are not standing: the Warlock stands 0-4 s between 18 s and the stand, 0-1 s in the keys where it is far (`trail-pv.txt`).
- The logged Warlock, Mage and Paladin trail too, by 42-61 yd at 34-35 s (`log-near.txt`). They are beside the tank at the stand
  because it runs out to y -5174 and comes back 35 yd. Our tank comes back a median of 14 yd.
- `MeetSpots` now counts the seconds a member would still be over 25 yd away. It was too weak: 0.4-1.0 s late in 5 keys, with a member
  31, 33, 35 and 38 yd off at four stands. In key 9 the tank rolled the 12 yd back in 0.4 s, which the count does not know.

## The tank's deaths
Not solved, and not shown to follow from the stand's time. Over the 36 keys the tank lived to 130 s in 8 of 21 stands before 40 s and 10 of
15 later ones (p 0.18; the three sets are different builds). Counted from the stand, 65 s later it is 15 of 21 and 11 of 15: the
later stand has had less time to die by 130 s. The deaths come 41-71 s after the stand here. In the last 6 s the largest part is its own Stagger (124255),
then the melee of Thornclaw Gatherer (`survival.txt`).

No creature was lost: 15 or 16 within 8 yd at best in every key, as in pj and pl (14-16).
