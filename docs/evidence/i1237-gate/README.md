# Item 1237: The Hoardmonger's offering gate (world state 28803, boss 241812) timed out at 5/6

## Cause

- The gather hold had one clock (`Run::GatherHoldSinceMs` / `GatherTimedOut`) for the walk, the pull and the `use`
  link. Each tick the guide walk asked `PartyHoldHolds(beforeWalk=true)`; the walk's question is distance only, so it
  passed and zeroed the clock; the walk clear then picked a pack and asked the pull's question, whose sight test failed
  and restarted the clock at `now`. The pull hold therefore never reached `Bot.Dungeon.GatherTimeoutSeconds` (45 s).
  Item 1235's instance 4 (archived DB, `old-soak9-gate-tally.txt`): the pull hold for 'Codpsa' 6 yd back "out of line
  of sight" ran 505 s before its gave_up; inside it the gate's own 120 s stall clock spent spawn 11000479 and 11000492
  (`gate.use gave_up reason=stalled`) and `gate.failed reason=timeout value 5`.
- The pull's sight test was `member->IsWithinLOSInMap(bot)` (one way, `ModelIgnoreFlags::Nothing`, M2s block), while
  the follower's stop test (`BotEyesMeet`) and spell line of sight are two-way at eye height with M2s ignored. A
  follower stopped where it sees the tank stayed "out of line of sight" to the pull.

## Fix (commit e3dbb2d80d)

- `BotDungeonMgr.h/.cpp`: `Run::GatherClock` (SinceMs, AskedMs, TimedOut); the walk, the pull and the `use_link`
  hold each keep their own (`WalkGather`, `PullGather`, `LinkGather`); `GatherHold` takes the clock, the walk's release
  radius keys off the walk's own clock, and a hold not asked for `BOT_DUNGEON_GATHER_HOLD_GAP_MS` (5 s) starts fresh.
- `BotSteer::EyesMeetAt` / `EyesMeet` / `UnitsEyesMeet`: the two-way, eye-height, M2-ignoring test moved out of
  BotAI.cpp's anonymous namespace (BotAI's `BotEyesMeet` wrappers call it). `PartyGathered` (pull question) and
  `MeasureGather` use it. Where the core test and it disagree on a member inside the radius, a throttled
  `Group.lead.sight` row (core_los, eyes_meet, both positions) says so.

## Round (build e3dbb2d80d, 9 finder parties at once, dungeon 3051)

Staging as item 1235's round: `create.sh` + `create9.sh`, `./stack.sh party` of the 45, `level.sh` + `level9.sh`,
`gear90.sh` + `gear9.sh`, the Den guide path rows imported (`DB_CONTAINER=wow-i1237-db
tools/guide-compiler/import-routes.sh`) then a restart, `stage.check` -> `stage-check.txt` (10/10), slice bots.conf
`Bot.AutoLogin.Min = Max = 45`, `Bot.Dungeon.PartiesPerDungeon = 9`, `Bot.Dungeon.DungeonId = 3051`,
`Bot.Dungeon.QueueWithoutPlayer = 1`, `reload config`.

- `soak9-gate-tally.txt` (`gate-tally.py`): `Group.gate.done` 6/6 for boss 241812 in all 9 instances (602-681 s), no
  `gate.failed`, no `gate.use gave_up`, no regroup gave_up, no hold series past 60 s.
- `soak9-sight-regroup.txt`: 7 `Group.lead.sight` rows, all core_los 0 / eyes_meet 1 for a member 7-8 yd from the tank
  at (4193,-5111) (not the barrel); regroup rows in the window: 56 walk holding, 0 pull holding, 0 gave_up; The
  Hoardmonger killed (`Group.pull.kill` entry 241812) in all 9 instances.
