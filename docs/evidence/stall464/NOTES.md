# Item 464 - eight sync WorldDatabase bot caches -> in-memory indexes

## What changed (src/server/game)
- Bots/BotDungeonMgr.cpp `GetMapSpawnPoints`: whole map->spawns index from `sObjectMgr->GetAllCreatureData()`, sorted by spawnId.
- Bots/BotQuestMgr.cpp: `GetCreatureSpawnIndex`/`GetCreatureSpawnPoints`, `CreatureEntryIsSpawned` (same index), `HasGameObjectLootSource`, `HasGameObjectQuestItem`, `GetCreatureQuestItemCarriers`, `GetItemSourceGameObjects`, `GetItemSourceCreatures` (+ `GetCreatureLootIdIndex`, `ResolveBotLootIds`, `Get{Creature,GameObject,Reference}LootIndex`). Each index is a function-static initialiser (build once, thread-safe), fetched BEFORE the per-cache mutex is taken; the build is logged once as "Bot ... index built: ... in N us" (logger bots.perf -> Bots.log).
- Core additions (bot-framework marked): Loot/LootMgr.h `LootStore::ForEachTemplate`, `LootTemplate::ForEachStoreItem` (+ LootMgr.cpp; walks Entries and both lists of every Group); Globals/ObjectMgr.h `GetCreatureQuestItemMap()`.
- Untouched: GetPhasedSpawnInfo, GetKillCreditCreatures, GetQuestAreaTriggers, GetQuestsHandingOutItem, LoadEventSummoned.

## Method
Temporary console probe (`bots stall464 <idfile> <out>`, commits 2-3, removed in the last commit) called each function once per key of ids.txt (703 keys) on the CLI thread, timing each first call and dumping the result. Before = unmodified SQL code; after = new code; same id file, same DB. Probe timings are wall time around the call (cache miss = in-lock time, uncontended).
ids.txt: spawnmap 54 (7 named + 42 random real maps + 5 nonexistent), spawn 66, spawned 70 (each incl. entries without spawns), golootsrc 55, goquest 55, carriers 59 (incl. 99999999), gosrc/crsrc 86 items x withoutQuest 0/1 each (items from direct loot rows, reference rows, QuestRequired=1 rows, creature_questitem, 99999999). Picked by `ORDER BY MD5(..)` SQL, see ids.txt.
Non-empty results before (= after): spawnmap 49/54, spawn 55/66, spawned 55/70, golootsrc 40/55, goquest 43/55, carriers 50/59, gosrc 78/172, crsrc 134/172.

## Parity: 0 mismatches
`diff before after` over all 703 result lines (ordered, byte-for-byte; vectors compared in their returned order): 0 lines differ for every function. md5 of before.maps == after.maps (ef1fddc9...) and of before.quest == after.quest (85ffa7da...), see the archive RAW-WINDOWS.md.
No loader-explained differences showed up in this id list. The ones that can exist (not hit here): a SQL row the loader rejects is absent from memory - LootStoreItem::IsValid (LootMgr.cpp ~:315: MinCount 0, nonexistent item/currency, zero chance outside a group, chance < 0.0001, MaxCount < MinCount, reference with zero chance), ObjectMgr::LoadCreatureQuestItems / LoadGameObjectQuestItems (nonexistent creature template / gameobject template / item in ItemStore -> skipped), and creature rows the creature loader skips (CreatureData absent). Also runtime-created spawns (.npc add) would now appear in the spawn indexes; the index is built at first use, not live.
Quirk reproduced on purpose: the old creature SQL clause 3 joins r1.Item = r2.Entry with r1.ItemType = 0 (relates an item id to a reference id), which is probably a bug for "second reference level". `ResolveBotLootIds(..., twoLevels=true)` implements it literally so results are unchanged; fixing it is a separate behaviour change. Ordering: old SQL gave ascending order in these keys; the new code sorts ascending, and the diff confirms the same order.

## Timing (first fill per key, us; probe wall time on the CLI thread)
| function (probe key) | keys | BEFORE mean us | BEFORE max us | BEFORE total ms | AFTER 1st call us (incl. index build) | AFTER mean of rest us | AFTER max of rest us |
|---|---|---|---|---|---|---|---|
| spawnmap | 54 | 2021 | 45519 | 109.2 | 52747 | 137.2 | 5528 |
| spawn | 66 | 44 | 171 | 2.9 | 53567 | 0.6 | 9 |
| spawned | 70 | 23 | 36 | 1.7 | 0 | 0.0 | 0 |
| golootsrc | 55 | 2087 | 2963 | 114.8 | 827 | 0.0 | 0 |
| goquest | 55 | 145 | 238 | 8.0 | 160 | 0.0 | 0 |
| carriers | 59 | 13998 | 15856 | 825.9 | 6486 | 0.4 | 2 |
| gosrc | 172 | 7682 | 15124 | 1321.5 | 10119 | 0.0 | 1 |
| crsrc | 172 | 408963 | 553845 | 70341.7 | 53760 | 1.7 | 29 |

Reading it: BEFORE every key costs one DB round trip under the mutex; the real stall is the creature item-source query (crsrc, mean 409 ms, max 554 ms per key, 70.3 s over 172 keys), then gosrc 7.7 ms, carriers 14 ms, golootsrc 2 ms. AFTER the per-key cost is ~0 (rest columns; spawnmap rest is the probe formatting up to 100k spawns into a string, not the lookup). The "AFTER 1st call" column is the one-time whole-index build included in the first call of each family (spawn indexes share one build, so "spawned" shows 0 because the spawn probe ran first). Build durations from Bots.log: map spawn index 47323 us (538697 spawns), creature spawn index 53544 us, GO loot index 820 us, GO quest item 157 us, creature quest item 6477 us, reference loot 686 us, creature loot 38896 us, creature loot-id 14795 us.

## Notes / issues
- Observe's console client times out after 8 s; a probe run longer than that stalled partway in the BEFORE run (deterministically near key 618) and had to be finished in chunks (one.txt + rest.txt, first rest line dropped as a cache hit). Not a data problem: that key runs fine alone. Cause not found (no gdb in the container); the after run completed in one go.
- Raw dumps: stacks/evidence-archive-2026-10-12/docs/evidence/stall464/ (RAW-WINDOWS.md has md5s).
- No SQL migration, no Bot.* key.

## rg check (shipped code)
`rg -n WorldDatabase src/server/game/Bots/BotDungeonMgr.cpp src/server/game/Bots/BotQuestMgr.cpp`
```
src/server/game/Bots/BotQuestMgr.cpp:524:    /// `WorldDatabase.Query` per entry under a mutex). The whole index is built on
src/server/game/Bots/BotQuestMgr.cpp:2196:    // Every cache below used to run a synchronous `WorldDatabase.Query` per key, from
src/server/game/Bots/BotQuestMgr.cpp:2953:        if (QueryResult result = WorldDatabase.Query(
src/server/game/Bots/BotQuestMgr.cpp:2963:            if (QueryResult result = WorldDatabase.Query(
src/server/game/Bots/BotQuestMgr.cpp:3065:        if (QueryResult result = WorldDatabase.Query(sql.c_str()))
src/server/game/Bots/BotQuestMgr.cpp:3164:        if (QueryResult result = WorldDatabase.Query(sql.c_str()))
src/server/game/Bots/BotQuestMgr.cpp:5219:        if (QueryResult result = WorldDatabase.Query(sql.c_str()))
src/server/game/Bots/BotDungeonMgr.cpp:556:    /// `WorldDatabase.Query` per map, run on a map thread under a mutex). The index
src/server/game/Bots/BotDungeonMgr.cpp:1519:    QueryResult result = WorldDatabase.Query("SELECT map, entry, source_script FROM instance_event_summoned");
```
Hits are: two comments (524, 2196, 556), then the 4 excluded helpers (2953/2963 GetPhasedSpawnInfo, 3065 GetKillCreditCreatures, 3164 GetQuestAreaTriggers, 5219 GetQuestsHandingOutItem) and BotDungeonMgr 1519 LoadEventSummoned.
