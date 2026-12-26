# Snow field and valley of route blood at +21: causes, two corrections, one wave

Slice `i1903sr` from 32869a891df. The wave ran on 21bcd8682a2 and fails the check (below).

## What the archive of i1903sg-plus21 and 15 logs show (`tables/summary.txt`, `tables/field/`, `tables/causes.txt`)

`readers/field.py ROOT OUT ARCHIVE=NAME` writes one file a key and a log from the valley's first blow to the ridge's: every creature with first
blow, death and damage taken, draws, creatures in the fight and damage by 10 s, positions of the members by 10 s, every cast. The logs are the
15 of the dungeon's data file with the places' seconds: seven at +24, 22980036 at +21, seven at +20. A stored log above +20 without them
(27700909, 27681167, 27596246) is not read. Out of the way of this table: the walk from The Hoardmonger to the valley.

Snow field, median of the eight keys (second 0 its first blow; log 22980036 ends at 166):

| stretch | s |
|---|---|
| first gather (chain 1160) to its last death | 144 |
| nobody fought: Harsh Winter's shelter, then a patrol waited for | 21 |
| the three Frostfangs of route pull 24 (12195064, 12195062, 12195063) alone | 54 |
| walk to the ridge | 26 |

- The big gather is as fast as the log's: the same draws, 20 to 22 creatures at most, last deaths at 132 to 148 s (ad 205) against about 150.
- The loss is the three Frostfangs fought alone at about 1 M a second: 75 s with the gap before them. They are not in pull 1160, so the
  controller asks for them beside the dying gather. In key af it asks first at +120.7 s and is refused `24:wind`, then `shelter`; the next pull
  waits 5 to 12 s for the patrols of the Glacial Revenants 12195069 and 12195070.
- The logs: 27217303 (+24) strikes them 2 s after the Frostfangs 12195059-61, before the Avatar; route blood's own log 26968381 strikes route
  pulls 23 and 24 at 771-776 and 777-778 s. Eleven of the 15 routes read from logs hold them.
- The shelter in the draw (`pause`, 15 to 16 s from +35 to +45) is in every key and does not make the gather slower than the log's.
- Open: ab (136 s) and ae (78 s) between the Frostfangs and the ridge. Rows of these stretches: `shelter.target` / `arrive`, `chain.member_wait draws`,
  `approach.detour` and `blocked`. Cause not read.

## The cut of the valley (`tables/valley-decisions.txt`)

The forecast was wrong. In six of eight keys (ac to ah, all three cut ones) `PresentDamage` took a quarter of the party's damage off for the whole fight,
because a dealer was in `Gates.Away`. In ac the Rogue had used the boon 12 s before the decision, and every member struck again within 35 s of it in
all keys. With it the forecast kill was 102 to 183 s, and 80 and 104 s in the two keys without it. ac was forecast 179 s and stayed whole only
because its spare seconds were 19. The five whole gathers had no death. A second, smaller error stays: a boss fight at 2.4 creatures
is learned into the same curve and lowers its exponent (0.70 to 0.59 in aa), which the next gather puts back.

## Changes

- `BotGatherProjection.h`, `BotGatherCapacity.{h,cpp}`: a dealer out on an errand is missing until its return (`ReturnSec`: its run back, and the
  longest errand there and back while the order is open), not for the whole fight; later parts of a cut gather have everybody. New fields
  `away` and `away_s` in `Group.pull.capacity`. Whether the valley is then left whole is not shown: no decision was replayed.
- `snow-field-gather.patch`: route pull 24 is part of pull 1160. The slice's `bots_2_data_bot_dungeon_guides.sql` is compiled from the patched
  guide; `dungeon_guides/` itself is not edited, so the patch has to be applied there before the next compile.

1748 unit tests pass (`tables/tests.txt`).

## The wave: 14 parties, staged as The Hoardmonger dies, read to second 700

`set.stage` (`readers/make_stage.py`: `cleared 3207`, `pulls_done 8`, `dead 11000640`, the median cooldowns of the eight keys of i1903sg).
`readers/wave.py` (`tables/wave.txt`; the eight keys of i1903sg in `tables/wave-sg.txt`), `readers/field.py` (`tables/wave-summary.txt`,
`tables/wave-field/`), deaths in `tables/wave-deaths.txt`.

| check | i1903sg, 8 keys | this wave, 14 | result |
|---|---|---|---|
| median snow field fight, at most 180 s | 216 | 222 (at most 180 in 2 keys) | fail |
| median out of combat, at most 20 s | 31 | 34 | fail |
| the three Frostfangs struck inside the gather, 12 keys | 0 | 8 by the gather's last death, 6 within 58 s of the first blow | fail |
| valley at most 110 s, 12 keys | 4 of 8 | 10 | fail |
| chain 1100 not cut | cut in 3 of 8 | cut in 0 | pass, see below |
| 13 keys without a death, no wipe | 3 of 8 (whole key) | 9 to second 700, 12 up to the ridge; wipes rb and re | fail |

Snow field:

- Chain 1160 takes route pulls 17-24 in all 14 (10 of 10, 24 creatures, no cut). The gather ends before its last pack in the eight keys where the
  Frostfangs are struck late (+156 to +254 s) or after the main gather: stop `shelter` rc, rf; `timeout` ra, rl, rm; `tank_health` rk; rj and rn
  end with 3 dropped and no stop row. Frostfangs in the gather from +50 to +58 s: rb, rd, re, rg, rh, ri.
- Unplanned: the Glacial Revenants 12195069 and 12195070 join the gather in ra (+61 s), rb (+55), re (+52), rg (+54), rh (+51), rk (+191), by
  their own aggro on a member (`engaged` with a victim, not in a pack, no `area_hit`, no pull order; inferred). Both wipes (rb 179 s, re 231 s of
  the key) are of keys where they joined early. Curious Yearlings 12195042 and 12195043 join 13 keys at +8 to +19 s (not rj), as in i1903sg.

Valley: whole in all 14 (6 of 6 pulls, 17 of 17, parts 1). Nine decisions have `away` 1, `away_s` 28.6, forecast kill 99 s; five have `away` 0,
94.5 s; spare 20 to 21 s; no death in the valley. This wave does not show that the correction prevents the cut in a whole key: the staged parties
have Bloodlust ready at the valley (the whole keys are sated), and the forecast here reads `d1` 1.03 M and `aoe_exp` 0.45 where i1903sg's first
decision row reads 0.61 M and 0.62.

Deaths (15, second of the staged key): rb 179-191 five, wipe; re 231-245 six, wipe; after the ridge's first blow: rc 639 Holy (Raging Squall;
Divine Protection and Divine Shield ready), ri 660 Arms (Sentinel of Winter; Die by the Sword, Sacrifice, Lay on Hands ready), rl 529-530
Elemental and Subtlety. In rb Blessing of Sacrifice stood ready at the Blood Death Knight's death.

Not measured: the walk from The Hoardmonger, the cost in seconds of each join, why the chain's time runs out, whether a whole key differs.
