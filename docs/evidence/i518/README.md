# Item 518 - LFG role respec restore, replayed onto bots (slice-i518)

Branch `slice/slice-i518` from bots 0cafb4764c: 4a132b62af + 7046fbffe6 (the run-1 commits 564b6a9143 and
93aed26f24, replayed), 7ce2c8468a (Part E line, `lfg_restore` event). Binary `TrinityCore rev. 7ce2c8468a97`.
Raw windows: `RAW-WINDOWS.md`.

## Conflicts resolved
- BotSpecMgr.cpp includes: both sides kept (BotMgr, BotEventLog, BotTalentMgr, Map + BotLfgMgr, Group); duplicate LFGMgr dropped.
- BotSpecMgr.cpp `GetRoleSpecs` (bots: role-aware 1:1:3, item 615): bots' rotation+talent-build gate kept; Part D
  Augmentation skip re-applied, for the Dps role only.
- BotSpecMgr.cpp `ChooseSpec(class, role)`: bots' signature kept; body is now `ChooseAmong(class, GetRoleSpecs(class, role))`
  (run 1's extraction); `MainStatOf` added.
- BotSpecMgr.cpp `AssignSpec`: a bot on Initial takes bots' role rule (ChooseRole + ChooseSpec) unchanged; a bot in a role
  spec (the Part B net) gets the main-stat damage pick. The bots `LogTake` event stays for the Initial pick; the net emits
  `Combat.spec.spec_set` why `role_spec_net` and keeps run 1's Bots.log `took damage specialization ... main stat` line.
- BotSpecMgr.cpp `UpdateBot` comment (93aed26f24): bots' PlayerChoice pick block kept, run 1's comment replaces the old one.
- BotRotationMgr.cpp `ApplyRoleSpec`: bots removed `LearnRotationSpells` (item 855), so it is not taken back; the
  `previousSpec` out-param and Part 0 are applied; at `Took` the bots `lfg_role` event is kept (item 832), no Bots.log line.
- BotLootMgr.cpp includes: both kept. The Part C keep block is moved above the item-95 comment it had split.

## Threads (Step 3)
Readers on map workers: `BotSpecMgr::UpdateBot` -> `IsStuckInRoleSpec` -> `BotLfgMgr::HasAssignment`
(BotAI::UpdateAI BotAI.cpp:378); `BotLootMgr::CollectSurplus` -> `GetPendingRestoreSpec` (BotAI.cpp:464 SellSurplus,
BotGearMgr.cpp UpdateBot, BotQuestMgr.cpp:2420, BotVendorMgr.cpp:235/367).
Writers of `_assignment` / `_deferredSpecRestore`: `BotLfgMgr::WorldTick` (BotMgr::Update BotMgr.cpp:386 ->
World::Update World.cpp:2288) and everything it calls (UpdateBot, ApplyQueuedRoleSpec, the LeaveDungeonRun drain,
CheckStuckDungeonState, the sweeps); `BotLfgMgr::StopBot` (BotMgr::LogoutBot BotMgr.cpp:1655, called from
BotMgr::Update, BotPoolMgr::Update, shutdown, `.bots` commands - chat is PROCESS_THREADUNSAFE, CLI via
World::ProcessCliCommands). All run on the world thread before or after `sMapMgr->Update` (World.cpp:2348),
which returns only after `m_updater.wait()` (MapManager.cpp:348). No writer runs while a map worker reads, so
no lock is added. Part E's `_statMismatchLogged` (map workers, StopBot on the world thread) is under BotGearMgr's
`_stateLock`.

## Observed (this slice)
Step 2 net (Bots.log, boot 07:02Z):
`Bot 'Halsey' took damage specialization 'arms' (class 1: 1 arms, 2 fury; main stat match: strength (2)); primary specialization protection -> arms.`
`Bot 'Fanley' took damage specialization 'retribution' (class 2: 0 retribution; no damage spec of the role spec's main stat (intellect): all damage specs); primary specialization holy -> retribution.`
Check 6b: `Bot 'Fanley' equipped TH_SWORD (item 57248) in slot 15: score 54.15 > 11.76` (57248 Well-Used Greatsword,
Strength only); DB slot 15 is no longer 157629. The slot counted missing through the TYPE rule: `bot_gear_itemtype_weight`
spec 70 lists no MACE (TH_* only), so `IsRoleLegal` fails before the stat test, and the Part E line does not fire
(0 `carries .* only` lines). Controls: 58905 (Arms: TH_* only, same type path) and 157654 (Strength + Intellect,
`SingleMainStat` = none) got no line either. No roster bot isolates Part E (data in the hand-back).
Seat (event log): `Halsey spec_set {"from":71,"to":73,"why":"lfg_role"}`, `Fanley {"from":70,"to":65,"why":"lfg_role"}`;
check 4: no `lfg_role` event for Wghunt, Kevyn or Phillip; Wghunt DB 254 after `saveall`.
Part C: `Bot 'Halsey' keeps item 57248 (Well-Used Greatsword): a weapon of the specialization 'arms' it goes back to after its LFG seat.` (DEBUG, x4); Fanley 12249 Merciless Axe x8.
Restore: run 1 ended through the stale-group janitor, not BotDungeonMgr:
`Bot 'Halsey' enters area trigger 503 (map 34)` / `MAP CHANGE 34 (51,-3,-16) -> 0` while walking to guide step 4 (Lord Overheat),
then `... Disbanding the stale LFG group (store id 1, 5 bot member(s))` and
`Bot 'Halsey' left the finder (its stale LFG group was disbanded): back in specialization 'arms' (was 'protection') ...`,
`Bot 'Fanley' left the finder (its stale LFG group was disbanded): back in specialization 'retribution' (was 'holy') ...`.
Run 2 (re-queued at 07:22:34Z) gave up every guide step (`the party cannot get any closer to its point`); the
restart ended it: `left the finder (it is logging out): back in specialization 'arms'` / `'retribution'`;
after that DB Halsey 71, Fanley 70; `.bots spec Halsey` -> `specialization 'arms' (71), rotation 'arms'`;
`.bots spec Fanley` -> `specialization 'retribution' (70), rotation 'retribution'`.
Not observed: a BotDungeonMgr-ended run (`ending phase` / `WorldTick drained a queued LeaveDungeonRun`) and a
talent line after a restore (the only `Combat.spec.talent` rows are at the net, ranks 0).
Checks: `observe slice-i518 check docs/evidence/i518/i518.check` -> 5 passed, 0 failed.
