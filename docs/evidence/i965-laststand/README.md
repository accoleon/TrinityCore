# Item 965 - 14222 Last Stand: swap-grid area 0 and PhaseBotInto removed

Binary `ea522743ca` (slice/slice-i965). Bot `Laststand` (Worgen warrior, level 7), quests up to 14221 rewarded
with `.bots quest reward`, goal questing, `.bots guide stage Laststand 43`, teleported to Crowley at
(-1619.57, 1498.06, 32.9).

## Area oracle (`.bots position Laststand`, terrain map 638)
- (-1637.1, 1514.6): `terrain area 4761 zone 4755 (terrain map 638); bot area 4761 zone 4755`
- (-1660, 1540):     `terrain area 4755 zone 4755 (terrain map 638); bot area 4755 zone 4755`
- Crowley:           `terrain area 4761 zone 4755 (terrain map 638); bot area 4761 zone 4755`

## Run (bot event log, guid 44; distance = 2D yd from Crowley, bot position at credit)
| t (UTC) | event | bot at | yd |
|---|---|---|---|
| 18:19:45 | accepted 14222 from 35566 | (-1619.6, 1498.1) | 0.0 |
| 18:19:49 | 35627 0->1 | (-1602.4, 1519.0) | 27.0 |
| 18:19:53 | 1->2 | (-1602.4, 1519.0) | 27.0 |
| 18:19:59 | 2->3 | (-1599.3, 1516.3) | 27.3 |
| 18:20:05 | 3->4 | (-1588.0, 1531.9) | 46.3 |
| 18:20:10 | 4->5 | (-1576.0, 1543.7) | 63.1 |
| 18:20:16 | 5->6 | (-1576.0, 1543.7) | 63.1 |
| 18:20:23 | 6->7 | (-1576.0, 1543.7) | 63.1 |
| 18:20:29 | 7->8, objectives_done | (-1583.4, 1541.6) | 56.6 |
| 18:20:37 | turned_in 14222 to 35566 | (-1617.8, 1500.2) | 2.8 |

The kill step's open line: `kill step 115 (step_order 44, quest 14222) opens: 7 alive creature entry 35627 within
45 yd, phases [179,]`. The 35627 spawns nearest Crowley lie 27.9-64.5 yd from him (14 of them); the guide's kill
point (-1563.2, 1553.5) is 78 yd away. 5 of 8 credits were taken 46-63 yd out: the "every kill within 45 yd"
criterion is not met as written.

`i965.check` is the acceptance file (`observe slice-i965 check --since-boot`).
