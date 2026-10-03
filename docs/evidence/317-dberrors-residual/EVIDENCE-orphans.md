# Item 317 — DBErrors boot flood residual: orphan-row families

Slice `item317orphans`, branch `slice/item317orphans`, base `bots` @
`a1d202cd30a185337a3dd4d60409c2ab44400ebf` (a1d202cd30).

Migration: `sql/updates/world/master/2026_10_02_03_world_dberrors_orphan_rows.sql`
(allocated by `wow_sql_migration next --db world --stream tree --slug dberrors_orphan_rows`;
`wow_sql_migration check --tree stacks/active/item317orphans/tree` verdict: **ok**).

Emitters / rationale (loader skips or masks in memory, so removing/masking in the DB is a
runtime no-op):

| family | emitter (`trinitycore/src/server/game/Globals/ObjectMgr.cpp`) | loader action |
|---|---|---|
| `quest_poi` (+`quest_poi_points`) with no `quest_template` row | `:8390` | logs and `continue`s (points not logged separately) |
| `creature_quest_currency` with a CurrencyId not in client `CurrencyTypes` | `:10841` | logs and `continue`s |
| `creature_addon` guid with no `creature` row | `:1195` | logs and skips |
| `creature_template.npcflag` `UNIT_NPC_FLAG_SPELLCLICK` (`0x01000000`) with no `npc_spellclick_spells` data | `:8468` | `npcflag &= ~UNIT_NPC_FLAG_SPELLCLICK` in memory |
| same flag, spellclick row whose spell the client cannot resolve | `:8439` + `:8468` | row skipped, then flag cleared in memory |

## SQL (the migration body)

```sql
DELETE qp FROM quest_poi qp LEFT JOIN quest_template qt ON qt.ID = qp.QuestID WHERE qt.ID IS NULL;

DELETE qpp FROM quest_poi_points qpp LEFT JOIN quest_template qt ON qt.ID = qpp.QuestID WHERE qt.ID IS NULL;

DELETE FROM creature_quest_currency WHERE CurrencyId IN (3252);

DELETE a FROM creature_addon a LEFT JOIN creature c ON c.guid = a.guid WHERE c.guid IS NULL;

UPDATE creature_template ct
LEFT JOIN (SELECT DISTINCT npc_entry FROM npc_spellclick_spells) s ON s.npc_entry = ct.entry
SET ct.npcflag = ct.npcflag & ~0x01000000
WHERE (ct.npcflag & 0x01000000) <> 0 AND s.npc_entry IS NULL;

UPDATE creature_template
SET npcflag = npcflag & ~0x01000000
WHERE entry IN (31883, 31893, 31894, 31895, 31896, 31897) AND (npcflag & 0x01000000) <> 0;
```

`<bad ids>` derivation (client-data set materialised, as the task allows): distinct
`creature_quest_currency.CurrencyId` (185 ids) MINUS DB2 `CurrencyTypes` ids
(`dev-tools/wowdb2`, 1472 ids) = **{3252}** — a single id, so the migration is self-contained.
That id's row count in the table is 4,995 = the A-arm log class count.

`4b`(the last statement) is the loader's skip fallout for family 4: templates 31883,
31893–31897 carry the flag and have a `npc_spellclick_spells` row for spell **60123**; 60123
is absent from the client DB2 `Spell`/`SpellName` stores (`wowdb2 get Spell --id 60123` →
`has no row`), so `npc_spellclick_spells` skips the row (`:8439`) and the flag check then
removes the flag (`:8468`). Persisting that removal closes the exact 6-line gap between the
DB predicate of statement 4 (1,554 templates) and the A-arm log class (1,560 lines). This is
the only hardcoded entity list in the migration, and it is exactly the set the loader masks.

## Baseline (migration ABSENT) — `DBErrors.log` whole-file census (A arm)

```
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' stacks/active/item317orphans/logs/worldserver/DBErrors.log | sort -rn
```

- total lines **68555**, bytes **6649470**, classes **696**
- item-317 families (4 census lines, 12,261 lines):

```
193232|1560|npc_spellclick_spells: Creature template N has UNIT_NPC_FLAG_SPELLCLICK but no data in spellclick table! Removing flag
411585|5635|`quest_poi` quest id (N) IdxN (N) does not exist in `quest_template`
5386|71|Creature (GUID: N) does not exist but has a record in `creature_addon`
603152|4995|Table `creature_quest_currency` has nonexistent currency (ID: N) in creature (entry: N, currency: N), skipped
```

Baseline `world` DB (the task's exact predicates), before the migration:

| query | value |
|---|---|
| `quest_poi` orphans | 5635 |
| `quest_poi_points` orphans (not logged separately) | 12731 |
| `creature_quest_currency` rows with CurrencyId=3252 (the bad set) | 4995 |
| `creature_quest_currency` rows total | 90062 |
| `creature_quest_currency` rows with nonexistent creature | 0 |
| `creature_addon` orphans | 71 |
| `(npcflag & 0x01000000)<>0 AND entry NOT IN (SELECT npc_entry FROM npc_spellclick_spells)` | 1554 |
| same via LEFT JOIN | 1554 |

The baseline `world.updates` already contained the previous item-317 migration, so the
A-arm matches the 68,556-line live reference (A here is 68,555; it equals the previous
slice's after-arm exactly):

```
2026_10_02_02_world_creature_disallowed_flags.sql   3AB1BAB99904C714480F48DD7E7DD19D588D0C4B   RELEASED
```

## Apply

`Server.log`, first boot with the file (it was applied, then re-applied after the 4b
statement was added — the updater logs both):

```
>> Applying update "2026_10_02_03_world_dberrors_orphan_rows.sql" 'A7096FD'...
...
>> Reapplying update "2026_10_02_03_world_dberrors_orphan_rows.sql" 'A7096FD' -> '23E294F' (it changed)...
>> Applied 1 query. Containing 126 new and 0 archived updates.
```

`world.updates` row (the real updater ran it; hash is the final file content):

```
name                                                hash                                                        state      timestamp            speed
2026_10_02_03_world_dberrors_orphan_rows.sql        23E294FBC7E3EE45B2339BDAC49AB466D4BAF518  RELEASED   2026-10-03 00:20:04  377
```

## After arm (B) — same census

- total lines **56294**, bytes **5436115**, classes **692**
  (delta: −12,261 lines = 5,635+4,995+71+1,560; −4 classes)
- the four families are **0**.

`comm -3` A vs B (LC_ALL=C byte-sorted census files; tab-prefixed = A-only; nothing else,
no B-only line):

```
	193232|1560|npc_spellclick_spells: Creature template N has UNIT_NPC_FLAG_SPELLCLICK but no data in spellclick table! Removing flag
	411585|5635|`quest_poi` quest id (N) IdxN (N) does not exist in `quest_template`
	5386|71|Creature (GUID: N) does not exist but has a record in `creature_addon`
	603152|4995|Table `creature_quest_currency` has nonexistent currency (ID: N) in creature (entry: N, currency: N), skipped
```

Post-migration acceptance queries (`world` DB), all **0**:

```
SELECT COUNT(*) FROM quest_poi qp LEFT JOIN quest_template qt ON qt.ID=qp.QuestID WHERE qt.ID IS NULL;                    -- 0
SELECT COUNT(*) FROM quest_poi_points qpp LEFT JOIN quest_template qt ON qt.ID=qpp.QuestID WHERE qt.ID IS NULL;           -- 0  (12,731 rows removed, never logged)
SELECT COUNT(*) FROM creature_quest_currency WHERE CurrencyId IN (3252);                                                  -- 0
SELECT COUNT(*) FROM creature_addon a LEFT JOIN creature c ON c.guid=a.guid WHERE c.guid IS NULL;                         -- 0
SELECT COUNT(*) FROM creature_template ct LEFT JOIN (SELECT DISTINCT npc_entry FROM npc_spellclick_spells) s ON s.npc_entry=ct.entry
  WHERE (ct.npcflag & 0x01000000)<>0 AND s.npc_entry IS NULL;                                                             -- 0  (1,554)
SELECT COUNT(*) FROM creature_template WHERE entry IN (31883,31893,31894,31895,31896,31897) AND (npcflag & 0x01000000)<>0; -- 0  (4b, 6)
```

The `npc_spellclick_spells ... references unknown spellid` class (11 lines) is untouched by
the migration and remains at 11 in B (it is not one of the four target families).

## Idempotency

Re-running every statement by hand (`ROW_COUNT()` after each) returns **0** for all six:

```
DELETE quest_poi            -> 0
DELETE quest_poi_points     -> 0
DELETE creature_quest_currency (3252) -> 0
DELETE creature_addon       -> 0
UPDATE creature_template (predicate 4) -> 0
UPDATE creature_template (entries 4b)  -> 0
```

## Bots

`wow_stack op=bots` after the restart:

```
name      level online guide_key                                                                    step
Furybot   34    1      Leveling Guides\Legion (10-70)\Legion Intro                                  159
Trailbot  30    1      Leveling Guides\Battle for Azeroth (10-70)\Kul Tiras\Mechagon Island\...       21
```
