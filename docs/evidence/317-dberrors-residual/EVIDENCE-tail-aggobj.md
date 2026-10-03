# Item 317 — residual DBErrors: aggregate the tail in `Globals/*` + `ConversationDataStore.cpp`

Slice `aggobj`, branch `slice/aggobj`, base `bots` @ `f8febabfbf8e5d1236509c62a6a88e873960b502`.
Diff: C++ only (no SQL, no DB writes, no committed conf).

Pattern (same as `slice/lootagg317`): every per-row `TC_LOG_ERROR("sql.sql", …)` of a family is
replaced by `TC_LOG_ERROR_AGG("<family>", …)`, which (a) keeps the exact per-row text at
`TC_LOG_DEBUG("sql.sql", …)` and (b) folds the finding into one accumulator. At the end of the load
phase `SqlErrorAggregator::FlushAll()` emits exactly one `TC_LOG_ERROR("sql.sql", …)` per family:
`[aggregated] <family>: N occurrence(s), D distinct, samples: <up to 5>`.

New files:
- `src/server/game/Globals/SqlErrorAggregator.h` — header-only aggregator (`Add`/`Flush`/`FlushAll`,
  one function-local static map shared across TUs) + the `TC_LOG_ERROR_AGG` macro.
Flush points (only in owned files): end of `ObjectMgr::LoadPhaseNames()` (the last `sObjectMgr->Load*`
in `World.cpp`) and end of `ConversationDataStore::LoadConversationTemplates()`.

## Census (same command both arms)

```
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' \
    stacks/active/aggobj/logs/worldserver/DBErrors.log | sort -t'|' -k2 -rn
```

## Family table (A arm: 24,664 lines / 677 classes)

| family | A lines | emitter (file:line) |
|---|---|---|
| `quest_objective` | 2638 | `Globals/ObjectMgr.cpp:4990–5060` (switch, 13 sites) |
| `quest_relation_creature` | 2030 | `Globals/ObjectMgr.cpp:8608,8622` |
| `quest_template` | 990 | `Globals/ObjectMgr.cpp:4721–5229` (15 sites) |
| `creature_template_gossip` | 836 | `Globals/ObjectMgr.cpp:509,516` |
| `gameobject_data` | 655 | `Globals/ObjectMgr.cpp:7513,7533,7682,7700,7772` |
| `conversation_actors` | 194 | `Globals/ConversationDataStore.cpp:90,108,114,144,150` |
| `quest_relation_gameobject` | 181 | `Globals/ObjectMgr.cpp:8579,8581,8593,8595` |
| `pet_level_stats` | 165 | `Globals/ObjectMgr.cpp:3790` |
| `creature_addon_aura` | 157 | `Globals/ObjectMgr.cpp:823,838,1263,1278` |
| `vendor` | 150 | `Globals/ObjectMgr.cpp:9819–9889` (8 sites) |
| `spawn_group_members` | 104 | `Globals/ObjectMgr.cpp:2838,2843` |
| `creature_display` | 96 | `Globals/ObjectMgr.cpp:653,1077` |
| `npctext` | 85 | `Globals/ObjectMgr.cpp:6303,6314,6322` |
| `ui_map_quest_line` | 73 | `Globals/ObjectMgr.cpp:11511,11517` |
| `gossip_menu` | 71 | `Globals/ObjectMgr.cpp:9566` |
| `quest_offer_reward` | 61 | `Quests/QuestDef.cpp:230` |
| `conversation_line` | 40 | `Globals/ConversationDataStore.cpp:52,266` |
| `trainer_spell` | 35 | `Globals/ObjectMgr.cpp:9300,9306` |
| `gameobject_addon` | 26 | `Globals/ObjectMgr.cpp:1375` |
| `spawn_missing_template` | 23 | `Globals/ObjectMgr.cpp:2182,2541` |
| `spawn_tracking_state` | 21 | `Globals/ObjectMgr.cpp:11870` |
| `area_trigger` | 20 | `Globals/ObjectMgr.cpp:7146` |

Families split across several emitters are merged by one accumulator + one flush
(`quest_objective` = creature/gameobject/areatrigger/item/…; `quest_relation_creature` =
starter+ender; `quest_relation_gameobject` = starter+ender; `gameobject_data` = lock/SpellFocus/
PageText/Destructible/Spell; `creature_display` = list + no-model; `creature_addon_aura` =
template_addon + creature_addon; `vendor` = all `(game_event_)npc_vendor` rows).

## A -> B (stock conf)

| | A arm | B arm | delta |
|---|---|---|---|
| DBErrors.log lines | 24,664 | 16,035 | **-8,629** |
| DBErrors.log classes | 677 | 642 | -35 |
| summary lines | 0 | 22 | +22 |

Exact per-class check (dictionary over the normalised class text): **removed = 57, appeared = 22
(all 22 are `[aggregated] …`), rose = 0.** No class rose and none appeared besides the intended
summaries.

Per-family summaries on the B arm (occurrence counts preserved from the A classes):

```
[aggregated] area_trigger: 20 occurrence(s), 20 distinct, …
[aggregated] conversation_actors: 194 occurrence(s), 194 distinct, …
[aggregated] conversation_line: 40 occurrence(s), 40 distinct, …
[aggregated] creature_addon_aura: 157 occurrence(s), 157 distinct, …
[aggregated] creature_display: 96 occurrence(s), 96 distinct, …
[aggregated] creature_template_gossip: 836 occurrence(s), 796 distinct, …
[aggregated] gameobject_addon: 26 occurrence(s), 26 distinct, …
[aggregated] gameobject_data: 655 occurrence(s), 655 distinct, …
[aggregated] gossip_menu: 71 occurrence(s), 71 distinct, …
[aggregated] npctext: 85 occurrence(s), 85 distinct, …
[aggregated] pet_level_stats: 165 occurrence(s), 165 distinct, …
[aggregated] quest_objective: 2638 occurrence(s), 2638 distinct, …
[aggregated] quest_offer_reward: 61 occurrence(s), 61 distinct, …
[aggregated] quest_relation_creature: 2030 occurrence(s), 2030 distinct, …
[aggregated] quest_relation_gameobject: 181 occurrence(s), 181 distinct, …
[aggregated] quest_template: 990 occurrence(s), 990 distinct, …
[aggregated] spawn_group_members: 104 occurrence(s), 104 distinct, …
[aggregated] spawn_missing_template: 23 occurrence(s), 23 distinct, …
[aggregated] spawn_tracking_state: 21 occurrence(s), 7 distinct, …
[aggregated] trainer_spell: 35 occurrence(s), 35 distinct, …
[aggregated] ui_map_quest_line: 73 occurrence(s), 20 distinct, …
[aggregated] vendor: 150 occurrence(s), 150 distinct, …
```

(`distinct` < occurrences where several rows share one id, e.g. `creature_template_gossip` 836 rows
over 796 distinct menu ids, `spawn_tracking_state` 21 rows over 7 spawn ids.)

## Detail survives (step 5)

`Logger.sql.sql=5,DBErrors` (`configs/worldserver.conf:4158`) is **ERROR-only** — the per-row
`TC_LOG_DEBUG` detail is discarded under the stock conf (`Logger::write` drops below the logger
level), the same finding `slice/lootagg317` reported. The ERROR summaries are unaffected (level 5
passes). Proven with a **runtime-only, uncommitted** change to the slice's own conf:

```
configs/worldserver.conf:4129  Appender.DBErrors=2,2,0,…  ->  2,5,0,…
configs/worldserver.conf:4158  Logger.sql.sql=5,DBErrors   ->  2,DBErrors Server
```

After that restart `DBErrors.log` is byte-for-byte the same 16,035 lines (summaries are ERROR), and
`Server.log` carries every per-row finding, e.g.:

```
grep -m3 "objective .* has non existing" stacks/active/aggobj/logs/worldserver/Server.log
Quest 97321 objective 475906 has non existing areatrigger id 43587
Quest 97321 objective 475816 has non existing gameobject entry 661396, quest can't be done.
Quest 96466 objective 473359 has non existing areatrigger id 42857

grep -m3 "npcflag does not include UNIT_NPC_FLAG_QUESTGIVER" stacks/active/aggobj/logs/worldserver/Server.log
Table `creature_queststarter` has creature entry (397) for quest 26694, but npcflag does not include UNIT_NPC_FLAG_QUESTGIVER
Table `creature_queststarter` has creature entry (620) for quest 3861, but npcflag does not include UNIT_NPC_FLAG_QUESTGIVER
Table `creature_queststarter` has creature entry (682) for quest 186, but npcflag does not include UNIT_NPC_FLAG_QUESTGIVER
```

## Classes left (>= 20) — none in owned files

Every B-arm class still >= 20 lines is emitted outside this slice's ownership, so it belongs to
another slice: LootMgr (`lootagg317`), and `SpellMgr` / `ConditionMgr` / `SkillDiscovery` /
`SkillExtraItems` / `PoolMgr` / `SmartScriptMgr` / `WorldStateMgr` (`aggmisc`). The census points
into `Globals/*` and `QuestDef.cpp` are all aggregated above; `Globals/*` has no remaining >= 20
class. Sub-20 leftovers left as-is (a 1–19-line class is not reduced by aggregation):
`quest_details` Emote (13), `quest_request_items` Emost (2), `creature_summon_groups` summons,
`vehicle_template*`, `creature_template_difficulty` GoldMin (~9), `creature_template_model`
fallbacks (already handled by chunk 3), etc.
