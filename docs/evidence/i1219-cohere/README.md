# Item 1219: Den of Nalorakk party cohesion (phase A)

Staging (one finder party, bots 1-5 of `parties.sh`): `create.sh` (15 bots, tanks / healers / mages in guid order),
`./stack.sh party` of all 15, `level.sh` (level 90, specs 73 / 65 / 64), `gear90.sh`, then the party of five
(Cotanka, Coheala, Comagea, Comageb, Comagec; the other ten `bots logout`), slice bots.conf
`Bot.AutoLogin.Min = 0`, `Max = 5`, `Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 3051`,
`reload config`. A run ends with `QueueWithoutPlayer = 0` + `reload config` (the all-bot party leaves group and
instance: `Group.run.leave result=left_group`).

- `run1-tally.txt`: build b3cdb89e4b (exploratory). Found: the anchor walked on while the others' pyre hops were in
  flight; walk holds of 30-45 s for a follower 15-17 yd back (FollowMovementGenerator paths again only when its target
  moves). Fixed in 9e0f903d37.
- `run2-tally.txt`: build 9e0f903d37, fresh finder party, fresh instance, guide from step 0. The Hoardmonger killed;
  the guide's Sentinel of Winter and Nalorakk steps fail `no_progress` (`run2-guide-after-hoardmonger.txt`: the walk is
  cut by the Cave Door 570512 and the dream stretch has no spawns - item 1222), so no Sentinel/Nalorakk kill and no
  finished-dungeon.
- `phaseA.check` -> `phaseA-check.txt`: the Server.log half.
- `run3-tally.txt`: build 2792b6f351 (Water Door OpenWhenDone, walk-hold release at 10 yd). Encounter 3207 DONE
  (`.instance getbossstate 0 Cotanka` -> state 3) but the walk to Sentinel of Winter still turned north-east to the
  Cave Door (14 Travel.door.cut on 570512). `astar-den.py` -> `astar-den.txt`: an A* over data/mmaps closes 4935
  nodes before the goal (160 polygons, south through the tunnel); Detour's 1024-node pool returns the partial
  corridor nearest the target. Cohesion: 0 trailing stretches over 10 s.
- `run4-tally.txt`: build 5e094e1802 (node pool 8192). The walk goes through the tunnel (nearest row 3.0 yd from
  (4241,-5300), 0 Cave Door cuts before the Sentinel); Sentinel of Winter killed with all four abilities hitting the
  party. The anchor then crossed the snow Ethereal Pyre 616428 alone; no follower approached it (0 follower
  Travel.navlink rows, `run4-return-pyre.txt`), they walked the long way or wandered; regroup gave_up at the hub;
  Coheala recovered from under the world to z 210.7 (Travel.underworld.recovered). Run ended without Nalorakk.
- `run5-tally.txt`: build 0785c635b4 (node pool reverted; anchor hold before a use link's hop; capped walk may take a
  use link; instance underworld recovery to the nearest floor), guides recompiled from main 64054ec
  (`guide-paths.check` -> `guide-paths-check.txt`: 18 Den path rows). The Hoardmonger, Sentinel of Winter and
  Nalorakk DONE (`.instance getbossstate`), every Normal ability hit the party, finished-dungeon at 1469.9 s, the snow
  pyre crossed 5/5 after a gathered row, 0 Cave Door cuts before Sentinel of Winter, 0 z-jumps, 0 underworld
  recoveries. Fails: one walk-hold gave_up (Comageb standing on FOLLOW 15 yd back for 129 s, `run5-straggler.txt`) and
  the run's ending never began (Nalorakk friendly and alive kept the pack, `run5-ending.txt`; fixed in the next commit,
  built, not run). The Nalorakk step's Cave Door point resolved z 61.7 (rule any-bot), not the hub's 13.6.
- `run6-tally.txt` + `phaseA-run6.check` -> `phaseA-run6-check.txt`: build 002ff9f720, phase A passes every check.
- Phase B: `phaseB-attempt1.txt` (9c52d7770c: round 1 passed; round 2 hit the standing follower at (4234.1,-5565.9);
  stopped), `phaseB-attempt2.txt` / `phaseB-attempt2-tally.txt` (233739f60b: 9 full runs, 3 per tank, all finished
  3/3, 0 deaths, 0 wipes, 6 gate uses each; instance 8 one walk-hold gave_up at the same spot, now explained by the
  unstick rows; instance 4 no Glacial Torment damage row). `b-summary.py` makes the table. Shadowfang Keep spot check
  beside it: `sfk-spot.txt` (`sfk-tally.sh`), `sfk-stage.sh`.
