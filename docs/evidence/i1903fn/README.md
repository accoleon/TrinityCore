# Interrupts in gathers: which casts finish, why, and the rule that hands a cast on

Offline: no party was staged. Ours are 148 parties at +24 from five archives (`RAW-WINDOWS.md`), retail the five stored references of
+21 to +25. All archives were recorded before the kick hold and the step-in walk of i1903eh, which the merged tree (a84d91ee504) holds, so
results are given for three states: the archive, the merged planner and this branch.

## Which casts finish (`table.txt`)

"5289 of 7093" counts kicks over begun casts; the rest were mostly stopped by a control spell or ended with the caster.

| cast of Earthwhisper Tender 241814 | begun | interrupted | control | caster died | unexplained | finished | one costs |
|---|---|---|---|---|---|---|---|
| Earth Bolt 1241214, ours | 4452 | 3477 | 403 | 34 | 22 | 516 (12%) | 549k, 53% of the target's health; 25 deaths |
| Earth Bolt, +24 reference | 64 | 48 | 7 | 3 | 1 | 5 (8%) | 609k |
| Earth Bolt, five references | 250 | 207 | 18 | 8 | 2 | 15 (6%) | 593k |
| Healing Breeze 1297696, ours | 502 | 364 | 43 | 5 | 1 | 89 (18%) | heals 16.4M (21.9M with 7+ creatures) |
| Healing Breeze, five references | 80 | 68 | 6 | 2 | 2 | 2 (2%) | |

The Tender is the only interruptible caster of route pulls 1-12. Finished Earth Bolts:

| | ours, % of begun | ours, per caster and minute | five references, % | per caster and minute |
|---|---|---|---|---|
| 1-3 creatures | 7% | 0.65 | 0 of 9 | 0.00 |
| 4-6 | 11% | 0.99 | 3% | 0.26 |
| 7-10 | 14% | 1.03 | 5% | 0.33 |
| 11-14 | 39% | 2.74 | 9% | 0.63 |
| 15+ (ours: 22 casts) | 32% | 2.06 | 6% | 0.39 |
| 1 Tender alive | 10% | 0.83 | 2% | 0.16 |
| 2 Tenders | 13% | 1.26 | 11% | 0.72 |
| 3 Tenders (84 casts) | 54% | 4.05 | never happened | |

The number of Tenders matters more than the number of creatures. The references never had more than two alive together.

## Why ours finish (`causes.txt`, `unfired.txt`)

605 finished casts of the Tender:

| cause | all | 7+ creatures |
|---|---|---|
| ordered, not carried out in time | 56% | 30% |
| three or more members dead or over 60 yd away | 21% | 44% |
| an interrupt ready, its owner out of reach | 13% | 19% |
| ready and in reach, not ordered | 4% | 2% |
| only the healer's in reach, not ordered | 3% | 1% |
| ready a step-in away, not ordered | 2% | 4% |
| no interrupt ready | 1% | 0% |

- The 337 orders not carried out: 110 Pummels refused by the core during Bladestorm (already fixed in the merged tree), 79 step-ins that did not
  arrive, 64 interrupts on cooldown when the cast began, 58 kickers that left their reach, 24 in reach without an attempt, 2 at the edge.
- What they share: an order its member could not carry out kept the cast from every other kicker, and from the stops until the last 350 ms.
- A stun, incapacitate or fear was ready in reach for 51% of the finished casts. The Brewmaster rotation spends Leg Sweep at three attackers.
- No cast had the kicks of two members. Interrupts on cooldown had last stopped Earth Bolt (928) or Healing Breeze (141): none was spent on a
  cast of low worth. Line of sight is not recorded and could not be separated from reach.

## What the references do (`reference.txt`)

- They kick later: quartiles 0.93 / 1.28 / 1.69 s into the cast with one Tender, 1.26 / 1.69 / 2.06 s with two; ours 0.06 / 0.13 / 0.20 s.
  The next cast of the Tender comes 5.0 s after an interrupt (retail 5.7), so a late kick also delays every later cast.
- Interrupts a minute of combat, +24 reference: Arms 1.30, Outlaw 1.30, Brewmaster 1.18, Feral 1.03, Restoration 0.59; controls 0.24, 0.47, 0.16,
  0, 0. All five interrupt.
- 45 interruptible casts finished in five runs, 39 of them with an interrupt ready (reach is not known there). No cast is clearly let through on
  purpose: Lightning Bolt 10%, Earth Bolt 6%, Frigid Roar 6%, Healing Breeze 2%, Winter's Shroud 1%, Arc Lightning 0%.
- Whether they pull the casters into the stack is not answered here.

## The rule

`BotKickPlan` (pure), used by `BotRotationMgrKick.cpp`; no row per creature, no new `Bot.*` key.

1. **Hand-over.** An open cast whose ordered member cannot kick now (`CanKickNow`: dead, out of reach, interrupt not back, or in reach for 500 ms or
   more with under 700 ms left) goes to a member in reach with its interrupt ready, at most three times; the first order is cancelled. The healer takes
   a damage cast only under 1.4 s before its end. An order is carried out 250 ms after it was given at the earliest.
2. **Worth.** A cast without a timeline entry costs its learned damage. A member held for a predicted cast takes an open one of the same or higher cost
   (at the same cost: of the same or higher danger).
3. **Stops.** A cast whose kicker will not be in time (`KicksInTime`) is open to stops. An area stop needs two casts no interrupt takes, or one plus casts
   it takes along (`StopWorth`); their unfired kicks are cancelled and stay ready.
4. **Leg Sweep** is left to the stop orders while two or more casters live (`interrupts_short`, a new rotation gate).

## Before and after (`replay.txt`, `variants.txt`)

The recorded casts replayed through both planners, finished casts:

| | begun | archive | merged planner | this branch |
|---|---|---|---|---|
| all | 4931 | 605 | 757 | 542 |
| 1-3 creatures | 948 | 73 | 55 | 28 |
| 4-6 | 3155 | 354 | 507 | 344 |
| 7-10 | 586 | 87 | 97 | 82 |
| 11+ | 242 | 91 | 98 | 88 |
| damage a minute with a Tender | | 685k | 901k | 636k |

Generated gathers, finished Earth Bolts a minute and their damage a second:

| gather | Tenders | merged | this branch |
|---|---|---|---|
| 7 creatures (pulls 1-3, 7, 8) | 1 | 0.4, 4k | 0.1, 1k |
| 11 creatures (pulls 4-6, 8, 9) | 1 | 0.4, 4k | 0.1, 1k |
| - | 2 | 1.2, 11k | 0.4, 4k |
| - | 3 | 6.0, 55k | 4.3, 39k |
| 17 creatures (pulls 10-12) | 4 | 14.9, 136k | 13.0, 119k |

- **Against the archive the gain is small at 7 creatures or more** (178 to 170 finished casts): there most casts finish with members dead or far away.
- **The hand-over carries the gain.** Without it the branch finishes 756 recorded casts, as the merged planner. Taking held casts along with an area stop
  (563 without it) and keeping Leg Sweep (564) add little.
- A longer kick hold and keeping an interrupt back for Healing Breeze were tried and dropped: no gain.
- **Without control spells the branch gains almost nothing in generated gathers** (one Tender 0.6 to 0.4, four 20.8 to 20.5): it depends on the
  stops where the interrupts run out.
- The branch is better at every assumed rate of missed orders (0 to 20%) and every kick hold tried (0 to 1.6 s).

**Four Tenders are more than a party can interrupt.** They begin about 36 Earth Bolts a minute; five members interrupt about 16. A 17-creature gather of
pulls 10-12 therefore takes about 13 finished Earth Bolts a minute, 119k damage a second, whatever the planner does. `BotGatherCapacity.cpp` belongs to
another run and was not changed: it should count this, or keep a gather to two Tenders as the references do.

## What this cannot show

- The replay compares rules; it does not forecast a party. Recorded casts keep their start, so a later kick does not delay the next cast, which
  makes both planners look worse than the archive.
- `sim.cpp` uses the server's planner code, but its own copy of the choice of stops and of walking. Assumed: 3% missed orders, walks at 7 yd/s that
  arrive, distances drawn from 2997 recorded casts, Tenders dying over the last 45% of the fight.
- Walks that fail in the server, line of sight and facing are not in it. Dead and distant members are not changed by this branch.
- The later casters (Frigid Mauler, Stormbound Mystic, Fractured Shivercore, Loa Speaker Nanea) hardly occur in the archives at +24.

## Merge and checks

Merge of a84d91ee504 without conflicts. Rotation SQL regenerated from the `.dsl` files (54 rows). The results of the checks are in the run's report.

## Numbers for the next party run

Add its archive to `SETS` in `casts.py`, then:

    cd docs/evidence/i1903fn
    uv run -q --no-project --with 'click>=8.5,<9' python3 -B casts.py
    python3 -B table.py; python3 -B causes.py
    uv run -q --no-project --with 'click>=8.5,<9' python3 -B unfired.py

| number | archives | expected direction |
|---|---|---|
| finished Earth Bolts, 1 / 2 / 3 Tenders alive | 10% / 13% / 54% | lower with 1 and 2 |
| finished Healing Breezes | 18% | lower |
| "ordered, not carried out in time" of the finished | 56% | clearly lower; if not, the hand-over does not work in the server |
| seconds into the cast at the kick, median | 0.13 | about 1.2, from the merged hold |
| casts with two members' kicks | 0 | 0 |

Events, on the unpacked archive:

    select type, count(*) from event where subsystem='Group' and feature='controller' and type in ('stop_order','interrupts_short') group by type;
    select sum(json_extract(payload,'$.kicks_freed')) from event where feature='controller' and type='stop_order';
    select count(*) from event where feature='controller' and type='order' and json_extract(payload,'$.reason')='other_order';

Replay: `sh build.sh`, `python3 -B replay.py`, `sh variants.sh` (after `table.py`'s input exists in `/tmp/fn`).
