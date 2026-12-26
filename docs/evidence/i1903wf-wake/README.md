# A sleeping boss woken, and a strike that lands late (Den of Nalorakk)

One wave of 22 parties at +21 on revision 68b4a4959c1d: 16 at the ridge pack beside Sentinel of Winter (8 of log-23351536 with the
Restoration Shaman, 8 of log-22980036) and 6 on the stairs before the Grizzled Warbringers. `readers/pause.py` stopped the worldserver
process for 1.0 to 1.5 s in seven Poison Spear Volley casts. It is a tool of this set, no code of the server.

`set.stage` is written by `readers/make_stage.py` from the stages of `docs/evidence/i1903vw-stand`. Readers run as
`WINDOW=1 python3 -I readers/run.py READER ARCHIVE` (`WINDOW=1` reads each play to its boss); their output is in `tables/`, that of the
earlier wave in `tables/*-i1903vw.txt`. The archive is in `RAW-WINDOWS.md`.

## Causes

- Acid Rain 378597: the Restoration set 1296629 lets Chain Heal and Healing Wave lay a Healing Rain at a healed ally. No gate asked about
  these heals, the gate of the pressed rain took 11 yd instead of the 13 the server strikes in, and the party waited 18.6 yd from the boss,
  within 13 yd and his 6 yd of body. In the wave i1903uz the shaman had also pressed Surging Totem 6 s before; which of the two rains struck is not known.
- The fight without an order: Arcane Surge calls an Arcane Phoenix 223453, which noticed the boss at 17.9 yd by itself.
- The late Volley: the first scan after a pause read a cast timer one update old, so the end of the cast looked like a stop and the spots were dropped.

The stored logs (`tables/wakelogs.txt`): the tank strikes Sentinel first in every one; Acid Rain is the first event on 35 of 3090 creatures, so it
does strike what nobody pulled, and the core's targeting stays. `tables/volleyback-logs.txt`: players are back a median of 2.1 s after the landing.

## Results

| | here | i1903vw |
|---|---|---|
| Sentinel in combat only after an order (`bosswake`) | 16 of 16 | 26 of 28 |
| party's place, yards from him: with / without rain or phoenix (`waitplace`) | 21.6 / 18.6 | 18.6 / 18.6 |
| rains pressed a minute of the ridge fight (`rains`) | 15 in 10.2 min, 1.47 | 14 in 9.1 min, 1.54 |
| stands over 5 s under `melee_gate` (`gate`) | 0 | 3 |
| Volley casts / strikes on members (`volleyplay`) | 53 / 0, 21 of them with a pause | 233 / 0 in the window |
| back after the landing, median: no pause / pause | 3.1 / 2.2 s | 3.0 s |

The return without a pause is 0.5 s over the bound (logs 2.1 s and 0.5 s more), as it was before this change.

## Not proved

- The gate `set_rain` refused no heal in this wave: the place alone kept the rain off the boss.
- Server stalls (`tables/stalls.txt`, `tables/worldticks.txt`): besides the seven pauses, world updates of up to 2.65 s at 12:09:09 to 12:09:17, 2510 updates in the minute to 12:09:27 and 704 in the
  minute to 12:10:29, against 6900 to 20500 in the others, while the host's load rose from 40 to 82. The cause of the load is not known.
- Raging Squall 1235635 struck 4 parties in about 27 casts (`tables/squall.txt`; 0 in about 72 of i1903vw). bk, dl and fl stood still in the world updates of 2.0 to 2.5 s in
  that minute. In dj the updates came 0.3 to 0.5 s apart: the shaman stopped 5.0 yd from its own spot, and the other two were hit clear of every spot the
  bots had stored. The likely reason, not shown by a row: the script stores the spots as the cast begins, the bots at their next scan, and the tank ran between the two.
- fj: Subtlety stepped to the boss 0.3 s after the tank's first blow from 43 yd and died to his swing (940000) before the tank had him.
- All deaths of the wave: `tables/deathsall.txt`, `tables/deaths.txt`.
