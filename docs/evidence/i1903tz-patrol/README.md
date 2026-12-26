# The patrolling Spirit of Hunger 11000565 at the second gather: totems, the healer's way, the tank's way

Wave: 14 parties at once on `8edd15cc335d` (`set.stage`, `mplus-run play --until 420`), and two parties of `blood` (`blood-entrance.stage`, tzo and tzp) staged into the
same running server 3.5 minutes after the first 14. They replace tzm and tzn: those two were staged with `pulls_done 8` and `dead 11000640` left in from the older stage
file, so they did not start at the entrance and are not counted. Compared with i1903th (12 keys of route 23351536 on `282a2506614`) read by the same readers to second 420.
Between the two builds lie other changes of the `bots` branch, so a difference is not proved to come from this slice alone.

**Result: fail.** The patrol, the gather's length, the totems and the deaths meet their limits; the summons do not (4 of 14 keys).

| check | result |
|---|---|
| 11000565 joins at most 1 of 9 keys of 23351536 | pass: 1 (za, for 1.0 s and again for 1.0 s, it evaded and struck nobody); i1903th 8 of 12, i1903tp 3 of 7 |
| no unpulled creature's first target is a totem, an image or a pet, 14 of 14 | **fail**: 10 of 14 (zd, zi totems; zj, zk Dreadstalkers) |
| second gather of 23351536 at most 150 s, median | pass, by 0.4 s: 149.6 (133 to 231); i1903th 187.4 |
| totems a minute not below before | pass: median 6.57 (5.86 to 7.29); i1903th 6.43 (5.71 to 7.29) |
| no wipe | pass: 0 |
| parties without a death | 14 of 14 (9 of 9 on 23351536); i1903th 8 of 12 |

Fisher's exact test, two-sided: joins 1 of 9 against 8 of 12 p = 0.024; no death 9 of 9 against 8 of 12 p = 0.10; summons 2 of 9 against 3 of 12 p = 1.0.
Outside route 23351536 the patrol joined in 1 of 3 keys of 24460440 (zj) and 1 of 2 of `blood` (tzp).

## The logs (`tables/retail_phase.txt`)

18 logs of +19 and more leave it alone. Its round is 87 s and its phase at the start is not known, so distances are to its walk. Members cross the walk when it is
elsewhere or stay 16 to 29 yd from it. Summons are put down 16 to 40 yd from the walk, nearly all 21 yd or more. No logged tank stands and waits before it passes, so
the puller's wait of `slice/i1903tb` (`BotPatrolCall.h`) is not taken.

## Changed

1. A totem, statue or banner is not put down where an unpulled creature notices it in the time it stands, a patrol on its walk included (`BotWayOrders::StandsUnnoticed`,
   gate `put_down` in `BotRotationMgrDsl.cpp`); Mirror Image asks what guardians ask; Wind Rush Totem asks for its whole time. It is not moved to another place: the cast is
   left until the place is free.
2. The healer goes through a patrol to a tank out of its reach only when the tank falls before the patrol has gone by (`BotWayRules::PassesPatrol`, `ClearsSec`, `LastsSec`).
3. A member that is attacked stands before a patrol, 6 s at most, instead of walking through (`AttackedGoesOn`).
4. A puller that waits on its way for its party or its pack keeps its chase off a patrol (`PullerView::Waits`).
5. The way of a gather's leg is looked at against where the patrols will be, and leads round the patrol's places at the seconds it would meet it
   (`RoundTimed`, `TakesTimedRound`; rows `pull.patrol_round`).

## What the wave shows of each

1. `put_down` refused 5 casts, in za, ze and zg. No totem was the patrol's first target (i1903th 2 keys, i1903tp 2).
2. The healer's `gave_up` at a patrol: 0 rows (5 in 5 keys before).
3. and 4. Members that walked on through a patrol's reach: 9 rows in 9 keys (33 in 12 before). Which of the rules did it is not separated.
5. `patrol_round`: 18 looks met a patrol; 3 took a new way (zb twice at 122 and 123 s, tzn once at 530 s), 4 found no better one, 11 none.

Each rule acted few times, so the drop of the joins is not divided among them.

## What still wakes a creature

- **zj (155.1 s, the patrol), zk (100.4 s, Keen-Eyed Striker 11000545)**: Call Dreadstalkers 104316 is cast in the same tenth of a second, 24 and 22 yd from the creature, and
  a Dreadstalker is its first target. `BotWayOrders::SummonsFit` asks only what notices the summons at the caster's own place; the Dreadstalkers run to the member's target.
- **zi (236.5 s)**: a Healing Stream Totem at the third gather's stand is the first target of the pack 11000564, 11000562, 11000592, 0.3 s before the tank's Moonfire lands on it. The
  healer stood 18.7 yd from 11000564; the rule's limit is 18.5 (notice reach 16.5 and 2 yd for where the totem stands beside its caster).
- **zd (275.3 s)**: the same pack entered with the tank as first target; 11000592 took the totem 2.8 s later. Counted by the check, not a creature the totem woke.
- **tzp (203.1 s, the patrol)**: struck by the Elemental Shaman's 1310209. Which effect carries it there is open.
- **za (128.9 s, the patrol)**: nearest member 23 yd, no blow, no target in its samples. Open.

## Deaths

None to second 420 in any of the 16 keys, so there is no killer and no unused defensive to list.

## World update, 06:10:42 to 06:20:42 PST (`tables/world-tick.txt`, windows of 60 s, percentiles are upper bounds of the timer's steps)

Median 0.064 to 16.4 ms, p95 8.2 to 32.8 ms, max 151.3 ms. The window to 06:21:42, in which the last two keys ended, has median 32.8, p95 65.5, max 145.7 ms.

## Files

`readers/run.sh check.py DB 420` gives `tables/check-*.txt`; `sets.py` and `gather.py` the medians; `trace.py` one entry. `mplus-run`'s check of the bots gave no answer (a party was
first read after its key had started). Unit tests: `tables/tests.txt`. Archives: `RAW-WINDOWS.md`.
