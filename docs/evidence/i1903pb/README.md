# The snow field and the ridge at +20: damage, dispels and the Sentinel's Divine Shield

Wave: 11 full keys at +20 in parallel (`set.stage`), 8 of route `blood`, one each of 23320902, 23351536 and 24953478, build 3028b8bac740, run 2 of the archive.
Before: the wave of `i1903ox`, run 3. Set report: `report.md`. Reader and table names below are in `readers/` and `tables/`.

| check | before | wave | |
|---|---|---|---|
| Rumbling Ward 1296519, `blood`, percent of health a key, party sum, against the +20 logs (2007) | 2689, 1.34 | 2187, 1.09 | met |
| Harsh Winter 1309964 (logs 887) | 745, 0.84 | 885, 1.00 | met |
| Cryo Surge 1239871 (logs 1172) | 664, 0.57 | 647, 0.55 | met |
| the same on the other routes | | 23351536 Ward 1.51; 23320902 Ward 2.30, Cryo 1.42; the rest at most 1.31 | above 1.33, see below |
| a member dies with a Cryo Surge that a ready dispel could have taken | 0 | 1 (23320902, 846.6 s) | **not met** |
| Sentinel circles left empty | 2 of 60, both for a Divine Shield cast by a root order | 1 of 67, its Divine Shield cast by a defensive order | met |
| Divine Shields cast by a root order | 5 | 0 | |
| `blood` keys in time / without a death / deaths | 7 / 4 / 6 | 7 / 6 / 8 | not part of the acceptance |

By member (`member.txt`), `blood` against the logs: 0.51 to 1.12, the tank's Rumbling Ward 1.34 (Blood here, other specializations in the logs).

## What each changed rule did
- Healer inside the cloud: the healer's Harsh Winter ticks are 0.97 of the other members' mean (0.68 before; about 1.0 in the logs). One key (aqg) still has 3 against 14.25:
  Divine Shield covers part of it, the rest is not explained.
- Circle of a sheltering bearer (`neighbours.txt`): ticks on neighbours later than 1.5 s after the aura came 60 -> 21, with more auras longer than 1.5 s (9 -> 17).
  All neighbour ticks 234 -> 219: the first half second (150 -> 184) is too early for a step. Gap: `DispelDueMs` counts a dispel that is refused again and again as due, so the neighbours stay.
- Root order and Divine Shield: above.
- Jump down out of a strike: never needed in the wave (0 `strike_jump`, 0 hits of Poison Spear Volley 1247030, 2 before). Proven by its unit test only.
- Subtlety Rogue's finishers (`rogue.txt`): the rows held Eviscerate and Black Powder for a Secret Technique that the burst plan held itself. Longest run of builders without a finisher
  on the ridge 45 -> 7, finishers per builder 0.92 -> 1.15.

## Deaths
| key | s | member | place | cause |
|---|---|---|---|---|
| aql (blood) | 990.3, 990.3 | Rogue, Elemental | ridge | Pulverize 1240280 in their Glacial Tombs, 7.7 s after these came: the tank's, Paladin's and Warrior's were broken first |
| aqg (blood) | 1754.7 to 1760.4 | Paladin, Warrior, Rogue, Elemental | Nalorakk | Spectral Slash 1255577 every 2 s with Overwhelming Onslaught 1297793. 54 hits in this key, 0 to 3 in the other `blood` keys, 0 to 8 before. Cause open |
| aqg | 1954.0, 1956.0 | Paladin, Warrior | Nalorakk | the same, second attempt |
| aqb (23320902) | 124.4 | Priest | first gathers | 1238439, 145 percent of its health |
| aqb | 845.6, 846.6 | Arcane Mage, Warrior | ridge | Cryo Surge, below |
| aqb | 851.7, 851.7 | Rogue, Priest | ridge | Glacial Tomb and Pulverize after it |
| qc (23351536) | 153.3, 153.9 | Arcane Mage, Rogue | first gathers | 1238725 |

Deaths after a key was given up are in `judge.txt` and not listed.

## The Cryo Surge that was not dispelled (aqb, 840.4 to 846.6 s)
Purify 527 was ready (last cast 830.0 s) and ordered on the right member at once (840.38 s). The order was refused `busy` at 842.45 and 844.02 s; the Priest's one verified cast in between is
1262763 at 840.8 s. It was not used on a healthier member. What kept the Priest busy is open. The Mage stood 3 yd from the Warrior in the circle for 5 s, since a dispel was due by plan.

## Rumbling Ward above the logs on two routes
The Terra Rumblers live 591 s in sum on 23320902 (220 s in its log; the wipe adds two) and 315 s on 23351536 (155 s in its log). Nobody interrupts, purges or dispels it in any log.

## The task's claims
- Elemental dying undispelled: wrong. 1239871 is the area round the bearer; the Elemental stood in the Paladin's circle and carried no aura.
- Healer beside the cloud, Divine Shield spent by a root order: right.
- Poison Spear Volley: its damage is right (the logs' only hit is 1.94M unmitigated). The two stood on a parapet with no walkable way down.
- Matriarch: right as an event, seen once. The Warrior out-threatened the tank; the rule that leaves a creature to the tank ends at 0.5 percent of its health in threat. Not changed.
- Tank ahead of its dealers before the Avatar's tombs: not seen in the wave before. `BotPullJail` already waits for two dealers. Of two tanks hit by Pulverize there, one had its dealers
  4 yd away, one 19 to 22 yd; neither died. Not changed.
