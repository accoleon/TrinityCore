# i1903fp: how our damage dealers open at a gather's stand

Offline run: no party was staged. "Ours" is measured in +24 archives of older builds; every "after" is a projection.

## Result

- Most of the first-10-second gap is creature count. At equal counts Arms is about 14% short, Feral 57%, Outlaw 45%.
- The rest is timing. Arms and Feral held their majors until 70% of the pack stood within 8 yd of the tank, or until the stand's 8 s bound. The references go at 65-75%, about 3.5 s sooner.
- The majors now go when 60% stand together, round the tank or round the dealer's own target: about 4.0 s after the stand instead of 6.5 s.
- **The projected gain is small.** One major is worth 1-7% more. That does not close the gap: route pull 12 dies about 3 s sooner (535 to 532 s).
- Larger gathers matter far more than the opener. Party damage would have to rise 15% to save 75 s.

## Where the gap comes from

17 reference stands (+21 to +25) and 102 of ours with 5 or more creatures: 82 with 5-7, 13 with 8-10, 7 with 11 or more. Only three reference stands have a Feral and an Outlaw.

| cause | references | ours | files |
|---|---|---|---|
| creatures at the stand | 13-18 on the first two | 5-7 on 80% | `stands.txt` |
| damage 0-10 s, k/s, 15+ alive; ours scaled from 5-7 by n^0.62 | Arms 887, Feral 1163, Outlaw 1314 | 764, 500, 718 | `project.txt` |
| first major after the stand, s (median) | Avatar 4.7, Incarnation 5.9, Adrenaline Rush 3.0 | 8.3, 8.3, 0.6 | `opening.txt` |
| 70% of the pack within 8 yd of the tank, s | 5 | 7.2 (5-7 creatures), 7.9 (8 or more) | `stacked.txt`, `latency.txt` |
| first second striking 3 or more creatures | Arms -1.5, Feral 1.4, Outlaw -6.2 | 2.9, 4.8, 3.8 | `curves.txt` |
| share of the living creatures struck a second, 0-5 s / 5-15 s | Arms .41/.81, Feral .25/.73, Outlaw .43/.64 | .43/.83, .32/.83, .35/.80 | `curves.txt` |
| major on cooldown at the stand | 3 of 21 | Arms 38, Feral 42, Outlaw 34 of 102; spent 34-46 s before | `latency.txt` |
| time held by the threat ceiling, first 10 s | not known | Arms 0.9 s, Feral 0.6 s, Outlaw 0 | `latency.txt` |
| Energy at the stand | Feral 120, Outlaw 78 | full | `opening.txt` |

- Our dealers strike as large a share of the pack as the references do. Targets per area strike are not the cause.
- Adrenaline Rush went off at 0.6 s, before the pack arrived.
- Single traces (`trace.py`) show Arms charging up to 42 yd out to a creature that was already running to the tank, and Feral using Burn Incense from 0.5 to 4.5 s after the stand. The references finish Burn Incense at 0 s or earlier.
- Bosses pulled with a carried pack: the references' dealers are 5-20 yd from the tank before the pull and cast majors at 1.4-5.7 s. In our 11 pulls they were about 50 yd from the boss, arrived at 5-8 s, and cast Avatar and Incarnation at 0.2-0.6 s, out of reach (`carry_ref.txt`).

## What the references do before the stand

- Arms: Sweeping Strikes 10.6 to 1.6 s before, Charge or Heroic Leap from 1 s before to 2.8 s after.
- Outlaw: Blade Flurry -2.7 s, Roll the Bones -1.7 s, Blade Rush -0.7 s, Between the Eyes 0.3 s, Adrenaline Rush 1.9 s. It is also the tagger.
- Feral: four Rakes, then Incarnation, Tiger's Fury, trinket and potion at 5.0 s, Primal Wrath 5.4 s, Frantic Frenzy 6.4 s.
- Bloodlust at about 3 s. Potions at 1.7-5 s.

## Changes

- `BotPullApproachOrders::PackStacked` (`pack_stacked`): counts the creatures round the tank or round the asking bot's own target, whichever is more. It also applies for the first 8 s after a boss is pulled with a carried pack.
- `BotAI::UpdateChainGatherAssist`: at the stand a melee member does not run out to a creature still coming to the tank from more than 12 yd.
- `BotDungeonMgr::ChainTrailStep`: on a carry's walk to its boss the members keep 14 yd behind the tank instead of 24.
- `BotLustOrders::BurstWaits`, new gate `burst_waits_for_stand`: in a trash fight a major waits for a stand within 30 s that has at least twice the creatures, and at least 5. New event `Combat.controller.burst_schedule`.
- `71_arms.dsl`, `103_feral.dsl`, `260_outlaw.dsl`: Avatar, Tiger's Fury, Incarnation, Berserk, Primal Wrath and Adrenaline Rush at 60%; Colossus Smash, Bladestorm and Frantic Frenzy stay at 70%. Sweeping Strikes, Blade Flurry and Roll the Bones go at the stand before the member has a target.
- Rules in `BotStandOpener.h`, tests in `tests/game/BotStandOpener.cpp`.

No resource pooling was added: Energy is already full at the stand. Rage and combo points of our bots cannot be read reliably from the archives.

## Before and after, k damage a second (`project.txt`)

| dealer | creatures | 0-10 s: reference / before / after | 10-40 s: reference / before / after | 0-40 s |
|---|---|---|---|---|
| Arms | 5 | - / 400 / 482 | - / 1053 / 1002 | x0.98 |
| Arms | 8 | - / 470 / 579 | 703 / 1207 / 1104 | x0.95 |
| Arms | 11 | 494 / 687 / 837 | 1409 / 1564 / 1477 | x0.98 |
| Arms | 17 | 887 / 764 / 930 | 1467 / 2009 / 1897 | x0.98 |
| Feral | 5 | - / 262 / 290 | - / 930 / 913 | x0.99 |
| Feral | 8 | - / 391 / 432 | 464 / 846 / 830 | x1.00 |
| Feral | 11 | - / 531 / 586 | - / 1090 / 1069 | x1.00 |
| Feral | 17 | 1163 / 500 / 552 | 2542 / 1774 / 1740 | x0.99 |
| Outlaw | 5 | - / 376 / 334 | - / 743 / 816 | x1.07 |
| Outlaw | 8 | - / 366 / 329 | 549 / 667 / 701 | x1.03 |
| Outlaw | 11 | - / 378 / 337 | - / 572 / 622 | x1.05 |
| Outlaw | 17 | 1313 / 718 / 640 | 1173 / 1417 / 1538 | x1.06 |

- **For Arms and Feral this mostly moves damage forward.** Over 0-40 s Arms loses 2-5%, because fewer creatures are in reach early. The major is ready again 2.5 s sooner, and with that counted an Avatar is worth x1.01 to x1.05, an Incarnation x1.03 to x1.06, an Adrenaline Rush x1.03 to x1.07 (`gate_spec.txt`).
- Outlaw gets slower in the first 10 s and gains afterwards: Adrenaline Rush no longer runs before the pack is there.
- 60% is the best or near-best threshold for all three. At 50% the majors go at 0.6-1.4 s: worse for Arms, no clear gain for Outlaw, slightly better for Feral with 8 or more creatures.
- Primal Wrath comes earlier too; one cast at 60% reaches 2.2 times the creatures-seconds of today's (`gate.txt`). It is not in the table.
- "17" scales our 5-7 creature figure. "-" means fewer than three reference seconds. Reference cells at 5 and 8 creatures are ends of larger fights and are left out where they mislead (Arms 5: 15 and 153).

### Route clock, seconds to the death of route pull 12 (`route_clock.txt`)

| party damage | slice/i1903fi | with slice/i1903ex's overlap |
|---|---|---|
| as now | 535 | 371 |
| x1.002 (the hold) | 535 | 370 |
| x1.005 (majors 2.5 s sooner) | 532 | 369 |
| x1.05 | 508 | 350 |
| x1.15 | 460 | 316 |

The hold for a larger stand saves 0.2% of fight seconds and 6% of the seconds with 8 or more creatures alive (`ahead_sim.txt`). A 45 s limit costs time, so the limit is 30 s.

## Threat

- On one creature in the first 5 s the tank deals 35k a second, Outlaw 34k, Arms 29k, Feral 4k; from 5 to 10 s 54k, 125k, 94k, 55k (`threat.txt`).
- The tank's threat was 3.8 times its damage in the archives' rows, with a wide spread (quarters 0.8 and 14.2). It is an estimate: I did not find the passive's factor in the client data.
- With that factor, Arms holds 39% of the tank's threat at 7 s after the change (24% before), and 77% in the worst tenth of stands (52% before). Feral 2%, worst tenth 38% (`threat_after.txt`).
- The dealers still stop at 50% of the tank's threat in an area fight, and never strike a creature the tank has no threat on. So the pack should stay on the tank, but **Arms will be held more often**, which eats part of its gain. The Outlaw's threat goes to the tank through Tricks of the Trade.

## What this cannot show

- The wait on the stack, the earlier area buffs and the shorter distance on a carry walk have no projected value. They are read from code and single traces.
- Nothing has run with a party. Whether Sweeping Strikes, Blade Flurry and Roll the Bones really go off without a target needs a party run.
- Uptime of the cleave buffs and defensive casts between the openers were not measured per stand.
- From 10 to 40 s the archives lack the rotation changes of slices i1903dr and i1903ds (Outlaw Blade Flurry 4.7 a minute against 16.1, Blade Rush 2.5 against 5.8).

Not fixed here: Burn Incense starts after the stand (`BotBoonOrders`).

## What one combined party run can check

`tools/mplus-compare/mplus-compare all --ref … --ours … --out DIR` gives the damage per spec. From the slice's archive:

| check | expected | query on `event` |
|---|---|---|
| first Avatar / Incarnation after a stand | median 4-5 s (was 8.3) | `latency.py` on the new archive |
| first Adrenaline Rush after a stand | 3-5 s (was 0.6) | `latency.py` |
| Blade Flurry, Roll the Bones, Sweeping Strikes before the pack | cast within 2 s of the stand | `opening.py` |
| dealers' distance to the boss at a carried pull | under 35 yd (was 50) | `carry_ref.py` |
| majors held for a larger stand | some rows, each followed by a cast at that stand | `select payload from event where type='burst_schedule'` |
| threat holds, 0-10 s | Arms mean under 1.5 s (was 0.9) | `select count(*) from event where type='threat_hold' and payload like '%hold_ceiling%'` |

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fp` | builds and boots, running revision 5f223e21711b |
| `tests/run-offline-tests.sh` | 738136 assertions in 495 cases pass, 3 cases new |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits`, `bot-event-log-schema` | pass |
| `compile_dsl.py --verify-migrations`, `--check-spells` | 54 rows current; 13 no-owner findings, as before |
| `wow-sql-migration check`, `check_ref.py --ref slice/i1903fp` | ok; current |
| `DBErrors.log` against the merge's boot | no new line; `did not pass Validate` 53 both, `Missing name` 0 |
| `bot-state-teardown.py --ref slice/i1903fp` | 0 findings |

Scripts run from this directory: `PYTHONPATH=. uv run -q --no-project --with 'click>=8.5,<9' python3 X.py`.
