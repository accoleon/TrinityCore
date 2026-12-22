# Den of Nalorakk +20: The Hoardmonger's death to Sentinel of Winter

Two waves of eight parties. Stage: `den-key20.stage --suffix xa..xh` / `ya..yh`, then `after-hoardmonger.stage` /
`after-hoardmonger-2.stage` once every keystone runs. Window: 1200 s from `.bots afterboss`.

| | wave 1 (f8f11b481a1) | wave 2 (07d96012b9c) |
|---|---|---|
| Sentinel pulled within 1200 s | 2 of 8 (924, 1118 s) | 3 of 8 (773, 813, 1154 s) |
| result of those pulls | 2 kills (205, 255 s) | 3 wipes (326, 220, 205 s) |
| Sentinel pulled later | 5 (1241-1498 s): 1 kill, 4 wipes | 1 (1289 s), cut off by the server's stop |
| deaths in the first 300 s | 12 in 5 parties | 1 in 1 party |
| Frozen Tempest hits outside the eye, in the arena | 1 in 30 storms | 3 (one member) in 17 storms |
| Raging Squall impact (1235635) hits | 16 | 8 |
| recoveries of 60 s and more | 24, mean 174 s | 25, mean 149 s |

The kill counts of the two waves are small samples of different builds; nothing here shows why wave 2 killed none beyond the
deaths listed in `wave2-parties.txt`.

The commit after wave 2 (an area's strike time, `Hazard::StrikesAtMs`) has not been run in a fight. In wave 2 the walk test and the
soaker's step looked at `LandsAtMs`, which a `cast_spots` area such as Raging Squall does not carry, so both were without effect on it.

- `encounters.txt`, `encounter-N.txt`: every boss pull, and each against the reference kill (1-12 wave 1, 13-19 wave 2).
- `waveN-parties.txt`: arrival, every death with the last hits before it, hits by mechanic, potions (`readers/wave1903gt.py`).
- `waveN-route-pulls.txt`: seconds by route pull and cause (`readers/split.py`).
- `waveN-recoveries.txt`: each recovery with its states and the stretches without a damage row (`readers/holds.py`).
- `waveN-squall-impacts.txt`: each impact hit, the member's soak order and its first and last warning (`readers/dies.py`).
- `waveN-frozen-tempest.txt`: orders and outside hits of each storm (`readers/tempest2.py`). It counts 41 hits for wave 1: 40 of them
  are on members already outside the dungeon, on whom the aura ran on.
