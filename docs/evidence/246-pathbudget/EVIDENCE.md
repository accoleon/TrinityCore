# The 74-point point-path budget: a truncated smooth walk is kept as `PATHFIND_SHORT`, not discarded

Slice `pathbudget246` — stack `stacks/pathbudget246`, branch `slice/pathbudget246`, worktree
`stacks/pathbudget246/tree`, binary `TrinityCore rev. de3911538d97+ (slice/pathbudget246 branch)`.
One self-queued 5-bot run of LFG dungeon **12** (The Stockade, instance map **34**), unguided
(`bot_dungeon_guide` emptied), `Bot.Dungeon.MaxPackSize = 3`, `QueueWithoutPlayer = 1`,
`DungeonId = 12`, `PartySize = 5`, every bot in Chromie Time **5 (cata)**.

The run's own entrance is the point item 246 was measured on: item 245's migration (patch 0238,
already in `bots`) moved `world_safe_locs` 3599 to the corridor floor `(66.8395, 0.820416,
-22.9799)`, and the defect this item is about was measured from the **old** point. So row 3599 was
restored *inside this slice's own `world` DB* to item 241's value —
`UPDATE world_safe_locs SET LocX=56.6821, LocY=0.62376, LocZ=-19.2691 WHERE ID=3599` — and the
worldserver restarted (`ObjectMgr::LoadWorldSafeLocs` is startup-only), exactly as item 245's
pre-fix arm did. The row is not part of this commit; only the code change is.

Loggers on the `Server` appender: `Logger.maps=3`, `Logger.mmaps=3`, `Logger.maps.mmaps=1`,
`Logger.mmaps.tiles=1`, `Logger.bots=2`. `Appender.Server=2,2,0,/logs/Server.log,w` carries no
timestamp field, so every window is quoted by its line number in
`stacks/pathbudget246/logs/worldserver/Server.log` (truncated and re-opened at every worldserver
restart) and by the wall-clock window it covers.

## 1. Before the change (windows from this slice)

Both windows below are the same state, the same slice and the same binary line; the only thing that
changes between them is the code under test. The before window ran on a build whose *only* patch was
the temporary logging described in §2 (logging-only: it adds `SMOOTHLOOP` lines and changes no
decision).

| | before | after |
|---|---|---|
| window length | 170 s (log 1 304 132 lines) | 250 s (log 3 850 077 lines) |
| `++ PathGenerator::BuildPointPath FAILED! path sized 74 returned` (the bare, `PATHFIND_NOPATH` variant) | **1271** | **1064** |
| `… returned, lower than limit set to {}` (the `PATHFIND_SHORT` variant) | **2** | **1276** |
| `the pathfinder finds no walk from (…)` (pass-overs) | **772** | **0** |
| distinct from-coordinates of those pass-overs | **1** — `(56.7, 0.6, -19.3)` | — |
| `Bot '…' pulling '…'` | 2 | 3 |
| `Bot '…' killed '…'` | **0** | **32** |
| `holds the run: no fightable creature within 60 yd` | 2 | 0 |
| capped smoother walks (`SMOOTHLOOP`, map 34) | 991 | 1530 |

Verbatim, before (pass-overs, all from the run's entrance):

```
Bot 'Trailbot' passes over 'Petty Criminal' (entry 46382): the pathfinder finds no walk from (56.7, 0.6, -19.3) to it
Bot 'Trailbot' passes over 'Vicious Thug' (entry 46379): the pathfinder finds no walk from (56.7, 0.6, -19.3) to it
Bot 'Trailbot' holds the run: no fightable creature within 60 yd of the party on map 34 (the search is a radius around the party, not a route through the instance)
```

The build that produced them is the one this item is about, and it is the **bare** variant — the
`dtStatusFailed(dtResult)` arm, i.e. `_type |= PATHFIND_NOPATH`, not the `PATHFIND_SHORT` arm that
the cap was supposed to take:

```
++ PathGenerator::BuildPointPath FAILED! path sized 74 returned
++ BuildShortcut :: making shortcut
```

Item 245's own window from the identical state pairs the same three lines line-by-line
(`docs/evidence/245-entrance-z-stockade/pre-fix-window.txt`: `finds no walk 659`, `FAILED! path sized
74 returned 2991`, `pulls: 1 kills: 13`); this slice's window is the same signature an order of
magnitude smaller because it is 170 s long instead of a whole run.

Attribution of the before window's bare-variant lines to their `CalculatePath()` caller (the log
names the source per path, and a capped build is followed by the pass-over of the same probe):

```
  616  Player-1-00000007        (a puller)
  152  Player-1-00000006        (a puller)
  768  both players together   vs   772 pass-over lines
  280 + 26 + 24 + 21 + 14 + 13 …  creatures (their own chase/roam paths)
```

## 2. What the instrumentation showed (temporary, reverted before the commit)

`FindSmoothPath` was instrumented to record, for every map-34 walk that hit the cap, the corridor
size entering it, the walk's own trajectory, detour's `moveAlongSurface` status detail and whether
the walk revisited its start. First lines of the before window, verbatim:

```
++ SMOOTHLOOP map=34 polyPathSize=17 maxSmoothPathSize=74 nsmoothPath=74 moveStatus=0x40000000 backAtStart=0 start=(56.7,0.6,-19.3) end=(108.9,21.9,-26.5) leave=(108.9,4.9,-25.1) firstToLast=52.7 toTarget=17.1 trace=17:56.7,0.6,-19.3;17:60.7,1.0,-19.9;…;6:104.6,4.9,-25.4;6:104.8,4.9,-25.4;6:104.9,4.9,-25.4;6:105.0,4.9,-25.4;6:105.0,4.9,-25.4;6:105.0,4.9,-25.5
++ SMOOTHLOOP map=34 polyPathSize=16 maxSmoothPathSize=74 nsmoothPath=74 moveStatus=0x40000000 backAtStart=0 start=(56.7,0.6,-19.3) end=(111.8,18.7,-26.4) leave=(108.9,4.9,-25.1) firstToLast=52.7 toTarget=14.2 trace=…
```

What it says, in order of what the item asked for:

* **The corridor entering the smoother is 17 polygons** (`polyPathSize=17`), so this is *not* the
  polygon budget (`findPath`'s `MAX_PATH_LENGTH` is 74) — the walk is long in *distance*, not in
  polygons. The budget it fills is the **point** budget.
* **`nsmoothPath=74` at the return**, i.e. exactly `maxSmoothPathSize`, and the smoother's tail
  (`return nsmoothPath < MAX_POINT_PATH_LENGTH ? DT_SUCCESS : DT_FAILURE;`) is what converts that
  into `DT_FAILURE`.
* **`moveStatus=0x40000000` = `DT_SUCCESS`**: no `DT_PARTIAL_RESULT` from any
  `moveAlongSurface` call — every step of the walk succeeded; the walk simply never reached its own
  end (`toTarget=17.1` yd short of the corridor's last point). The truncation is *only* the point
  cap, and detour never says "partial" about it: `FindSmoothPath` reports the cap as a hard
  `DT_FAILURE`, which is the whole defect.
* **`backAtStart=0`, `firstToLast=52.7`**: the walk is not a revisit of its start. It closes 52.7 yd
  of the corridor — three quarters of the way to the point it was heading for — which is real,
  walkable progress, and *that* is what was being thrown away.
* The trace's own shape adds the second half: the walker covers 48 yd in ~29 steps
  (`56.7→104.6`), then **stalls for the remaining ~45 steps** in a 0.4 yd neighbourhood of
  `(105.0, 4.9, -25.4)` — the corridor's corner, where a 4-yd `moveAlongSurface` step is clamped by
  the WMO geometry. So the cap is reached by *progress plus a stall*, not by a loop around the map:
  74 steps × `SMOOTH_PATH_STEP_SIZE` (4 yd) is a 296-yd budget, and this corridor is ~70 yd.

**Which cause the evidence points at:** a truncated path that is *usable* — the corridor is
legitimately longer than the point budget can express once the walker is clamped at the corner, and
the failure is that `BuildPointPath` throws the 74 usable points away and turns them into
`PATHFIND_NOPATH` + `BuildShortcut()` (a two-point straight line through the instance's geometry).
Raising the budget is **not** the fix: `PathGenerator.h` records that this project already tried
256 points and that a 256-point probe costs ~3.5× and froze the world thread past the 60 s
FreezeDetector (roadmap item 57), and `pointPathLimit` defaults to 74 by the engine's own choice.

## 3. The change

One decision, in `PathGenerator::BuildPointPath`: a point path that ran to the budget is
**truncated**, not broken, so it is kept as a short-but-walkable path instead of being discarded.

* `PathGenerator.cpp` — the cap arm (`pointCount >= _pointPathLimit`) is tested **before** the
  failure arm (`pointCount < 2 || dtStatusFailed(dtResult)`), so a capped smooth path no longer
  falls into the `PATHFIND_NOPATH` arm; and it no longer calls `BuildShortcut()`, so the 74 points
  are kept and the normal tail of the function (`_pathPoints.resize(pointCount)`,
  `SetActualEndPosition(last point)`) runs. Its log line is unchanged, so the two variants stay
  comparable.
* `PathGenerator.cpp`/`PathGenerator.h` — the net-progress gate that decides *which* truncations are
  kept: `TruncatedPathClosesDistance()` keeps a truncated path only when its last point is closer to
  the destination than the start was. A truncation that closed nothing is the real "loop" the
  smoother's own comment warns about (the stall case above), and it is left exactly as it was
  (`PATHFIND_NOPATH` + `BuildShortcut`), with a `pointCount >= 2` guard so no one-point path can ever
  be handed to a spline.

**What a `PATHFIND_SHORT` path is consumed as.** `PATHFIND_SHORT` is the type the engine's consumers
already treat as "walkable, possibly truncated": `PointMovementGenerator`, `ChaseMovementGenerator`,
`FollowMovementGenerator`, `RandomMovementGenerator`, `ConfusedMovementGenerator`,
`FleeingMovementGenerator`, `WaypointMovementGenerator`, `MoveSplineInit` and `Object::MovePosition`
all gate on `PATHFIND_NOPATH` / `PATHFIND_SHORTCUT` and accept `PATHFIND_SHORT`; the unit walks the
points it got and re-paths when the spline ends. The caller this item is about is
`BotDungeonMgr::PickNextPack` (`BotDungeonMgr.cpp:1877`), the pack probe's reachability gate:
`reachable = !(type & (PATHFIND_NOPATH | PATHFIND_BLANK))` — with `PATHFIND_NOPATH` the pack is
passed over (and every probe from the run's entrance was), with `PATHFIND_SHORT` the pull proceeds.
The two consumers that treat `PATHFIND_SHORT` as unusable are `BotTravelMgr` (long-distance travel)
and `Spell.cpp` (which re-paths), and neither is on this path.

## 4. After the change (verbatim, same state, same slice)

The capped build is now the `PATHFIND_SHORT` variant and the path survives it — the very next line
after the capped build is the **pull the before window passed over**, from the same entrance point
to the same pack:

```
2063:++ PathGenerator::BuildPointPath FAILED! path sized 74 returned, lower than limit set to 74
2064:++ PathGenerator::BuildPointPath path type 33 size 74 poly-size 17
2065:++ PathGenerator::~PathGenerator() for Player-1-00000006
2066:Bot 'Trailbot' pulling 'Vicious Thug' (entry 46379) with 3 in the pack, at (108.9, 21.9) map 34 - pull 1 of the run
```

`path type 33` = `PATHFIND_NORMAL (0x01) | PATHFIND_SHORT (0x20)`, `size 74` — the truncated walk is
the path, not `BuildShortcut`'s two points. The target `(108.9, 21.9)` is the same
`end=(108.9,21.9,-26.5)` the instrumentation logged for the capped walk.

A truncation that closed no distance is still rejected, and still says so in the same words as
before (the net-progress gate):

```
5973:++ PathGenerator::BuildPointPath FAILED! path sized 74 returned
5975:++ BuildShortcut :: making shortcut
```

The **committed** tree (this change, instrumentation removed) was built, deployed and run again in
the same state, and reproduces the same window 110 s in: `0` `SMOOTHLOOP` lines (no logging left),
`1331` `lower than limit set to` truncations kept (`1345` counted with their `path type 33 size 74`
follow-up), `475` bare-variant rejections, **`0` pass-overs**, `4` pulls, `34` kills.

Verdict of the pair, same state, same slice: **pass-overs `the pathfinder finds no walk` 772 → 0**,
`PATHFIND_SHORT` truncations kept 2 → 1276, pulls 2 → 3 and **kills 0 → 32** in windows of 170 s and
250 s; the run no longer holds on `no fightable creature within 60 yd`. The smoother still caps
exactly as often for the same walks (991 → 1530 on a longer, busier window; the same 74-point
walks), which is what makes this a *consumer-side* fix rather than a smoother change.

Caveats, stated plainly:

* the windows are not equal-length (170 s vs 250 s) and the after log is ~3× longer (3.85 M vs
  1.30 M lines) — once creatures actually move, the server does more work, so the *totals* are not
  directly comparable; the pass-over count, the type of the capped build, the pulls and the kills
  are the comparisons that carry the verdict, and they move monotonically in one direction;
* the before window's raw lines are quoted from the window as it was read (the `w`-mode appender
  truncates the file on every restart, so only the window presented here and the aggregates in §1
  survive);
* the same capped-build signature is not unique to the restored old point: the first window of this
  slice, on the stock `de3911538d97` binary in the **integrated** state (row 3599 at item 245's
  moved point, 90 s), counted 1299 total / **1269 bare `path sized 74`** / 1 `lower than limit`, and
  again **0** pass-overs — with the entrance probes succeeding, those capped builds are the puller's
  and the instance creatures' own movement paths (`ChaseMovementGenerator` stops the creature on
  `PATHFIND_NOPATH`, so they were frozen too), which is exactly the class §3 fixes. That window had
  3 pulls / 22 kills;
* the instrumentation of §2 is reverted; the committed branch carries §3's change and this file, no
  logging.
