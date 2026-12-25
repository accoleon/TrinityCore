# The party gathered on its tank as Glacial Tomb 1241463 lands, +20, 16 keys from The Hoardmonger 241812 to the ridge's Avatar 241869

Result: **fail**, on one condition: the seconds of route `blood`. One wave of 16 keys, build `e176b4b7b0f0`, telemetry run 3. `i1903oa`: run 5 of that set, same stage and configs.

| pass condition | i1903oa | this wave |
|---|---|---|
| two members apart at the landing, median (at most 6.5 yd) | 10.7 | 4.5 |
| widest pair, median (at most 11 yd) | 20.9 | 7.7 |
| tombs struck by one cast while 4 or 5 stand, share of the log's (at least 0.9): Black Powder / Shuriken Storm / Bladestorm / Cleave / Thrash | 0.76 / 0.71 / 0.71 / 0.61 / 0.67 | 1.06 / 1.04 / 0.98 / 0.903 / 0.99 |
| Pulverize 1240280 hits off the tank (at most 2) | 6 | 1 |
| Pulverize casts that land with no tomb standing | 66 of 81 | 59 of 69 |
| deaths to the ridge Avatar's death / of them at the ridge | 16 / 13 | 6 / 2 |
| seconds over the own log, median by route: blood | 1.06 | **1.14, not met** |
| 23320902 / 23351536 / 24460440 / 24953478 | 1.63 / 2.05 / 1.82 / 0.97 | 1.45 / 1.50 / 1.77 / 0.90 |

- `Cleave` passes by 0.003 on 21 casts of ours and 12 logged ones.
- blood: keys 1.14, 1.14, 1.14, 0.93 (before 1.01, 1.39, 1.06, 1.07). Its ridge took 116.5 s in the median (before 121). Key 11 began its first fight at 44 s of the clock (the other blood keys 18 s), before any Avatar; key 1 spent 149 s at the ridge, one wave of it with two dealers 34 and 36 yd from the Avatar. Route 23320902 took longer at the ridge than before (241 s, before 200) and less in all.
- One wave a side. The wave has other random draws than i1903oa's; deaths and seconds rest on 3 or 4 keys a route.
- Five seconds before a landing two members stand 8.6 yd apart, the logs' 6.0 (`tables/when*.txt`).

## What the logs do (`tables/when-log.txt`, `tables/log-leave.txt`)
The party stands together throughout: 5.7 yd between two members 14 s before a landing, 5.4 at it. Healers stand 5.5 yd from the tank, ranged members 8.4. For Pulverize all of them, the tank too, walk out 5 to 8 s after the landing
(the tank 10 yd from its place) and are back 10 to 11 s after it.

## Who stood away in i1903oa (`tables/away-i1903oa.txt`)
230 of 640 member-waves over 8 yd from the party's middle: 103 ranged members and healers outside the strike's area, the order of slice/i1903nv. That order held; the place it gave was the cause.
84 are tanks and melee dealers, 36 of them at a creature away from the Avatar. In this wave 44 of 530 member-waves are over 8 yd (`tables/away.txt`).

## Earthquake 77478 (`tables/earthquake.txt`)
Nothing is missing. A hit is 8 to 11 thousand, a critical one 3.3 times that, in the logs and in ours, whatever the number of targets. The 25 thousand of the logged Elemental at +20 (22537757) is a median that falls on a critical hit: 55% of its hits are critical, 46 to 47% of ours. Our Elemental is the player of 26968381, 48%.

## Files
`readers/check.py DB RUN DIR` is the acceptance table; `DIR` holds `tombcasts.pkl`, `tombdmg.pkl` and `mw.pkl`. `passed.py`, `parts.py`: of set i1903oa. `lm.py` and `pulv.py`: the logs; `trace.py`: one stretch of a key.
`tables/verify.txt`: the bots that differ from the logged players in more than used-up items. That comparison ran while the keys were played, so it also shows running procs as attributes.
