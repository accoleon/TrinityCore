# The way The Hoardmonger to the Sentinel of Winter, route 23320902 at +20: gathers split beside a fight
This directory is the set of slice i1903pn made from cca1e0fb189d; the files one level up belong to an older set of the same name.
Played build: 63e083074b95, eight keys from the entrance, one wave. Compared with the four keys of `../../i1903pd/way`.

| | log | before (4 keys) | this wave (8 keys) |
|---|---|---|---|
| seconds of the way, median | 434 | 702 (3 keys reached its end) | 612 (539 to 1092) |
| creatures at once, median | 7.8 | 6.0 | 7.3 |
| deaths a key on the way | 0 | 5.5 | 3.2 |
| to The Hoardmonger, seconds, median | 232 | 338 | 326 (226 to 737) |

| cause | proof | state |
|---|---|---|
| beside a fight a given gather was cut to what the projection allowed | `gather-decisions`: 22 / 23 / 24 / 25-27 and 32 / 33 / 34 before; whole in all eight keys now, but for 32 and 33 in key 7 (cut by the spare rule after two lost fights) | fixed |
| a gather let go before its first fight stayed done, its packs came one by one | before: key 1, 12-16; now: key 7, 28-31 begun at 1276 and again, whole, at 1297 | fixed, one case |
| the meeting place was not tested against patrols | `third-gather`: `patrols` of the `meets` rows | changed; the patrol joined on the draw instead (keys 2 and 7) |
| a Terra Rumbler left over is hardly struck once the next fight begins | `leftovers`, `third-gather-damage`: key 4, projected 7 s, lived 56 s, two Rumblers strike together, one dead, then all; at the Sentinel in 6 of 8 keys (0 of 3 before), projected 4 to 36 s, lived 20 to 124 s | open |

Fights lost by the whole party: 8-10 in key 5 (patrol 11000565 joined), 22-27 in keys 2 and 7 (patrol 12195065 joined), 22-27 in key 4 (two Terra Rumblers), the recovery of key 7,
and the Sentinel in keys 1, 6 and 8. `play` ends at second 1400; the archive is the later copy of the same run, in which every key reached the Sentinel.
Stage: `readers/mkstage.py`. Readers take the unpacked archive; `way.py` and `split.py` need `uv run --with click --with rich`.
