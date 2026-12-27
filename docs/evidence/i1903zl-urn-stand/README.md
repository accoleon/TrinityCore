# i1903zl-urn-stand

Den of Nalorakk +21, route log-22980036, 14 keys (aa..an) to 560 s, build badcd69caffc. Compared with the slice's first wave
(`i1903zl-carried-draw`) and the set i1903yx. Seconds of the key, medians (keys that have the moment in brackets).

| | log | i1903yx | wave 1 | wave 2 |
|---|---|---|---|---|
| second gather's last kill (last kill before the carried pack is struck) | 184 | 210.7 | 201.2 | 202.2 |
| draw of the carried pack begins | 198 | 242.5 | 206.4 | 222.7 |
| first blow on the carried pack | - | 250.3 | 228.4 | 236.3 |
| that blow after the last pool landed | - | +2.3 | -5.5 | -4.1 |
| offering 11000453 had | 209 | 261.7 | 245.0 | 257.2 |
| 11000453 after the draw begins | 11 | 20.1 | 30.8 | 34.5 |
| last urn filled | 226 | 271.5 | 262.4 | 262.2 |
| last urn after the last offering, median / worst | - | 7.0 / 30.2 | 8.8 / 28.7 | 5.8 / 14.6 |
| gate done (`floor_ready`) | - | 276.5 | 266.8 (13) | 269.4 |
| The Hoardmonger pulled | 238 | 286.6 | 278.3 | 289.7 |
| The Hoardmonger dead by 560 s | - | 532.8 (14) | 515.6 (12) | 514.3 (10) |
| deaths to 560 s | - | 2 | 8 | 9 |

The second wave is worse at the pull of the boss: 11 s on the median, five keys more than 20 s behind it.

## Why the draw begins later

- **Barrel of Apples 245716 refused (ac, ak, am; no key of the two older sets).** `BotGateRules::CoveredReach` now adds both combat reaches to
  the click's range when lasting ground lies under the object. That holds for a click on a creature. The barrel's click spell 1239300 opens
  the gameobject beside the creature, and the core measures a gameobject without the combat reaches: ac clicked from 6.7 yd, five refusals in
  1 s, `gave_up`. The offering is missing at the last kill, two are wanted then, and the pack stands beside one only: `GathersPack` is false until
  both pools have landed. The draw begins 28.7, 31.9 and 28.9 s after the last kill (ac waits 12 s of it for the patrol 11000565 as well).
- **The puller stands before the pack until a pool's end is known (point 3).** aj, ae.

## Keys pulled more than 20 s after the median (289.7 s)

- **aa 539 s**: wipe at 77-84 s in the first gather of 18; the second gather stands at 388 s.
- **ah 378 s**: the patrol 11000565 noticed the puller that stood waiting at 242.3 s; the leg of the Matriarch 11000551 was skipped (`no_way`);
  the pool 11000498 broke off 4.2 s in (251.8 s) and was fished again only at 346-358 s, after that fight. Two deaths in the second gather (159, 160 s).
- **af 353 s**: the leg of the Matriarch 11000551 was skipped (`no_way`, 10 s held by the patrol 11000565, 238.3 s). Taken as a pull of its own at
  261 s; the Blood Beast woke the Spirit of Hunger 11000593 at 266.9 s. The gate was done at 277 s, that fight at 348 s.
- **ag 334 s**: the second gather took 95 s from its stand, deaths at 183 and 209 s, then the recovery to 260 s.
- **ai 321 s**: the draw began at 237.8 s while a creature of the second gather still lived (to 245 s): both pool errands cancelled `busy` at 243.8 s
  (`CarriedFights` answers true for any gather under way), 11000453 cancelled twice (`window_closed`, `busy`), had at 301 s.

No key of wave 1 skipped a leg of the carried pack. Whether a change of this build leads to the skips of af and ah was not found.

## The points

1. `InstanceBotInfo.h`: 118 of 1,856 `.d` files name it, `InstanceScript.h` 1,460.
2. The pack's place is clear of all open urns in every key (`beside_spend` 0); the worst wait at the urns falls from 28.7 to 14.6 s.
3. No pool use was broken by the puller's own strike. In ah it struck at 258.0 s all the same while it waited (`peace_waits` at 256.4 s): the Death
   Grip reached 38.9 yd, farther than the 30 yd `AtPack` counts with, and the draw was not held by `PeaceWaits`.
4. Not met: 34.5 s. The member's way is long: round the north (ad, aa) or back round the west (ac, an), 20 to 30 s each. `graze` let two walks go on.
5. Not met: Shadow Dance goes out between the draw and the stand in 6 of 14 keys (aa, ad, ah, aj, al, am; wave 1: 3). In all nine cases the window of the first gather had
   no `fight_over` row before; in none of the eight keys that had one did it go out. `KeptForWindow` returns at the first window that names the
   spell when that window does not keep it, and does not ask the next one. Read in the code, not tested.
6. No sleeping creature woke by a knockback; `thrown_far` moved one member (ah, 464 s).

`report.md` is `mplus-run report` over the three sets, `gate-times.txt` the per-key seconds, `details.txt` the rows behind the points.
