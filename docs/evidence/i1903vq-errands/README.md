# Members on an errand, and The Hoardmonger's Hearty Bellow and Putrid Burst

Den of Nalorakk +21, route `log-22980036`, 14 parties at once, two rounds (`set.stage`, `set2.stage`), from the entrance to second 620; The Hoardmonger died in all 28.

**Verdict: fail.** Eight deaths in 28 plays; the check allows one.

**Build.** Round 1 ran on 5fe0f0de466, round 2 on 2e992292855, which adds evidence files only. Both hold `slice/i1903vj` 2d0417f62aa (storm orders, i1903ve's offering orders), `bots` as of e3ebd44d2f6
(the gather led round a patrol's walk), the item proc correction of da8e3135754, and the corrections below. `mplus-run` refuses a second set on used bots, so the slice was recreated between the rounds.
The head's code differs from the played one by three forward declarations (d6d9149c6da) without which the unit tests
did not compile on this base; `bots` holds the same lines by now. No key ran on the head.
`bots` has since gained bbb340c4808 and e32731ce33c; they are not in this build. The stage is i1903ve's, which begins at the entrance, not at second 230.

| check | result |
|---|---|
| no creature joins because of a member on an errand | 0 of 28 (`tables/joins.txt`). **Weak**: also 0 of 9 in i1903ve and 0 of 14 in i1903vj; the known case is 1 of 14 in i1903vf |
| at most 1 death, no wipe | **fail**: 8 deaths in 5 keys, no wipe |
| offerings missed not above i1903ve's | 11 uses in 28 keys; i1903ve 6 in 9 keys |
| The Hoardmonger's begin | median 274.5 s; i1903ve 293, i1903vj 276.5, i1903uq 239 as i1903vj reports it |
| his kill | median 503.5 s; i1903vj 510.5. i1903ve's keys were cut at 400 s, so there is no kill of theirs to compare |

Keys with a death to his kill: 5 of 28, i1903vj 5 of 14 (p 0.26), i1903ve 1 of 9 (p 1.0). No difference is shown.

## The statements of the task

1. **vn, partly right.** The gate order at 272.3 s is confirmed. The Tender did not follow the Elemental: its victim was the tank and it walked to him. At 272.1 s, before the order, an ordered Wind Shear on it set off Rune of
   Unleashed Fire, Acidbrood Scourge, Void Eruption and Rune of Lingering. A tick of Rune of Lingering at 275.1 s set off Void Eruption as the Tender walked past the Strikers. The errand explains why the Elemental stood there
   (an earlier order, 261.6 s, had led it out); the strike came from the interrupt.
2. **38e72182180 does not drop errands as the carried pack is drawn.** It keeps uses that need peace from being dropped. By reading the code, vj would still have given the order in vn: a barrel needs no peace and the
   fight the walk woke lets the gate lead on. In vn the same spawn was given ten more times in 45 s, each time broken off by a creature. The 13 to 15 s beyond the healer's reach were not measured again.
3. **vg is right**, see below.

## Errands, the logs beside ours (`tables/uses-before.txt`, 36 logs; ours: 78 keys of six sets)

| barrel uses | logs | ours before | these rounds |
|---|---|---|---|
| uses | 144 | 270 | 89 |
| while the party's fight lasts 8 s or longer (of those with a tank position) | 30 of 134 | 123 of 270 | 40 of 89 |
| of these farther than 40 yd from the tank | 12 of 30 | 48 of 123 | 28 of 40 |
| the member strikes creatures on the way, beyond 30 yd | 16 (11 %) | 77 (29 %) | 21 (24 %) |
| it is struck there | 6 (4 %) | 41 (15 %) | 17 (19 %) |

- Logged players **do** go in combat and far from the tank, so "no errand begins in combat" would be wrong. What differs is that ours strike and are struck on the way.
- The last two rows did not change with the correction (p 0.41 each against before). The rule refused 45 casts; the reader counts from 12 s before the use to 15 s after it, more than the order's own time.
- A first reading, that no logged user is struck in a lasting fight while 29 of 123 of ours are, was dropped: 31 of the 33 hits were the pack's party-wide spells, not a creature on the member.

## Changed

1. Core: Rune of Unleashed Fire (and the orbs that share its enemy choice) is not set off by a spell that deals no damage. With it the same rule for Call the Swarm, Void Eruption and Breath of Corruption (da8e3135754).
   Unleashed Fire within 0.15 s of a kick: ours before 132 of 1562 (chance 25 of 1851), logs at the level of chance, now 10 of 622 (chance 12 of 687). **Shown** (`tables/kicks.txt`).
2. Bots: a spawn a creature kept a member from is given to nobody while the fight the walk woke lasts. **Not exercised**: no such fight occurred in 28 plays. The unit case is its only test.
3. Bots: a member on an errand more than 30 yd from the puller strikes only what attacks it; an ordered interrupt stays allowed. It acts (45 refusals), **no gain is shown**.

## Which of i1903ve's orders hold up

- The click inside its own range: holds. No refused click in vj's 14 keys and these 28.
- The healer places while the tank holds the pack: works (12 of 179 urns here, vj 10 of 93).
- Handing a spawn to the nearer member, and the reserve: both act in all sets; their gain was not separated.
- 38e72182180: the puller fished no pool in 42 keys, in i1903ve it did. Holds.
- **Opening the carried pack while a pool is fished does not hold up.** Of 35 pool uses of the four sets during which the puller was struck within 25 yd of the member, 12 broke; of the others 1 of 82 (`tables/pools.txt`).
  The user is hit by the pack's party-wide Rotten Supplies 1297699, or by an Earth Bolt, and nobody is left out of combat to repeat it: The Hoardmonger begins at 296 to 366 s in most such keys. This confirms i1903vj's three cases and
  is the largest delay left. The proposed rule is that the puller leaves the carried pack alone while a pool within its spells' reach is fished, at most 15 s. It is **not written**: the task allowed one build.

## The Hoardmonger (`tables/hoardmonger-hits.txt`)

- **Putrid Burst never struck a player in 36 logs.** In ours it is one mushroom nobody touched: 1 of 2199 in uq, ul, uz and ux, 4 in vj (3 of them struck the party), no hit in these 28 keys. It strikes the whole party for 42 to 73 % of maximum
  health, so standing elsewhere does not save anyone and no defensive rule is the cause.
- **vg**: mushroom 367 had 7.1 s left at 390.3 s when every member already held another. At 390.1 s the tank was given mushroom 374 with 11.9 s left, then 375 with 11.6 s, while 367 stood nearer its end. From 392.4 s each member that came
  free was too far (`walk`). It burst at 397.4 s and took 58 % of the Elemental; Hearty Bellow then killed it. jl's burst at 573 s has the same row, `other_circle` for all five.
- Hearty Bellow's direct hit: median 26 % of maximum health in ours, 34 % in the logs, largest 76 and 98 %; our share includes the tank and is after reductions. The core's strike is not too hard, so nothing was changed. Positions,
  defensives and externals before each bellow were **not** read for this set.
- **Not corrected**: the planner (`BotSoakPlanner.cpp`, the tank's way through a small party's touch circles) should put a circle that ends soon, and that no one else can still reach, before a nearer one with time left. One event in some
  2000 mushrooms cannot be judged by a wave; it needs an offline case built from vg's twelve circles.

## Deaths (`tables/deaths.txt`: health lost over 6 s, distances, what stood ready; none names Forbearance)

| key, s | member | by | note |
|---|---|---|---|
| ci 114 | Elemental | Razor Dive | 49 yd from the healer; no gate order from 60 s on; Blessing of Sacrifice ready |
| da 150, 165 | Holy, Elemental | Feast of Misery, Razor Dive | |
| dg 148, 157, 174 | Holy, Elemental, Arms | Razor Dive twice, Feast of Misery | |
| dk 257 | Holy | Earthshatter Slam 1234021 | 21 s into the boss; Divine Shield and Divine Protection ready |
| de 263 | Subtlety | Earthshatter Slam 1234021 | the slam alone took the whole 909 820; Evasion held, Feint and Cloak ready |

Six are in the first two gathers, where the offerings play no part. The two slams are a defensive or positioning cause at The Hoardmonger, named here for i1903vi and not traced.
The `killed` rows of Blood in dh 77 and dl 82 are left out: he fought on, which fits Purgatory (inferred, not read).

## Server

- Stalls: `mplus-run report` finds none in either round. By member samples alone one gap of 1.2 s (cb, 264 s) and none in round 2. No death lies near it.
- Longest update per sample from the first second: round 1 median 10 ms, p95 44, max 262; round 2 median 1, p95 23, max 78. World updates a minute: `tables/world-tick.txt`; the lowest are 3908 (round 1, minute ending at 290 s) and 4298
  (round 2, 101 s). No death lies in either minute.

## Checks

`tables/checks.txt`, `tables/tests.txt`.

- Unit tests of d6d9149c6da in a fresh directory: all passed, 823390 assertions in 1855 cases. Tidy gate against `slice/i1903vj`: 0 new. SQL check: `verdict: ok`; no SQL changed. Boot: d6d9149c6da, revision checked.
