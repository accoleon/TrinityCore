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
