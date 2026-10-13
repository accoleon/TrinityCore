# Item 459: bots rebased onto upstream 7516455be1

Result: `git rev-list --count origin/master..HEAD` = 601, `merge-base --is-ancestor origin/master HEAD` = 0. No commit skipped or emptied.

## Conflicts (only two stops of 601)
1. src/server/game/Server/WorldSession.h, framework d70af2b291 (item 346 slice 1, char-select extras). Upstream dropped the `/*enumCharacters*/` comment
   from HandleCharEnumOpcode/HandleCharUndeleteEnumOpcode declarations (named params). Resolved: kept upstream's two lines, appended the framework's
   HandleGetRegionwideCharacterRestrictionAndMailData declaration.
2. src/server/game/Handlers/MailHandler.cpp, framework bbc10eb680 (item 346 phase 5, warband binding). Upstream replaced `player->GetSession()->GetAccountId()` /
   `GetBattlenetAccountId()` with `GetAccountId()` / `GetBattlenetAccountId()` in HandleSendMail. Resolved: upstream's unqualified calls plus the framework's
   `IsWarbandBound()` conditions.
Other upstream files (Spell.cpp, SpellMgr.cpp, Player.*, Item.cpp, MiscHandler.cpp, DBCEnums.h) auto-merged and compiled with no fixups.

## Build / boot
`./dev-loop.sh --stack rebase459 --force`: build 77s, no compile errors, "ready again after 12s".
Banner: `TrinityCore rev. ce7b17ac37ff 2026-10-12 18:09:07 -0700 (slice/rebase459 branch) ... ready...`
wow-sql-migration check: world 205/205 applied, pending=0, verdict ok. Upstream's new files applied by the updater:
`2026_10_12_00_world.sql`, `2026_10_12_01_world.sql` (updates rows present). Logs: 0 "Missing name", 0 "Unknown column", 0 DBErrors/SQL hits.
Bot: `./stack.sh bots rebase459` -> `Trailbot 30 online=1`; Server.log `SendPerksProgramActivityUpdate: player=Trailbot ...`.

## Notes
- dev-loop warned "sql/updates/world/master/ reuses the id(s): 2026_10_03_01 2026_10_03_02 2026_10_12_01". 2026_10_12_01 is upstream's file vs the
  framework's 2026_10_12_01_world_delves_atal_aman_spawns.sql (different names, same id prefix; both applied). The 10_03 pair was pre-existing.
