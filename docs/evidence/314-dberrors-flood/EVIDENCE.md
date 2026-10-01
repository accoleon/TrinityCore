# Item 314 - the DBErrors boot flood, dominant class: `creature_template.faction = 0`

**Slice** `dberrors` (branch `slice/dberrors`, worktree `stacks/active/dberrors/tree`), 2026-10-01.
**Fix** `sql/updates/world/master/2026_10_01_01_world_creature_faction_zero.sql`:
`UPDATE creature_template SET faction = 35 WHERE faction = 0;` (83,724 rows).

**Conclusion.** The flood's dominant class is a **world-data defect in the base TDB dump**, not an
appender problem: TDB ships `faction = 0` for 83,724 of its 227,633 `creature_template` rows, and
`FactionTemplate.db2` has no row 0, so `ObjectMgr::CheckCreatureTemplate` rejects every one and writes
one error line per row. Recording the value the loader already forces in memory (35) removes
**9,125,916 of the 18,692,697 bytes** a boot writes (48.8 %, and 83,724 of its 176,721 lines) with no
gameplay change.

## Mechanism

Emitter - `src/server/game/Globals/ObjectMgr.cpp:1023-1027`. `LoadCreatureTemplates` calls it once for
every stored template (`ObjectMgr.cpp:395-396`):

```cpp
for (auto const& ctPair : _creatureTemplateStore)
    CheckCreatureTemplate(&ctPair.second);
```

and the check itself is:

```cpp
FactionTemplateEntry const* factionTemplate = sFactionTemplateStore.LookupEntry(cInfo->faction);
if (!factionTemplate)
{
    TC_LOG_ERROR("sql.sql", "Creature (Entry: {}) has non-existing faction template ({}). This can lead to crashes, set to faction 35.", cInfo->Entry, cInfo->faction);
    const_cast<CreatureTemplate*>(cInfo)->faction = sFactionTemplateStore.AssertEntry(35)->ID;
}
```

`Logger.sql.sql=5,DBErrors` routes that to `logs/worldserver/DBErrors.log`.

* `wow_db2 get FactionTemplate --id 0` -> `error: FactionTemplate has no row with id 0 (id table + 48
  record copies, 1817 rows)`. So `faction = 0` names a template that does not exist.
* `wow_db2 get FactionTemplate --id 35` -> `{ "ID": 35, "Faction": 31, "FriendGroup": 1, ... }`, the
  value the loader's own fallback asserts.

Author of the rows - the base dump, not a migration:

* `tdb/TDB_full_world_1210.26091_2026_09_09.sql` inserts all 227,633 rows and carries the zero
  itself, e.g. field 11 of its own tuple:
  `(120122,0,0,'Lady Jaina Proudmoore','',NULL,NULL,NULL,0,0,0,0,1,1.14286,...)`;
* no file under `sql/updates/world/master/` inserts `creature_template` rows (0 hits for `INSERT INTO
  \`creature_template\`` across all 117 world update files);
* `sql/base/dev/world_database.sql` also declares `faction` `DEFAULT '0'`, but the dump specifies
  every column, so the default is not what produces the rows - an `ALTER` on it would only diverge
  from the tree's own schema, so none was made.

## Paired boot measurement (same census command on both arms)

Census command, run over a boot's whole set of files:

```bash
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' <files> | sort
#                                                                                ^bytes ^lines ^normalised class
```

The appender (`Appender.DBErrors=2,2,0,/logs/DBErrors.log,w,10485760`) caps a **file** at 10 MiB and
does not cap a boot, so a pre-fix boot spans a rotation plus the current file; a post-fix boot fits in
one file.

| | arm A - before | arm B - after |
|---|---|---|
| invocation | `UPDATE ... SET faction = 0` for the original 83,724 entries, then a worldserver restart (the `updates` row still present, so the updater did **not** re-apply) | `DELETE FROM world.updates WHERE name='2026_10_01_01_world_creature_faction_zero.sql'`, then a restart - `Server.log`: `>> Applying update "2026_10_01_01_world_creature_faction_zero.sql" '1AF0299'...` |
| files | `DBErrors.log.2026-10-01_15-09-11` 10,587,425 B + `DBErrors.log` 8,105,272 B | `DBErrors.log` 9,566,781 B (one file, no rotation) |
| **bytes** | **18,692,697** | **9,566,781** |
| **lines** | **176,721** | **92,997** |
| classes in the census | **702** | **701** |
| `SELECT SUM(faction=0), SUM(faction=35) FROM creature_template` | `83,724, 63,150` | `0, 146,874` |

Arm A's revert set is the original one, reconstructed rather than guessed: the surviving rotation
holds 65,544 faction lines and the tail's 18,180 were saved before the truncation, and their union is
**exactly 83,724** entries (disjoint halves). Arm A is also **byte-identical to the original boot**:
its 10,587,425-byte rotation has `md5 fd85b6e4a4a97f58293c7ed651f3c316`, the same md5 as the
second boot's rotation file left by the original boot (`DBErrors.log.2026-10-01_15-02-39`) - the flood
is deterministic, and the arm A / arm B pair differs only by the migration.

**The full class diff is one line.** `comm -3` over the two censuses (702 vs 701 lines) prints exactly:

```
9125916|83724|Creature (Entry: N) has non-existing faction template (N). This can lead to crashes, set to faction N.
```

so the removal is attributed exactly: 176,721 - 92,997 = **83,724** lines and 18,692,697 - 9,566,781 =
**9,125,916** bytes, the class's own count and size. Every other class is byte-and-line identical
between the arms (e.g. `No model data exist ...` 28,219 x / 2,506,384 B, `disallowed unit_flagsN`
19,063 x / 2,271,713 B, `creature_quest_currency` 4,995 x / 603,152 B).

The loader's own time for the same 227,633 templates drops as a side effect: `>> Loaded 227633
creature definitions in 2656 ms` (pre-fix) vs `600 ms` / `1540 ms` (the two post-fix boots).

## What was not run, and why

* **No gameplay A/B.** The migration writes the value the loader already forced at load
  (`AssertEntry(35)`), so a spawn's runtime faction is unchanged by construction. 135 of the 83,724
  templates were spawned (`creature` join); the other 83,589 are unused TDB templates. Bots logged in
  normally on every boot (`wow_stack bots`: `Furybot` 34, `Trailbot` 30).
* **Raw windows are not committed** (`docs/evidence/README.md`): the log files above lived in
  `stacks/active/dberrors/logs/worldserver/` and went away with the slice; the numbers, the exact
  commands and the one-line diff are above.

## Remaining classes (by design, and the follow-up shape)

The flood is **not** emptied - it halves. The remaining classes, largest first: the model-data class
(28,219), the `creature_template` disallowed-`unit_flags`/`unit_flags2` pair (23,220) plus the
`creature` rows of the same kind (733) and `flags_extra` (489), the loot-template "Entry does not
exist but it is used by ..." family (10,385: gameobject 5,790 / spell 2,265 / item 2,024 / disenchant
306), `quest_poi` (5,635), `creature_quest_currency` (4,995), the empty-pool class (1,801),
`creature_questender`+`creature_queststarter` npcflag mismatches (2,030) and `npc_spellclick_spells`
(1,560). Each is a separate TDB data gap with its own authoring fix (`unit_flags` needs the
*effective* flag set per entry - `docs/reference/azure-vault-audit.md` shows the per-row method), so
they are deliberately left for their own items rather than blanket-rewritten here.
