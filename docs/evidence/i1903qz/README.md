# Arc Lightning left to land, Den of Nalorakk +20

Wave: 12 parties of `set.stage` from the first gather with a Stormbound Mystic, code 014b7097cce2 (tree 8f7b0ac5569b). It fails the check and does not
measure the main case.

| cast | logs begun, completed (seven +20 logs) | before (43 keys) | wave (12 keys) |
|---|---|---|---|
| Arc Lightning 1297778 | 54, 1 (1.9 %) | 236, 16 (6.8 %) | 73, 2 (2.7 %) |
| ... caster under 30 yd from the tank | | 206, 3 | 73, 2 |
| ... caster 30 yd and more from the tank | 3 begun | 30, 13 | none begun |
| Lightning Bolt 1246687 | 141, 36 (26 %) | 769, 82 (10.7 %) | 242, 15 (6.2 %) |
| Lightning Bolt 1290205 | 79, 11 (14 %) | 384, 27 (7.0 %) | 133, 12 (9.0 %) |
| Earth Bolt 1241214 | 246, 59 (24 %) | 1608, 145 (9.0 %) | none begun |

"Before" is the pool of i1903pu, qf, qm, qa and qn: other routes and starts than the wave, so the two are not a like-for-like pair.

## The 16 completed Arc Lightnings before the change

- 12: an interrupt spent on the lesser Lightning Bolt (or the other Mystic's cast) seconds before, every other kicker out of reach.
- 2: every interrupt ready, nobody in reach.
- 2: all in reach, all interrupts on cooldown, two Mystics casting together.

Eleven are single Mystics trailing the tank on route `blood` (the traces of four show a carry of about 155 yd to the next stand). In the logs the caster is a
median 4 yd from the tank.

## Change

A cast that costs 0.8 of a member's health and more is grave (`GRAVE_COST`). Its interrupt is kept over lesser casts, also while it is overdue; the timers are
read for it as far ahead as for heals; a melee kicker walks up to 35 yd to it, a ranged one 20 yd past its range, when it arrives in time.

## Open

- The walk to a far caster: no such cast in the wave, and whether the change is why is not known.
- Key 6, 65.4 s: Paralysis ended the Arc Lightning, the Mystic began it again 0.1 s later with every interrupt on cooldown; no order had expected it.
- Key 7, 205.6 s: the order stayed with a tank 21 yd away until it refused at 2.2 s.
- Three of the 16 have a second Mystic off a standing pack. In the one traced (pu key 7) it stood 34 to 48 yd from the tank and `pull_in` took a Bonded
  Beasttamer; not changed.
- Earth Bolt: the stage starts after the last Earthwhisper Tender. Its deaths on route 24460440 were not traced.

Files: `tables/`, `readers/` (they read the pickles that `logstops.py` and `ourstops.py` write to /tmp).
