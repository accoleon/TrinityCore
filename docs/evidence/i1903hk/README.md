# i1903hk: only the puller starts a fight (Den of Nalorakk, map 2825, +24)

Base `slice/i1903hd` (c22f92d4479). Read offline: party run 3, 12 parties. Then two waves of six +24 parties (bound 8, from the key's start: no stage
file starts after the first gather), one per build, each read up to 60 s after the second gather's stand.

## Who starts a fight in party run 3 (`starts-party-run-3.txt`)

138 trash fights began with a creature outside the pull's pack, 53 of them on a member that is not the tank. No pet started one.

| cause | starts | deaths within 60 s |
|---|---|---|
| walked into the aggro radius | 24 | 26 |
| - to a shelter with a pack on it (12195053, 12195062) | 8 | 14 |
| - patrol 11000565 (a leap, a chase, the way back from a kick) | 5 | 5 |
| - standing Spirit 11000518, on the way to a gate | 2 | 5 |
| - chases, a regroup and others | 9 | 2 |
| struck from outside the radius by an area spell or proc | 23 | 8 |
| first hit by the tank / not explained | 3 / 3 | 0 / 0 |

Deaths are counted once per start and are not proven to follow from it.
Correction: of the 8 member pulls of 11000518, 6 passed at 11 to 15 yd, outside its 8.5 yd radius, and an area spell woke it (Acid Rain 378597 three times,
Void Eruption 1310209 twice, Venomfang Burst 1306639 once). A way round alone does not stop those.

## The change

- `BotWayRules.h` (pure) and the lane `BotWayOrders` (`run.Way`): each walk of a member of a keystone run, whichever layer issued it, is tested up to 40 yd ahead
  against the aggro radius of the unpulled creatures, a patrol's at the place it has when the member gets there. It is led round; else along the tank's
  trail; else it walks on to 8 yd before the meeting and stands, 6 s at most.
- `MoveOwner::Way`: below the hazard escape, above the boon errand and everything that chases or follows.
- `UseWalkAbility`: a leap or charge that would wake a creature is refused (`wakes_unpulled`).
- Shelter: a member's own choice, or its change because of a ground hazard, takes a shelter without an unpulled pack first; otherwise it waits before the pack until it must go in.
- Acid Rain: Healing Rain, Surging Totem and Totemic Projection count as an area on enemies for a shaman with the talent.

## Waves (`starts-window.txt`, `arrival.txt`, `way-rows.txt`)

Key's start to 60 s after the second stand.

| | party run 3 (12) | wave 1 (6) | wave 2, final build (6) |
|---|---|---|---|
| walk starts | 4 | 0 | 1 |
| within the radius and struck at once | 4 | 0 | 0 |
| area starts | 15 | 9 | 3 |
| not explained | 3 | 1 | 2 |
| deaths in the window | 18 | 1 | 2 |
| member's arrival after the tank's stand, median / worst | 2.9 / 30.5 s | 2.5 / 10.4 s | 1.7 / 12.8 s |
| members later than 3 s | 21 of 45 | 9 of 23 | 4 of 24 |

- Counts of six parties, no rate. **Not like for like**: party run 3 ran an older build with other gathers, so deaths and arrivals are not this change's alone.
- Wave 1 stood eight members 6 s each for 11000619, 66 to 95 yd ahead of them. The 40 yd and 8 yd limits come from that; wave 2 has no `gave_up`.
- Wave 2: 19 rounds of patrol 11000565, 2 along the tank's trail; the lane owned a member for 2.8 s at the median, 4.7 s at most. Six leaps refused (two in wave 1).
- Cost (`perf.txt`): 4.8 and 8.5 us a test, about 0.05% of a core with six parties.

## Open

1. The one walk start of wave 2 (lb, 342 s): the lane stood the Arms warrior 4 yd before the meeting and patrol 11000565 walked on into it. The hold does not
   ask whether the patrol comes to where the member stands; it must step back then. Not fixed: it needs a third build.
2. Patrols that walk into an Acid Rain already lying. Refusing the totem wherever a patrol is due takes the healer's main heal at a stand the patrol joins anyway.
3. Item procs that splash 10 yd round the enemy struck (Void Eruption, Venomfang Burst) are not covered.
4. **No wave reached a shelter.** On party run 3's eight orders (`shelters-party-run-3.txt`, straight lines, walk estimated at 1.3 times) the new choice
   changes 2 made by `own` (7 deaths) and probably the one made by `hazard` (5). In 3 the wind came too soon for another shelter and the member still goes in.

## What the next party run must show

- `Group.way.round` rows with `round`, `trail`, `hold`; few `gave_up`; no member start of 11000518 or 11000565 with the member inside the radius.
- `Dungeon.shelter.target` with `via` = `no_pack`, and fewer starts of 12195053 and 12195062 by a member.
- Members' arrival (`readers/arrive.py`) no later than 1.7 s at the median.

## Merge note

- New: `BotWayRules.h`, `BotWayOrders.{h,cpp}`, `tests/game/BotWayRules.cpp`. Changed: `MoveOwnerRank` (ranks from Hazard up moved by one), `MoveOwnerName`, `MoveOwnerRefuses`,
  `BotAI::UpdateInstanceParty`, the `UpdateBot` call in `BotAI.cpp`, `BotAI::UseWalkAbility`, `BotCarryOrders::WaypointRound` (its joining of disks is now `BotPullApproach::Joined`),
  `BotShelterOrders::Pick`, `ViewOf`, `EntersNow`, `BotShelterPlan::Choose`, the area test in `BotRotationMgrDsl.cpp`, `Run::Way`, `BotPerf::Id::MemberWay`.
- Trial merge: `slice/i1903hc` clean. `slice/i1903hf` conflicts in `BotAIEncounterWalk.cpp` and `BotPullApproach.{h,cpp}`, `slice/i1903hb` in `BotPullApproach.{h,cpp}`,
  `BotPullApproachOrders.cpp` and the generated rotation SQL (regenerate it). In the i1903hf ones both sides stay; the i1903hb ones were not read.
- i1903hc's `UnpulledRound` decides whether a member is ordered to a target; this lane decides how it walks. Both stay.
- `BotFloorRules.cpp` (test) lacked `using Catch::Approx`, so the offline suite did not build.
