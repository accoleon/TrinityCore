# Item 317 — residual DBErrors tail aggregation (slice `aggmisc`, core-only logging change)

Slice: `aggmisc` (stack created from `bots`; `./stack.sh new aggmisc`, bots=2) · worktree branch
`slice/aggmisc` · base revision `bots` @ `f8febabfbf8e5d1236509c62a6a88e873960b502`.
B binary banner: `TrinityCore rev. f8febabfbf8e+ 2026-10-02 18:30:09 -0700 (slice/aggmisc branch)`.

Owned files only: `src/server/game/{Pools/PoolMgr.cpp, Spells/SpellMgr.cpp,
AI/SmartScripts/SmartScriptMgr.cpp, Conditions/ConditionMgr.cpp, Skills/SkillDiscovery.cpp,
Skills/SkillExtraItems.cpp, World/WorldStates/WorldStateMgr.cpp}`. No edit to
`Globals/*`, `DataStores/ConversationDataStore.cpp` or `Loot/LootMgr.cpp`.

User decision of 2026-10-02, verbatim: *"Aggregate the whole tail"* and *"Aggregate the message in
core"*. Same shape as the sibling loot slice (`slice/lootagg317`, `a77ef43bf4`): the per-row finding
stays at `TC_LOG_DEBUG("sql.sql", ...)` unchanged, the load phase flushes one `TC_LOG_ERROR("sql.sql",
...)` summary per family with occurrences, distinct affected ids and up to 5 samples. Nothing is
deleted, no content authored, no gameplay behaviour touched.

## Census commands (identical on both arms)

```
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' \
    stacks/active/aggmisc/logs/worldserver/DBErrors.log | sort -t'|' -k2 -rn
```

## Logging config relied on

`configs/worldserver.conf` (slice-local, NOT committed; root `configs/` is the human's live surface):

- `Appender.DBErrors=2,2,0,/logs/DBErrors.log,w,10485760` (line 4129)
- `Logger.sql.sql=5,DBErrors` (line 4158)

`Logger.sql.sql=5` = Error; `Log::ShouldLog` (`src/common/Logging/Log.cpp:330-346`,
`logLevel <= level`) drops the DEBUG per-row detail before any appender — that is why the summaries
must be ERROR to keep the numbers visible in `DBErrors.log`. **The DBErrors numbers below are
identical under the stock config** (all summaries are ERROR, they pass level 5; only the DEBUG detail
is filtered).

For the acceptance "detail still discoverable" step the two lines were changed at runtime only (as
the loot slice did), so DEBUG also reaches `Server.log`:

- `Appender.DBErrors=2,2,0` -> `2,5,0` (DBErrors keeps error-only)
- `Logger.sql.sql=5,DBErrors` -> `2,DBErrors Server` (DEBUG detail to Server.log; summaries to both)

## A/B totals (fresh boots, same reflinked DB, same bot pool of 2)

| metric (DBErrors.log) | A arm (base `f8febabfbf8e`) | B arm (this change) | delta |
|---|---|---|---|
| total lines | 24,664 | 21,348 | **-3,316** |
| distinct normalised classes | 677 | 663 | **-14** |
| classes that appeared | — | 13 (the 13 summaries) | +13 |
| classes whose count rose | — | **none** | 0 |

Class arithmetic: 27 old classes removed, 13 summary classes added (one of them, the ConditionValue
summary, is 3 lines: one per `(sourceType, conditionType, index)` key) => 677 - 27 + 13 = 663, and
3,331 removed lines - 15 summary lines = -3,316. Every removed class was re-checked with
`comm -23` (gone) and `comm -13` (appeared) and `join ... | awk '$3>$5'` (rises: empty output).

## Family table (normalised message class; emitter `file:line` in the committed tree)

| # | family (normalised class) | emitter | A lines | B | distinct affected |
|---|---|---|---|---|---|
| 1 | `Pool Id N is empty (has no creatures and no gameobects …` | `Pools/PoolMgr.cpp:707` | 1412 | 1 summary | 1412 pool ids |
| 2 | `` `pool_creature` pool id (N) is not in `pool_template`, skipped. `` | `Pools/PoolMgr.cpp:480` | 21 | 1 summary | 1 pool id (369) |
| 3 | `Spell Id N has DBC ProcFlags …, but it's of non-proc aura type …` (17 hex-normalised classes) | `Spells/SpellMgr.cpp:1867` | 1418 | 1 summary | 1363 spell ids |
| 4 | `SmartAIMgr: Entry N … uses non-existent Spell entry N, skipped.` (3 emitters) | `AI/SmartScripts/SmartScriptMgr.cpp:746,1299,1378` | 175 | 1 summary | 39 spell ids |
| 5 | `SmartAIMgr::LoadSmartAIFromDB: Creature entry (N) is not using SmartAI, skipped loading.` | `AI/SmartScripts/SmartScriptMgr.cpp:162` | 28 | 1 summary | 14 creature entries |
| 6 | ``The `spell_proc` table entry for spellId N has `SpellTypeMask` value defined …`` | `Spells/SpellMgr.cpp:1649` | 20 | 1 summary | 20 spell ids |
| 7 | ``The `spell_proc` table entry for spellId N has a `SpellPhaseMask` value defined …`` | `Spells/SpellMgr.cpp:1658` | 62 | 1 summary | 62 spell ids |
| 8 | ``The `spell_proc` table entry for spellId N has `HitMask` value defined …`` | `Spells/SpellMgr.cpp:1667` | 24 | 1 summary | 24 spell ids |
| 9 | `Spell Id N has SPELL_ATTR3_CAN_PROC_FROM_PROCS attribute … infinite proc loops …` | `Spells/SpellMgr.cpp:1953` | 48 | 1 summary | 48 spell ids |
| 10 | `[Condition …] has useless data in ConditionValueN (N)!` (3 classes: ConversationLine 44, Phase 1, Player Condition 2) | `Conditions/ConditionMgr.cpp:2845` (helper) | 47 | 3 lines (1 class) | 1 value each |
| 11 | `Spell (ID: N) has got N% chance random discovery ability, but does not have data …` | `Skills/SkillDiscovery.cpp:192` | 31 | 1 summary | 31 spell ids |
| 12 | `Skill perfection data for spell N has a non-existing spell id in the `skill_perfect_item_template`!` | `Skills/SkillExtraItems.cpp:115` | 25 | 1 summary | 25 spell ids |
| 13 | ``Table `world_state` contains a world state N with invalid MapID (N), map ignored`` | `World/WorldStates/WorldStateMgr.cpp:121` | 20 | 1 summary | 10 world state ids |

## B-arm summary lines (verbatim, DBErrors.log)

```
The `spell_proc` table entry has `SpellTypeMask` value defined, but it will not be used for the defined `ProcFlags` value: 20 occurrence(s) over 20 distinct id(s), skipped (sample ids: 59057, 93621, 135288, 157299, 187878)
The `spell_proc` table entry has a `SpellPhaseMask` value defined, but it will not be used for the defined `ProcFlags` value: 62 occurrence(s) over 62 distinct id(s), skipped (sample ids: 59057, 72059, 93621, 115946, 135288)
The `spell_proc` table entry has `HitMask` value defined, but it will not be used for defined `ProcFlags` and `SpellPhaseMask` values: 24 occurrence(s) over 24 distinct id(s), skipped (sample ids: 36032, 48484, 85804, 145251, 199806)
Spell has DBC ProcFlags, but it's of non-proc aura type, it probably needs an entry in `spell_proc` table to be handled correctly: 1418 occurrence(s) over 1363 distinct id(s), skipped (sample ids: 2479, 5302, 5707, 5784, 6727)
Spell has SPELL_ATTR3_CAN_PROC_FROM_PROCS attribute and no restriction on what spells can cause it to proc and no cooldown; proc data was not generated and `spell_proc` data is required: 48 occurrence(s) over 48 distinct id(s), skipped (sample ids: 14190, 49530, 55221, 371780, 372381)
`pool_creature` references 21 occurrence(s) over 1 distinct pool id(s) not in `pool_template`, skipped (sample ids: 369)
1412 empty pool(s) are empty (has no creatures and no gameobects and either no child pools or child pools are all empty), they will not be spawned (sample ids: 2000, 2001, 2002, 2003, 2004)
Table `world_state` contains a world state with invalid MapID: 20 occurrence(s) over 10 distinct id(s), ignored (sample ids: 3600, 3601, 3610, 8524, 8529)
Spell has 100% chance random discovery ability, but does not have data in the `skill_discovery_template` table: 31 occurrence(s) over 31 distinct id(s) (sample ids: 115063, 123516, 123548, 123549, 129673)
Skill perfection data references a non-existing spell id in the `skill_perfect_item_template`: 25 occurrence(s) over 25 distinct id(s), skipped (sample ids: 53834, 53835, 53853, 53855, 53862)
Conditions have useless data in ConditionValue: 1 occurrence(s) over 1 distinct value(s) for SourceType 26 ConditionType 47 index 3 (sample values: 1)
Conditions have useless data in ConditionValue: 44 occurrence(s) over 1 distinct value(s) for SourceType 29 ConditionType 48 index 2 (sample values: 1)
Conditions have useless data in ConditionValue: 2 occurrence(s) over 1 distinct value(s) for SourceType 34 ConditionType 48 index 2 (sample values: 8)
SmartAIMgr: entries using a non-existent Spell entry: 175 occurrence(s) over 39 distinct id(s), skipped (sample ids: 2, 1243, 2052, 9081, 11990)
SmartAIMgr::LoadSmartAIFromDB: creature entries that are not using SmartAI: 28 occurrence(s) over 14 distinct id(s), skipped (sample ids: 1769, 4514, 8816, 18274, 24400)
```

Overlap check: 20+62+24+1418+48+21+1412+20+31+25+1+44+2+175+28 = 3331 = exactly the removed lines.

## Detail still discoverable (step 5, runtime-only conf flip above)

`grep -m3 "Pool Id .* is empty" logs/worldserver/Server.log`:

```
Pool Id 3522 is empty (has no creatures and no gameobects and either no child pools or child pools are all empty. The pool will not be spawned
Pool Id 3521 is empty (has no creatures and no gameobects and either no child pools or child pools are all empty. The pool will not be spawned
Pool Id 3520 is empty (has no creatures and no gameobects and either no child pools or child pools are all empty. The pool will not be spawned
```

`grep -m3 "of non-proc aura type" logs/worldserver/Server.log`:

```
Spell Id 277706 has DBC ProcFlags 0x0 0x4, but it's of non-proc aura type, it probably needs an entry in `spell_proc` table to be handled correctly.
Spell Id 278543 has DBC ProcFlags 0x255514 0x0, but it's of non-proc aura type, it probably needs an entry in `spell_proc` table to be handled correctly.
Spell Id 216509 has DBC ProcFlags 0x244400 0x0, but it's of non-proc aura type, it probably needs an entry in `spell_proc` table to be handled correctly.
```

`grep -m3 "uses non-existent Spell entry" logs/worldserver/Server.log`:

```
SmartAIMgr: Entry 1046 SourceType 0 Event 0 Action 11 uses non-existent Spell entry 15242, skipped.
SmartAIMgr: Entry 1046 SourceType 0 Event 2 Action 11 uses non-existent Spell entry 14145, skipped.
SmartAIMgr: Entry 1046 SourceType 0 Event 3 Action 11 uses non-existent Spell entry 15230, skipped.
```

`grep -m3 "useless data in ConditionValue" logs/worldserver/Server.log`:

```
[Condition SourceType: (Phase), SourceGroup: 5049, SourceEntry: 0, ConditionType: 47 (Quest state mask)] has useless data in ConditionValue3 (1)!
[Condition SourceType: (ConversationLine), SourceEntry: 33931, ConditionType: 48 (Quest objective progress)] has useless data in ConditionValue2 (1)!
[Condition SourceType: (ConversationLine), SourceEntry: 33932, ConditionType: 48 (Quest objective progress)] has useless data in ConditionValue2 (1)!
```

## Families left with a reason

| family | A lines | reason left |
|---|---|---|
| ``Table `quest_offer_reward` has non-existing EmoteN (N) set for quest N. Skipped.`` | 61 | emitter is mine (`Quests/QuestDef.cpp:229`, `QuestDef::LoadFromDB`, called per quest), but its natural flush site — the end of the quest-template load loop `ObjectMgr::LoadQuestTemplates` — is `Globals/ObjectMgr.cpp`, owned by slice `aggobj`. Per the hard file split it is left for that slice; the emitter is untouched. |
| `Spell (ID: N) does not have any MECHANIC_DISCOVERY (28) value …` | 1 | < 20 lines; a 1-line class cannot be reduced by aggregation. |
| ``The `spell_proc` table entry for spellId N doesn't have any `SpellPhaseMask` value defined …`` | 8 | < 20. |
| `Spell Id N has DBC ProcFlags …` remainder classes each < 20 | — | subsumed by family 3 (all hex variants share emitter `SpellMgr.cpp:1867`). |
| `SmartAIMgr::LoadSmartAIFromDB: Creature entry (N) guid (N) is not using SmartAI …` | < 20 | guid variant (< 20), left at ERROR. |
| ``Table `world_state` … AreaID (N) not on any of required maps`` | 3 | < 20. |
| `Skill perfection data … non-existing required specialization / low proc chance / non-existing perfect item` | < 20 each | < 20. |

## Emitters outside this slice's ownership (handled by the sibling slices; NOT touched)

- Loot-template family (`Entry N does not exist but it is used by …`, all `*_loot_template`,
  `equal-chanced grouped entry …`) — `Loot/LootMgr.cpp` -> slice `lootagg317` (already landed,
  `a77ef43bf4`).
- `creature_questender`/`creature_queststarter` npcflag, quest objective non-existent
  creature/gameobject/areatrigger/item, `QuestSortID`/`ItemDrop`/`RewardFactionValueIdOverride`,
  `creature_template_gossip`, `gossip_menu`, `npc_vendor`, GameObject lock/PageText/SpellFocus,
  `gameobject_queststarter`/`gameobject_questender`, `gameobject_addon`, Creature display/pet stats,
  `NPCText`, `trainer_spell`, `spawn group`/`spawn_tracking_state`, `ui_map_quest_line`,
  `AreaTrigger.dbc`, quest data classes — all emit from `Globals/ObjectMgr.cpp` -> slice `aggobj`.
- `conversation_actors` invalid guid, `conversation_line_template` missing template —
  `DataStores/ConversationDataStore.cpp` -> slice `aggobj`.

---

## Revert of family #3 — `Spell Id N has DBC ProcFlags … of non-proc aura type` (2026-10-02)

User decision D4 (verbatim): *"Leave it - client data, changes with the client"* — the
"log once with a count" option was rejected, so this family stays per-row at ERROR. The
`TC_LOG_DEBUG` + `DberrorsFamilyAggregate nonProcAuraSpells` accumulator and its `Flush` were
removed from `Spells/SpellMgr.cpp`; the per-row line at `SpellMgr.cpp:1866` is back to
`TC_LOG_ERROR` with its text unchanged. The other 12 families are untouched.

### Per-row detail gets a dedicated rotating appender (repo `configs/worldserver.conf`, not committed here)

| conf line | value |
|---|---|
| `Appender.SqlDetail` | `2,2,0,/logs/SqlDetail.log,w,10485760` |
| `Appender.DBErrors` | `2,5,0,/logs/DBErrors.log,w,10485760` (error-only) |
| `Logger.sql.sql` | `2,DBErrors SqlDetail` |

The slice's own `configs/worldserver.conf` (never committed) carries these; stock config also
yields the same DBErrors counts (DBErrors is error-only either way).

### A/B before-revert vs after-revert (same tree = `bots` @ `3189db5724`, only the ProcFlags family differs)

Binary A `3189db5724` (ProcFlags aggregated) vs binary B `3189db5724+` (ProcFlags reverted).
DBErrors.log:

| metric | A (before revert) | B (after revert) | delta |
|---|---|---|---|
| total lines | 10,780 | 12,197 | **+1,417** |
| distinct normalised classes | 663 | 675 | **+12** |
| ProcFlags family lines / classes | 1 / 1 (summary) | 1,418 / 13 | +1,418 / +12 |
| summary lines (aggregated families) | 15 | 14 | -1 |
| classes risen | — | **none** | 0 |
| classes appeared | — | exactly the 13 ProcFlags per-row classes | +13 |
| classes gone | — | exactly the 1 ProcFlags summary class | -1 |

`+1,417 = 1,418 per-row lines - 1 removed summary line`; `+12 = 13 per-row classes - 1 summary
class`. Nothing else moved (`join | awk '$3>$5'` empty; `comm` shows only the ProcFlags shapes).

### Plumbing proof (dedicated `SqlDetail.log`)

- `SqlDetail.log` exists, **41,109 lines**; `DBErrors.log` **12,197 lines**.
- per-row detail in `SqlDetail.log`, verbatim:

```
Spell Id 277706 has DBC ProcFlags 0x0 0x4, but it's of non-proc aura type, it probably needs an entry in `spell_proc` table to be handled correctly.
Spell Id 278543 has DBC ProcFlags 0x255514 0x0, but it's of non-proc aura type, it probably needs an entry in `spell_proc` table to be handled correctly.
Pool Id 3522 is empty (has no creatures and no gameobects and either no child pools or child pools are all empty. The pool will not be spawned
Pool Id 3521 is empty (has no creatures and no gameobects and either no child pools or child pools are all empty. The pool will not be spawned
SmartAIMgr: Entry 1046 SourceType 0 Event 0 Action 11 uses non-existent Spell entry 15242, skipped.
SmartAIMgr: Entry 1046 SourceType 0 Event 2 Action 11 uses non-existent Spell entry 14145, skipped.
```

- `DBErrors.log` per-row lines for the 12 still-aggregated families: **0** (only their summaries).
- ProcFlags per-row lines in `DBErrors.log`: **1,418** (reverted to ERROR, as required).
