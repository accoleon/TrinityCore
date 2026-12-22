# i1903fz: The Hoardmonger 241812 - Bonespikes, Rotten Mushrooms and who soaks them (item 1903)

Offline: logs, archives, a replay, a clean boot. No party was staged, so nothing here shows the bots doing it.

- Two server values were off the logs and are fixed: the Bonespikes (a solid wedge of wide spikes, now a loose field over the slam's whole cone) and where Rotten Mushrooms land (6 to 12 yd from a member, now anywhere in the room).
- Two causes on the party's side are fixed: a soaker's walk ran straight through spikes, and the tank took only mushrooms within 12 yd.
- In the replay the fights with a death fall from 431 to 274 of 1000 (mean of five curves). They do not reach the references, where nobody dies: what is left is Toxic Spores still ticking when a bellow lands.

## 1. Ledger (`ledger-ref.txt`, `soakers.txt`, `ledger-ours.txt`, `spikes-ours.txt`)

Every cached kill at +20 and more (five), against our 108 pulls up to the first death. **Ours are archives of builds before the fixes merged here** (i1903dh, dj, dm).

| | references | ours | whose |
|---|---|---|---|
| Toxic Spores 1234846, stack-ticks a mushroom | tank 1.1-1.4, the four together 0.8-2.3 (median 1.13), all 2.1-3.4 | ticks a minute: tank 1.1, Resto 2.2, Feral 3.7, Arms 3.6, Outlaw 3.3 | play: our tank ticked least, theirs most |
| Toxic Spores, first tick, radius, 12 s timer | at the touch | at the touch | server, equal |
| who touches | tank 47%, healer 26%, all dealers 27% | - | play |
| yards the toucher walks, 50% / 90% | tank 20 / 33, healer 22 / 31, dealers 17 / 34 | tank at most 12 by rule | play |
| Spoiled Supplies hits a wave | 2.7-2.9 | 3 targets, about 2.0 a minute each | server, equal |
| Putrid Burst 1245593 | 0 in every kill | one wave in 4249 s | play, equal |
| Bonespiked 1235405, hits a minute after the first slam | tank 0-5.5, others 0.1-2.3 each | tank 12.0, others 1.5 each | server (places, size) and play (the walk) |

A Bonespiked hit and one stack of Toxic Spores are the same size. No Warcraft Logs kill was newly fetched: these are the kills already in the cache.

## 2. Server values

**Bonespikes** (`places.txt`, `spikes_video.py`). 138 hits in 11 kills: 130 lie within 60 degrees of the slam's facing, 8 between 60 and 75, none beyond, although members spent 5776 member-seconds there. The client's cone is 120 degrees. The Outlaw's video of 26582959 shows about 37 small spikes, nearest neighbours about 3.7 yd apart, out to about 38 yd. 161 hits fell on 149 casts, so a stay rarely lasts to a second tick: contact about 1 yd. Ours planted 18 with a contact of 4 yd (a sphere counts the unit's 1.5 yd reach on top of 2.5) within 20 degrees: a solid wedge.
Now about 40 on rings over 120 degrees, contact 1 yd (a cylinder, which tests the unit's own place). This makes the spikes easier to walk between and puts them under more of the room.

**Rotten Mushroom 1234740** (`places.txt`, `touches.txt`). 132 touches: 7 / 18 / 28 yd from the room's centre (10 / 50 / 90%), centred on the room and hardly on the boss (3.6 +- 2.3 yd toward it when it stood 21 yd off). The nearest member was 12.9 yd away in the median; a mushroom 6 to 12 yd from a member would show 7.1. Now drawn evenly over a disc of 31 yd, on ground a walk reaches. **This makes the fight harder**: the four walk about 170 yd for mushrooms instead of 80.

## 3. What our bots did at the spikes (`spikes-ours.txt`)

63% of the tank's stays on a spike and 65% of the others' began while a soak order walked the member to a mushroom. Soaking goes before the hazard escape, rightly (12 s or a burst), and the walk was a straight line. `BotGroundWalk` now finds a way round lasting areas for any soak walk; the end inside an area is still reached. In a drawn field it meets 0.004 spikes a yard for 0.055 straight, for 2.5% more way (`field.txt`); the replay counts 0.018, nearer the references' one hit in 45 yd.

## 4. Who soaks: the rule in `BotSoakPlanner`

For a party of five and a touch circle with `prefer_low_aura` (today only the Rotten Mushroom row; raid fights keep the old order):

1. The tank clears the circles it reaches one after another, nearest first, 1.5 s before each ends, up to 6 stacks, from half health up. A circle on its way is kept for it for 2 s, then anybody free takes it.
2. The others: the lowest of (stacks it would carry) / (health squared) + 0.03 a yard.

## 5. Replay (`run.py`, `replay.txt`; `soak.py` walks the mushrooms out, on top of `../i1903ft/replay.py`)

Fights with a death in 1000, 3000 fights a cell, seeds the rule was not chosen on. Rallying Cry counts 17% in every row.

| | 26582959 +24 | 22980036 +21 | 27596246 +25 | 27681167 +23 | 27700909 +22 | mean |
|---|---|---|---|---|---|---|
| **before**: old server, old rule | 567 | 254 | 689 | 249 | 397 | **431** |
| server values fixed, straight walks | 530 | 159 | 707 | 165 | 389 | 390 |
| + walks round the spikes | 450 | 106 | 616 | 111 | 326 | 322 |
| + mushrooms shared as the references share them | 440 | 94 | 633 | 105 | 345 | 323 |
| **after**: + the new rule | 378 | 64 | 569 | 73 | 284 | **274** |
| best of 32 assignments in hindsight (900 fights) | 74 | 57 | 89 | 51 | 51 | 64 |
| no mushrooms, no spikes | 73 | 62 | 88 | 51 | 48 | 64 |

First deaths on the first curve, Resto / Feral / Arms / Outlaw: 311/145/105/20 before, 207/138/51/11 after.

- **The replay is harsher than i1903ft's** (239 there, 270 for the same code here with 900 fights, 567 with the mushrooms walked out). Compare rows of this table only.
- The perfect assignment knows whom the later throws hit, so part of its gain cannot be had by any rule. It shows that the room between 274 and 64 is in which stacks meet which hit, not in fewer mushrooms.
- `variants.txt`: the cap, the slack, the walk's weight, cures and the next bellow in the cost, holding touches for the bellow, and the order of the dispels move the mean by 16 or less. A longer hold for the tank (6 to 8 s) gives 235-252 but lets a mushroom burst in 2 to 11 of 100 fights; the references never do. Not taken.
- **Standing**: five layouts, from all at the boss to the healer 30 yd off, give 265 to 277. Nothing changed. The references' members stand 5.5 yd from the boss in the median. Ours stand 9.5 yd from one another and 33 yd from the healer (`ledger-ours.txt`), inside heal reach.
- Pile order: the references take the nearest unused pile 33 of 33 times (`../i1903fc`); not changed.

**What is left**, the after row without one source: without the bellows 41, without Toxic Spores 60, without Spoiled Supplies hits 219, without Bonespikes 252. A bellow and Toxic Spores together cause nearly all of it; either alone is survived. Stacks from touches later than about 7 s after the supplies still tick when the next bellow lands (about 19 s after them).
Sharing the mushrooms as the references do saves nobody in the replay, so what keeps their members alive is not who soaks. Healing into the bellow is the open suspect (`slice/i1903fs`), not shown here.

## 6. What this cannot show

- The model's walking speed, start and touch distance are assumptions, as is the old field's 0.10 spikes a yard. The tank does not die in it and is taken to stand at 65% health; at 85% the after mean is 242. Fortifying Brew therefore has no effect in any row.
- No curve is truly held out: the family of rules was picked while looking at all five. Only the seeds are fresh.
- The tank walks about 240 yd for mushrooms and the boss follows it. What that costs in damage or in the bellow's and slam's direction is not modelled.
- Whether the client draws the smaller spikes at the server's places was not looked at.

## 7. Checks (`checks.txt`)

Clean boot; offline tests 738425 assertions in 539 cases pass (new: `BotGroundWalk.cpp`, the party's touch circles in `BotSoakOrders.cpp`); `DBErrors.log` and failed `Validate()` lines: none that the `i1903ft` boot does not have (three waypoint lines carry a GUID other boots also print). The walk's test found that the search gave up whenever its end lay between grid points; fixed before this replay's numbers for `field.txt`.

## 8. For one later combined party run

| number | command | expected |
|---|---|---|
| Bonespiked stays | `python3 spikes_ours.py DB:RUN` | tank well under 12 a minute, most stays one tick |
| the walks | `sqlite3 -readonly DB "SELECT json_extract(payload,'$.around'), count(*), sum(json_extract(payload,'$.inside_yd')), sum(json_extract(payload,'$.straight_inside_yd')) FROM event WHERE feature='encounter' AND type='soak' AND payload LIKE '%\"walk\"%' GROUP BY 1"` | yards inside far under the straight line's |
| who soaks, how far | `python3 ../i1903fc/ours_soaks.py DB:RUN` | the tank about 40%, walks over 12 yd among them |
| Putrid Burst, ticks a minute, first death | `python3 ledger_ours.py DB:RUN` | no burst; the tank's Toxic Spores ticks above each dealer's |

`kills.json` is `uv run --with click --with rich --with zstandard python ../i1903ev/refkills.py kills.json 14`; `run.py` and `variants.py` need `uv run --with numpy`.
