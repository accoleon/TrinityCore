# Item 1219: Nalorakk (246404, DungeonEncounter 3209) Normal abilities

Scripts: `con.sh`, `parties.sh` (one party), `create.sh`, `gear90.sh`, `boss.sh` (step 1's recipe, slice `i1219-nalorakk`).
Static + log acceptance: `acceptance.check` (`observe i1219-nalorakk check`), excerpt `server-lines.txt`.
Raw windows: `RAW-WINDOWS.md`.

Cadence chosen (not sniffed): energy +4/s (Fury of the War God at 100 energy = the 25 s opening timer); per 25 s cycle,
Echoing Maul at +5 s and +10 s (journal timeline "5 s / 10 s"), Forceful Roar at +17 s (2 s cast; after the last Maul has landed and
7 s before the Fury), Fury of the War God at +25 s (energy back to 0, cycle restarts). Echoes: 2 per Fury, 8 yd apart, charge Zul'jarra
at run speed x1.5; the first player within 3.5 yd stops one and takes Echoing Fury; an Echo within 4 yd of Zul'jarra makes her cast
Demoralizing Scream; a stopped Echo casts Spectral Slash 8 s after stopping, then every 12 s (the dot's duration); the previous Fury's
Echoes vanish at the next Fury. Every living Echo casts Echoing Maul with Nalorakk (journal 33166).
