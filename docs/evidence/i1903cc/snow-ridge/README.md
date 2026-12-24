# Den of Nalorakk +24 after The Hoardmonger: the snow field and the ridge

Eight staged keys a wave (`../after-hoardmonger-key24x8.stage`: `cleared 3207` with a `keystone` block), read for 700 s from the keystone's start.
Compared with the stored sets lq9 to lq12 in the same window and with six logged +24 runs (Warcraft Logs, `REFS` in `readers/common.py`).

| wave | run_id | build | wipes in snow and ridge | deaths there | snow minutes |
|---|---|---|---|---|---|
| 3 | 6 | 82ec6143edd | 2 | 32 | 74 |
| 4 | 7 | 0691ac3ddf4 | 5 | 28 | 72 |
| 5 | 8 | dc95c23fdd8 | 4 | 27 | 73 |
| 6 | 9 | 7ae5db17cc0 (head) | 2 | 24 | 73 |

Waves 1 and 2 had defects in the staged start (the Rogue left for a far Warding Incense, a member on a flight path) and a server crash in wave 1; they
are not measured.

`tables/`: `compare-*` (wipes, deaths, hits a minute, permutation tests), `deaths-by-cause`, `freedom-and-wind` (Glacial Tomb and Harsh Winds),
`fartomb` (tombs beyond 8 yd of the Avatar of Determination), `wardref` and `long-wards-run8` (Rumbling Ward), `matriarchs-logs` and
`first-snow-minute` (Territorial Matriarchs fought together), `patrol-splits-party` (the patrol 12195065 between tank and party), `avatar-fights-run6`.
`readers/`: run with `uv run --with click python <reader>.py <run_id>`; `common.py` holds the paths.
