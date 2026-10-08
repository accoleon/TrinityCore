# Roadmap item 358 — The MOTHERLODE!! (map 1594) port — Phase A evidence

Slice: `slice-motherlode` (branch `slice/slice-motherlode`, worktree `stacks/active/slice-motherlode/tree`,
tip at capture `29429da64913`).
Artifact: `third-party-cores/stefalwow @ 33d5265bc037`, `src/server/scripts/Custom/Zandalar/TheMotherlode/`
(7 C++ files) and `sql/custom/world/World/Zandalar/TheMotherlode/` (4 SQL files).

Driven binary: `TrinityCore rev. 29429da64913+ 2026-10-07 18:45:26 -0700 (slice/slice-motherlode branch)
(Linux, x86_64, Release, Static)` — `deploy/worldserver` rebuilt 21:41 with the new
`Custom/Zandalar/TheMotherlode/*.cpp.o` objects; the tree tip is the same `29429da64913`.

> **CORRECTION 2026-10-08: the Phase-B captures at the end of this file are NOT map 1594 — they are
> Acherus (map 609, the DK starting zone). The spawn block *was* later observed populating and
> rendering the instance: see `docs/evidence/358-motherlode-observation/EVIDENCE.md` and the
> "CORRECTION" section at the foot of this file.**

## Deliverables committed

- `src/server/scripts/Custom/Zandalar/TheMotherlode/` — the seven files verbatim from the fork
  (`Custom_Motherlode_Instance.cpp`, `_Zone.cpp`, `_Boss_Azerokk.cpp`, `_Boss_CrowdPummeler.cpp`,
  `_Boss_MogulRazdunk.cpp`, `_Boss_RixxaFluxflame.cpp`, `_Defines.h`). No API fixes were needed; the
  files compile unchanged against this tree's TrinityCore master.
- `src/server/scripts/Custom/custom_script_loader.cpp` — six prototypes + six calls added to
  `AddCustomScripts()`: `AddSC_custom_instance_motherlode`, `AddSC_custom_boss_crowd_pummeler`,
  `AddSC_custom_boss_azerokk`, `AddSC_custom_boss_rixxa_fluxflame`, `AddSC_custom_boss_mogul_razdunk`,
  `AddSC_custom_zone_the_motherlode`.
- `sql/updates/world/master/2026_10_07_18_world_motherlode_main.sql`
- `sql/updates/world/master/2026_10_07_19_world_motherlode_spawns.sql`
- `sql/updates/world/master/2026_10_07_20_world_motherlode_loot.sql`
- `sql/updates/world/master/2026_10_07_21_world_motherlode_creature_text.sql`

`tools/sql-migration/wow-sql-migration check --tree stacks/active/slice-motherlode/tree --stack slice-motherlode`
prints `verdict: ok`; ids 18..21 are strictly newer than the newest applied row
(`2026_10_07_17_world_archaeology_achievement_rewards.sql`).

## Boot 1 — updates apply

```
>> Applying update "2026_10_07_18_world_motherlode_main.sql" '3A94EA4'...
>> Applying update "2026_10_07_19_world_motherlode_spawns.sql" '3EF56D6'...
>> Applying update "2026_10_07_20_world_motherlode_loot.sql" 'C4F67F3'...
>> Applying update "2026_10_07_21_world_motherlode_creature_text.sql" '3498B37'...
>> Loaded 312348 creatures in 748 ms
>> Loaded 20034 creature texts for 4745 creatures in 12 ms
World initialized in 0 minutes 9 seconds
```

`world.updates` rows (hash after the fix; all four files applied):

```
2026_10_07_18_world_motherlode_main.sql          3A94EA41EC3E2C821CEC9BD0F3EF143E450158C5
2026_10_07_19_world_motherlode_spawns.sql        61C1171E1DE3909A182203601342C7D22E361D48
2026_10_07_20_world_motherlode_loot.sql          C4F67F3237C83EDD9F04407963F744541654107A
2026_10_07_21_world_motherlode_creature_text.sql 3498B37A5D6CFB459FF72A9F37F15D81A09E65F1
```

## Boot 2 — the one edited file re-applies, nothing else

The spawns file was edited after its first apply (see the `spawnDifficulties` fix below), so boot 2
re-applied exactly that file:

```
Updating World database...
>> Reapplying update "2026_10_07_19_world_motherlode_spawns.sql" '3EF56D6' -> '61C1171' (it changed)...
>> Applied 1 query. Containing 179 new and 0 archived updates.
```

## Boot 3/5 — a second boot re-applies nothing

```
Updating Auth database...
>> Auth database is up-to-date! Containing 21 new and 0 archived updates.
Updating Character database...
>> Character database is up-to-date! Containing 60 new and 0 archived updates.
Updating World database...
>> World database is up-to-date! Containing 179 new and 0 archived updates.
Updating Hotfixes database...
>> Hotfixes database is up-to-date! Containing 4 new and 0 archived updates.
```

No `Applying update` / `Reapplying update` line at all.

## The one open field — `spawnDifficulties`

Our `ObjectMgr::ParseSpawnDifficulties` (`src/server/game/Globals/ObjectMgr.cpp:2149`) tokenizes the
`spawnDifficulties` string on `,` with `Trinity::Tokenize(..., ',', false)` (no trim) and resolves each
token with `Trinity::StringTo`, which does not skip whitespace (`src/common/Utilities/Util.cpp:57`,
`StringConvert.h:266`). The fork wrote the **creature** rows as `'1, 2, 8, 23'` (spaces), so the three
spaced tokens failed to parse to `DIFFICULTY_NONE`/0 and every one of the 544 guids logged

```
Table `creature` has creature (GUID: 70033281) has unsupported difficulty 0 for map (Id: 1594).
```

three times — **1632 new DBErrors lines** (`grep -c 'unsupported difficulty' DBErrors.log` = 1632, all
`Id: 1594`; a boot without the block has 0). Note the token `1` did parse and map 1594's MapDifficulty
set is exactly `{1,2,8,23}` (`dev-tools/wowdb2 get MapDifficulty` shows DifficultyID 1/2/8/23 only — there
is **no** DifficultyID 0 row), so the repack's suggested literal `'0'` would have kept failing too; the
zero-error form is the same four difficulties written without spaces, which is also this database's
convention (`1,2,8,23` backs 3475 creature rows; the fork's own 17 gameobject rows already used it).

Fix: a documented idempotent `UPDATE creature SET spawnDifficulties='1,2,8,23'` appended to the spawns
migration, after the INSERT. No row is dropped. Post-fix DB state:

```
spawnDifficulties  COUNT(*)
1,2,8,23           544
```

and boots 2/3/5 have **0** `unsupported difficulty` lines.

## Loaded counts and row counts (boot 5, `--` slice DB)

```
>> Loaded 312348 creatures in 745 ms
>> Loaded 20034 creature texts for 4745 creatures in 12 ms
>> Loaded 5289 C++ scripts in 191 ms
World initialized in 0 minutes 9 seconds
```

| query | value |
|---|---|
| `SELECT COUNT(*) FROM creature` | 312348 |
| `creature` map 1594 | 544 |
| `creature` map≠1594 | 311804 → 311804 + 544 = 312348 ✓ |
| distinct spawn entries on map 1594 | 74 |
| `gameobject` map 1594 | 19 (17 ours + 2 pre-existing) |
| `creature_addon` guid 70033281..70033824 | 144 |
| `gameobject_addon` guid 70004526..70004542 | 1 |
| `creature_loot_template` rows for the 74 entries | 2463 over 46 distinct entries |
| `creature_template_difficulty` LootID=Entry bindings for the 74 | 244 (4 bosses: 16) |
| `instance_template` map 1594 `script` | `custom_instance_the_motherlode` |
| `creature_text` 129214 / 129227 / 129231 / 129232 | 10 / 11 / 9 / 17 = 47 |
| `world_state` 14432/14435/14437/14439 | 4 |

`creature_template.ScriptName`:

```
129214  boss_coin_operated_crowd_pummeler
129227  boss_azerokk
129231  boss_rixxa_fluxflame
129232  boss_mogul_razdunk
```

## DBErrors A/B

`DBErrors.log` is rewritten per boot. Boot 1 = 5146 lines, of which **1632** were the new
`unsupported difficulty 0 for map (Id: 1594)` lines; the remaining **3514** are the pre-existing baseline.
Boots 2, 3 and 5 = **3514** lines each: no line names a guid in either block (70033281..70033824,
70004526..70004542), a new entry (129214/129227/129231/129232/129246/140636/129802/141303/131247),
or `motherlode`:

```
motherlode: 0   guid 70033281: 0   guid 70004526: 0
unsupported difficulty: 0
```

`ScriptName`-related DBErrors lines are unchanged from the baseline (the pre-existing rows for other
entries); no line names one of our five script names or our four boss entries.

## The pre-existing rows the port overwrote (measured, not assumed)

Live DB (read-only, `wow_live`) before the port, re-verified in the slice after:

- `areatrigger_template` 10202: before `IsCustom=0, VerifiedBuild=22810`; after the migration deleted the
  `IsCustom=0` row and re-inserted it — `IsCustom=0, VerifiedBuild=69814`. Still exactly 1 row.
- `areatrigger_template` 12307: before `IsCustom=0, VerifiedBuild=22747`. The migration's custom-row
  INSERT did **not** delete the retail row (its DELETE targets `IsCustom=1`), so after the pass there are
  **two** rows for Id 12307: the pre-existing `IsCustom=0, VerifiedBuild=22747` and the new
  `IsCustom=1, VerifiedBuild=0`. No DBErrors line mentions 12307; the create-properties row
  (`Id=12307, IsCustom=1, AreaTriggerId=12307`) resolves to the new custom template, which is the intent.
- `world_state` 14432/14435/14437/14439: already present in the live DB with `DefaultValue=0, MapIDs=1594`
  and the same comments the migration writes. The migration's `DELETE`+`INSERT` rewrites them to the same
  values — the overwrite is a no-op difference.
- `areatrigger_create_properties` custom rows installed: 7 (`15623, 14739, 15262, 12208, 12307, 12803,
  15055`).

## Registration oracle (four boss AIs + the instance script)

`ScriptMgr::Initialize` (`src/server/game/Scripting/ScriptMgr.cpp:1340-1353`) collects every **database
bound** script name (`ObjectMgr::GetAllDBScriptNames`, which includes `creature_template.ScriptName` and
`instance_template.script`) and logs one `TC_LOG_ERROR("sql.sql", ...)` per name that no core script
claimed:

```
Script '{}' is referenced by the database, but does not exist in the core!
```

immediately *before* the `>> Loaded {} C++ scripts` line, so the check demonstrably ran. Boot 5 prints
exactly three such lines, all pre-existing and unrelated, and **none** naming one of ours:

```
Script 'spell_arena_dalaran_sewers_pipe_flush_knockback_search' is referenced by the database, but does not exist in the core!
Script 'spell_gear_repaired_aura_q55194' is referenced by the database, but does not exist in the core!
Script 'spell_kaelthas_remove_weapons' is referenced by the database, but does not exist in the core!
```

Positive control (proves the check is sensitive): `UPDATE creature_template SET
ScriptName='item358_control_nonexistent' WHERE entry=3` + a boot produced

```
Script 'item358_control_nonexistent' is referenced by the database, but does not exist in the core!
```

and reverting the row + a boot removed it again. So the absence of `custom_instance_the_motherlode`,
`boss_coin_operated_crowd_pummeler`, `boss_azerokk`, `boss_rixxa_fluxflame`, `boss_mogul_razdunk` from
that list is proof the six `AddSC_*` calls in `custom_script_loader.cpp` registered them, not merely that
they compiled.

## DungeonEncounter / area data

The main session pre-cleared `DungeonEncounter.db2` (CrowdPummeler=2105, Azerokk=2106,
RixxaFluxflame=2107, MogulRazdunk=2108; 1345 rows) and `AreaTable.db2` (zone 8064, areas 9729/9723/9726).
Consistent with that, no boot printed a `DungeonEncounter` line at all (`grep -ci dungeonencounter
Server.log DBErrors.log` = 0/0), and no DBErrors line mentions map 1594 apart from the difficulty lines
fixed above. (Bare `2105`/`2107` substrings do occur, but in unrelated rows: `spell_proc` spell 210607,
the Battle for Darkshore LFG rows, Torghast dungeon ids, etc. — none reference map 1594.)

## Phase B — the client half (partial)

Run on a second slice `slice-motherlode-client` (branch off `slice/slice-motherlode`, `withClient`),
because a stack cannot gain a client after creation. In-world (`Chana is online`), as a GM:

```
.go xyz 593.956 -3581.68 0.984246 1594
```

was typed in-game and accepted; the two captures attached (`20261007-215108-motherlode-go.png`,
`20261007-215125-motherlode-npcinfo.png`) show the character standing inside the instance interior.
`key tab` then `.npc info` returned **"You should select a creature."** — Tab found no target inside the
arrival room, so the `.npc info` fingerprint of a specific spawn was not obtained (this is the one
Phase B item not completed; see `blockers`). NOTE: this slice's worldserver was still the **host build**
(`rev. 29429da64913`, tree `317186396a27`) — `stack.sh new` seeds `deploy/` from the host, so the client
half exercised the DB-driven spawn block (which is what a screenshot can show) but not the slice's own
C++ scripts. The spawn block itself was proven server-side on the first slice.

## The four boss encounters' combat — residue

Not exercised: staging players into the four encounters is out of scope. That the four boss AIs load
and register is proven above; that their rotations play is untriggered and reported as residue, not as
a failure.

## CORRECTION (2026-10-08) — the Phase-B captures are Ebon Hold, not the Motherlode

The "instance interior" the Phase-B captures show is **not map 1594**. The character used for them
(`Chana`) was a level-9 Human Death Knight still inside the Acherus starting zone on map **609 (Ebon
Hold)**, and the DK starting-zone leash reverts every teleport out of it: `.go xyz 593.956 -3581.68
0.984246 1594` **and** `.go xyz -8842 626 94 0` both left her on map 609

```
2026-10-08_05:13:29 Command: go xyz 593.956 -3581.68 0.984246 1594 [Player: Chana … Map: 609 (Ebon Hold) Area: 4342 (Acherus: The Ebon Hold) …]
2026-10-08_05:14:17 Command: gps [Player: Chana … X: 2413.8528 Y: -5621.6577 Z: 376.80643 Map: 609 …]
2026-10-08_05:14:44 Command: go xyz -8842 626 94 0 [Player: Chana … Map: 609 (Ebon Hold) …]
```

with the client printing *"Until you've escaped The Lich King's grasp, you cannot leave this place!"*.
Both captures are Acherus's "Hall of Command" — the area text the frames carry — and are pixel-for-pixel
the same room as the control capture in the observation slice.

The spawn block itself **does** populate and render, verified the same day on a session actually inside
the instance (`docs/evidence/358-motherlode-observation/EVIDENCE.md`, branch `slice/mlobs358`, now in
`bots`):

- `.list creature 137716 10` returned all three 137716 rows in the **live** form — `70033281 - [Bottom
  Feeder X:593.955994 Y:-3581.679932 Z:0.984246 MapId:1594] Creature-0-1-1594-0-137716-0000000001 *` —
  which `cs_list.cpp` prints only when the player's own map holds the spawn, while the map-0 control
  entry `239630` printed the DB-row form in the same session;
- the client's own `/run print(UnitGUID('target'))` = `Creature-0-1-1594-0-137716-…`, the target frame
  read `40 Bottom Feeder`, and `.npc info` returned creature fields at two positions ~100 s apart (the
  row wanders, `wander_distance = 10`), with model and nameplate rendered in the capture.

So the "why did the arrival room look empty" question is answered: guid 70033281's row is byte-identical
to the `.go` coordinate used here, i.e. the creature sat inside the character model / behind the camera,
and Tab only targets enemies. `AreaTable 9729` reads `Platinum Sands / The MOTHERLOLE!! / map 1594`.

`GM.log` for the working session (`Rayna`, no leash): `… Command: gps [Player: Rayna … X: 593.956 Y:
-3581.68 Z: 0.9607629 Map: 1594 (The MOTHERLOLE!!) Area: 9729 (Platinum Sands) Zone: The MOTHERLOLE!! …]`.
