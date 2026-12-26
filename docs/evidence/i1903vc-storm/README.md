# i1903vc: the storm on the ridge of Den of Nalorakk (item 1903)

One wave, +21, 14 parties placed before the first key began: 7 of route blood with the passage (without the change of its first gather), 7 of log-22980036. Played commit 821b3776c77 to 640 s. Head f15c30bac93 adds one
rule that was built and unit tested but not played. **The acceptance failed**: six keys had a death before Sentinel of Winter, four of them a whole wipe.

## Why a draw paused in one key and stopped in another

Not the route. `BotShelterPlan::PausesDraw` pauses while legs are left and a shelter is in time; `SeeksInGather` stops when nothing is left to draw. Whether legs are left was settled 6 to 12 s earlier, where the draw waits
before the pack of the Avatar of Determination (`jail_wait why=hazard`): it goes on with 13.0 s and more to the storm at 37 to 38 yd from that pack, and holds with 12.9 s and less (`tables/holds.txt`, `jail-hazard.txt`).

In the logs (`tables/storm-logs.txt`) four draws on the ridge met the storm: one goes on through it to The Winter Squall's ring and arrives 5 to 6 s into the wind, two end in a shelter with 14 to 15 creatures and fight there, one waits
about 12 s. So "a draw ends in a shelter within reach" holds for two of four. The fight goes on in the shelter in all of them.

## What changed in the code

- `BotShelterPlan::DrawsThrough`, `BotShelterOrders::DrawsThrough`: the draw goes on when the walk over the legs left to the stand's own shelter ends by the storm (4.5 s late allowed to a puller with 80 % health).
- `BotPassageRules::LiesBehind`, `BotPassageOrders::PassedBefore`: a shelter behind passed creatures is no member's own to take; it takes the tank's.
- `BotShelterPlan::HoldsParty` (not played): the same while the tank has no shelter at all.
- `WalkWaited` of 4da33efb9ba, code and unit case.
- `BotStageMgr`: groups that enter an instance do so side by side, and no key plays while another party is still placed.

## The wave

| | i1903tl | i1903uq | i1903ur | this wave |
|---|---|---|---|---|
| log-22980036: snow field and ridge, median s (keys) | 319 (7) | 336 (8) | 411 (3) | 344 (7) |
| blood: the same | 430 (7) | - | 381 (10) | 343 (2 of 7 keys only) |
| storms in which members took different shelters | 3 of 79 | 2 of 32 | 13 of 76 | 3 of 57 |
| keys with a death to 640 s, before the boss | 2 of 14 | 1 of 8 | 5 of 14 | 6 of 14 |
| of these blood / log-22980036 | 1/7, 1/7 | -, 1/8 | 4/10, 1/4 | 5/7, 1/7 |

The ridge's draw paused in 11 of 13 keys of i1903ur and in 0 of the 12 keys of this wave that came to it. No party had a gap of 1000 ms; i1903ur had 167. World update: median 1 ms, p95 32 ms, longest 232 ms.
The blood median counts two keys, the ones that were not held up by a wipe: it is no proof that the time is met.

**The times above are not a valid comparison.** 5 of the wave's 11 minutes had 3594 to 8021 world updates, against 11895 and more in the others; a neighbouring wave lost its minutes at 3273 to 8366. Too many waves
played on the host. The limit of 8500 updates is read off that neighbour, not given by the server. Without the keys of which more than 10 s of a part lie in such a minute (`readers/starved.py`, `tables/starved.txt`):

| median s (keys left) | i1903tl | i1903uq | i1903ur | this wave |
|---|---|---|---|---|
| log-22980036: snow field | 153 (1) | 176 (4) | - (0) | 159 (5) |
| log-22980036: ridge | 161 (7) | 142 (8) | - (0) | - (0) |
| log-22980036: both | 322 (1) | 314 (4) | - (0) | - (0) |
| blood: snow field | - (0) | - | - (0) | 153 (2) |
| blood: ridge | 196 (7) | - | - (0) | - (0) |
| blood: both | - (0) | - | - (0) | - (0) |

So neither the wave's ridge times nor i1903ur's 381 s say anything about the code. That the draw no longer pauses is read from its orders, not from a time.

## Why route blood wiped

With the passage and without the first gather's change the route plans 721 of 729 enemy forces. The forces lane (`BotForcesOrders`, row `plan result=added missing=8`) then adds the pack 12195007 (four Curious Yearlings, one
Territorial Matriarch) to the snow field's big gather: 22 creatures instead of the 17 of i1903ur, in all seven keys (`tables/first-gather-creatures.txt`). ca, cc and cg wiped there at 85 to 98 s, the tank first, by melee
of the Territorial Matriarchs and Thornclaw Gatherers. i1903ur, with 17, had none in ten keys: 3 of 7 against 0 of 10, p 0.05. The
added pack is proved; that it alone made the wipes is not: 46 of the seconds 20 to 100 of every key lay in the wave's most starved minute. Five of i1903ur's blood keys had 49 to 80 such seconds there and no wipe (3 of 7
against 0 of 5, p 0.20).

## Still open

- cm: a patrol held the tank for 8 s without a shelter in time; the Elemental Shaman ran on alone and died at 329 s, the Arms Warrior took the shelter 103 yd back. `HoldsParty` answers the choice of shelter, not the hold.
- cd: the tank stood 28 yd short of The Winter Squall through a whole storm (11 ticks); the Subtlety Rogue died at 322 s. The cause is not proved.
- ce: the healer died at 150 s, 46 yd from the tank; the party wiped at 307 s in a gather that held the pack of the Avatar beside the snow field's.
- The passage waits for the storm when the last creature dies too late for the walk (about 21 s are needed): `walk_on` already starts by the projected death. Nothing was changed.
- log-22980036 reads 25 s longer than i1903tl's (p 0.46), with every ridge in starved minutes: not judged.

Archives: `RAW-WINDOWS.md`. Readers: `readers/`, tables: `tables/`. `den-of-nalorakk.guide.patch` is the guide the wave ran.
