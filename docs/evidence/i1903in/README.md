# i1903in: why the later gathers kill, an enrage removal that waits, a chance that reads what is ready

Den of Nalorakk, map 2825. Recorded gathers of party runs 5 and 6 and the waves of i1903ie, ii, im (causes) and also ib, hx, hu (fit); two waves
of eight parties here. Base b8f53e89ca8.

## Causes of the first death (`causes.txt`, `causes.py`; 251 gathers without a boss fight, 64 with a death, 47 wipes)

| cause | deaths | wipes |
|---|---|---|
| the Avatar pack of route pulls 20/21 (Pulverize 1240280, Glacial Tomb 1241464) | 15 | 14 |
| Feast of Misery 1238725 (two Spirits of Hunger, at the stand and before it) | 15 | 10 |
| Territorial Matriarch under Mother's Wrath 1238053 | 12 | 11 |
| Harsh Winds, 7 of 8 in party run 5 | 8 | 7 |
| a member more than 35 yards from the tank | 6 | 2 |
| another member's loss | 6 | 2 |
| a Matriarch on a member | 2 | 1 |

Not the cause: health, members alive and mana at the start (100 %, 5, about 90 % in both groups, `begin.txt`). Group cooldowns ready differ at +20
(Healing Tide 47 against 14 %, Spirit Link 53 against 21, Rallying Cry 59 against 29), not in one direction at +24. Not read: trinkets, the stagger pool, threat.

The enrage: a dying Curious Yearling gives each Matriarch near it 50 % damage. Shiv and Paralysis went on the first stack, 175 of the 275 removals
before the last Yearling died, and the next five stacks stood until they came back 30 s later (`enrage.txt`). The reference takes it off after
the last Yearling: 54.5 s, Shiv 56.2, Paralysis 63.1; 150.7, Shiv 152.3, Paralysis 154.1.

The reference (`refgathers.txt`): 8 fights, 102 s out of combat in all, no wait for a cooldown or a drink, major cooldowns at nearly every stand, 7 to 11
kicks in 40 s, Healing Tide 29 to 51 s after the stand. Second gather: 19 creatures, 4.19 M/s; ours 1.9 to 2.8 M/s in later gathers.

## The rules

- `BotEnrageRules.h`: the party's removals are shared out over the enraged enemies; one waits while deaths near the enemy add stacks and is
  worth more after them. The rows read `enrage_target(spell)`. A stop order leaves such a spell alone.
- `BotGatherProjection`: a creature's death gives its enrage (read from its SmartAI) in the projected fight. The chance of a death falls by the share
  of the major and the group cooldowns ready at the stand, for 90 s from it. Learned rates are divided by the enrage the creature carried.

## The chance (`calibration.txt`: sum of chances / gathers with a death)

| set | class | before | now |
|---|---|---|---|
| party run 6, not in the fit | first | 1.5 / 0 | 1.2 / 0 |
| | later 1-8 | 3.3 / 5 (0.66) | 3.9 / 5 (0.77) |
| | later 9-12 | 4.2 / 10 (0.42) | 5.1 / 10 (**0.51**) |
| | later 13+ | 7.1 / 9 (0.79) | 12.1 / 9 (1.34) |
| the seven older sets, in the fit | later 1-8, 9-12, 13+ | 1.01, 0.52, 0.68 | 1.10, 0.75, 0.99 |
| | first | 11.0 / 2 | 7.5 / 2 |
| wave 1, not in the fit | first, later | 3.2 / 4, 2.5 / 1 | 3.2 / 4, 2.7 / 1 |
| wave 2, not in the fit | first, later | 2.1 / 0, 3.4 / 9 | 1.5 / 0, 4.0 / 9 (**0.44**) |

**9 to 12 creatures of party run 6 and the later gathers of wave 2 miss the band of 0.7 to 1.4.** The window of 90 s was chosen after wave 1; its constants are
fitted without wave 1 and party run 6 (`fit-window.txt`). Leave-one-out fits of the form without the window are in `fit.txt`: they move the
constants by up to a factor of 2.

## Replay of party run 6 (`replay.txt`)

Later gathers, both on the tree's chance: as fought 11.3 (+20) and 9.6 (+24) expected deaths, with the removals held 10.0 and 8.8, with the sizes chosen now 8.3 and
6.4. The projected seconds rise by 282 s over six +20 parties (47 s each) and 198 s over six +24 parties (33 s each) against the old
choice; the +24 first gathers save 237 s (40 s each). No whole route time was projected, so none stands against 1921 s.

## The waves (`wave1.txt`, `wave2.txt`, `pull10.txt`)

| | gathers | with a death | wipes | by an enraged Matriarch |
|---|---|---|---|---|
| pull 10 with its Yearlings: party run 6 | 11 | 9 | 9 | 5 |
| waves 1 and 2 | 15 | 5 | 2 | 0 |
| later, before pull 16: party run 6 | 43 | 15 | 10 | 5 |
| wave 1 / wave 2 | 18 / 19 | 2 / 9 | 1 / 3 | 0 / 0 |
| first: party run 6 | 12 | 0 | 0 | 0 |
| wave 1 / wave 2 | 8 / 8 | 4 / 0 | 0 / 0 | 0 / 0 |

The mean Matriarch swing fell from 1.9 to 3.4 times her own to 1.0 to 1.5. The gathers are also smaller (pull 10: 14 creatures met against 11), so
the fewer wipes are not the removals' alone. Wave 1 counted what is ready over the draw as well: it chose first gathers of 15 to 17 and four of
eight lost a member, three before the stand. Wave 2 ran the build with the window. Of its nine later deaths six are Feast of Misery.

Work directory of the readers: the unpacked archives, named in `streams.py`, `gatherfights.py` and `projlib.py`.
