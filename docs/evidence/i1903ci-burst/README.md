# The second gather's Spirit of Hunger, Den of Nalorakk +24 (item 1903)

Three waves of eight keys, one per build. In the tables `c1`, `c2`, `c3` are this set's waves w1, w2, w3; `w3` is `i1903cg-burst/w3`, `lq13` is `i1903lq13`.
h0 = the Spirit's first hit after 100 s. `p` = share of random splits of the keys with a difference as large, not corrected for the number of measures.

| | lq13 | w3 | c1 | c2 | c3 |
|---|---|---|---|---|---|
| Spirit lives, s | 90.8 | 75.8 | 71.9 | 72.4 | 71.1 |
| channels of Feast of Misery | 3.62 | 3.00 | 2.88 | 3.00 | 3.00 |
| best 10 s, M/s | 3.27 | 4.30 | 4.89 | 4.27 | 4.41 |
| first 30 s, M/s | 2.38 | 3.01 | 3.34 | 2.74 | 3.01 |
| tank's nearest to the first Effigy, yd | 18.1 | 10.1 | 11.1 | 14.3 | 3.6 |
| first Effigy lives, s | 13.0 | 11.6 | 14.0 | 18.9 | 8.8 |
| member-seconds held at spawn 11000593 | 1.7 | 5.2 | 0.3 | 0.0 | 0.8 |

- Builds: c1 = nearer berth for a member with no way round, a Shadow Dance kept for held Shadow Blades (its walk to the planned place was
  refused in 6 of 7 keys); c2 = that walk working, and members fetch offerings during a draw; c3 = the walk removed, the patrols looked at 12 s
  ahead while an Effigy lives. c1 ran to second 300, c2 and c3 to 420.
- c3 against w3: the Spirit's life -4.7 s, p 0.31, not shown; the tank's nearest to the Effigy, p 0.015; held seconds, p 0.002.
- A Spirit outside the pull joins after the gather in 7 of 8 keys of c3 (`second-spirit.txt`, `joins.txt`).
- `keys.txt`, `compare.txt`, `press.txt` per key; `ci_patrol_sim.py` the patrol rule replayed on archived Effigies (paths of the archives inside).
- c2 and c3 also carry the commit that lets members fetch offerings during a draw, c1 and w3 do not. Member-seconds over 40 yd from the tank at
  h0-6..+10, on an errand / not: w3 7 / 28, c1 6 / 24, c2 170 / 54, c3 62 / 30. The lower burst of c2 therefore cannot be put on the walk to
  the planned place alone, as the commit that removed it says; no wave separates the two. That the walk brings the tank no nearer to the
  Effigy rests on the 14.3 yd of c2 and on `ci_patrol_sim.py`.
