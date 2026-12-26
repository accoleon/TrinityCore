# The way past the avoided pack and the ridge, route `blood` at +21

One wave of 14 parties on 511e212f4b0, from the snow field's last two pulls (`set.stage`, `pulls_done 22`) to 760 s.
**The check fails**: the pack the guide avoids was woken in one key (sc). The correction for sc is cfd9a7b4f99; it is built,
unit-tested and booted, and **no key was played on it**.

| check | wanted | wave (511e212f4b0) | |
|---|---|---|---|
| avoided pack (12195066, 12195067, 12195068) fought | 0 of 14 | 1 of 14 (sc, 237 s) | fail |
| at most two Glacial Revenants in the ridge's fight | 12 of 14 | 14 of 14 (one each) | pass |
| wipes | 0 | 0 | pass |
| keys without a death | 13 of 14 | 13 of 14 | pass |
| median first ridge blow to Sentinel of Winter's pull | 150 s | 147 s (136 to 167) | pass |

World update diff while the keys ran (`tables/tick.txt`, 219 samples): median 1 ms, p95 26 ms, max 176 ms.

## What this wave does not show

- **It is not a like-for-like comparison with the wave before** (5 of 14 keys woke the pack). Code, guide and stage changed together.
  That stage skipped pulls 23 and 24, which gave its parties a walk from the entrance past the pack that whole keys do not make. Of 8
  whole keys of an earlier set, 1 fought the pack (`tables/joins-whole-keys-sg.txt`): 1 of 14 is not a shown improvement on that.
- **Most new rules hardly ran.** Tank keeps a struck shelter (`struck`): 0 orders. Way back to the tank (`back`): 1 order (sc, Elemental,
  272 s). Least margin's own way: 2 rows; `blocked_straight`: 0 rows (4 in the wave before). A waiting tank led out by a Frigid Mauler that
  does not fight: not met in the wave. Their proof is the unit tests and the older traces.
- The readers' first ridge blow leaves out a Glacial Revenant fought south of y -5400, because the walking pair now belongs to
  pull 24. Every such fight of this wave began south of y -5432, outside the readers' window, so no number here depends on it.

## Who woke the pack

- `keystone/blood` has no passage at this pack, so none ran and none was refused; Shroud passages there belong to other routes.
- Wave before (kc, ki, kk, km, kn): the tank, by its place, 14 to 16 yd from Revenant 12195068 (`tables/joins-tk.txt`). In kc, km, kn it left its
  shelter for a Frigid Mauler that did not fight yet; in ki, kk the way search named no creature and the walk went straight.
- This wave, sc (`tables/sc-tank-226-237.txt`): a strike took the tank's shelter at 232.1 s. The shared choice was shelter 5. `Pick` then dropped
  the list of creatures the walks wake (already weighed for shelter 5), and the second choice took shelter 6, 51 yd off
  beside the pack. cfd9a7b4f99 weighs a changed choice with that list again.
- The walking pair 12195069, 12195070 woke in most keys of the wave before; reference log 26968381 kills it before the ridge. The guide patch
  puts it in route pull 24. All 14 keys killed it before the ridge.

## The logs

- 11 of 18 cast Shroud of Concealment on the way, 10 to 38 s before the first ridge blow, all by the Rogue; 7 do not. They pass on the west side.
  Nearest member 22 yd, median 42 yd (`tables/logs-way-past.txt`). Where the patrols were then is not readable out of combat: open.
- A member over 30 yd from its tank as a wind begins is back within 15 yd in 1 to 5.5 s (`tables/logs-back-to-tank.txt`).
- A strike begun in the 8 s before a wind: **one case in 18 logs**, and that tank moved 51 yd (`tables/logs-strike-before-wind.txt`).
  The logs therefore do not support the rule that the tank keeps the struck shelter; it rests on the kf wipe alone.

## Deaths (`tables/deaths.txt`), both in sn

| second | member | killer | ready |
|---|---|---|---|
| 363.9 | Zuthourtsn, Subtlety, 28 yd from tank and healer | Avatar of Determination, Pulverize 1240280 (510k) after Glacial Tomb 312k | Feint, Cloak of Shadows; Blessing of Sacrifice, Lay on Hands |
| 404.9 | Zuuglorrtsn, Elemental, 8 yd from the tank | Terra Rumbler, Rumbling Ward 1296519, after Harsh Winter 523k | Lay on Hands (Astral Shift 45 s) |

The Rogue was ordered out of the strike at 359.9 s and did not move. Glacial Tomb was hitting it; that this held it is not proven. It had spent
Evasion on the Pulverize 5 s earlier. Why Zuuglorrtsn took three ticks of the wind is not traced. Both are open.

## Guide

`den-of-nalorakk.guide.patch` is against the root guide as it was when the slice's SQL was compiled. The root guide has changed since: the
patch still applies, with offsets, and the SQL has to be compiled again from the patched guide when this lands.
