# i1869t - map 0 relocation and visibility cuts at the i1869s crowd (item 1869)

Build: slice/i1869t on bots 3152841c043 (the i1869s base), Release, WITH_WARNINGS (-Werror), no frame-pointer flags.
Commits: e948c88c1e9 (relocation notifies spread by object phase), 49f21abe1ae (CanSeeOrDetect distance check first),
fbc52ee193b (`m_clientGUIDs` flat table + visit generation), d1f25ca67de (melee AttackStart to the new viewer only).

Conf (slice only): `Bot.AutoLogin.Min = Max = 450`, `Races = 1`, `Classes = 1 2 3 4 5 7 8 9 10 11`, `Bot.Perf.Enable = 1`,
`Bot.Perf.WindowSeconds = 60`; worldserver.conf identical to i1869s (`MapUpdate.Threads = 4`, `MapUpdateInterval = 10`,
`Visibility.Distance.Continents = 100`, `Visibility.Notify.Period.OnContinents = 1000`).

## Offline proof

- `-Werror` build green (`./dev-loop.sh --stack i1869t`, WITH_WARNINGS=1).
- Catch2, full suite (`docker exec -u 1000 -e TMPDIR=/build/tmp-i1869t wow-i1869t-builder bash /src/tests/run-offline-tests.sh /build/catch-i1869t`):
  `All tests passed (715802 assertions in 260 test cases)`; new tags `[relocation],[visibility]`: 712131 assertions in 8 cases.
  - `tests/game/RelocationNotifySchedule.cpp`: over 100 periods of random diffs (0-120 ms) every phase is due exactly once
    per period of clock time, never before the clock crosses it, at most one diff after; a flagged object waits at most
    period + one diff; diff >= period makes all due, 0 none; a changed period keeps the clock inside it; GUID counters
    spread evenly (no 50 ms slot above 1.25x its share).
  - `tests/game/ClientGuidSet.cpp`: 300 rounds x 5 passes of random inserts/erases between passes, a grid walk that marks,
    erases and inserts, and a transport passenger take, against the old copy scheme (`GuidUnorderedSet` copy, erase on
    visit, rest out of range): same out-of-range GUIDs, same final set every pass; insert-during-pass kept; nested pass.
- clang-tidy gate `tools/tidy/tidy gate --base 3152841c043 --tip slice/i1869t`: `30 of 30 TU(s) compared: 0 new, 28 existing` (`tidy-gate.txt`).
- `tools/tests/bot-state-teardown.py --ref slice/i1869t`: `PASS ... 0 finding(s)`.

## Measurement (one run, `botperf-windows.txt`, `crowd.txt`)

Boot 2026-12-19 23:57:50 UTC; 444 online at 23:58:29, 432-433 from 00:00 on. Crowd at 23:58:40: 427 in Northshire
(zone 6170, grid (48,32)), players within 100 yd of a player p50 380 / p95 425 (i1869s t1: 391 / 397), within 533 yd p50
426 (i1869s 426). At 00:09:15 (after the windows): 423 in Northshire, within 100 yd p50 258 (i1869s t3 at 23:32: 330),
within 533 yd p50 423. Host: load 5.5-14 on 32 cores (slice i1916a running beside it).

`map_update_0` per 60 s window (`.bots perf`; percentiles are the timer's power-of-two bucket upper bounds):

| window (read at, UTC) | calls | mean ms | p50 | p95 | p99 | max ms | core_pct | ai_update core_pct | map 0 minus ai_update |
|---|---|---|---|---|---|---|---|---|---|
| 0 (00:01:56) | 5308 | 7.7 | 8 | 32 | 32 | 269 | 67.8 | 31.5 | 36.3 |
| 1 (00:03:06) | 5237 | 7.5 | 8 | 32 | 65 | 294 | 65.8 | 28.9 | 36.9 |
| 2 (00:04:09) | 4735 | 10.3 | 16 | 32 | 65 | 335 | 81.2 | 34.1 | 47.0 |
| 3 (00:05:11) | 5175 | 8.9 | 8 | 32 | 32 | 126 | 76.9 | 31.9 | 45.0 |
| 4 (00:06:14) | 5437 | 7.6 | 8 | 16 | 32 | 111 | 69.2 | 29.9 | 39.2 |
| 5 (00:07:17) | 4840 | 9.7 | 8 | 32 | 65 | 172 | 78.2 | 33.3 | 44.9 |
| 6 (00:08:19) | 5480 | 7.8 | 8 | 16 | 32 | 785 | 70.9 | 28.6 | 42.3 |
| i1869s window 1 (base) | 3454 | 13.7 | 8 | 65 | 262 | 361 | 78.8 | 26.1 | 52.7 |
| i1869s window 2 (base) | - | 12.2 | - | - | 262 | 605 | - | - | - |

- p99 262 ms -> 32-65 ms in every window; p95 65 -> 16-32 ms; mean 13.7 -> 7.5-10.3 ms. Map 0 runs 4735-5480 updates a
  minute instead of 3454 (79-91/s vs 58/s), so bots tick 40-55 % more often (`ai_update` calls 2.05-2.37 M vs 1.49 M) and
  `core_pct` totals are not like for like; map 0 time outside the bot AI fell from 52.7 % to 36-47 % of a core while
  doing 37-59 % more updates.
- The remaining max ticks are not the relocation burst: window 1's 294 ms update holds a 280 ms single `ai_update`
  (`quest_update_bot max_us=279913`); window 2's 335 ms holds a 147 ms `ai_update`. Window 6's 785 ms has no bot AI
  spike (`ai_update max_us=32086`); it falls when the crowd starts leaving grid (48,32) for (49,32)/(49,31) (crowd.txt t1);
  i1869s window 2 had a 605 ms max at the same stage. Proposed (not checked): a grid load on map 0 (`EnsureGridLoaded`
  for a new grid) - this run has no profile to show it.

## Per change: expected share (i1869s profile 1, shares of Map::Update), equivalence

| change | share in i1869s | equivalence |
|---|---|---|
| 1 relocation notifies spread by object phase | 33.1 % total unchanged; the 1 Hz burst (the p99/max driver) removed | Each object has a fixed phase in `Visibility.Notify.Period` (GUID counter hash); a flagged object is processed and cleared in the update whose clock window passes its phase, so it waits at most one period (+ one diff), as with the per-grid timer, and each object is processed once per period (Catch2). A player is due with its viewpoint's phase, so the update that clears a creature viewpoint's flag processes the player too (as within one grid today). What changes is only which update inside the period handles an object - already different between objects of different grids today; the delay of visibility and `MoveInLineOfSight` stays in [0, period]. A pair where one side was cleared earlier in the period may run one extra reverse `UpdateVisibilityOf` (same result). |
| 2 CanSeeOrDetect distance first | ~3.5 % (of the 4.5 % ConditionMgr lookup) + spawn-tracking reads | The moved checks (private object, smooth phasing, ConditionMgr visibility, spawn tracking) only `return false` and read const state; the distance block only returns false; a conjunction of side-effect-free false-returns is order-independent. The always-visible `return true` checks stay first. Only observable: fewer debug-level `condition` log lines for out-of-range objects. |
| 3 `m_clientGUIDs` flat table + visit generation | copy 3.9 % -> 0; part of `HaveAtClient` 16.7 % and find/erase 5.7 % | Same membership operations (Catch2 against the copy scheme). Differences only when a side effect during the player's own pass touches its set: a GUID erased by a side effect and not visited is no longer sent out of range a second time; a GUID erased and re-inserted by a side effect during the pass stays (today it was erased again at the end while the client had just been sent its create). The iteration order of the out-of-range GUIDs in one packet and of `UpdateTriggerVisibility`/quest-giver status walks follows the new table. |
| 4 AttackStart only to the new viewer | ~2.9 % | The new viewer gets the packet on the same delivery `SendMessageToSet` gives it (own viewpoint: same phase, within the source's visibility range in 2D, source at client; any other viewpoint: the same `MessageDistDeliverer` walk, sending to this viewer only). The only observable change: the other players in range (and a player attacker itself) no longer get a duplicate AttackStart each time another viewer starts seeing the attacker. |
| 5 relocation radius at the visibility range | ~13-15 % | Not done (below). |

Per-change shares were not measured separately: the run is one measurement of all four; the per-change numbers are
i1869s's profile shares.

## Change 5 not done

Visiting at the map visibility range instead of `MAX_VISIBILITY_DISTANCE` is not the same visible set without more
machinery: (a) an object at the client that leaves range between 100 and 533 yd is today visited and dropped through
`UpdateVisibilityOf` (`BeforeVisibilityDestroy`, `BuildOutOfRangeUpdateBlock` or `BuildDestroyUpdateBlock` for destroyed
objects); with a smaller radius it falls to `SendToSelf`'s unvisited path (`AddOutOfRangeGUID`, no hook) - a different
packet for destroyed objects; (b) far-visible and distance-overridden objects (`GetVisibilityRange` up to 533 yd), units an
owner or group member always sees (`IsAlwaysVisibleFor`), and ghosts' corpse checks need a per-map registry kept
across spawn/despawn and flag changes, visited at the full radius; (c) `CreatureUnitRelocationWorker` runs
`MoveInLineOfSight` for creatures up to 533 yd whose sight range can exceed the visibility range. It needs its own
item with an offline visible-set comparison of both radii.

## Raw windows

`RAW-WINDOWS.md`.

## Rebase onto bots 1625ab3c3db (item 1917 Bot.ClientlessReceivers)

The commits above were replayed linearly onto bots 1625ab3c3db as 64fd26a5edb, 515ebc826ab, cc705fd5a43, 7da9c3e38c9.
The measurement above was taken on the old base; the rebase was checked offline only.

One conflict, `src/server/game/Grids/Notifiers/GridNotifiers.cpp` `VisibleNotifier::SendToSelf` (commit
`m_clientGUIDs` flat table): bots iterated the per-pass copy `vis_guids`, erased each GUID from `m_clientGUIDs` and
skipped `AddOutOfRangeGUID` for a clientless receiver; the slice iterates `m_clientGUIDs.EraseUnvisited(i_visitPass)`.
Resolved as the slice's loop with the clientless gate kept: the unvisited GUIDs are erased for every receiver, the
out-of-range block is built only when `!clientless`, the reverse `UpdateVisibilityOf` for players runs for both.
Auto-merged 1917 sites use the ClientGuidSet API with unchanged meaning: `Player::UpdateVisibilityOf` (both
variants) `erase`/`insert` (non-unit entries erased for a clientless receiver after `MarkVisited`/`TakeUnvisited`,
so they stay out of the set), `WorldObjectClientDestroyWork` `erase`, `HaveAtClient` `contains` (MessageDistDeliverer
skips the clientless receiver before it), `SendQuestGiverStatusMultiple`/`UpdateVisibleObjectInteractions` iterate
the set (and return early for a clientless receiver).

- `-Werror` build green (`./dev-loop.sh --stack i1869t --build-only`, WITH_WARNINGS_AS_ERRORS=1).
- Catch2 full suite (fresh work dir `/build/catch-i1869t2`, TMPDIR `/build/tmp-i1869t2`):
  `All tests passed (715830 assertions in 263 test cases)`; `[ClientlessReceiver]` 28 assertions in 3 cases,
  `[relocation]` 307217 in 5, `[visibility]` 404914 in 3.
- `tools/tidy/tidy gate --base bots --tip HEAD`: `30 of 30 TU(s) compared in 153 s: 0 new, 28 existing, 0 suppressed`.
- `tools/tests/bot-state-teardown.py --ref slice/i1869t`: `PASS  trinitycore slice/i1869t: 0 finding(s)`.
