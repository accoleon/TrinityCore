# i1903io: the refused clicks at the Barrels of Apples and the gate that failed for good (Den of Nalorakk, map 2825)

Base `slice/i1903im` b8f53e89ca8. Fix 98a94548bfe. Read: party run 6 (`../i1903if`, run_id 5) and item 1855's archive.

## Cause

**The clicks went to another barrel, the one already used.** The gate gave the travel hop only the creature entry (245716), not the spawn.
`ExecutePlanHop` searched 100 yd round the *member* and took the live creature of that entry nearest the hop's source. The four barrels stand in
three places; a used one stays alive. For a member within 100 yd of the used barrel 11000453 and more than 100 yd from 11000492 or 11000469, the
search finds only 11000453.

- All seven give-ups of party run 6 (parties 2, 3 twice, 7 twice, 11, 12; the gate failed in 3 and 7) have their member 187-197 yd from the barrel
  asked and beside 11000453 (`tables/run6-barrels.txt`).
- Server.log names the clicked spawn: 11000453, five more times for each give-up, "handled 0" (`tables/run6-server-log-clicks.txt`).
- Nothing the member carried refused it: no offering held, form, mount, cast, combat, range or line of sight. Members beside 11000453 clicked at
  once; one ordered from (4250, -5136) was walked *back* to it (party 3, 917 to 925 s).
- The other uses succeeded because the member stood more than 100 yd from every other barrel, or the asked one was in the search.

**Why "the cast was refused" stands in used rows too.** A barrel's row spell is Gather Apples 1239300, an open-lock on a gameobject: cast at the
creature it always fails. The creature's script (`OnSpellClick`) gathers and withdraws the spellclick. The hop judged by the cast, the gate by the
flag. A used barrel has no flag to withdraw, so there both said refused.

**Why the gate failed for good.** Five refusals in one second put the spawn in the set of the used ones. With 5 of 6 offerings the gate waited 60 s, wrote
`no_spawn_left`, and 60 s later the guide went on to Sentinel of Winter behind the closed door.

## Correction

| place | change |
|---|---|
| `BotTravelMgr::PlanHop::SpawnId`, `PickHopObject` | the caller names the spawn (gate, boon). Without a name the nearest object found counts only when one nearer the source would have been in the search too; else the bot walks to the source |
| `FindHopGameObject`, `UsePortal` | the same rule for gameobjects: they took the one nearest the bot |
| `ExecutePlanHop`, spellclick | a click whose creature withdrew its spellclick is done; the summary names the clicked spawn |
| `BotGateOrders::SetAside` | a spawn given up (refused, stalled, cast without outcome) is open again after 30 s, 60 s, ... at most 180 s |
| `OpenUnused`, `gate.again` | out of spawns or of time, every spawn that still offers its click is opened again; the gate fails only with none |
| `TakeUpAgain`, `ReturnToGuideOrder` | a failed gate is looked at every 10 s; with an unused spawn it is taken up and the guide goes back to its order |

Other uses of the hop with the same cause (`bot_travel_edge` against the spawns, like objects within 200 yd of the source): flight masters 33359
Lor'danel (80 yd apart) and 162666 Oribos (177 yd); portals 195139 and 195140 on map 530 (70 yd). All follow the rule now; none was run here.
The navigation links that use an object (`bot_nav_link`: gameobjects 453062, 616377, 616428) have one spawn each.

## Item 1855: not the same cause

Its two give-ups are `stalled`, not refused, and no barrel is in them (`tables/item1855-gate.txt`). The tank died twice in the void (environmental, fall to void, 342 s and 807 s), stood
up at the entrance, and `lead.regroup` held its walk for the members, who went on without it (187 to 446 yd). The gate's 120 s stall clock ran through
that hold and gave up 11000480 and 11000458; the 900 s bound ended the gate. On this base the regroup hold is asked before the gate
(`BotPullerOrders.cpp`, `PartyHolds` before `Decide`), so the gate's clocks move on by the hold (`GapStepOf`): read in the code, not run. Its second
run's `no_spawn_left` came 10 ms after the last urn's click, before the cast ended; the present 60 s wait covers it. The tank left behind is a
separate defect, not touched.

## Wave on the fix (`tables/wave-barrels.txt`, `wave-errands.txt`)

+24, `../i1903ea/den-key24.stage`; `.bots atboss` without the offerings kills the trash on the way and leaves 0 of 6 (`atboss-k.stage`). No stage
file starts there by itself. ka kb kc went that way. kd ke kf were placed before their keystones ran, stood behind the start barrier, were put back
and then beside 11000453 during a route pull (`back-k.stage`, `beside-k.stage`): they played the route on, not the wanted state. So la lb lc were staged the
same way as ka, their members put beside 11000453 at 11000453's use (`beside-l.stage`). All nine are counted.

| spawn | used | refused | given up |
|---|---|---|---|
| 11000453 | 9 | 0 | 0 |
| 11000492 | 8 | 0 | 0 |
| 11000469 | 8 | 0 | 0 |
| 11000479 | 5 | 0 | 0 |

| party | ka | kb | kc | kd | ke | kf | la | lb | lc |
|---|---|---|---|---|---|---|---|---|---|
| gate | done | done | done | done | done | done | done | done | done |

Three uses began in the refused state, the used 11000453 the only barrel within 100 yd of the member: kd to 11000469 (147.6 yd, used 19 s later), lb to
11000469 (157.9 yd, 18 s), lc to 11000492 from beside the used barrel (182.8 yd; that order ended in a fight, a later one used it). Two more (ka, kb to
11000469) began with 11000453 the only one in the search and still unused: the old rule would have used that one in its place.

## The second chance (builds with injected faults, not committed; `injected-*.diff.txt`)

- Every barrel click refused for 300 s, 90 s aside (`tables/injected-refusals.txt`): six more give-ups, 11000453, 11000469 and 11000492 were ordered again and
  used, both gates done.
- One party's gate failed by force at 233 s, looked at again after 80 s (`tables/injected-failure.txt`): it stood at the closed boss, `gate.again`
  at 313 s, done at 564 s.
- Not seen in a run: `gate.again` after the 60 s wait or the 900 s bound, and the guide going back an order (the gate was taken up before the guide left it).
  The decision is unit tested (`OutOf`), the calls are read only.

## Checks

| check | result |
|---|---|
| offline tests, new directory `/build/io-tests-1`, 6 jobs | 749641 assertions in 742 cases pass |
| `bot-state-teardown --ref slice/i1903io`, `bot-event-log-schema --ref slice/i1903io` | 0 findings / ok |
| boot of the committed build | `Missing name` 0, FATAL 0, ASSERT 0 |

New rows: `Group.gate.again` (`boss`, `unused`, `reason` `timeout`, `no_spawn_left`, `unused_spawn`), `Group.lead.drive` result `guide_return`. `gave_up` now means set aside.
No new configuration key, no SQL.
