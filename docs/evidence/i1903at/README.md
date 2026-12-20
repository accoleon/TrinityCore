# i1903at: death and wipe recovery in the instance controller (item 1903, a step of item 1918)

## 1. Cause (i1903al walk, i1903aq combined run 3)

- `BotDungeonMgr::UpdateWipe` (BotDungeonMgrWipe.cpp, removed here) handled only a wipe (3 of 5 dead). A single death had
  no run-level recovery: the corpse decided alone (`BotAI::HandleDungeonDeath` / `ResolveRezWait`: wait 90 s for a
  carrier, else release to the entrance), and the revived member was then just a follower. When the dead member was the
  tank, the revived tank stood at the entrance and *was the puller*: its guide walk and gather hold led from the entrance
  (i1903al: `held engaged`, `held_gave_up`, then a `walk_clear` pull of Thornclaw Gatherer at the entrance), while the
  four others followed a leader 300+ yd away.
- "nopath": `BotGroupStuckMgr` classified a path as `stranded nopath` on `PATHFIND_INCOMPLETE`, which is what any path
  longer than the pathfinder's polygon cap returns - a 260-320 yd walk back along the route, not an island.
- The wipe regroup walked everyone to the *entrance* in a straight `MoveTo` and relocated (teleported) members that could
  not get there; the party then re-walked the whole cleared dungeon. In i1903aq the second wipe came 2.5 min after the
  first, the Spirit of Hunger pack having followed the party to the entrance.

## 2. Design: the recovery lane (`BotRecoveryOrders`, order kind `recovery`)

The controller (`BotInstanceController::Update`, every 500 ms) owns the recovery; bots execute orders.
- Cleared route: the tank's walk, a point every 6 yd from the run's entrance (`Run::Recovery.Route`, up to 4000 points).
- Wipe latch and bound moved from `UpdateWipe` (same keys: `Bot.Dungeon.WipeDeaths`, `WipeWindowSeconds`,
  `WipeRecoverySeconds`, `WipeMaxRecoveries`; `WipeRegroupRadius` is the resume radius).
- `Dead` order per corpse with its call (`BotRecoveryRules::DecideDeath`): wipe or nobody standing -> release; boss
  encounter with a ready battle res and a charge -> wait for the battle res; a living carrier of a resurrection -> wait
  (bounded 90 s from the death and 20 s past the fight's end); else release. The corpse's own tick reads the call
  (`BotRecoveryOrders::DeathCallOf` in `HandleDungeonDeath`); release keeps the entrance revive.
- Regroup point: a death -> the corpse (the carrier raises it there; a released member runs back to it, to the fight if
  the party still fights); a wipe -> the route point 30 yd of walked route before the wiped pull.
- `RunBack` order: a member that released walks the cleared route leg by leg (`RunBackNext`, lookahead 4 points), takes
  the nav links the route crossed (`TryNavLinkCross` / `TryNavLinkApproach`), skips a waypoint it cannot close on in 6 s,
  and is put on the point only after 20 s stalled at the last waypoint.
- `Regroup` order: living members, out of combat, walk to the point and hold (the puller's pull is held: `Execute` owns
  the tank's tick; the follow and assist are held through `IsWipeRecovery`).
- Resume (`ResumeState`): every member alive within the regroup radius, then party buffs (`BotRaidBuffs::Missing`),
  90 % health and healer 80 % mana, at most 25 s after the last arrival; then the orders land, the wipe latch opens and
  the guide clocks restart. A recovery is bounded at 240 s.
- Stuck classifier: `PATHFIND_INCOMPLETE` is no longer `stranded nopath`; a recovering run counts as holding.
- Tests: `tests/game/BotRecoveryRules.cpp` (7 cases, 38 assertions).

## 3. Check (den-full-walk.stage, Mythic, slice i1903at)

Reference (`ref_recovery.py` -> `ref-recovery.txt`, raider.io `deaths` of the stored Den of Nalorakk runs): first death to
the next enemy engaged, 25 single/double deaths: median 20 s, q1 10 s, q3 39 s, max 99 s. No stored run has a wipe (3+
deaths within 15 s). The next pull is the first later `enemies[].started_at` (first engagement per enemy type) or boss
pull, so a gap is an upper bound when a later pack of an already-seen type came first.

- `tank-death-timeline.txt` (`bots kill Viadok` mid-pull 9, Curious Yearling pack): call `wait_res` (carrier Tuflashor,
  battle res ready but no charge out of an encounter); the four finished the pack; Kukokarn raised Viadok with Ancestral
  Spirit (2008) at the corpse 46 s after the death; rebuff (Skyfury) 6 s; resume 61 s; next pull 105 s after the death.
- `run2-wipe-before-navlink-timeline.txt`: the tank kill at a 14-attacker pull cascaded into a wipe (3 dead in 8 s): the
  calls turned `release`, the point was set 30 yd of route before the pull (route point 65 of 75), the runners stood up at
  the entrance - and stalled where the route climbs a nav link (z 13 -> z 105, `walk_reject above_ground`). Fixed by the
  nav-link hop on the run-back (commit 753232e6b2a); the wipe run after the fix is section 4.

## 4. Full wipe after the nav-link fix (`wipe-timeline.txt`)

`bots kill` on all five mid-pull: wipe detected (5 dead), point at route point 30 of 37 (30 yd before the pull), every
call `release`, all five stood up at the entrance within 7 s and ran the route east to the Ethereal Pyre link mouth
(4475,-4913; link 403, gameobject 616377, the gossip teleport the tank took at 01:31:49 to (4349.8,-4951.1,104.9)).
**Not resolved**: at the mouth `Travel.navlink.approach result=in_mouth` is followed by no `cross` row; 6 s later the
run-back walks back west (4428,-4921) and the cycle repeats every 12 s (49 approach rows by 01:35:09). The run-back does
not reach the regroup point, so no resume and no next pull were measured for the wipe. Next: why `TryNavLinkCross` does
not hop link 403 for a `run_back` caller standing in its mouth (the follow and boon callers hop it: `cross reason=follow`,
`reason=boon` at 01:31:49-52) - likely the target it is given (the lookahead route point) or the 6 s waypoint skip
pulling the target back west.
