# i1903ls: why the parties left the named route in Den of Nalorakk

Read from the archive of i1903ky (`raw/bots-events.sqlite.zst`, run_id 3 = wave 1, run_id 5 = wave 2). No party ran on these corrections:
unit tests and `ways.txt` are the only checks of them. The corrections are in commits 659253a89b9, da0d6583709 and babdcc9b9dc.

`ways.py` writes the recorded walks, `way.cpp` runs `BotPullApproach::Round` on them over the navmesh, `ways.txt` is the output. The harness
does not ask the pathfinder (`LegClear`), so a way it finds may still be refused in the game.

## Observable

| departure | parties | cause | correction | event in the next run |
|---|---|---|---|---|
| Strikers 11000579/580/585 | pb, pd, qd, na | the search box of 35 yd held no way to pull 9 | the 45 yd box of the base: found for all four (`ways.txt`) | no `leg` `taken_along` / `way_pull` with 11000579 |
| | qa, qc | after opening pull 6 the tank went back to a hold spot 171 yd away, past them | `StandsAtPack` of the base (has not run) | no `hold_spot` `returning` over 100 yd |
| | qb | a member let the creature go after 6 s and ran through (`BotWayOrders::Owns`, `gave_up`) | way over the floor before the hold; found, 225 yd | `way round` `floor`, no `gave_up` on a standing creature |
| | pa | stand moved to 8 yd from them: `ClearOfUnengaged` lets a creature without line of sight pass | `ClearStandSpot` refuses a point in any waiting aggro radius | `brings_one` `moved_yd`; no stand within 16.5 yd of a waiting creature |
| | nb | `Advance` tested the straight line, the pathfinder's walk bent through them | the pathfinder's walk is tested too | `approach` `detour` where `tried` has `path_enters` |
| | pc | the tank walked straight to a gate object (`dungeon_gate`), 645.5 s | `WaypointRound(all)`: round everything; found, 152 yd | `carry round` `floor`, caller `dungeon_gate` |
| 8 or 9 before 7, 9 before 6 | pa, na, qa, qc, wave 1 | `PickBeside` passed over a pull that was far, shut or too heavy; the reason is recorded for pa and na only | `ComesBeside`: the next pull or none | no `leftover` `overlap` with a number above the lowest pending one |
| 8 before 7 after a wipe | qa | `PickRoutePull` skipped pull 7 at 233 yd (range 200) | `PullsToTry`: the earlier one is tried first | `route_pull` in order after `wipe recover` |
| 9 after a wipe | pc, nb | the committed pull outlived the wipe (226 s, 380 s) and was chased with no planned way | `LetsPullGo` at the resume | `pull` `let_go` after `wipe recover` |
| Spirit 11000565 | pb, pc, pd | the tank followed Gatherer 11000594 along its patrol to the Spirit's path; the log's tank stays at (4131,-5126), 31 yd from it | `FollowsStraggler` | `chain` `straggler_left`; stand within 10 yd of (4131,-5126) |
| Spirit 11000504 | nb | at 271 s the tank stood at the log's place, then chased a caster 41 yd off it to the end of the Spirit's path | **none here**: the tank's chase (i1903lm) | - |
| Spirit 11000518 | pc | the same 6 s give-up as qb; the floor search finds **no way** here either | **open** | `way round` `gave_up` 11000518 |
| | qa | taken along on the way to pull 9 | the 45 yd box; this start was not run in the harness | no `taken_along` with 11000518 |
| Spirit 11000593 | qa | gate walk, as pc above | `WaypointRound(all)`; found, 114 yd | as pc |
| | qc | pull kept through the wipe, as pc 473 s | `LetsPullGo` | as above |
| | na | two members apart from the tank by 240 yd (caller `follow`) had only the one-corner way and stood among the packs; it woke 19 yd from one | `WaypointRound` searches the floor for every walk apart from the tank | `carry round` `floor`, caller `follow` |
| | nb | **not traced**: at 825 s the row names a member 193 yd away as its victim | - | - |
| Striker 11000596 | nb | pull kept through the wipe | `LetsPullGo` | as above |
| | pa | the Rogue on the berry errand Sapped it 7 yd away, then hit it 0.1 s after the order to go to the stand | **none**: a member's area strike beside a creature it controls | `engaged` 11000596 |
| 12 before 10 and 11 | pa read, others by the same rule | a gather drew the nearest pack first (202 yd against 205) | `GatherGroup`: a named route's pulls in their order | `walk_plan` `order` |
| 35 before 32 | pa read | pack 35 shuts the corridor; no way round even with 4 yd disks | none: the log's party cast Shroud of Concealment at 1346 s and passed | recorded |
| 11000468/452/493 | pa, pb, pc | no way round at 16.5 yd (`way_pull`), one at 12 yd | none: the log's party passed at 1269-1277 s with Stealth, Distract and Death's Advance | recorded |
| Avatar 12195065 | pc | the tank's Special Delivery 196733 landed on it from 34 yd, as the first hit | **none**: class spell | `engaged` 12195065 |
| | pd | a member gave up before the patrol after 6 s and walked into it, the tank 117 yd away | **none**: the floor search is for standing creatures | `way round` `gave_up`, `patrol` true |

## Point 6: the first gather

With GatherMaxCreatures 10 every first gather stopped at 9 or 10 (`gather_max`); no stored row projects 15. What is stored:

| tank, key | creatures: chance of a death | limit |
|---|---|---|
| Brewmaster +24 (qa) | 2: 0 %, 5: 2 %, 10: 8 % | 25 % |
| Blood +24 (rc) | 2: 0 %, 5: 2 %, 9: 4 % | 25 % |
| Blood +20 (na, nb), pull 4 beside the fight | 10: 20-21 %, refused | 20 % |

With 0 the ceiling is the chain's 15 creatures, so the projection ends the gather. Whether 15 pass is not known. The tank carries nearly all of the
chance; its row has `tank_self` 0.65 and `tank_own` 1, so no measured mitigation of its own. i1903lm must supply the Blood tank's own factor,
and it must hold for pull 4 beside the first three too.

## Point 7: +24, from The Hoardmonger to the Sentinel

The 38 deaths, all in qa, qc and qd, by what took most in the 8 s before each:

| what | deaths | cause | correction |
|---|---|---|---|
| Glacial Revenant, Cryo Surge 1239871 (4 yd round its bearer), with Rumbling Ward 1296519 | 17 | 404 of 561 ticks hit two to five members | `bot_hazard_spell_area` row: the bearer walks away, except while the party shelters |
| Territorial Matriarch pack 12195008-013 | 7 | the run back cut a corner 8 yd from a pack the route leaves out | the run back goes round all |
| The Winter Squall, Harsh Winds 1252825 | 7 | 3 released from the edge after 60 s while the tank was still away, 2-7 s before the wind (qc 1686, 1688, qd 1472); 1 on a run back (qc 1802), 1 while following (qc 1997) and 2 with the Revenant and the Avatar in the wipe of qd 2095: not traced further | `OpenBoundMs`: 200 s in a recovery |
| Frigid Mauler melee | 4 | 1 as the tank died; 3 alone in the field while the tank fought the Matriarchs | the two rows above |
| Terra Rumbler (1), the tank's own Stagger 124255 (2) | 3 | creature damage, the tank's class | none |
