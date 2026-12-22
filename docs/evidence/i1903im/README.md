# i1903im: merge round E (Den of Nalorakk, map 2825, Mythic+)

Base `slice/i1903ii` f25bbace3bf. Built and waved revision `d179e103a72`.

## Merges

| commit | merged | conflicts and resolution |
|---|---|---|
| 1dba4eb83ac | i1903ig 04a3ad785de | none |
| e90cfb19564 | i1903ic 89792a8f4cf | none; `git grep -nw Guarded -- 'src/server/game/Bots/BotCooldown*' src/server/game/Bots/BotRotationMgrCooldownOrders.cpp` finds nothing |
| b31fefa5099 | i1903hz 9e9e09533aa | `tests/game/BotPullApproach.cpp`: the one test hz adds is already in the base, the other side of the hunk is the base's own tests; markers removed, file equals the base's (`merge-hz-resolution.diff.txt`) |
| b7450d53de1 | i1903ib be94d91a1c1 | `BotAIHazard.cpp`: `IsCastArea` beside `PartyMemberNotTank` and `PackReach`; the kept-hazard test as the task gives it. `tests/game/BotHazardEscape.cpp`: both sides' cases (`merge-ib-resolution.diff.txt`) |

`d179e103a72` adds the timers `gather_choose` (`BotGatherCapacity::Choose`) and `cooldown_plan` (`BotRotationMgr::PlanCooldownOrders`): the merged
tree timed neither. No SQL or rotation source differs from the base.

## The reserve and the held cooldowns (`BotCooldownPlanner`, `BotRotationMgrCooldownOrders.cpp`; read, not changed)

No case found where both answer the same cooldown in opposite ways in ordinary play; they have different scopes.

- The reserve (`KeptInReserve`, `Overwhelmed`) applies only where `GatherPressure` has a value: a party under ten in a dungeon with no
  encounter in progress. A held cooldown (`Held`) comes from a sequence or `Later` plan row, which is made for an engaged boss's windows.
- Where they could meet (a plan row still standing with no encounter in progress), the reserve wins: it sets `ReadyInMs` 1 first, the `Held`
  marking takes only cooldowns with `ReadyInMs` 0, so `DiesNow` does not release a reserved one.
- "Dying" differs: the reserve yields to two members at 40 % or less, or to `Overwhelmed` (300 % lost in 5 s with one at 40 %); a held one
  yields to one member at 25 % or less whom periodic damage kills.
- Inside i1903ic: `CooldownOrderGate` refuses an own cast that a **sequence** row holds with no `MemberDiesNow` exception; the reactive
  planner releases it, and the own rows release only a `Later` one. So "the reactive planner and the own rows spend a held one when a member
  dies" holds for the own rows only for later turns.

## `BotPullApproachOrders::Advance`: the order of decisions

1. Gather bound (chain time less the jailer waits, `Jail.HeldMs`) and the tank's health stop the drawing.
2. Finished legs are closed, `no_way` after `WalkHoldSinceMs` 10 s (2.5 s while fighting) included.
3. No leg left: stand or walk back.
4. The order has arrived: nothing else is asked.
5. `JailHolds` (i1903hz, gathers only): true ends the tick.
6. The way is checked (every 250 ms); only then `AtClosedWay` (i1903hx) decides about a creature that closes it.

The jailer wait decides first. One edge, read in the code and not seen: `CloseOrder` does not reset `WalkHoldSinceMs`, so a hold that
`AtClosedWay` started runs on if the jailer wait begins afterwards, and step 2 can skip the leg as `no_way` during that wait.

## Checks

| check | result |
|---|---|
| offline tests, new directory `/build/im-tests-1`, 6 jobs | 749624 assertions in 739 cases pass |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` (`SRC=tree`) | exit 0 each |
| `compile_dsl.py --verify-migrations`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown --ref slice/i1903im` | 0 findings |
| `bot-event-log-schema --ref slice/i1903im` | ok |
| `wow-sql-migration check --stack i1903im` | ok, 0 pending |
| boot | `Missing name` 0, FATAL 0, ASSERT 0 (before the wave and after the restart) |

Configuration: the slice's `bots.conf` is a copy of i1903if's (`KeystoneForces` 1, `ForcesLeaveOut` 0, `GatherMaxCreatures` 0,
`OverlapPullYards` 80, `WalkOnLeftoverSeconds` 4, `GatherLearn` 0, `Bot.Perf.Enable` 1, `Bot.AutoLogin.Max` 100).

## Wave (`wave.sh`; va vb +20, wa wb +24; party run 5's stage files `../i1903ea/den-key{20,24}.stage`)

Seconds from each key's `running` row. The agent-exit hook (`tools/stack/autohold`) stopped the stack while the run waited, so wb's window
ends at 319 s and vb's at 309 s instead of 360 s.

| party | first gather killed | second gather | deaths | later |
|---|---|---|---|---|
| wa +24 | 78 | killed 208 | 3 (94, 97, 309) | |
| va +20 | 77 | killed 125 (2 creatures) | 5 (194-233) | third gather (13) wiped 251 |
| wb +24 | 102 | chosen 237, **not finished at 319** | 0 | |
| vb +20 | 85 | killed 242 | 0 | third killed 305 |

No crash, ASSERT or FATAL.

Rows of the merged branches: `patrols` with a chance in `capacity.decide` (`11000504:245855:30:100`, `11000565:245855:17:40`);
`avoid.hazard` with `close` `victim` 35, `pack` 23. **Not shown:** `cover` (no boss pulled, so no `cooldown_plan` row), the jailer wait (no
`jail_*` row), i1903ig's boss places (no boss).

| timer | calls | longest, us |
|---|---|---|
| `pull_way` | 17 | 1078 |
| `gather_choose` | 13 | 4865 |
| `cooldown_plan` | 14916 | 2009 |

All under 5000 us. `gather_choose` is close to it. `cooldown_plan` here holds no boss window, so the sequence plan's new deal
(`MaxDealSteps`) never ran: that time is still unmeasured. Also seen, not traced: `dungeon_puller` longest 242 ms and `map_update_dungeon`
281 ms in the windows of the first gathers.

The twenty staged bots are deleted (`delete.stage`; 0 such characters left).
