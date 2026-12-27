# Every damage dealer strikes a kill-first creature until it is dead

Den of Nalorakk +21, route `log-22980036`, first pull to the second gather's end, 28 keys a side. The change: `f56655dc90b` on `1fcb03fa0b1`, one server.
The base: the stored keys of `i1903xz-defensive-pair` (`784738e4d31`, two rounds of 14). The sides differ in code besides this change, in parties a
server and in host load (47 to 81 here, 18 to 34 there).

| | base | change |
|---|---|---|
| Starvation Effigy, life, median / 90th percentile | 6.77 / 12.81 s | 5.27 / 8.41 s |
| Insatiable Hunger finished, a key | 1.68 | 0.46 |
| Spirit of Hunger, life, median | 45.62 s | 45.63 s |
| first pull to the second gather's end, median | 174.4 s | 176.1 s |
| second gather, median | 94.5 s | 95.5 s |
| party damage, median | 2.93 M/s | 2.91 M/s |
| deaths | 1 | 0 |
| falls below 40 % / 25 %, a key | 1.14 / 0.07 | 1.18 / 0.11 |
| threat turns, a key | 4.75 | 4.25 |

By key, permutation: mean effigy life 7.30 to 5.56 s, p 0.00005; finished casts p 0.00005. The other rows were not tested.

Only the Starvation Effigy of the guide's list stands in these two gathers. In the whole keys of `i1903ye-plus21` the others appear first at key second
614 (Terra Rumbler), 633 (Glacial Tomb), 890 (Fractured Shivercore), 1108 (Magma Totem) and 1280 (Volatile Totem): planner tests alone cover them here.

`kill_first_kept_off` counts changes of the reason, not seconds; `none` is a dealer back on one.

- `tables/keys.txt` (`readers/effigy.py`), `tables/onit.txt` (`readers/onit.py`), `tables/align-*.txt` (`mplus-compare align --on 245567`, the first effigy),
  `tables/tests.txt`, `tables/wave.txt`; `wave.stage` and `readers/wave.sh` play it.
