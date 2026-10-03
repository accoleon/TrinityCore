# Item 317 — residual DBErrors loot-family aggregation (core-only logging change)

Slice: `lootagg317` (stack created from `bots`) · worktree branch `slice/lootagg317`
Base revision: `bots` @ `f8febabfbf8e5d1236509c62a6a88e873960b502`
Slice stack: `./stack.sh new lootagg317` (bots=2); worldserver binary banner
`TrinityCore rev. f8febabfbf8e ... (slice/lootagg317 branch)`.

User decision of 2026-10-02, verbatim: D1 loot refs = *"Aggregate the report in core"*;
D2 gameobject loot = *"Aggregate, keep the references"*.

## What changed (C++ only)

`src/server/game/Loot/LootMgr.cpp` / `src/server/game/Loot/LootMgr.h` — the loot-store
`ReportNonExistingId` finding is now **accumulated** per (store, ownerType) and flushed as
one summary; the raw per-id line is kept at DEBUG. No loot generation, no `lootIdSetUsed`
bookkeeping and no `*_loot_template` row changes.

Edits (file:line in the committed tree):

- `LootMgr.h:24` `<map>` and `:27` `<string>` includes; `:91-93` new
  `void ReportNonExistingIdsSummary() const;` declaration.
- `LootMgr.h:109-113` `struct NonExistingIdRefs { uint32 Count; LootIdSet LootIds; };`.
- `LootMgr.h:119-121` `mutable std::map<std::string, NonExistingIdRefs> m_nonExistingIdRefs;`
  (mutable: the 13 per-id call sites are `const` members and only record during the
  single-threaded startup loaders).
- `LootMgr.cpp:239-248` `LootStore::ReportNonExistingId` now emits the message unchanged at
  `TC_LOG_DEBUG("sql.sql", ...)` and accumulates `++Count` / `LootIds.insert(lootId)`.
- `LootMgr.cpp:250-272` `LootStore::ReportNonExistingIdsSummary` — one `TC_LOG_ERROR("sql.sql", ...)`
  per (store, ownerType): reference count, distinct-id count, table name, up to 5 sample ids;
  clears the accumulator afterwards.
- `LootMgr.cpp:1506-1518` — the single flush site, at the end of `LoadLootTables()` (the driver
  of the whole `LoadLootTemplates_*` family, called by `World::SetInitialWorldSettings`) after
  every loader has run, so each summary carries the complete count. All 12 stores are flushed.

The 13 call sites are unchanged (grep `ReportNonExistingId`): `:565,:576,:974` (Reference),
`:1089` (Creature), `:1124` (ItemDisenchantLoot), `:1136` (ItemBonusList), `:1187` (Gameobject),
`:1235` (Item), `:1260` (Milling), `:1289` (Pickpocketing), `:1322` (Prospecting), `:1373`
(Skinning), `:1414` (Spell).

## Logging config relied on

`configs/worldserver.conf`:
- `Appender.DBErrors=2,2,0,/logs/DBErrors.log,w,10485760` (line 4129)
- `Logger.sql.sql=5,DBErrors` (line 4158)

`Logger.sql.sql=5` = Error; `Logger::write` (`src/common/Logging/Logger.cpp:46-53`) drops any
message whose level is below the logger's, so the ERROR summaries land in `DBErrors.log` and the
DEBUG per-id detail does not (it is filtered before any appender).

To make the DEBUG detail **discoverable in `Server.log`** (acceptance step 5) the slice's
`configs/worldserver.conf` was changed at runtime only (not committed; this file lives under the
slice, and the live `configs/` is not ours):
- `Appender.DBErrors=2,2,0,...` -> `2,5,0,...` (appender keeps error-only, as before)
- `Logger.sql.sql=5,DBErrors` -> `2,DBErrors Server`

With that, DEBUG detail writes to `Server.log` (appender level 2), ERROR summaries write to both
`DBErrors.log` (appender level 5) and `Server.log`. **The DBErrors numbers below are identical
under the unmodified config** — the summaries are ERROR and pass `Logger.sql.sql=5`; only the
DEBUG detail is dropped there.

## A/B measurement (fresh boots, same reflinked DB, same bot pool)

A = base `f8febabfbf8e` binary; B = A + this change.

| metric (DBErrors.log)                         | A arm   | B arm   | delta      |
|-----------------------------------------------|---------|---------|------------|
| total lines                                   | 24,664  | 14,096  | **-10,568**|
| total bytes                                   | 2,590,693 | 1,616,893 | -973,800 |
| `grep -c "does not exist but it is used by"`  | 10,576  | 0       | -10,576    |
| summary lines (`reference(s) by`)             | 0       | 8       | +8         |
| distinct normalized sql.sql shapes            | 677     | 677     | 0          |
| distinct first-word sql.sql classes           | 37      | 37      | 0          |

A per-owner breakdown (`grep -o "used by [A-Za-z]*" | sort | uniq -c`):
`Gameobject 5790, Spell 2265, Item 2102, ItemBonusList 306, ItemDisenchantLoot 110, Creature 3`
(sum 10,576 = the whole family). B: the raw family is 0 in DBErrors; the 8 raw per-(store,owner)
shapes are replaced by exactly 8 summary shapes (net 0 class change; 677/37 both arms).

B summary lines, verbatim (DBErrors.log):

```
Table 'creature_loot_template': 3 reference(s) by Creature to 2 distinct loot id(s) that do not exist (sample ids: 43325, 223657)
Table 'disenchant_loot_template': 306 reference(s) by ItemBonusList to 38 distinct loot id(s) that do not exist (sample ids: 52786, 55475, 60647, 66890, 66891)
Table 'disenchant_loot_template': 110 reference(s) by ItemDisenchantLoot to 110 distinct loot id(s) that do not exist (sample ids: 9, 10, 11, 12, 13)
Table 'gameobject_loot_template': 5790 reference(s) by Gameobject to 4847 distinct loot id(s) that do not exist (sample ids: 55, 799, 2216, 2882, 3215)
Table 'item_loot_template': 2024 reference(s) by Item to 2024 distinct loot id(s) that do not exist (sample ids: 5857, 5858, 6715, 10456, 13247)
Table 'milling_loot_template': 49 reference(s) by Item to 49 distinct loot id(s) that do not exist (sample ids: 72234, 72235, 72237, 79010, 79011)
Table 'prospecting_loot_template': 29 reference(s) by Item to 29 distinct loot id(s) that do not exist (sample ids: 72092, 72093, 72094, 72103, 123918)
Table 'spell_loot_template': 2265 reference(s) by Spell to 2265 distinct loot id(s) that do not exist (sample ids: 75183, 87604, 87628, 88343, 102923)
```

Sums check: 3+306+110+5790+2024+49+29+2265 = 10,576 references — every A-arm reference is
accounted for, none dropped or zeroed.

## Detail still discoverable (step 5)

`grep -m3 "does not exist but it is used by" logs/worldserver/Server.log`:

```
Table 'creature_loot_template' Entry 223657 does not exist but it is used by Creature 223657
Table 'creature_loot_template' Entry 43325 does not exist but it is used by Creature 43325
Table 'creature_loot_template' Entry 43325 does not exist but it is used by Creature 43325
```

`grep -c "does not exist but it is used by" logs/worldserver/Server.log` = **10,576**;
`grep -c "reference(s) by" logs/worldserver/Server.log` = 8.

## No DB writes

`git diff --stat` touches only the loot loader/logging path:
`src/server/game/Loot/LootMgr.cpp | 46 +++++++-`, `src/server/game/Loot/LootMgr.h | 12 ++`,
57 insertions, 1 deletion. No SQL migration, no `INSERT`/`UPDATE`/`DELETE` on any
`*_loot_template` in the change.

World DB row counts (slice `world` schema), identical between arms (see A/B table below).
The A arm was rebuilt and re-booted after committing the change (base `LootMgr.cpp`/`.h` checked
back out at `f8febabfbf8e`) purely to read the same counts from the same DB; it reproduced the
A numbers above (24,664 / 10,576).

| world row count          | A arm (f8febabf) | B arm | same |
|--------------------------|------------------|-------|------|
| `creature_template`      | 227,633          | 227,633 | yes |
| `gameobject_template`    | 83,006           | 83,006  | yes |
| `spell_loot_template`    | 440              | 440     | yes |
| `item_loot_template`     | 4,960            | 4,960   | yes |
| `creature_loot_template` | 311,417          | 311,417 | yes |
| `gameobject_loot_template`| 18,793          | 18,793  | yes |
| `reference_loot_template`| 14,669           | 14,669  | yes |
| `disenchant_loot_template`| 180             | 180     | yes |
| `milling_loot_template`  | 51               | 51      | yes |
| `prospecting_loot_template`| 48            | 48      | yes |

No reference was deleted or zeroed: the B-arm summaries sum to 10,576 references, equal to the
10,576 raw A-arm findings, and the DB row counts are unchanged.

## Exact commands

```
./stack.sh new lootagg317                       # from bots @ f8febabfbf8e
./dev-loop.sh --stack lootagg317                # A-arm build+boot (base)
wc -lc logs/worldserver/DBErrors.log
grep -c "does not exist but it is used by" logs/worldserver/DBErrors.log
grep -o "used by [A-Za-z]*" logs/worldserver/DBErrors.log | sort | uniq -c
awk '{gsub(/[0-9]+/,"N"); c[$0]=1} END{print length(c)}' logs/worldserver/DBErrors.log
awk '{c[$1]=1} END{print length(c)}' logs/worldserver/DBErrors.log
# edit LootMgr.cpp/.h, edit slice configs/worldserver.conf (Appender.DBErrors / Logger.sql.sql)
./dev-loop.sh --stack lootagg317                # B-arm build+boot
# recount the same five numbers; then:
grep -m3 "does not exist but it is used by" logs/worldserver/Server.log
```
