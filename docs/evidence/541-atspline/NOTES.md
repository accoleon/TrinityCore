# Item 541 - AreaTrigger null _spline (segfault at 38)

## Fix
- AreaTrigger.cpp InitSplines: spline built in a local; `_spline`/`_reachedDestination` replaced only when timeToTarget > 0
  (a zero-length re-init keeps the previous spline + PathData consistent).
- CalculateLocalSplinePositionAndRotation: null `_spline` -> stationary result with Status Arrived.
- spell_priest.cpp areatrigger_pri_entropic_rift::UpdateMovement: skip InitSplines on PATHFIND_NOPATH or < 2 points.
- First commit (3078c2dd97) wrongly used the moved-from `spline` after `_spline = std::move`; the harness crashed on it
  (InitSplines+1114, caught by the harness backtrace) and efacec2e4c fixes it.

## Harness
Temporary `.bots sim rift <bot> <mode> <count>` (patch: stress-harness-bots-sim-rift.patch, NOT in the tree). Runs on the
map thread (m_Events); summons a rabbit (721) and casts 447445 from the bot with CustomArg=target guid (same as
spell_pri_entropic_rift). Modes: 0 target 60 yd above ground (unreachable), 1 target inside the rift, 2 target killed
right after the cast, 3 target teleported 300 yd away, 4 target 400/400 yd away, 5 caster teleported 20 yd away.
Caster was bot Trailbot (warrior) - the cast is direct, class is irrelevant to the AT code path.
Console casting from the console thread is racy; do it via the event.

## Results
- Pre-fix build (original AreaTrigger.cpp + spell_priest.cpp, harness on), 3 rounds of 6x40: worldserver crashed repeatedly.
  Backtrace from the harness SIGSEGV handler, resolved with gdb `info symbol`: Movement::Spline<float>::computeIndex <-
  AreaTrigger::CalculateLocalSplinePositionAndRotation <- __do_visit <- CalculateLocalPositionAndRotation <-
  CalculateWorldPositionAndRotation <- UpdatePositionAndRotation <- AreaTrigger::Update <- ObjectUpdater::Visit<AreaTrigger>
  <- Map::Update <- MapUpdater::WorkerThread. Identical to the live dump. Kernel: `segfault at 28`/38 class null deref.
- Fixed build (efacec2e4c), 2 rounds of 6 modes x 40 = 480 casts (80 per mode... 40 x 2 per mode): all
  `RIFT batch mode N done 40/40`; 0 segfaults in journalctl -k since the window start, no Segmentation in Server.log,
  no AreaTrigger errors (entities.areatrigger count 0). An earlier fixed-build run (before the final rebuild) did 240 more.
