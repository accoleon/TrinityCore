# guideguard249 - roadmap item 249: a dungeon run never walks the party to a guide target outside its instance

Slice `guideguard249`, stack `stacks/guideguard249`, branch `slice/guideguard249`, worktree
`stacks/guideguard249/tree`. The change is in the **dungeon/guide layer only**
(`BotDungeonMgr.h`, `BotDungeonMgr.cpp`) plus the config key's two homes; no `BotAI.*`/`BotMgr.*`
edit, so the brief's file-overlap warning about `Rez247` does not apply.

## The defect, and what the run already knew

In an LFG dungeon run the *puller* is the party's march anchor (`GetMarchAnchor`): every other
member follows it, so a guide step whose point is not in the instance does not merely waste a walk -
it leads the whole party out (`strung out` / `holds the run`, roadmap item 249's live reading in
Wailing Caverns, map 43).

What the run already carries about its own instance, and what the guard uses:

| datum | where | frame | used |
|---|---|---|---|
| the run's own entrance, captured once per run as the first position the party is seen at on the map (`Run::EntranceMap/X/Y/Z`) | `BotDungeonMgr.cpp:713-722` (`SyncRun`) | the instance's own | **yes - the bound's origin** |
| `Player::GetDungeonEntrance()` (the areatrigger that ports into the map, `world_safe_locs` 3599 for map 34) | `Player.cpp:20400`, already used by `BotAI::ReviveAtDungeonEntrance` | instance | no (a second lookup per line for the same point; the run's own entrance is the same resolve for a finder run) |
| the map's playable rectangle (client `UiMapAssignment` `Region[0..1]` per map) | client DB2, reachable via `DB2Stores.cpp:1603-1612` | instance | no - **it would not catch the second shape of the bug**: a pre-instance `|goto 0,0` placeholder compiles onto a *corner of the correct rectangle*, inside it, ~200-1700 yd from the entrance (item 242's 11 guides) |
| the map's own creature-spawn box | `world.creature` | instance | no - too tight to be a runtime bound: the Stockade's own guide step 0 sits 18 yd *outside* its spawn box |
| the navmesh | `PathGenerator` | - | no: Wailing Caverns' mmaps are incomplete (item 241), so a path query calls legitimate in-instance points unreachable |

## The guard

`BotDungeonMgr::GuideStepInsideInstance` (`BotDungeonMgr.cpp:2061-2097`), called once per guide row
before the row can be announced, walked or probed from (`BotDungeonMgr.cpp:1344-1363`,
`UpdatePuller`), with `LogOutOfInstanceGuideRow` (`BotDungeonMgr.cpp:2099-2110`) as its voice. Two
clauses, both cheap:

1. **the row's own map column** (`step.InstanceMap != run.MapId`): the guide is keyed by instance
   map, so a positional row filed under another map is a row out of a different map's body - a
   cross-map walk the walk itself already refused while the row's point still anchored the target
   search;
2. **the distance** from the run's entrance, a squared compare against `Run::EntranceX/Y` (no
   pathfinder, no `GetHeight`, no DB2 lookup), bounded by
   `Bot.Dungeon.GuideStepMaxDistanceYards`.

An out-of-instance row is disposed of exactly like the rows the run can never satisfy
(`IsUncompletableGuideStep`): named, and the cursor moves on (`AdvanceGuide`) - so the run *continues*
instead of wedging, which is the difference between this and the give-up watchdog (60 s of no
progress).

## Why that number (the measurement)

Per compiled dungeon guide (198 in the slice's own DB, imported from live), the distance from the
map's own entrance safe-loc to every positional step, with the map's creature-spawn box as the
validity oracle (`world.creature`, per map, generous +-200 yd margin because the box is coarse):

| map | instance | spawn box (yd) | steps | largest legit entrance-to-step |
|---|---|---|---|---|
| 533 | Naxxramas | 1260 x 2326 | 287 | **1958** |
| 429 | Dire Maul | 1077 x 1718 | 278 | 1880 |
| 732 | Blackrock Caverns | 1965 x 1487 | 18 | 1737 |
| 560 | The Escape from Durnholde | 1890 x 1588 | 31 | 1403 |
| 940 | - | 1565 x 767 | 10 | 1380 |
| 230 | Blackrock Depths | 1213 x 1033 | 167 | 1265 |
| 34 | The Stockade | 124 x 279 | 48 | **136** (its step 0 is 18 yd) |

and the cross-frame class this guard exists for:

| map | guide | first positional step's distance from the entrance |
|---|---|---|
| 43 | Wailing Caverns (item 248: percentages read against the Barrens' own rectangle) | **2363** (whole guide 2178-2476) |
| 349 | Maraudon (three bodies) | **3946-4130** |
| 2164 | The Eternal Palace | 1721 |
| 1594 | The MOTHERLODE!! | 1135 |
| 1877 | Temple of Sethraliss | 1064 |
| 1754 | Freehold | 927 |
| 2097 | Operation: Mechagon | 872 |
| 1763 | Atal'Dazar | 856 |
| 1762 | Kings' Rest | 783 |
| 1841 | The Underrot | 752 |
| 1771 | Tol Dagor | 626 |
| 1862 | Waycrest Manor | 350 |
| 1861 | Uldir | 183 |

So the window a *distance* bound has to fit in is **[1958, 2363]** - and `2200` is the round number
inside it: 242 yd above the largest legitimate walk measured, 163 yd below the defect.

**What a distance bound cannot catch, stated rather than papered over:** the 11 guides in the second
table are the *pre-instance placeholder* shape (`Press _I_ and Queue`, `|goto 0,0` compiled onto a
corner of the correct rectangle). Six of them resolve 350-1135 yd from their entrance - inside the
legitimate range of a 2000+ yd instance - so no distance bound can separate them without misfiring
on real steps; that shape is the compiler's half of the pair (item 248, `GuideZoneFix`'s slice:
resolve a zone frame through the `UiMapAssignment` row whose `MapID` is the guide's `instance_map`).
The guard is what stops the *next* data shape, which is why it does not read the row's text.

## The three arms (one binary each, one run at a time)

`characters.bot_guide_step` for map 34, `Dungeon Guides\Classic Dungeons\The Stormwind Stockade`,
order 0 (`id 158031`, the run's first walk) or order 1 (`id 170492`), moved 2400 yd from the run's
entrance; the run state is item 241/245's (`Bot.Dungeon.QueueWithoutPlayer=1`, `DungeonId=12`,
`PartySize=5`, `MaxPackSize=5`, Chromie Time `cata` for all 8 pool bots, `lfg_data`/`group_member`/
`groups` cleared and a restart per arm so the guide's rows are re-read).

| arm | binary | synthetic row | what the log shows |
|---|---|---|---|
| **before** | slice branch @ `de3911538d` (no guard) | order 1 at (47.5, 2400.7) | `walks the party to guide step 1 ('objective', objective floor 1) at (47.5, 2400.7) - 2427 yd to go`, then `2249 yd to go` (the puller *closing on* the far point) with the party left behind - the item's own defect, reproduced: the run walks a 2400-yd-away guide point |
| **after** | `25752c427b` (the guard, bound 2200 yd) | order 0 at (48.7, 2400.4) | the skip line + the walk to the *next* step the guide names + the run's first kill (`evidence/after-arm.txt`) |
| **control** | `25752c427b` (the guard, bound 2200 yd) | none - the guide rows restored to their compiled points | the run executes the guide normally: step 0 walked at 18 yd, `finished guide step 0`, then steps 1, 2 and 3 walked at their own points, `pull 1 of the run` - and **0** guard lines, 0 `holds the run` (the control run's window ends before its first kill; the after arm's window carries one) (`evidence/control-arm.txt`) |

The guard's margin on the arms: the bad step sits at 2400 yd, the bound is 2200, and the Stockade's
own steps sit 8-136 yd from the entrance - so both arms are far from the bound's edge in either
direction, and the control arm's reading is not an artifact of the arm's geometry.


One reading needs care when reading the raw windows: `party is strung out - ... 1 of 5 member(s)
within 30 yd` is **not** by itself the wedge - the control arm also prints it (line 2782 of the final control window)
while the party is spread out *in* a fight it is winning. What the before arm has and the others do
not is the `walks the party to guide step 1 ... at (47.5, 2400.7) - 2427 yd to go` line and its
`2249 yd to go` successor: the puller walking away from the instance with the party following.

The before arm was run with the bad row on **order 1**, the after arm on **order 0**: order 0 is the
run's first walk, so the after arm does not depend on the run finishing an earlier order (the
control arm showed the run can hold on order 0 while it fights, which would have delayed - not
changed - the after reading). Both arms measure the same thing: whether a 2400-yd-away guide point
is walked to or skipped.


## Files

* `src/server/game/Bots/BotDungeonMgr.h` - the two declarations + the predicate's contract
* `src/server/game/Bots/BotDungeonMgr.cpp` - `BOT_DUNGEON_GUIDE_MAX_DISTANCE_YARDS`,
  `GuideStepInsideInstance`, `LogOutOfInstanceGuideRow`, the hook in `UpdatePuller`
* `src/server/worldserver/worldserver.conf.dist` + the slice's own `stacks/guideguard249/configs/
  worldserver.conf` - `Bot.Dungeon.GuideStepMaxDistanceYards` (both, one commit)
* `evidence/` - this directory: `before-arm.txt`, `after-arm.txt`, `after-arm-run.log` (the whole
  window), `control-arm.txt`, `bound-measurements.txt`
* `synthetic/` - the inject/undo SQL for the deterministic out-of-instance step
