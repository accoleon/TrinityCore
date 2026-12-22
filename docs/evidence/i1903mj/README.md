# i1903mj: full keys on landing 21

Den of Nalorakk, build 4e9c0cc22f70, run_id 3, eight parties at once, one wave. aa ab ac: meta group +20; ba bb bc: meta group +24; ca cb: old group +20.
Reference: Warcraft Logs nMqTCFLx9XH31vG6#14 (+24, 1822 s). `accept20.txt` / `accept24.txt` judge boss casts, timing and damage taken against
Rq8vjW6TXLaMwYPA#1 (+24): `mplus-compare accept` needs a stored `mplus-ref` run and nMqTCFLx9XH31vG6#14 has none.

Not as staged: `bot_gather_incoming` was not emptied. It held the 27 migration rows (`wcl:`) and no learned row.

| key | finished | deaths tank/healer/dealer | wipes | forces of 729 |
|---|---|---|---|---|
| aa +20 | 2177 s | 0/0/1 | 0 | 824 |
| ab +20 | 2518 s | 0/3/6 | 1 | 801 |
| ac +20 | 2643 s | 1/2/5 | 1 | 827 |
| ca +20 | 2033 s | 0/0/0 | 0 | 843 |
| cb +20 | 2163 s | 0/0/1 | 0 | 854 |
| ba +24 | no, tank walks between two gathering spawns from 548 s | 0/0/0 | 0 | 164 |
| bb +24 | no, 2 bosses in 2500 s | 0/0/5 | 0 | 808 |
| bc +24 | no, tank walks between two gathering spawns from 759 s | 0/0/0 | 0 | 243 |

ab and ac finished after the 2500 s window: they were left running until the wave closed.

- `notes.txt`: causes read in the code, with the events
- `tables/`: `keys` (part 1), `deaths`, `corrections`, `more` (gathers, draws, Spirits, shelter, route points), `spec`, `compare-24` (all eight parties
  pooled by the tool), `accept20`, `accept24`, `perf`
- `readers/run.sh DB 3 WORK` writes the tables from the archived database
- `RAW-WINDOWS.md`: raw files and md5
