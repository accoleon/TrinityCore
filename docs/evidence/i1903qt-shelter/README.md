# Eight Den of Nalorakk keys at +20: one shelter for tank and healer, a hold that ends the chase

Worldserver revision 1a584bc5ddb9 (the shelter and hold changes on `slice/i1903qm` 065441028ec), party `blood` (`blood.stage`), eight keys at once, one wave. The tip after it widens one limit (`FOLLOW_EXPOSED_MS`) and was not played. An earlier start of the wave, on code without `slice/i1903qm`, was stopped in its first minutes and nothing of it was kept.

| key | time (limit 1920 s) | deaths | forces (need 729) |
|---|---|---|---|
| aa | 1648 s | 0 | 750 |
| ab | 1690 s | 0 | 750 |
| ac | 1639 s | 0 | 750 |
| ad | 1712 s | 0 | 750 |
| ae | 1709 s | 0 | 750 |
| af | 1723 s | 0 | 745 |
| ag | 1737 s | 0 | 750 |
| ah | 1743 s | 0 | 736 |

No member has a killing hit or a sample at zero health (`tables/deaths.txt`).

## Healer and tank in the wind (`readers/windlib.py`, `logwinds.py`, `ourwinds.py`)

A wind counts as apart when the two are over 40 yd apart in one of its seconds or more. Winds at the Winter Squall's own ring are not counted: its death ends the wind.

| | winds | apart | in the first wind | in a later one | seconds apart | deaths in those winds |
|---|---|---|---|---|---|---|
| nine logged parties | 32 | 6 | | | 24 | - |
| i1903qf | 40 | 6 | 3 of 8 | 3 | 48 | 4 of 4 |
| i1903pu | 49 | 6 | 4 of 8 | 2 | 55 | 0 of 0 |
| i1903qa | 65 | 6 | 2 of 12 | 4 | 46 | 6 of 7 |
| this wave | 32 | 3 | 3 of 8 | 0 | 34 | 0 |

- Of the logs' 24 s, 21 are three winds late in the key with the healer 91 to 160 yd off, on the way beyond the ridge. The other three winds have 1 s each.
- The logged healer stands in the shelter a median 2 s after the tank and up to 9 s into the first wind; the tank goes ahead, the others follow through the wind (`tables/winds-logs.txt`, with creatures struck and the healing by member; the healing is by member, not by spell).
- Half of our winds apart before (9 of 18) are a key's first one. In 6 of the 9 the healer stopped at the edge, about 53 yd from the tank's shelter, for all of the wind, as in all 3 of this wave; in the other 3 it went in late. The wave's rule let it follow at 6.5 s in the wind at most and never applied; the three healers needed 7.2 to 7.7 s. The tip allows 8 s. Healers that stood 11 s in the wind in earlier sets lived, lowest at 39 to 84 % (`tables/long-in-wind.txt`).
- Line of sight is known only from refused casts: none under a wind here, 2 in i1903qf (`tables/line-of-sight.txt`).
- By straight distances one shelter serves both in nearly every seek (`tables/one-shelter.txt`); most rows it counts as none have the two side by side, many at the Winter Squall's ring, which that reader does not know. What creatures and ground hazards rule out is not in the archive. So the party sets out sooner, by the longer of the two walks, and is not held back.

## The strike hold (`readers/backs.py`, `tables/hold-before.txt`, `tables/hold-left.txt`)

`MotionMaster::MoveIdle` sets the default slot only. A chase in the active slot stays and starts again, and a move not begun yet begins after the stop. In 12 of the 14 cases of i1903qf the active generator at the hold was a chase, in 2 a point move. `BotSteer::Halt` clears it.

| | holds | inside again | struck |
|---|---|---|---|
| i1903qf | 402 | 14 | 3 rows of one strike series |
| this wave | 409 | 1 | 0 |

The one (key ac, 39.0 s) stood still on its hold for 0.43 s, then left for a second Rotten Ground laid on it and crossed the first circle 157 ms before it landed. The way out does not ask for a circle it crosses; open.

## World stops

| second of the wave | length |
|---|---|
| 12 | 331 ms |
