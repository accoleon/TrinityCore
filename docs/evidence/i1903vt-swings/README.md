# Who a large creature strikes, how hard, and why the Death Knight fell

Den of Nalorakk +21. The size of the swings is right. Two causes are proved and corrected: Purgatory asked for the whole blow as healing instead of its excess, and damage dealers struck Sentinel of Winter before the tank did.
**Acceptance: fail**, by the letter: the wave took three builds, the first snow field round was starved, ended with deaths in all 14 plays and was replaced, the pack on route log-22980036 is slower than in the whole keys, and the Sentinel's kill time was not measured (below).

## Swings (`tables/size.txt`, 36 stored logs; before mitigation, scaled to +21)

| creature | logs, median K | log 22980036 | ours |
|---|---|---|---|
| Sentinel of Winter 244100 | 1726 | 1723 | 1.20 M left on a Subtlety Rogue; the logged Rogues keep 72 % of a swing, 1.24 M |
| Territorial Matriarch 241808, plain | 1382 | 1283 | 342 K left on the Death Knight (26 %), logs 327 K |
| the same with Mother's Wrath 1238053 | up to 3970 | x2 and x3 | up to 1522 K left (Bone Shield's armor nearly gone), logs up to 1379 K |

- Mother's Wrath, 50 % for each dead Curious Yearling, is right; in log 22980036 the Matriarchs hit for three times the plain swing for up to 30 s.
- Interval, median: Matriarch 2.01 s in the logs, 2.31 ours; Sentinel 2.01 and 2.40. Mean 2.15 and 2.48, 2.34 and 2.60: ratios 1.15 and 1.11. The logged Death Knights' creatures also swing at about 2.4 s.
- The Death Knight avoids 56 % in the logs (+18 and more), 58 % ours.
- Share of the tank's maximum health by one Sentinel swing: 0.21 median in the log, 0.23 ours. So one swing kills a damage dealer in both; no change to the creatures.

## The Death Knight: Purgatory (`tables/purgatory-*`)

i1903ux um, 550.9 s: a swing of 1,522,223 met 1,520,158 health, 2,065 too few. Our Purgatory absorbed **the whole swing**, left the health bar as it was and put a Shroud of 1.52 M on it. Bots and healer saw 87 % health: the only Death Strike came
2.8 s later, at 32 to 85 runic power before that, Vampiric Blood ready, Lay on Hands ready, the healer healed itself. The Shroud took 1.32 M of healing and the Death Knight died of the rest.

The logs show three uses (22980036 at 50.9 and 527.2 s, 26968381 at 1352.7 s): health falls to **1** and Purgatory absorbs only the excess (25,592, then 118,768 of a further hit; 421,502; 129,406 = 220,365 less 90,960 health and 1). The Death
Knight strikes with Death Strike at +1.0, +1.3 and +0.3 s, the Paladin casts Word of Glory at +0.6 and Lay on Hands at +1.4 s in the second. All three live.

Corrected in `spell_dk_purgatory` (`BloodDeathKnightRules::PurgatoryTakes`). Before: 7 uses in 50 keys, 2 ended in death (one in a wipe). In the wave outside the starved round: 4 uses, no death; in the starved round 6, 3 deaths.

## The first swing on a damage dealer (`tables/first-logs.txt`, `first-ours.txt`, `opening-*.txt`, `opening-casts.txt`)

| | pulls | boss swings on others in 10 s |
|---|---|---|
| logs +18 and more, three bosses | 60 | 1 (Sentinel, on a Retribution Paladin that struck 0.6 s before the tank) |
| logs, all levels | 108 | 9 |
| ours before, 50 keys | 150 | 5: Sentinel 4, Nalorakk 1; one death |

Causes, by swings (deaths):
1. **A damage dealer strikes first: 4 (1).** The tank opens with Death's Caress from 28 to 35 yd. Its missile flies 0.3 to 0.8 s; the damage dealers stand 12 to 20 yd ahead of it, charge or Shadowstep as the cast starts, and the boss swings at the
   first one in reach within half a second. In uj it was the Rogue's first white hit. Two rules let it pass: the wait for the tank's opener left out creatures that do not attack on sight, as the Sentinel, and ended as the encounter began.
2. **More threat than the tank after its first strike: 1 (0).** ue, Nalorakk: Arms at 139 % of the tank's threat 1.7 s in, the tank 31 yd away, its taunt on cooldown. Open: the 80 % line stops the next blow, not the one that crosses it.

No Tricks of the Trade or Misdirection took part, and no burst order given before the tank's strike was the first blow.

Corrected (`BotStandOpener::TankOpens`, `BossStruck`, `WaitsForBossStrike`): members other than the tank leave an encounter's boss to the tank until its threat is 1 % of its own health (a strike or a taunt), for at most 3 s.
Trash: swings on others 1.5 to 8.9 a key over the four sets, 3.9 in the logs of +18 and more. Not split by gather, by threat or by cast: that part of the question is open.

## The wave (`tables/check.txt`, `readers/check.py`)

| round | stage | commit | plays with a death | world update ms: median, p95, max |
|---|---|---|---|---|
| ka | snow field | 2d967ec2ad2 | **void: 14 of 14** (55 deaths, 52 within 6 s after a gap) | 10, 627, 770 |
| kb | snow field | fb070c221e8 | 0 | 1, 29, 73 |
| kf | snow field | fb070c221e8 | 0 in the pack; 1 wipe in the next gather | 36, 59, 542 |
| kc | Sentinel, wait without effect | 2d967ec2ad2 | 0 | 1, 16, 74 |
| kd | Sentinel, wait without effect | fb070c221e8 | 0 | 19, 54, 131 |
| kh, kj | Sentinel, wait in effect | 5dcb0092dfa | 0 of 28 | 30, 111, 255 and 25, 124, 328 |

- **Three builds, not one.** In the first two the wait never held at the Sentinel (`waits 0`): first her react state, then a few points of threat from the first contact let it pass. Both were found from the round's rows and corrected.
- **ka is void by this run's judgement, not by the brief**: 381 gaps of 1.0 to 4.3 s in seconds 27 to 136, host load up to 91 beside other slices' builds. The same stage file and the same code for this pack gave 0 deaths in kb and kf. Counted in, the snow field is 14 of 42 plays with a death.
- kj has 13 gaps up to 1.06 s in its first 15 s, kd one, kf 17 at second 306 on; no death within 6 s after them.

| check | wanted | result |
|---|---|---|
| boss swings on others, first 10 s | logs' rate (1 of 20 Sentinel pulls at +18 and more) or fewer | **0 of 28** with the wait; 3 of 27 without; 4 of 50 before (p 0.16 against before) |
| deaths, snow field pack | at most 1 in 28, no wipe | **0 of 28** (kb, kf); before 1 of 50 keys, p 0.64; ka void |
| deaths, Sentinel -20 to 60 s | the same | **0 of 28**; before 1 of 50, p 0.64 |
| swing size, interval | 0.75 to 1.33 | size 0.97 to 1.05, interval 1.11 to 1.15 |
| pack's time, median | at most 5 s later | log-22980036 85.7 s (14), i1903ur's parties of the same stage 83.7 (4), whole keys 73.7 to 78.4; blood 70.9, i1903ur 84.5. **Against the whole keys log-22980036 is 7 to 12 s later** |
| Sentinel's time | at most 5 s later | **not measured**: the stage ends 60 s after the pull. Her health there, median: blood 67.1 %, log-22980036 69.7 %; without the wait 66.8 and 72.0; whole keys 71.2 to 74.6 |

The deaths themselves were too rare before (1 of 50 for each stage) for this wave to show fewer. What it shows is the first blow: the tank's, or within 0.2 s of it, in 28 of 28 pulls (before the wait held, another member's in 21 of 27).

### Deaths outside the stages
- kfc, 197.7 to 204 s, a wipe, no gap: 17 creatures of the next gather, the Avatar of Determination and two Matriarchs with it. The Death Knight had 100 % at 196.2 s and 68 % at 197.2; Matriarch 1.52 M, Frostfangs 1.65 M in 8 s. Dancing Rune Weapon
  and Blessing of Sacrifice ready, Purgatory spent at 66.8 s, no Forbearance looked up.
- kbh, 419 s: the Elemental Shaman, to the Avatar of Determination, while the round waited for the next one.

## For others
- **i1903vi**: Purgatory now shows 1 health and a small Shroud, so its rules see the danger; kfc died with Dancing Rune Weapon and Blessing of Sacrifice ready and Heart Strike pressed twice in the last 2 s.
- A round beside heavy builds is no evidence about deaths: ka and kb differ only in the host's load.

## Checks
`tables/checks.txt`: unit tests, tidy gate and SQL check pass on 0da01e1219d3, which was **not played**: it is 5dcb0092dfa (kh, kj) and three forward declarations in two headers, without which the offline tests do not compile. `bots` has the same lines. `readers/`: every reader; `raw.py`, `first_logs.py`, `ptl.py`, `purg.py` run with `uv-header.txt` before them. `snow.stage`, `sentinel.stage`: the last round of each.
