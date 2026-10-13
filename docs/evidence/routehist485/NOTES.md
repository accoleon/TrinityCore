# Item 485 - bot_route_history

Migration: `sql/updates/characters/master/2026_10_13_03_characters_bot_route_history.sql` (applied; `updates` row read back).

## Code (src/server/game/Bots)
- BotQuestMgr.h `State::RouteHist Hist` (per-route counters + snapshots); `StampRouteEntry/TouchRouteHist/WriteRouteExit/OnGoalChange`.
- BotQuestMgr.cpp: helpers just above `EnterRoute` (stamp at end of EnterRoute; UpdateBot re-stamps when no row is open
  and touches it each tick: level/xp/rewarded snapshot, travel_ms while RouteTravelActive, capped 5 s/tick).
  Exit writes: next_chain, reselect, park (UpdateBot), fatal_leave (MaybeLeaveFatalRoute), travel_reselect
  (UpdateRouteTravel arrival re-select; not a finished guide, so not seeded), logout (StopBot, from snapshots),
  goal_change (BotMgr::SetBotGoalByName -> OnGoalChange when the new goal != Questing; re-opens on the next tick after return).
- deaths: `++state.Hist.Deaths` beside `++state.DeathCount`. steps_executed = `Advance()` calls; steps_skipped =
  steps passed (state.Step at exit) minus executed (pre-filter / give-up jumps). quests_accepted = Accept steps advanced
  with the quest in the log; quests_completed = rewarded-quest-count delta; given_up_fatal/other = heads of
  `GivenUpQuests` (reason step_kills_bot vs the rest, item 480 turn-in give-ups land in other).
- xp_* = total XP across levels (sum of XPForLevel below the level + current bar). active_ms = wall time on the route minus travel_ms
  (assist-hold time is included).
- Seeding: `EnsureStarted` loads `CHAR_SEL_BOT_ROUTE_HISTORY_FINISHED` (exit_reason reselect/park) into `state.FinishedRoutes`
  and a *fresh* selection excludes them (falls back to unexcluded if everything fitting is finished). A resumed cursor still wins.
  MAX_ROUTE_TRANSITIONS untouched.

## Ranking query
```sql
SELECT route_key, COUNT(*) n, ROUND(SUM(active_ms)/3.6e6,3) h, SUM(deaths) d,
       ROUND((SUM(xp_exit)-SUM(xp_entry))/GREATEST(SUM(active_ms)/3.6e6,0.001)) xp_per_h
FROM bot_route_history WHERE exit_reason <> 'goal_change' GROUP BY route_key ORDER BY xp_per_h DESC;
```
Slice output (short run, mostly logout rows):
Jade Forest n4 h0.355 xp/h 6345; Redridge n34 h2.832 xp/h 4471; Deepholm/Vashj'ir/Badlands/Dustwallow/Felwood 0 xp/h.

## Acceptance (slice routehist485, 23 bots)
- `SELECT exit_reason,COUNT(*) ... GROUP BY 1` -> logout 56, goal_change 2, reselect 1 (3 reasons). next_chain, park, fatal_leave
  not reached in the window (code paths written, not exercised live).
- reselect row: `Alden reselect -> Kalimdor\Dustwallow Marsh (15-70)`, 352 steps, executed 52, skipped 300, accepted 6, transitions 1.
  (Reached by forcing character_bot_route.step near the end of Felwood while the worldserver was stopped; the route-end rewind
  loop took ~7 min before "finished guide ... re-selected".)
- Restart (`docker restart`): Bots.log `Bot 'Alden' route history: 1 guide(s) finished in earlier sessions will be excluded from re-selection`.
  With Alden's cursor row deleted, the fresh selection picked Dustwallow Marsh (not Felwood): `character_bot_route` = Dustwallow step 3.
  Not shown: a counterfactual run without the exclusion.
- Stopping the container wrote 14 then 28 logout rows (graceful shutdown reaches StopBot).
- DBErrors / Segmentation / errors mentioning bot_route_history: 0.

## Caveats / left
- OnGoalChange touches state from the command thread (no tick lock): benign, one bool flip.
- A relog resumes the cursor, so a seeded exclusion only bites on a fresh selection or later reselect.
- Doc text for the wow-bot-goals-questing skill = this file; root `.omp/` is the orchestrator's.

## Follow-up: OnGoalChange data race fixed
`OnGoalChange` (command thread) now only inserts the guid into `_pendingGoalChange` (guarded by `_statesMutex`, plus an atomic
count as a fast path). It touches no State. The bot's own thread consumes it via `ConsumeGoalChange(me)` called in
`BotAI.cpp` right after `GetBotGoal` (every tick, any goal) - chosen because `UpdateBot` is not called for a non-Questing goal,
so consuming only there would defer the row to the return to Questing. `StopBot` also clears a pending entry (it writes 'logout').
The row re-opens on the next `UpdateBot` after the bot returns to Questing (unchanged).
Check: `bots goal Furybot leveling` -> goal_change rows for Furybot 1 -> 2; `bots goal Furybot questing` restores.
Bots.log " ERROR" count 0; Server.log has no Segmentation and nothing mentioning bot_route_history (the ERROR lines are
existing spell-script/perks validation noise).
