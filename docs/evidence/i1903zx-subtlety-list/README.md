# Subtlety Rogue: the action list against its guide

Run 22980036 at +21, 14 parties to second 480, commit ba4c12c9972, against `VqtQ1w4mBkYLD68A#29`. Before: `i1903yx` run 3 (14 parties, without the
mechanics corrections of `i1903zr-subtlety`); the ten parties of `i1903zr-subtlety` (with them, old list) to second 420.
`shares.sql` with `shares.txt` (sqlite3 -readonly on the archives), `parties.txt` (`mplus-compare audit` for each party), `*-before.txt` and
`*-after.txt` (`mplus-compare`, `i1903yx` and this set).

| | before | after | log |
|---|---|---|---|
| finishers with a supercharged point, Secret Technique aside, that Ancient Arts repeats | 35% of 311 | 95% of 329 | not in the log |
| supercharged finishers without it though 5 points were stored | 209 | 13 | |
| finishers in Shadow Dance | 54.9% | 57.3% | |
| Shuriken Storm on 0 to 2 targets | 8.4% | 9.5% | |
| damage a second in combat, to 480, mean of parties | 515k +- 11 | 526k +- 11 | 599k |
| the same to 420 | 577k +- 14; 589k +- 12 with the mechanics corrections | 588k +- 11 | 647k |

The list does what the guide says; the damage did not move by more than parties differ. +- is the standard error of the parties' mean.
A supercharged finisher is one of the first two after a Shadow Dance in every row, since the older archives hold no aura for the point.
