# i1903iu: the Avatar of Determination's pack (route pulls 20 and 21), Glacial Tomb and Pulverize

Base: slice/i1903in 20fff7ddeaa. Three waves of six +20 and six +24 parties from The Hoardmonger on (`../i1903ho/den-key20.stage`, `../i1903ea/den-key24.stage`,
one `--suffix` a party, then `after-hoardmonger*.stage`), each on a changed build: 19c9df9731f, 27fb8e59484, 58bfa732a4e. `Bot.Dungeon.GatherLearn`, `KeystoneForces`,
`ForcesLeaveOut` and `GatherMaxCreatures` 0. The commit after 58bfa732a4e only moves one rule within its header, against a merge conflict.

## Result (`tables.txt`, `readers/parties.py`)

| set | key | at the Sentinel | without a wipe | their seconds | wipes | deaths | Avatar fights | Pulverize casts | hits | on the tank |
|---|---|---|---|---|---|---|---|---|---|---|
| i1903hz wave 1 | +20 | 5 of 8 | 4 | 609 609 667 727 835 | 4 | 27 | 16 | 44 | 14 | 4 |
| i1903hz wave 2 | +20 | 8 of 8 | 7 | 583 595 649 649 702 716 784 805 | 1 | 10 | 16 | 48 | 9 | 3 |
| wave 1 | +20 | 5 of 6 | 4 | 551 585 604 747 932 | 3 | 23 | 12 | 35 | 9 | 5 |
| wave 2 | +20 | 2 of 6 | 2 | 598 677 | 4 | 24 | 12 | 32 | 10 | 6 |
| **wave 3** | +20 | **6 of 6** | 6 | 538 563 575 606 745 882 | 0 | 3 | 12 | 34 | 5 | 3 |
| wave 1 | +24 | 0 of 6 | 0 | | 7 | 51 | 10 | 38 | 15 | 4 |
| wave 2 | +24 | 0 of 6 | 0 | | 5 | 36 | 9 | 29 | 10 | 3 |
| **wave 3** | +24 | **2 of 6** | 2 | 953 959 | 4 | 29 | 11 | 42 | 17 | 4 |

Six parties a wave prove no rate: wave 2's +20 parties did worse than wave 1's on a build with more corrections. The reading that ties wave 3 to its change is
section 3's, not the party count. Seconds count from the first gather of route pull 16 or later. `vf` (+24) was still fighting route pull 21 when the wave was ended.

## 1 The 15 gathers (`fifteen.txt`), all on builds before i1903hz's wait
| cause | party behind at the tag | party there |
|---|---|---|
| the tank entombed and stunned by Pulverize | 4 | 1 |
| Pulverize kills a held member | 3 | 1 |
| Pulverize kills a free member | 1 | 1 |
| a member away from the tank, by drawn creatures | 3 | 0 |
| entombed, Glacial Tomb and Rumbling Ward | 0 | 1 |

11 of 15 are what the wait corrects. The 4 others are Pulverize on held or free members and the tank held through it.

## 2 References (`ref-avatar-fights.txt`: 11 fights, 44 volleys) and the spells
- Nobody shares Pulverize: it hits each enemy within 12 yd in full, and the references leave the circle. 29 casts, 3 hits, none on a tank, none stopped or kicked.
- A volley is broken after 6.2 s (median; p90 8.9): the tank 4.8, dealers 4.2, the healer 5.5, by cleave, 0.90 M/s on tombs. The dealers are 5 yd from the Avatar in the
  first second of the cast and 13 in the third; ours left the tombs 1.5 to 2 s sooner.
- 4 to 21 creatures alive with the Avatar (median 11), dead after 49 to 117 s (median 76): they do not pull it alone.
- Our spells and scripts match the logs: targets, cast time, cooldown, full damage to each. The tomb has 928k at +20 and 1.36M at +24 (references 1.02M at +21, 1.36M at +24). Nothing
  changed there.

## 3 Causes left after the wait, and the corrections
1. **The stand walked the tank away from its dealers** (`readers/firsttomb.py`, `farwhy.py`). The compacting step took every creature more than 5 yd off as a straggler; the
   Avatar stops at its melee reach, 6.2 yd, so the tank backed off up to 10 yd while the pack stood within 2 yd of its centre. The tank's walk in the 6 s before the first tomb at
   route pull 21: 8.2, 8.8 and 10.4 yd (median; i1903hz wave 2, waves 1 and 2), 3.0 in wave 3. With the nearest dealer over 10 yd off at the first tomb, the first Pulverize
   hit the tank in 9 of 26 fights, else in 1 of 49 (wave 3: 1 of 1 and 2 of 21). At route pull 21 that was 6 of 9 fights in wave 2 and 0 of 10 in wave 3.
   `BotPullChainRules::Straggles`: a creature that reaches the tank is none.
2. **The tank walked on to a far creature with the Avatar on it** (`readers/walkon.py`): 13 of 75 fights, dealers over 10 yd off in 8, wiped in 4. Beyond 40 yd it is left to a later pull
   (`BotPullJail::WALK_ON_YD`). The Winter Squall was left 4 times in wave 3 and pulled afterwards each time.
3. **Members walked back into Pulverize's area**: party spacing asked the gather's wait point while the member was escaping; charges landed in the area (Blade Rush 271877 included,
   whose script casts the charge); at the cliff all 12 path queries went to spots off the edge.
4. **The healer's tomb stood last.** It is now the second, after the tank's.
5. **The dealers left the tombs too soon.** One that strikes a held member's tomb leaves the area when its walk out needs the time left: 69 times in waves 2 and 3, 2 of them hit.

## 4 The projected chance
A cast that roots its targets and summons a creature on each now counts those creatures (`Summon.Count`): 15 to 25 a fight at these pulls, 0 before. The tombs take 11.6 to 11.9 % of the
party's damage, but the fights with the Avatar lasted 1.45 to 1.71 times the projected seconds, other gathers 0.81 to 0.97; the tombs explain about half of that. The chosen
gathers' chances (0.16 to 0.27 at these pulls, `decisions.txt`) are not calibrated against deaths: too few gathers.

## 5 What remains
- +24: Pulverize on members still held. 19 members were still held two seconds into it, in 10 of 21 volleys; the hits are 61 to 171 % of the member's health. The dealers' damage on
  tombs is the references' (1.12 M/s), so the later volleys at the third and fourth cast decide it. One of the 4 wipes (vb) is the tank dead 8 s after the tag, before any tomb.
- `pull/capacity` calls a gather `reset` when a creature was left and the others died (6 of 6 at +20, route pull 21). A label only.
