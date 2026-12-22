# i1918d: the nav-link crossing leaves BotDungeonMgr

Offline refactor on `7c077dcad29` (`slice/i1903ea`) with `slice/i1903en` (`2b8c587285f`) merged: no party was staged. The new
home is one lane of `BotInstanceController`, `BotCrossOrders` (`src/server/game/Bots/BotCrossOrders.{h,cpp}`), with its pure
decisions in `BotCrossRules.h`; the table `bot_nav_link` is `BotNavLinks.{h,cpp}`. `BotDungeonMgrNavLink.cpp` and all `_nav*`
state are gone. Commits: `410810b93b9` (merge), `108b323dac1` (the move).

What stays of `_navMutex`: it also guarded the guide tables of `BotDungeonMgr` (`_boons`, `_pullChainOf`, `_pullChains`,
`_chainStands`, `_routes`), read by `BotDungeonMgrData.cpp`, `BotDungeonMgrRoute.cpp` and `BotPullApproachOrders.cpp` (two
places). It guards only those now and is called `_guideTablesMutex`.

## How the lane decides

* A crossing is each member's own. It is decided on that member's tick, at the place its movement code asks for a target, and the
  order (`BotOrder::OrderKind::Cross`, steps `approach` and `hop`) is given and taken in the same tick. An open hop owns the tick
  (`Execute`) from the place `UpdateCross` had.
* The order carries the hop or the approach: link, mouths, deadline, the use's progress. The member's record
  (`BotCrossOrders::Member`) holds what outlasts one order: link cooldowns, the two probe clocks, the stall sample.
* The run's part (`Party`) is the use link its tank last crossed, and when. Who is parted from the party follows from it and the
  positions (`BotCrossRules::FollowOf`), as before; no further list of members is kept, as nothing would read it.
* It waits: the tank in a use link's mouth until its party has closed up (`BotPrepOrders::GatherHolds`, `use_link`); a member
  while its tank stands in that mouth. It gives up: a hop after 12 s, a use after 45 s, an approach after 20 s / 120 s / 300 s or
  6 s without a yard gained.
* `Plan` (every 500 ms) decides nothing: it drops records of bots with no place on the controller and closed orders, and writes
  the order rows. A crossing order makes no bot busy for another kind and gives no chat line.

## Entry points before the move, and where they run

Every caller runs in the update of the instance map the bot stands on (one map-update thread at a time), unless noted.

| old entry point | callers | controller held |
|---|---|---|
| `TryNavLinkCross`, `TryNavLinkApproach` | guide walk, route fallback (`BotDungeonMgrGuideWalk`), pack picker (two, cross only), boon walk (`BotDungeonMgrMoveGate`), gate walk (`BotGateOrders`), run-back (`BotRecoveryOrders`), `UpdateStallProbe` (cross only) | yes, by `UpdateBot` |
| the same | follow (`BotAIParty`), chase (`BotAIMeleeGate`), follow stall (`BotAIFollow`, approach only) | no: taken by `BotRunRef::OfBot` |
| `UpdateCross`, `UpdateStallProbe` | `BotDungeonMgr::UpdateBot` | yes |
| `FollowUseLink`, `DropNavApproach` (three), `ReleaseChaseApproach` | `BotAIFollow`, `BotAIMeleeGate` | no: taken inside |
| `IsCrossing` | puller, route, tank spot, guide walk, boon, gate, preparation (own bot and members) | yes |
| `IsCrossing` | `BotBoonOrders::Plan`, `BotShelterOrders::Plan` | yes, by the controller's tick |
| `IsCrossing` | `BotAI::UpdateInstanceParty` | no |
| `_navHops`, `_navApproach`, `_navLinks` read directly | `BotPrepOrders.cpp`, `BotPrepOrdersHold.cpp` (three), `BotGateOrders.cpp` | yes, or a member's own tick |
| `ClearNavState` | dead member's tick, `LeaveRun`, `EndRun`; `StopBot` (world thread, logout) | `EndRun` yes; else no |
| `CountBotState` | the logout audit (world thread) | no |
| `LoadNavLinks`, `GetNavLinks`, `GetNavLinkMaps` | world init, `.bots navlinks` (world thread) | no |
| `CopyNavLinks` | `BotSteer` (two), `BotTravelMgr`, `BotGuideMgr`, `BotStageMgr` (map-update threads, open world too) | no |

Why the new place is safe:

* All lane state is on the controller and is touched only with its lock held (`BotRunRef`, or the caller holds it). No lock is
  added to the controller's. The old code already took the controller first (`BotRunRef`), then `_navMutex`, and answered no
  without a place in a run: a refused controller lock gives the same "no" as before in both asks.
* `IsCrossing` answered from `_navHops` alone. A controller lock is refused only to a thread that holds another instance's
  controller. The run is keyed by the group and its members' places move with it, so a member asked about by a lane is on the
  controller that lane holds, which never refuses its own thread; the other callers ask for their own bot and hold none.
* The lock-free answer while nothing crosses stays: `HopsLive` / `ApproachesLive` count the open orders of all instances. The
  count is kept by the slot itself (`OpenOrder`), so a controller that is dropped with open orders leaves no wrong count.
* `BotNavLinks` has its own `shared_mutex`; a map's links are handed out as a `shared_ptr` to a constant list, so a reload never
  frees the links an ask still reads.

## Functions

| old (`BotDungeonMgr::`) | new |
|---|---|
| `TryNavLinkCross` | `BotCrossOrders::TryCross`, with `MouthOf`, `NeedsCrossing`, `HopAllowed` |
| `TryNavLinkApproach` | `TryApproach`, with `HoldApproach`, `ChooseMouth`, `WalkToMouth` |
| `UpdateCross` | `Execute`, with `ExecuteUse`, `ExecuteSpline` |
| `UpdateStallProbe` | `StallProbe` |
| `PlanNavChain` | `PlanChain`; the search is `BotCrossRules::ShortestChain` |
| `FollowUseLink`, `DropNavApproach`, `ReleaseChaseApproach`, `IsCrossing` | `FollowUseLink`, `DropApproach`, `ReleaseChaseApproach`, `IsCrossing` |
| `ClearNavState` | `Forget`, called by `RemoveMember` (`LeaveRun`), `EndRun` and the dead member's tick; `Take` when the run moves |
| direct reads of the maps | `IsApproaching`, `ApproachesMouthOf`, `IsAtLink` |
| `LoadNavLinks`, `CopyNavLinks`, `GetNavLinks`, `GetNavLinkMaps` | `BotNavLinks::Load`, `Copy`, `Of`, `Maps` |
| none | `Plan` |

## Branches

`UpdateCross`:

| old branch | new place | rule |
|---|---|---|
| no hop anywhere / of this bot | `Execute`, first two returns | |
| hazard, or a wipe without the member's own recovery order: `dropped` row, a swim link's cooldown freed, tick handed back | `Execute` | `HopYields` |
| use hop: within 3 yd of the far mouth, `crossed` | `Execute`, `HopEnd::Crossed` | `HopEndOf` |
| use hop: 45 s, `timed_out` | `Execute`, `HopEnd::TimedOut` | `HopEndOf`, `USE_HOP_MS` |
| use hop: used, being teleported, or before the next try: wait | `ExecuteUse`, first return | |
| use hop in combat: `BotHealerReach::UseLinkInCombat` (i1903en) | `ExecuteUse` | unchanged |
| use hop: walk / wait / executed (`use` row) / refused (next try in 1 s) | `ExecuteUse` | |
| spline hop: `crossed`, `timed_out` after 12 s, the swim log lines | `Execute` | `HopEndOf`, `HOP_MS` |
| first leg done (swim: 1 yd in 3D; else 0.5 yd or no farther than the mouth) | `ExecuteSpline` | `FirstLegDone` |
| point move again: leg switched, 250 ms, slot lost, spline ended | `ExecuteSpline` | |

`TryNavLinkCross`:

| old branch | new place | rule |
|---|---|---|
| no bot, dead, key off, no place in a run, hop in flight, no links | `TryCross`, start | |
| the mouth: first match, nearest of the swim mouths, sunk below the shore, cooldown | `MouthOf` | `TakesMouth`, `SunkBelow` |
| the tank stands in the use link's mouth (not for `run_back`) | `TryCross` | `TankHoldsMouth` |
| one probe a second | `TryCross` | |
| the chain decides (not `NORMAL`, not a chase, not swim) | `NeedsCrossing`, `PlanChain` | `TakeOf`, `ShortestChain` |
| no path: commit; a use link only when its far side is nearer | `NeedsCrossing` | `TakeOf`, `FarSideTakes` |
| incomplete: no ground gained; else the mesh does not cross and the far side is nearer | `NeedsCrossing` | `TakeOf`, `MeshCrosses`, `FarSideTakes` |
| swim: always | `NeedsCrossing` | `TakeOf` |
| the tank waits for its party (`use_link`), the probe not spent | `TryCross` | |
| via the near mouth; a swim's rise point | `TryCross` | `ViaMouth` |
| walk validator: `refused` / `would_refuse`, 120 s cooldown, the approach ends `refused` | `HopAllowed` | |
| cooldown, the tank's use link, the approach ends `crossing` / `crossing_other`, the `hop` row, the spline | `TryCross` | |

`TryNavLinkApproach`:

| old branch | new place | rule |
|---|---|---|
| held: same target, chase changed | `HoldApproach` | `HeldForOf` |
| held use or chain: `z_change`, `own_path_normal`, `own_path_short`, `far_no_nearer` | `HoldApproach` | `Fell`, `ReleaseOf` |
| held other link: `no_progress` after 6 s, 120 s cooldown | `HoldApproach` | `ProgressOf` |
| held: walk on | `HoldApproach`, `WalkToMouth` | |
| `in_mouth`, `target_changed`, `timed_out`; probe at once / cooldown / open | `HoldApproach` | `AfterOf` |
| one probe in 2 s; the own walk suffices | `TryApproach` | `OwnWalkOf` |
| the chain's first mouth, by path or the wider search | `ChooseMouth` | |
| each mouth: reach, polygon cap, cooldown, far side, near walk | `ChooseMouth` | `InApproachReach`, `CappedAllows`, `FarSideWins`, `NearWalkOf` |
| none (`stalled` row), the member's own point, the time allowed, the walk | `TryApproach` | `ApproachMs` |

`UpdateStallProbe`: the 1 yd / 4 s clock is `StallOf`; the swim mouth, the wipe and hazard test and the target (victim, else the
guide walk's point) are in `StallProbe`.

## State

| old | new |
|---|---|
| `_navHops`, `_navApproach` | the open order of `Member.Hop` / `Member.Approach` (`BotOrder::CrossFields`) |
| `_navHopsCount`, `_navApproachCount` | `HopsLive`, `ApproachesLive` |
| `_navLinkCooldown`, `_navProbeMs`, `_navApproachProbeMs`, `_navStall` | `Member.Cooldowns`, `ProbeMs`, `ApproachProbeMs`, `StoodAt` + `MovedMs` |
| `Run::Nav.TankUseLinkId`, `TankUseLinkMs` | `Party.TankLinkId`, `TankLinkMs` |
| `_navIslands` (by map, all instances) | `State.Islands` (per instance) |
| `_navLinks` | `BotNavLinks` |
| `NavIslands::Complete`, `NavApproach::Tz` | removed: nothing read them |
| `BOT_DUNGEON_NAV_*`, `BOT_DUNGEON_USE_*` | the bounds in `BotCrossRules.h`, the cadences in `BotCrossOrders.cpp`, same values |

## Differences that remain

* A run that moves to another instance: its members keep their cooldowns, their hops and approaches end there. Before, a hop in
  flight went on for up to 12 s (a use: 45 s) toward the coordinates of the instance left behind, on whatever map the bot stood.
* The navmesh islands are flooded per instance instead of once per map for all instances: N copies of a dungeon flood N times a
  minute at most, each on its own map's thread, and no longer block every other instance's asks while they do. A polygon ref is
  taken from the instance's own navmesh.
* A held approach's "is this a use link" is the order's own (from when it was given), not read again from the table: it can differ
  only for a link changed by a reload while a member walks to it.
* `Group.controller.order` rows of `kind=cross` are new: `step` (approach, hop), `link`, `link_kind`, `asker`, `use_entry`,
  `near_x/y/z`, `far_x/y/z`, `chain`, `age_ms`. They carry the pull plan's fields like every kind, so an order in a fight reads as
  one no plan entry covers.
* A `Travel.navlink.*` row has the same fields and values; a member that dies or leaves in a hop writes no `cross` end
  row, as before, and neither does one whose run moves (new, first point above); the order row says `cancelled` / `window_closed`.

Read and left as they are, none changes a decision with today's data: a two-way `drop` link would be crossed upward from its far
mouth by `TryCross` (the approach and the chain leave that direction out; all 28 drops are one-way); a two-way use link would be
used from the far mouth, where its object does not stand (both use links are one-way); a `drop` link with an object counts as a
use link in a run (the one such row is on map 2552, the open world).

## Merges (`git merge-tree` against the branches as of this run)

| with | conflicts |
|---|---|
| `slice/i1903ea` (`af99c43ba28`) | `BotBoonOrders.cpp` (one line: take theirs, with `BotCrossOrders::IsCrossing(puller)`), the generated rotation SQL (regenerate) |
| `slice/i1903eo` (`cd802626c4a`) | `BotBoonOrders.cpp` (the same line), the generated boss-cast SQL (regenerate) |
| `slice/i1903ep` (`0ae53a0c0f6`) | `BotBoonOrders.cpp` (the same line and two more), `BotAIParty.cpp` (the include block: keep both), the generated boss-cast SQL |
| `slice/i1903es` (`344be34a899`) | none |

After each merge, `rg -n 'sBotDungeonMgr->(IsCrossing|TryNavLink|DropNavApproach|CopyNavLinks)|_navMutex|_nav[A-Z]' src/server/game/Bots`
has to find nothing (hits in `PathGenerator` aside): `slice/i1903ep` adds one such call (`state.Busy = sBotDungeonMgr->IsCrossing(member)`)
that merges without a conflict and does not compile. The renames are `sBotDungeonMgr->IsCrossing` to `BotCrossOrders::IsCrossing`,
`TryNavLinkCross` to `TryCross`, `TryNavLinkApproach` to `TryApproach`, `CopyNavLinks` to `BotNavLinks::Copy`, and `_navMutex`
round a guide table to `_guideTablesMutex`. None of the four changes `BotDungeonMgrNavLink.cpp`. The merged results were not built.

At landing in the root repo: `docs/bot-events.md` needs `kind=cross` for `Group.controller.order`, and its three mentions of
`BotDungeonMgr::TryNavLinkCross` / `TryNavLinkApproach` / `UpdateCross` the new names; `dev-tools/nav-links/README.md` names the
old functions too.

## Numbers a party run checks

`sqlite3 -readonly <bots-events.sqlite> < docs/evidence/i1918d/crossing.sql`. The same query on the archived run of `i1903dn`
(`$RUNTIME_ROOT/evidence/i1903dn/bots-events-final.sqlite.zst`, md5 `f8315a0848e089bdc916fa69940de6c7`) is `crossing-base-i1903dn.txt`. The Den of Nalorakk's two
pyres were links 413 and 414 there and are 485 and 486 here.

| number | base (i1903dn) | expected |
|---|---|---|
| hops started / ended | 59 / 59 | equal, but for members that died or left in a hop |
| `cross` `crossed` of the hops | 58 of 59 (1 `timed_out`, asker `run_back`) | no lower share |
| `use` rows | 59 | one per hop that reached the object |
| askers of the hops | follow 38, run_back 12, nopath 9 | the same askers |
| `approach` `walking` | 34 | each ends in one `crossing`, `released`, `in_mouth`, `timed_out` or `target_changed` row, or with the member's life or place |
| `approach` `released` `no_progress` | 0 | 0 at the pyres |
| order rows `kind=cross`, `step=hop` | none | `issued` = `landed` + `missed` + `expired` + `cancelled` |

Also: no member stays behind at a pyre (`Group.lead.regroup` `hold=use_link` ends without `gave_up`), and the seconds a revived
member waits at the pyre, `slice/i1903en`'s own number.

## Checks

* `./dev-loop.sh --stack i1918d` at `108b323dac1`: built without a compiler warning, booted, running revision ok.
* `.bots navlinks reload`: 124 lines (116 links on 6 maps, 2 gates), the same as from the base binary (`410810b93b9`), by `diff`.
* `DBErrors.log`: no line the base boot does not have. The scripts that fail `Validate()` are the 53 of `slice/i1903ea`'s boot.
* `wow-sql-migration check`: `verdict: ok`. No SQL is added; the merge regenerated the rotation SQL from the `.dsl` files.
* Unit tests: `[cross]` 12 cases, 121 assertions; `[bots]` 65 cases, 1986 assertions; the whole binary 418 cases, 719448 assertions;
  all passed.
* `old-vs-new.cpp` compares the removed code's branches (transcribed) with `BotCrossRules` on 2,000,000 random inputs: the commit
  rule, the own walk, the near walk, the held target, the end, the release and the chain search: 0 differences. Build:
  `g++ -std=c++20 -O2 -I<dir with a Define.h that names uint8, uint32, int32, uint64> -Isrc/server/game/Bots docs/evidence/i1918d/old-vs-new.cpp`.
* `tools/tests/bot-state-teardown.py --ref slice/i1918d`: the same 19 findings as the base, none in this lane.
* `tools/tests/bot-event-log-schema.py`: ok (0 failing).
