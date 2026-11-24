# i1206-split - BotQuestMgr.cpp and BotRotationMgr.cpp split into translation units of at most 5 s

Finding: no `src/server/game/Bots/*.cpp` takes more than 5 s to compile alone any more (largest after the split:
`BotQuestMgrActions.cpp` 4.28 s); the split binary boots with the same 268 `>> Loaded` counts and the same
boot-time ERROR set as the unsplit binary; bots run their guide routes on it at the reference rate. Commits: 7632624e17
(BotQuestMgr), a50b92730e (BotRotationMgr). The boots and timings below ran the same trees under their first shas
f97114834f / a36d558218 (the banner in the archived logs); the commits were re-made only to add a message trailer
(trees 7d0639798e / e7a5ca0ceb unchanged). No behaviour change: the code moves; function bodies are byte-identical except the default arguments that move to a declaration
and three dropped `static` keywords (`movecheck-new-lines.txt`).

## Timing (Step 1 / Step 4)

The game target's own compile command (`flags.make`, PCH included, no ccache) per file, run twice, lower kept
(`recipe/time-bots.sh`); slice builder `wow-slice-i1206-builder`, clang 19.1.7, Release. `timing-baseline.txt` is
the unsplit tree (939b533372), `timing-after.txt` is a36d558218. Files at or above 2.5 s:

| file | before s | after s | lines after |
|---|---|---|---|
| BotQuestMgr.cpp | 11.03 | 3.17 | 5056 |
| BotQuestMgrTravel.cpp | - | 3.28 | 4933 |
| BotQuestMgrActions.cpp | - | 4.28 | 6949 |
| BotQuestMgrUse.cpp | - | 3.45 | 6350 |
| BotRotationMgr.cpp | 5.32 | 2.58 | 4554 |
| BotRotationMgrTick.cpp | - | 3.97 | 5937 |
| BotCommands.cpp | 3.89 | 3.95 | 4063 |
| BotDungeonMgr.cpp | 3.77 | 3.91 | 6507 |
| BotGuideMgr.cpp | 3.47 | 3.62 | 2834 |
| BotAI.cpp | 2.84 | 2.97 | 7172 |
| BotMgr.cpp | 2.76 | 2.87 | 3424 |
| BotLfgMgr.cpp | 2.75 | 2.85 | 4803 |

No other Bots file was over 5 s in the baseline, so none other was split. The after column ran with five bots
online in the slice (about +0.1 s on every file against the baseline, which ran with none).

Touch one file, then `cmake --build /build --target worldserver` (compile + `libgame.a` + mold link), no ccache
(`timing-touch-link.txt`): BotQuestMgr.cpp 13.30 s before; after BotQuestMgrActions.cpp 5.17 s,
BotQuestMgr.cpp 4.05 s, BotRotationMgrTick.cpp 4.85 s.

## Layout

See the two commit messages (7632624e17, a50b92730e) and `shared-helpers.txt` (every helper that left an
anonymous namespace, its unsplit line and the parts that use it). Rules the generator (`recipe/gen2.py`) applies:
a helper one part uses stays in that part's anonymous namespace; a type, template or constant two parts use goes in
full into `BotQuestMgrInternal.h` / `BotRotationMgrInternal.h`; a function two parts use is declared there and
defined once (BotQuestMgrTravel.cpp / BotRotationMgr.cpp) at its unsplit relative position. No namespace-scope
object is shared: each one with a dynamic initializer stays in one TU (`s_openHint`, `s_seenThisBoot` in
BotQuestMgr.cpp; the `BotWorldIndex` maps and `s_no*` constants in BotQuestMgrUse.cpp; `DoNotDispelAuras` in
BotRotationMgr.cpp; `ConjureWatches` in BotRotationMgrTick.cpp); none reads another in its initializer.

One observable string changes: `BOT_ROTATION_SITE` (`__FILE_NAME__:__LINE__`, the `site` field of the rotation's
cast events) now reads `BotRotationMgrTick.cpp:<line>` where it read `BotRotationMgr.cpp:<line>`; any move of
those lines changes it.

Every unsplit top-level item appears exactly once in the output (`recipe/verify.py`: 640 and 277 items; the
exceptions are the three heads whose defaults moved and the removed forward declaration of `ExprReferencesGate`).

## Move check

`git diff bots...HEAD --color-moved=plain --color-moved-ws=allow-indentation-change -- src/server/game/Bots/`
classified by `recipe/movecount.py`: 56468 moved lines; added lines that are not moved and not text already in the
unsplit files: 69 declaration (the header declarations of the shared functions plus the 11 changed definition
heads), 51 namespace/brace, 18 comment (the part and header descriptions), 6 include (the internal headers'
own), 6 header guard, 6 `using namespace` - all listed in `movecheck-new-lines.txt`. Removed and not moved: 11
definition heads (default argument -> `/*= x*/`, `static` dropped) and 20 include lines.

## Boot (Step 4)

`loaded-diff.txt`: 268 `>> Loaded` lines in both boots, counts identical (ms ignored). The boot ERROR set is
identical; the only difference is the count of `SendPerksProgramActivityUpdate`, one line per bot login.
`startup-events-diff.txt`: the bot framework's startup events of the two boots (`Debug.startup.*`, timing fields
removed) differ only in the stop ledger (a new build clears it: `stops_cleanup deleted 4`) and the pool's
login count; the rotation load (`native` 1050 steps / 53 specs, `voidspark` 1267 / 39), the loot, spawn,
kill-credit and SAI indexes match. `i1206.check` passes on the split boot.

## Bots

`bot-window.txt`: the first 5 minutes of the reference boot (event-log run 3, unsplit 939b533372, pool Max 8)
against the first 5 minutes of the split boot (run 6, a36d558218, same pool): Guide.step.open 14 / 17,
Guide.step.done 6 / 6, Guide.step.walk_in 156 / 153, Guide.interact.gossip 9 / 9, Guide.cursor.resumed 9 / 13,
Travel.executor.trip_open 7 / 8; 11 bots with events in each. The worldserver stayed up throughout; no assert or
crash line. See ROTATION below for the combat side.

## What was not run

`.bots pool status` from the task's staging block is not a subcommand on this build (`bots pool status` prints
the `.bots` usage list); `bots list` gives the pool line instead.

## ROTATION

The bots of this slice fight little (quest steps here are mostly talk and walk-in), so the combat side is thin in
both builds (`bot-window.txt`, whole runs). Reference run 3 (unsplit, 14 min): 2 engagements, 8 casts, 7 verified.
Split run 6 (14 min): 1 engagement - Sarsam against Gnarlpine Augur, whose first rotation decision is the one the
unsplit runs 3 and 4 made at the same fight (native rule line 107, spell 8921, `SPELL_FAILED_BAD_TARGETS`; site
`BotRotationMgr.cpp:9356` before, `BotRotationMgrTick.cpp:4744` after) - and the bot's quest step stopped it 4 s
later (`Pool.park.parked`, `objective_no_credit`). Split run 7 (pool Max 16, 8 min): 1 verified rotation cast
(6673 on self, aura landed, site `BotRotationMgrTick.cpp:4708`), no engagement. The rotation load (both strategies,
same step and spec counts) is in `startup-events-diff.txt`.

Pool: the slice was created with `--bots 2`; that pool parked both bots within 90 s of the first boot (0 online),
so the reference and split windows ran with `Bot.AutoLogin.Max = 8` and the rotation supplement with 16, in the
slice's own `configs/bots.d/bots.conf`.
