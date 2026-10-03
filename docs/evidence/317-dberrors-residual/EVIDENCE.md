# Item 317 — DBErrors boot flood residual: creature flag masks

Slice `item317flags`, branch `slice/item317flags`, base `bots` @
`7b1dbfd41f34f00b7643f4890758ef51f4c84012` (7b1dbfd41f).

Migration: `sql/updates/world/master/2026_10_02_02_world_creature_disallowed_flags.sql`
(allocated by `wow_sql_migration next --db world --stream tree --slug creature_disallowed_flags`;
`wow_sql_migration check --tree stacks/active/item317flags/tree` verdict: **ok**).

## Mask derivation (`file:line`)

Emitters — both compute `x &= MASK` on the in-memory value (template: `const_cast`; spawn:
`*data.x &= MASK`), so recording the masked value in the DB is a runtime no-op by construction:

- `src/server/game/Globals/ObjectMgr.cpp:1119-1141` — `ObjectMgr::CheckCreatureTemplate`:
  - `:1119` `cInfo->flags_extra &= CREATURE_FLAG_EXTRA_DB_ALLOWED;`
  - `:1125` `cInfo->unit_flags  &= UNIT_FLAG_ALLOWED;`
  - `:1131` `cInfo->unit_flags2 &= UNIT_FLAG2_ALLOWED;`
  - `:1137` `cInfo->unit_flags3 &= UNIT_FLAG3_ALLOWED;`
- `src/server/game/Globals/ObjectMgr.cpp:2334-2360` — `creature` spawn load:
  - `:2342` `*data.unit_flags  &= UNIT_FLAG_ALLOWED;`
  - `:2350` `*data.unit_flags2 &= UNIT_FLAG2_ALLOWED;`
  - `:2358` `*data.unit_flags3 &= UNIT_FLAG3_ALLOWED;`
  (the creature load only touches the three `unit_flags*` columns; there is no per-spawn
  `flags_extra`.)

Masks, from `src/server/game/Entities/Unit/UnitDefines.h` and
`src/server/game/Entities/Creature/CreatureData.h`:

| constant | value |
|---|---|
| `UNIT_FLAG_ALLOWED` | `0x02002340` |
| `UNIT_FLAG2_ALLOWED` | `0x04034823` |
| `UNIT_FLAG3_ALLOWED` | `0x014DE0B6` |
| `CREATURE_FLAG_EXTRA_DB_ALLOWED` | `0x603FFFFF` |

Columns are `int unsigned` (`creature_template` NOT NULL DEFAULT 0; `creature` nullable), so the
`creature` statements are NULL-safe; the `WHERE (...) <> col` guard makes a re-run a no-op.

## Baseline (migration file ABSENT) — `DBErrors.log` whole-file census

Command (same for both arms):

```
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' stacks/active/item317flags/logs/worldserver/DBErrors.log* | sort > /tmp/317-census-before.txt
```

- total lines `93000`, bytes `9567178`, classes `701` (live post-314 reference: 92,997 / 9,566,781 / 701)
- item-317 classes present (5 census lines, 24,445 lines):

```
2271713|19063|Table `creature_template` lists creature (Entry: N) with disallowed `unit_flagsN` N, removing incorrect flag.
24748|205|Table `creature` has creature (GUID: N Entry: N) with disallowed `unit_flagsN` N, removing incorrect flag.
498118|4157|Table `creature_template` lists creature (Entry: N) with disallowed `unit_flags` N, removing incorrect flag.
59947|492|Table `creature_template` lists creature (Entry: N) with disallowed `flags_extra` N, removing incorrect flag.
63182|528|Table `creature` has creature (GUID: N Entry: N) with disallowed `unit_flags` N, removing incorrect flag.
```

(`unit_flagsN` merges `unit_flags2`+`unit_flags3`: 19,063 = 12,640 + 6,423.)

## Apply

`Server.log`:

```
>> Applying update "2026_10_02_02_world_creature_disallowed_flags.sql" '3AB1BAB'...
```

`world.updates` row (proves the real updater ran it):

```
name                                                   hash      state    timestamp            speed
2026_10_02_02_world_creature_disallowed_flags.sql      3AB1BAB9… RELEASED 2026-10-03 00:03:05  821
```

## After arm — same census

- total lines `68555`, bytes `6649470`, classes `696`; item-317 classes remaining: **0**
  (delta: −24,445 lines, −2,917,708 bytes, −5 classes)

`comm -3 /tmp/317-census-before.txt /tmp/317-census-after.txt` (tab-prefixed = before-only; the
five removed classes, nothing else):

```
	2271713|19063|Table `creature_template` lists creature (Entry: N) with disallowed `unit_flagsN` N, removing incorrect flag.
	24748|205|Table `creature` has creature (GUID: N Entry: N) with disallowed `unit_flagsN` N, removing incorrect flag.
	498118|4157|Table `creature_template` lists creature (Entry: N) with disallowed `unit_flags` N, removing incorrect flag.
	59947|492|Table `creature_template` lists creature (Entry: N) with disallowed `flags_extra` N, removing incorrect flag.
	63182|528|Table `creature` has creature (GUID: N Entry: N) with disallowed `unit_flags` N, removing incorrect flag.
```

## Row counts changed

`world` DB, before the migration:

| query | value |
|---|---|
| `creature_template` any of the 4 cols disallowed (rows) | 20369 |
| `creature_template.unit_flags` | 4157 |
| `creature_template.unit_flags2` | 12640 |
| `creature_template.unit_flags3` | 6423 |
| `creature_template.flags_extra` | 492 |
| `creature` any of the 3 cols disallowed (rows, NULL-safe) | 604 |
| `creature.unit_flags` | 528 |
| `creature.unit_flags2` | 0 |
| `creature.unit_flags3` | 205 |

After (the acceptance queries):

```
SELECT COUNT(*) FROM creature_template
 WHERE (unit_flags & 0x02002340)<>unit_flags OR (unit_flags2 & 0x04034823)<>unit_flags2
    OR (unit_flags3 & 0x014DE0B6)<>unit_flags3 OR (flags_extra & 0x603FFFFF)<>flags_extra;
-- 0

SELECT COUNT(*) FROM creature
 WHERE (unit_flags  IS NOT NULL AND (unit_flags  & 0x02002340)<>unit_flags)
    OR (unit_flags2 IS NOT NULL AND (unit_flags2 & 0x04034823)<>unit_flags2)
    OR (unit_flags3 IS NOT NULL AND (unit_flags3 & 0x014DE0B6)<>unit_flags3);
-- 0
```

Idempotency — re-running the first `creature_template` UPDATE by hand:

```
UPDATE creature_template SET unit_flags = unit_flags & 0x02002340 WHERE (unit_flags & 0x02002340) <> unit_flags;
SELECT ROW_COUNT();  -- 0
```

## Bots

`wow_stack op=bots` after the restart:

```
name      level online guide_key                                                                    step
Furybot   34    1      Leveling Guides\Legion (10-70)\Legion Intro                                  159
Trailbot  30    1      Leveling Guides\Battle for Azeroth (10-70)\Kul Tiras\Mechagon Island\...       21
```

---

# Item 317 — residual families with provable no-op fixes (chunk 4)

Slice `res317safe`, branch `slice/res317safe`, base `bots`. Single migration
`sql/updates/world/master/2026_10_02_04_world_dberrors_residual_families.sql`.

Method: same paired-boot A/B as chunk 1 — normalise every `DBErrors.log` line
(digits -> `N`), group by message class, keep bytes/lines/classes.

```
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' \
    stacks/active/res317safe/logs/worldserver/DBErrors.log | sort -t'|' -k2 -rn
```

Scope rule: a family is included only if its emitter either (a) skips the row and the row's
referenced owner is absent (unreachable garbage, not a `content should exist` marker), or
(b) overwrites the field in memory at load, so persisting the loader's own value is
behaviour-neutral. Recoverable *reference* markers (a TDB update could satisfy them) are left
alone even though the loader skips them.

## A-arm (migration absent)

`DBErrors.log`: **28075 lines / 691 classes / 2,929,731 bytes** (matches the item-317 residual
baseline 28,075 / 691).

## Families included (emitter file:line, A-arm class count)

| # | family | emitter | A-arm lines |
|---|---|---|---|
| 1 | `pool_template` empty + unreferenced | `Pools/PoolMgr.cpp:685` (skip) | 389 of the 1801-class |
| 2 | `game_event_gameobject` orphan guid | `Events/GameEventMgr.cpp:471` (skip) | 26 |
| 3 | `gossip_menu_option.ActionPoiID` -> 0 | `Globals/ObjectMgr.cpp:9654,9658` (in-memory 0) | 72 |
| 4 | `gossip_menu_option.ActionMenuID` -> 0 | `Globals/ObjectMgr.cpp:9649` (in-memory 0) | 16 |
| 5 | `creature_template.KillCredit1/2` -> 0 | `Globals/ObjectMgr.cpp:1069` (in-memory 0) | 381 |
| 6 | `creature_template.RequiredExpansion` -> 0 | `Globals/ObjectMgr.cpp:1149` (in-memory 0; value read `GetUInt32`, stored -3) | 26 |
| 7 | `quest_template_addon.ProvidedItemCount` -> 1 | `Globals/ObjectMgr.cpp:4948` (in-memory 1) | 401 |
| 8 | `quest_template.RewardSpell` -> 0 | `Globals/ObjectMgr.cpp:5188,5195` (in-memory 0) | 924+16 |
| 9 | `creature_model_info` orphan DisplayID (DELETE) | `Globals/ObjectMgr.cpp:1745` (skip) | 796 |
| 10 | `creature_template_spell` unresolvable (DELETE) | `Globals/ObjectMgr.cpp:1136` (`spells[j]=0`, array pre-zeroed :453) | 156 |
| 11 | `quest_template.StartItem` -> 0 | `Globals/ObjectMgr.cpp:4942` (in-memory 0) | 158 |
| 12 | `quest_template.RewardItem1` / `RewardChoiceItemID1` -> 0 | `Globals/ObjectMgr.cpp:5151,5102` (in-memory 0) | 29 / 5 |

Predicates for 1/2/9 are conservative supersets of the loader's skip test (id 5,6,7,8,10,11,12
use the loader's own logged id/value set), so they can only under-delete.

`creature.poolof` / `gameobject.poolof` do not exist in this schema (checked in
information_schema), so `pool_members` + `game_event_pool` are the complete reference set for
family 1.

## Families deliberately NOT touched

| family | A-arm lines | reason |
|---|---|---|
| loot-template `Entry does not exist but it is used by ...` (gameobject/spell/item/disenchant/milling/prospecting) | ~10,385 | per-entry TDB content that must be authored |
| `creature_questender`/`creature_queststarter` npcflag | 1814+216 | the relation IS loaded (ObjectMgr.cpp:8581-8602 only logs); needs content decision (add QUESTGIVER flag vs drop relation) |
| empty pool whose members were skipped | ~1,412 | deleting the template row would make its `pool_members` rows log "pool id not in pool_template" (new class) |
| spell DBC ProcFlags of non-proc aura type | 1271+54+28 | client DB2, not world data |
| quest objective nonexistent creature/gameobject/areatrigger/item | ~2,600 | recoverable reference marker; needs content authoring |
| quest QuestSortID / ItemDrop / RewardFactionValueIdOverride | 308 / 207+106 / 264 | loader only logs, no in-memory change and no skip |
| `creature_template_gossip` menu-missing | 836 | reference a TDB update could satisfy (per review guidance) |
| `gossip_menu` non-existing TextID | 71 | same recoverable-reference shape |
| `creature_template` spell/display/faction fallbacks already landed | — | handled by chunk 3 |
| `npc_vendor` without vendor flag, lock/PageText/spell-focus GO data, SmartAI | 86 / 145/325/43 / 175+ | skip is provable but the fix direction is content authoring; left for a content pass |
| `conversation_actors` invalid guid | 193 | the logged rows have GUID 0 and CreatureId 0 (`NoActorObject`/`ActivePlayerObject` unflagged); this is a content bug in the row itself, not an absent owner — left alone |

## B-arm (migration applied)

`DBErrors.log`: **24664 lines / 677 classes / 2,590,693 bytes**.
Delta vs A-arm: **-3411 lines, -14 classes, -339,038 bytes**.

Per-family class counts (A -> B):

| family | A | B | note |
|---|---|---|---|
| `pool_template` empty + unreferenced | 1801 | 1412 | -389 deleted; the rest are empty *because members were skipped* (left alone) |
| `game_event_gameobject` orphan guid | 26 | 0 | |
| `gossip_menu_option.ActionPoiID` | 72 | 0 | |
| `gossip_menu_option.ActionMenuID` non-None npc | 16 | 0 | |
| `creature_template.KillCredit` | 381 | 0 | |
| `creature_template.RequiredExpansion` | 26 | 0 | |
| `quest_template_addon.ProvidedItemCount` | 401 | 0 | |
| `quest_template.RewardSpell` (both variants) | 924+16 | 0 | |
| `creature_model_info` orphan DisplayID | 796 | 0 | |
| `creature_template_spell` unresolvable | 156 | 0 | also removed the "Spell N learn to invalid spell N" class (16) |
| `quest_template.StartItem` not in item store | 158 | 0 | |
| `quest_template.RewardItem1` / `RewardChoiceItemID1` not in item store | 29 / 5 | 0 / 0 | |

Rise check (exact, keyed by normalised message): **no class's count rose, and no class appeared.**

### Interaction found on the first measurement and fixed (family 13)

The first applied revision cleared `StartItem`/`RewardItemId1`/`RewardChoiceItemId1` but left the
paired count columns, which *created* log lines (loader: `id == 0 && count > 0`):

* `Quest N has SourceItemId = 0 but SourceItemIdCount = N, useless value.` 20 -> 178 (+158)
* `Quest N has RewardItemId1 = 0 but RewardItemCount1 = N.` 0 -> 29 (new class)
* `Quest N has RewardChoiceItemId1 = 0 but RewardChoiceItemCount1 = N.` 0 -> 5 (new class)

Family 13 zeroes the now-meaningless paired counts (`ProvidedItemCount` for the `StartItem`-zeroed
quests, `RewardAmount1`, `RewardChoiceItemQuantity1`); the second measurement is flat (20 -> 20 for
the pre-existing use-less-value class, 0 for both new classes).

## Apply proof

`Server.log`:

```
>> Reapplying update "2026_10_02_04_world_dberrors_residual_families.sql" '5E17357' -> '7F46E54' (it changed)...
```

The first authoring attempt (hash `96B678B`) aborted on `Unknown column 'spell1'` at line 103 before
committing anything (verified: the targeted row counts were unchanged), was fixed to delete from
`creature_template_spell`, and re-applied; the file was then amended once more for family 13 and
re-applied — hence the `Reapplying ... (it changed)` line.

Branch `slice/res317safe` (single commit, message "world: item 317 residual DBErrors families with
provable no-op fixes").
