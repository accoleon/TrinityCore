# i1229 - Den of Nalorakk character unlock

Den of Nalorakk (map 2825, LFGDungeons 3051, Normal) carries MapDifficultyXCondition 4045 = OR(type 86
EarnedAchievementOnAccount 62147, type 84 PlayerOnQuest 91958). Slice-i1229, branch `slice/slice-i1229`,
binary rev 7b4a47a33367 (no C++ change). Key lines: `key-lines.txt`; raw logs: `RAW-WINDOWS.md`;
DB acceptance: `acceptance.check` (`observe slice-i1229 check <file>`: 10 PASS).

Staging: a fresh Battle.net account 4 (`.bnetaccount create`) in the slice auth DB; game accounts 11 (Yves, T,
level 85) and 6 (Phillip, S) moved onto it while offline. Bot login resolves the Battle.net id from the game
account each time (`BotMgr` / `BotPoolMgr::AttemptLogin` -> `Battlenet::AccountMgr::GetIdByGameAccount`), and
`PlayerAchievementMgr` acquires the warband of `WorldSession::GetBattlenetAccountId()`. The finder reader is the
self-queue (`Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 3051`, slice conf only), whose
candidate loop reads `LFGMgr::GetLockedDungeons` per bot.

| step | result | proof |
|---|---|---|
| 1 refused, teleport | pass | TRANSFER_ABORT_DIFFICULTY (8), MapDifficultyXConditionId 4045; event 2355 Travel.teleport.refused |
| 2 refused, finder | pass | event 2528 not_candidate / locked, HAS_RESTRICTION with no timeline; entrance non-zero, so the map-difficulty condition |
| 3 admitted, quest 91958 | pass | event 3746 candidate open + 3748 queued for 3051; teleport into map 2825 |
| 4 admitted, sibling 62147 | pass | quest dropped: refused again (4166, teleport refused); Phillip 88 earns 62147 for account 4; event 4334 candidate open, teleport into 2825 |

Account 4's warband: 0 rows before T's first login; T's own account-flagged achievements were backfilled at
that login (29 rows, no 62147); after step 4 it holds 62147 (date 1796200616). The level-85 lock after admission
is none (no TOO_LOW_GEAR_SCORE: `lfg_dungeon_template.requiredItemLevel` is 0 for 3051).
