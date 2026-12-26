# Five causes of set i1903os, on 11 full keys at +20

One wave on `2fa8fd9e78f4` (code of `9f9d927a1cbd`), telemetry run 3: 8 keys of route `blood`, 1 each of 23320902, 23351536 and 24953478.

| route `blood` | og | oi | ol | oa | of | oj | om | ok |
|---|---|---|---|---|---|---|---|---|
| finished, s (limit 1920) | 1697 | 1766 | 1772 | 1789 | 1798 | 1823 | 1852 | given up at 1398 |
| deaths | 1 | 0 | 0 | 0 | 0 | 1 | 3 | 1 |

7 of 8 timed (i1903os 8), 4 with no death (3), 6 deaths (6). These counts are small and come from one wave a side.

| other routes | this set | i1903os |
|---|---|---|
| 24953478 | 1702 s, 0 deaths | 1650 s, 0 |
| 23351536 | not timed, 0 | not timed, 8 |
| 23320902 | not timed, 6 | not timed, 3 |

| cause | count, i1903os (same 11 parties) -> this set | |
|---|---|---|
| 1 two Frigid Roars 1309919 take all run speed | no member under half speed by a slow in the wave | retail's; the answer is shown in the scene only |
| 2 empty circles of the Sentinel | 4 -> 2 of 60 | **not met** |
| 3 a member outside Nalorakk's door | 1 key -> 0 | the new wait held one pull: oa 1608.9 s, 2 members outside, 1.0 s later both inside and Nalorakk pulled |
| 4 Raging Squall touches | 14 -> 4, none deadly | `touch_stay` ran 60 times |
| 4 Cryo Surge 1239871 ticks | 565 -> 567; casts refused across the cloud's edge 11 -> 10 | **no effect** |
| 5 Pulverize 1240280 on the tank in its tomb | 2 -> 2 (3 with route 24460440), none deadly | described, not changed |

## The scene (tables/roar-scene.txt)
Parties of two without an interrupt stood by two Frigid Maulers, not at the Sentinel: there the roars are nearly always kicked. Both roars landed: speed rate 0.01,
"Frigid Roar -100%". Two Holy Priests had no answer ready (Fade counts with the talent Phantasm only; that they lack it was not read back) and stood 14.9 to 15.0 s. Two Restoration Druids changed to Bear Form and
ran again 0.10 to 0.72 s after. A first staging with a tank and a Paladin kicked every roar.

## The two empty circles
| key | circle | Paladin | storm |
|---|---|---|---|
| og | 1047.8-1053.8 s, 33 yd from the storm's eye | ordered to the storm at 1047.6 | cast ends 1051.6 |
| oj | 1121.8-1127.8 s, 41 yd from the eye | 9 yd away at 1121.2, ordered to the storm then | cast ends 1129.8 |

No circle order was given: that far out the planner takes only a member with an immunity ready (`Shielded`, `KeptOut`). The Paladin's Divine Shield 642 was on its 300 s
cooldown: cast at 941.4 (og) and 955.6 s (oj) by a root order, to leave a Glacial Tomb. `BotBurstOrders::KeptForSoak` holds it for the boss, but
only `BotRotationMgrGuardOrders.cpp` asks; `BotRootOrders.cpp` does not. The same happened in i1903os, bl: cast at 956.5, circle empty at 1075.
In oj the Paladin also spent Divine Steed on the walk to the storm.

## Deaths of `blood`
| key | s | who | cause |
|---|---|---|---|
| om | 45.9 | Warrior | first gather: one melee hit of a Territorial Matriarch, 1.02M |
| oj | 923.3 | Shaman | ridge: 8 ticks of Harsh Winter 1309964 inside the cloud. The Paladin stood outside at 11 yd, Lay on Hands refused `interference` three times, and did not step in |
| ok | 1003.3 | Shaman | ridge: Cryo Surge, Rumbling Ward and Harsh Winter together, 5 Cryo ticks undispelled; why it was not dispelled is not traced |
| om | 1269.0 | Warrior, Rogue | Poison Spear Volley 1247030, 1.2M and 1.4M in the same moment, both at full health |
| og | 1606.9 | Warrior | Spectral Slash 1255577 at Nalorakk, 20 yd from the tank |

ok lost its key by the way back: the Shaman released and reached the party after about 177 s; the Sentinel began at 1216 s against 996 to 1075 s in the others.

## Logs
- `tables/logs-squalls.txt`: 42 Raging Squall casts in 12 logs, 1 touch, 7.6 s after its cast. In the 1.5 s after a cast the tank walks 7.0 yd (median), dealers 4.3, healers 4.8.
- Glacial Tomb with a Pulverize to come, 6 logs (`../i1903cq-pulverize/logs_tombs.py`): the party stands 5.0 yd (median) from the Avatar as the tombs come; dealers and tank break
  them together; the tank's last tick is at 4 s (median, 90 % 6 s), the strike at 8 s. No tank is hit.
- Ours, the three hits on a tank in i1903os: be 800.7 s and bh 1242.6 s, the tank had run 20 to 55 yd ahead of its dealers as the tombs came; bk 936.7 s, the party stood within
  5 yd, and the tank's tomb was broken only 7.5 s after. All are the Avatar of Determination's, none at Nalorakk.

## Files
`set.stage`, `roar.stage`, `roar-druid.stage`; `readers/ox.py`, `cryo.py`, `door.py`, `logsqualls.py`, `roar*.py`, `ro2.py`, `fr.py`; `tables/`; `RAW-WINDOWS.md`.
