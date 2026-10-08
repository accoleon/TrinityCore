# Roadmap 357 phase 1 — Archaeology DATA + DB2 + DB-layer core (inert)

Ported verbatim/adapted from `third-party-cores/stefalwow` @ `33d5265bc037`.
Phase 1 only: no seeding, no spell scripts, no player gameplay loop.

## New files (verbatim, md5 matches the mine)
- `src/server/game/Archaeology/ArchaeologyMgr.h`  (md5 24719ff2d89dbb9935636fb5aa9a43ed)
- `src/server/game/Archaeology/ArchaeologyMgr.cpp` (md5 c9703ef8395f6890f24d21b35970d426)

## Shared files (fork hunks applied to our bots tree)
- `DataStores/DB2Structure.h`: `ResearchBranchEntry`, `ResearchFieldEntry`,
  `ResearchProjectEntry`, `ResearchSiteEntry` before `struct RewardPackEntry`.
- `DataStores/DB2LoadInfo.h`: the 4 `Research*LoadInfo` before `struct RewardPackLoadInfo`.
- `DataStores/DB2Stores.h` / `.cpp`: `sResearch{Branch,Field,Project,Site}Store`
  declarations, definitions and `LOAD_DB2(...)` lines next to `sRandPropPointsStore`.
- `database/.../HotfixDatabase.h` / `.cpp`: the 12 `HOTFIX_SEL_RESEARCH_*`
  (branch/field/project/site × base/max-id/locale) next to `RAND_PROP_POINTS`.
- `database/.../CharacterDatabase.h` / `.cpp`: the 9 `CHAR_{SEL,DEL,INS}_CHARACTER_RESEARCH_*`
  after `CHAR_SEL_CHARACTER_SKILLS`.
- `Entities/Player/Player.h`: 3 `PLAYER_LOGIN_QUERY_LOAD_RESEARCH_*` enum entries; the 7
  load/save declarations; member `_researchSiteFindLocations`.
- `Entities/Player/Player.cpp`: `#include "ArchaeologyMgr.h"`; the 7 functions verbatim
  (`_LoadResearchSites`, `_EnsureResearchSiteFindLocation`, `_LoadResearchProjects`,
  `_LoadResearchHistory`, `_SaveResearchSites`, `_SaveResearchProjects`,
  `_SaveResearchHistory`); the 3 loads in `LoadFromDB` and 3 saves in `SaveToDB`
  (the fork's `InitializeResearch*()` calls are intentionally omitted — that is phase 2).
- `Handlers/CharacterHandler.cpp`: the 3 login queries after `PLAYER_LOGIN_QUERY_LOAD_SKILLS`.
- `World/World.cpp`: `#include "ArchaeologyMgr.h"` + the 4 load calls and the log
  line after `sObjectMgr->LoadQuestPOI();`.
- `Server/Protocol/Opcodes.cpp`: `SMSG_ARCHAEOLOGY_SURVERY_CAST` `STATUS_UNHANDLED` -> `STATUS_NEVER`.

## Acceptance evidence (slice `arch-p1`, branch `slice/arch-p1`)

Build: `src/server/game/CMakeFiles/game.dir/Archaeology/ArchaeologyMgr.cpp.o` compiled.

Boot log (`logs/worldserver/Server.log:15199-15203`):
```
Loading Archaeology research data...
>> Loaded 453 archaeology research sites across 9 maps in 0 ms
>> Loaded 441 archaeology dig-site branch mappings in 0 ms
>> Loaded 20 archaeology research-branch policies in 1 ms
>> Loaded 441 archaeology dig-site polygons (5292 points) in 1 ms
```

SQL applied — `updates.name` rows:
- `world`: all 17 `2026_10_07_01..17_world_archaeology_*.sql`
- `characters`: `2026_10_07_01_characters_archaeology_research.sql`
- `hotfixes`: `2026_10_07_01_hotfixes_archaeology_research.sql`

Tables:
- `world.archaeology_dig_site` = 441 rows, `world.archaeology_dig_site_point` = 5292,
  `world.archaeology_research_branch` = 20.
- `hotfixes.research_{branch,field,project,site}` exist (DB2-sourced; 0 fixed rows).
- `characters.character_research_{site,project,history}` exist.

Login: 2 bots auto-logged in, no `character_research` database errors in `DBErrors.log`.

Expected inert warnings (from the parent's SQL, phase 2/3 scripts not ported):
`Script 'spell_archaeology_solve' / 'go_archaeology_find' / 'spell_archaeology_survey' ... does not exist in the core!`
