# Item 317 batch 3 - "cheap no-op set" (user decision 2026-10-11)

Slice `dberr317b3`, branch `slice/dberr317b3`, base `bots` @ 1fb203339b.
Migration: `sql/updates/world/master/2026_10_11_01_world_dberrors_batch3.sql`
(id from `wow-sql-migration next --db world --stream tree --slug dberrors_batch3`).
Hash (updates row): `D9FA60245C86185CBE250582639A19F840CC01A8`, state RELEASED, applied by the real updater
(`>> Applying update "2026_10_11_01_world_dberrors_batch3.sql" 'D9FA602'...`).
`wow-sql-migration check --tree ... --stack dberr317b3`: world files=196 applied=195 pending=1 -> **verdict: ok**.

## Method
A = first boot of the slice (no migration); B = the `--sql` restart that applied it. Per-row DELETEs use the
loader's own logged (Entry, Item) pairs from `SqlDetail.log` (same shape as batch 2). Raw logs are not in the tree.
Class diff: digits -> N, `samples:` tail dropped, `sort | uniq -c`, diff/`comm` of A vs B `DBErrors.log`.

## Emitters and fixes
1. pet_level_stats (165): `Globals/ObjectMgr.cpp:3801-3808` - for level 1..MaxPlayerLevel-1 (MaxPlayerLevel=90 here), if
   `pInfo[level].health == 0` it logs and does `pInfo[level] = pInfo[level-1]` (whole struct). Level 1 missing aborts the
   server, so a level-1 row always exists. Data: 32 creatures, all contiguous from 1; 31 stop at 85, creature 26125 at 80.
   No row has hp = 0 and none is > 90. INSERT 86..90 from level 85 (31x5 = 155) and 81..90 from level 80 for 26125 (10) = 165.
2. creature/disenchant/gameobject loot "item does not exist": `Loot/LootMgr.cpp:329-334` -> `IsValid` false ->
   `LoadLootTable` (`:167-171`) deletes the item and `continue`s; never reaches `m_LootTemplates`. DELETE 282 / 72 / 16 rows.
3. reference_loot_template "group not defined": `Loot/LootMgr.cpp:336-341` (Chance = 0 AND GroupId = 0 for an existing item)
   -> same skip. DELETE 33 rows.

## A/B (DBErrors.log)
| family | A | B |
|---|---|---|
| pet_level_stats (aggregated, 1 line = 165 occurrences) | 1 line / 165 | 0 |
| creature_loot_template item does not exist | 282 | 0 |
| disenchant_loot_template item does not exist | 72 | 0 |
| gameobject_loot_template item does not exist | 16 | 0 |
| reference_loot_template group not defined | 33 | 0 |
| total DBErrors.log lines | 3823 | 3419 (-404) |

Normalised class diff of DBErrors.log: exactly those five classes removed, nothing appeared, no other count changed
(`diff A-fam B-fam` of aggregated families: only `pet_level_stats: 165 occurrence`). SqlDetail.log: the same five classes
(plus the 165 pet detail lines) vanish and the migration's own `REPLACE INTO updates` appears; the remaining differences are
runtime session SQL (A boot ran longer: character saves, resets), not DBErrors classes.
SqlDetail lines removed for the targets: 165 + 282 + 72 + 16 + 33 + 1 aggregate = 569.

## Expected live delta
DBErrors.log: -404 lines (aggregated pet_level_stats line = 165 occurrences, +282+72+16+33 per-row lines).
Occurrence count: -568. In-memory pet table byte-identical (rows now equal what the loop synthesised).

## Left out (with reason)
- gameobject_loot_template "isn't gameobject entry and not referenced" (113) and creature_loot_template "isn't creature entry..." (20):
  emitter `Loot/LootMgr.cpp:232-236` (`ReportUnusedIds`) only logs; the template stays loaded. A DELETE is NOT neutral:
  the 20 creature entries hold reference rows (ItemType 1, e.g. 520 -> 24060..24078, 32353 -> 24727/26001...) and the 113 GO entries
  hold many more (e.g. 195665 -> 12002, 34285...); `LoadLootTemplates_Reference` (`LootMgr.cpp:1485-1495`) counts refs from these
  unreferenced templates as "used", so deleting would raise new `reference_loot_template ... not referenced` errors. `conditions`
  also has rows on them (SourceType 1: group 32353 x3; SourceType 4: groups 2483, 13970, 26959, 27356 x4), and
  `ConditionMgr.cpp:1828/1855` would then log "no loot" errors. 107 creature + 402 gameobject rows would be touched.
- Not in scope though visible: item_loot_template (2) and reference_loot_template (3) "item does not exist" - left as is.
