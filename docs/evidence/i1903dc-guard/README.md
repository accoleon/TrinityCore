# Guard plan (defensives and healing cooldowns) at +24, Den of Nalorakk

Recipe: `mplus-run play i1903dc --dungeon den-of-nalorakk --stage set.stage --until N`, 8 parties a wave, from the key's start
(`set.stage`: RAW-WINDOWS.md; the stage format cannot start a party at The Hoardmonger). `AllowTwoSide.Interaction.Group = 1` in the slice's worldserver.conf.

| wave | build | until | The Hoardmonger, kills | wipes | guard on time (within 2 s) | burst on time |
|---|---|---|---|---|---|---|
| 1 | b931d3b6df74 | 1200 s | 5 | 2 | 49.9 % | 60.3 % |
| 2 | fa022cb42c06 | 1330 s | 5 (one on a second try) | 2 | 66.5 % | 62.3 % |
| 3 | 8b7221864fab | 1330 s | 3 | 3 | 67.0 % | 61.7 % |

Fights cut by the time limit and keys that never reached him are in neither column. The target (8 of 8, no wipe, 80 % on time) is not met.
The commits after 8b7221864fab ran in no wave: Earth Elemental left to the plan alone, and the lookup tidy-wave3-build.txt names.

- `guard_uses.py` DB: fights, planned uses with the reason of each miss, deaths. `wave1.txt` to `wave3.txt` hold its output, then
  `timed_blows.py` (health found against damage taken) and `elemental_defensives.py`.
- `hoardmonger_blows.py`, `hoardmonger_blows_logs.py`: health at each bellow, throws, spore ticks, ours and the logs' (`hoardmonger_logs.txt`,
  `hoardmonger_before.txt`).
- `trace.py DB KEY FROM TO`: one fight second by second. `spent.py`: what spent a kept spell.
