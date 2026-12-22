# i1903iv: where a Den of Nalorakk key's seconds go, and the offerings before The Hoardmonger (item 1903)

Base slice/i1903in 20fff7ddeaa. Read: party run 7 (`../i1903im/party-run-7`, six +20, six +24), reference 26582959 (+24, 1638 s; its events end at 1646 s).

## 1. The budget (`budget.txt`; every row there sums to the party's time)

| seconds, median / best party | 1-9 | 10-12 | 12 to Hoardmonger | Hoardmonger | 16-17 | 18-20 | 20 to Sentinel | Sentinel | after |
|---|---|---|---|---|---|---|---|---|---|
| +20 | 174 / 134 | 157 / 150 | 344 / 212 | 170 / 160 | 136 / 124 | 332 / 290 | 337 / 306 | 222 / 214 | not finished |
| +24 | 245 / 214 | 220 / 200 | 616 / 437 | 249 / 248 | 181 / 156 | 481 / 436 | not finished | - | - |
| reference | 149 | 70 | 51 | 237 | 128 | 139 | 145 | 224 | 503 |

Per block, `budget.txt` also has the holds, creature health (damage dealt), damage a second and seconds by creatures alive, tails and seconds with only some members dealing damage.
Route pulls overlap, so a block is a group of pulls; the pulls' single fights are in `pulls-*.txt` and `after-pull-12.txt`.

## 2. The excess, divided (`division.txt`; mean seconds a party, the parts sum to the excess)

| | +20: 1-9 | 10-12 | 12 to H. | 16-17 | 18-20 | 20 to S. | +24: 1-9 | 10-12 | 12 to H. | 16-17 | 18-20 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| excess | 18 | 101 | 290 | 7 | 212 | 316 | 108 | 260 | 536 | 105 | 386 |
| only creatures the route leaves out alive | 0 | 10 | 135 | 0 | 50 | 55 | 0 | 43 | 265 | 0 | 78 |
| creature health of the route's own | -58 | 18 | 120 | -26 | -40 | -15 | -25 | 76 | 165 | 25 | 0 |
| fewer at once, 3 and more alive | 62 | 81 | -83 | 0 | 76 | 12 | 89 | 131 | -72 | 34 | 153 |
| tail, one or two alive | 28 | 14 | 1 | 9 | 75 | 50 | 65 | 29 | 6 | 43 | 122 |
| less damage at the same number alive | -22 | -55 | -4 | 2 | -12 | 38 | -43 | -77 | -23 | -39 | -41 |
| walking, offerings | -15 | 15 | 47 | 4 | 16 | 14 | -11 | 16 | 54 | 3 | 15 |
| standing, healer, regroup, pre-pull, patrol | 18 | 12 | 69 | 17 | 22 | 102 | 25 | 27 | 119 | 18 | 21 |
| recovery after deaths, wipes | 4 | 6 | 4 | 0 | 24 | 59 | 8 | 16 | 23 | 20 | 39 |

- **Members do not deal less at the same number alive**, except after pull 20 (38 s). At 8 and more alive ours are lower because the reference has 12 and more for 220 s of 485 (Feral 0.78 and 0.94 M/s against 1.28).
  Seconds of fight without damage by a member: 101-152 of 1234 (+20), 152-199 of 1573 (+24), 54-73 of 1056 in the reference.
- Cooldowns of 60 s and more begun outside bosses with one or two alive: +20 635 of 2523 and +24 999 of 3203 (table by member in `division.txt`). The reference was not read for this.
- Tails: Territorial Matriarch 241808 in every block, Spirit of Hunger 245855 at +24, Avatar of Determination 241869 and Terra Rumbler 241911 after pull 18 (`tails.txt`). How the members stand to them was not read.
- Between route pulls 1 to 20 the next is in contact before the last is dead 65 times, after it 49 times (+20, median gap 14 s), 63 and 46 (+24, 17 s).
- The health row after pull 12 is large because the reference carries pulls 13 to 15 into the boss.
- Creatures left out: a +20 party spends 242 s, a +24 party 456 s with nothing else alive before Sentinel of Winter (`off-route.txt`).

**Pull 12 to The Hoardmonger.** The reference has six offerings used by 244 s, the first at 22 s and five from 220 s on; Restoration and Feral spend at the urns
(240-255 s) while the tank draws pulls 13 and 14; it pulls at 270 s. When pull 12 died ours had two to four offerings (+20) and none to three (+24). The puller then chose Berry Bush 11000480, 176-250 yd away, in ten of twelve
parties: `PickRank` put every spawn guarded by a creature off the route behind every free one, so Barrel 11000479 (48 yd, three guards) and Pool 11000498 came last. The way there
and back went through Spirits of Hunger 11000518 and 541, three Matriarchs and a Striker. The two parties that did not go (vd, vf) are the two fastest.

## 3. What a key needs

+20: the medians to Sentinel of Winter's death sum to 1872 s. Nobody in run 7 fought Nalorakk, so the rest is an estimate: 450 s for the pulls and 190 s for him. 2512 s in all, **591 s over 1921**.
+24: 1992 s to route pull 20's death; with the +20 parties' seconds after it about 3200 s, **about 1280 s over**.

| rank | what | +20 s a party | +24 s a party | risk |
|---|---|---|---|---|
| 1 | offerings by the quickest trip (built) | 164 (medians, see 5) | 286 | fewer fights |
| 2 | creatures left out after the boss: packs 12195031-035 and 022-024 on the way to pull 18, 062-075 after pull 20 | up to 105 | 78 and more | taken into pull 18's gather it grows by 5 |
| 3 | tails: damage into the largest creature earlier (i1903is) | up to 177 | up to 265 | none by size |
| 4 | standing and healer holds after pull 20 | up to 102 | not reached | lower mana at the pull |
| 5 | recovery after pull 18 | up to 83 | 39 and more | the cause is a death each time |
| 6 | gathers of 12 and more | 148 net | 335 net | see below |

Upper bounds: each is the whole excess of that cause, and they overlap with work in progress.

Later gathers with a death (`../i1903in/calibration.txt` on slice/i1903in, party runs 5 and 6, i1903ib, two waves): 10 of 95 at 1-8 creatures, 28 of 78 at 9-12, 22 of 56 at 13 and more.

- **+20 is in reach only with nearly all of 1 to 5 at once.** After rank 1, 427 s are missing; 2 to 5 hold 467 s at most.
- **+24 is not in reach with these.** After rank 1 about 1000 s are missing. Ranks 2 to 5 hold 382 seen, and what lies after pull 20 is not measured. It needs the reference's 12-19 creatures at once, at
  a chance of a death seen in 22 of 56 gathers.

## 4. Built

1. `BotOfferingOrders::Pick`: among gathering spawns the trip of the fewest seconds wins: the walk over the spawn to the urns plus the projected fights of what the ways and the spawn wake.
   A guard off the route is no rank of its own any more. A use without a stage keeps the old order. New field `trips` in `gate.pick`.
2. `BotGateOrders::FightsAhead` counts a spawn whose way wakes a creature as one that needs a fight.
3. `BotGateOrders::CarryOutUse`: a member walks to its own spawn before the use. The travel hop takes the creature nearest the spawn within its search range of the member: a member ordered to a Barrel
   129 yd away used the spent one beside it, and the ordered Barrel was given up. Once in run 7, three times in the first wave, in two parties, and both then went to 11000480.

Tried and dropped: a longer errand bound for a spawn the party walks away from. No errand of the first wave used it, because the next gather is drawn at once.

## 5. The waves (`wave.txt`): four +20 and four +24 each, from the key

The first ran with 1 and 2 (b3cf4e4bed3). It showed the third fault, so the changed build (61ec827458a) got a second.

| to the pull of The Hoardmonger, s: median (range) | party run 7 | first wave | second wave | both |
|---|---|---|---|---|
| +20 | 708 (553-753), 6 | 576 (530-898), 4 | 541 (440-546), 4 | **544** (440-898), 8 |
| +24 | 1116 (919-1474), 6 | 700, 753, 789, one not by 1030 | 872 (782-1177), 4 | **830** counting that one as latest |
| +20 pull 12 to him | 344 (212-435) | 182 (159-496) | 190 (97-229) | **182** |
| +24 pull 12 to him | 616 (437-671) | 270, 292, 364, one over 480 | 315 (309-449) | **315** |
| +20 only creatures left out alive | 168 | 102 | 48 | 67 |
| +24 | 328 | 119 in three | 150 | 145 in seven |
| parties that used 11000480 | 10 of 12 | 2 of 8 | 0 of 8 | |
| uses given up at a wrong spawn | 1 | 3 | 0 of 96 | |
| deaths / wipes, +20 | 4 / 0 in 6 | 1 / 0 | 0 / 0 | |
| deaths / wipes, +24 | 31 / 4 in 6 | 8 / 1 | 12 / 1 | |

- **The builds differ in more than this change.** Run 7 is b8f53e89ca8; this base adds i1903in's enrage removals and chance of a death, which choose other gather sizes. Run 7 also had twelve parties at once,
  the waves eight. i1903in's own waves end at about 650 s without a bound, so they give no pull time. What speaks for this change: up to pull 12's death the waves are not faster than run 7, the whole gain
  lies after it, and there the walk to 11000480 is gone. Run 7's two parties without that walk needed 212 and 308 s, the waves' seven such +20 parties 97 to 229.
- Party yb (+24, first wave) had wiped once and was deleted at about 1030 s, before it pulled him.
- Pulls 10 to 12 took longer than in run 7: 184 against 157 s (+20), 245 against 220 (+24). This change does not act there before pull 12 is dead except through errands; the cause was not looked for.
- What is left from pull 12 to him is 182 s against 51 s: pulls 13 and 14, one or two guarded spawns and standing (25-59 s a party over the whole window, second wave).

## 6. What the next party run must show

| observable | expected | look again when |
|---|---|---|
| The Hoardmonger pulled, median | about 540 s at +20, 830 s at +24 | over 620 / 950 |
| `gate.pick` with spawn 11000480 | none, unless 11000479 and 498 are used | any other |
| `gate.use` `refused` or `gave_up` | 0 | any |
| kill time and deaths at him | as run 7 (170 / 249 s) | the wave ended at his pull, so this is not measured |

## Checks

Offline tests, new directory `/tmp/iv-tests-2`: 749637 assertions in 749 cases pass. `Missing name`, FATAL, ASSERT 0 on the boots of both waves. `bot-state-teardown` 0 findings, `bot-event-log-schema` ok.
`git merge-tree` against slice/i1903ip fea55208e59: no conflict. Longest `world_tick`: 3.3 s in the first wave (while eight instances were made), 3.1 s in run 7.
`bots.conf`: no new key. The slice's copy has `GatherMaxCreatures` 10, `GatherLearn` 0, `Bot.AutoLogin.Min` 0, `Bot.Perf.Enable` 1. No SQL.
