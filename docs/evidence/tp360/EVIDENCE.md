# Items 359 (Trading Post / Perks) + 360 (Delves) — SQL port

Slice `tp360`, branch `slice/tp360`, built from `bots` @ `d7aaa36afcf9`.
Source: `third-party-cores/stefalwow/` @ `33d5265bc037` (DoomcoreCustom fork), `sql/custom/`.

## What was delivered

Three idempotent migrations in the slice's tree (the only writable SQL stream for a slice —
the root `local_sql_fixes/` is shared with the **live** stack, so a slice may not write it):

| DB | id | file |
|---|---|---|
| world | `2026_10_09_01` | `sql/updates/world/master/2026_10_09_01_world_tradingpost_delves.sql` |
| characters | `2026_10_09_01` | `sql/updates/characters/master/2026_10_09_01_characters_tradingpost_clubfinder.sql` |
| hotfixes | `2026_10_09_01` | `sql/updates/hotfixes/master/2026_10_09_01_hotfixes_socialclub_perks_delves.sql` |

Every source file was ported verbatim unless listed under *Adaptations* below. The sources were
merged per database (one migration each) rather than copied one-to-one, so overlapping statements
(`_toReview.sql` vs `AtalAman_setup.sql` / `TheShadowEnclave_setup.sql`) apply once in one boot.

## ID allocation

`wow-sql-migration next --stack tp360 --tree stacks/active/tp360/tree --db <db> --stream tree --slug <slug>`:

```
2026_10_09_01_world_tradingpost_delves.sql
target: stacks/active/tp360/tree/sql/updates/world/master/2026_10_09_01_world_tradingpost_delves.sql
2026_10_09_01_characters_tradingpost_clubfinder.sql
target: stacks/active/tp360/tree/sql/updates/characters/master/2026_10_09_01_characters_tradingpost_clubfinder.sql
2026_10_09_01_hotfixes_socialclub_perks_delves.sql
target: stacks/active/tp360/tree/sql/updates/hotfixes/master/2026_10_09_01_hotfixes_socialclub_perks_delves.sql
```

## Verification

### 1. Stream safety check (after apply)

`wow-sql-migration check --stack tp360 --tree stacks/active/tp360/tree`

```
world files=191 applied=191 pending=0 newest=2026_10_09_01_world_tradingpost_delves.sql
characters files=64 applied=64 pending=0 newest=2026_10_09_01_characters_tradingpost_clubfinder.sql
auth files=23 applied=23 pending=0 newest=2026_10_08_02_auth_bot_navlinks_command.sql
hotfixes files=5 applied=5 pending=0 newest=2026_10_09_01_hotfixes_socialclub_perks_delves.sql
verdict: ok
```

### 2. The real updater recorded all three (slice DB)

Applied by `./dev-loop.sh --stack tp360 --sql` (restart; the tree's `sql/` is bind-mounted
read-only). `SELECT ... FROM <db>.updates`:

```
world	2026_10_09_01_world_tradingpost_delves.sql	RELEASED
characters	2026_10_09_01_characters_tradingpost_clubfinder.sql	RELEASED
hotfixes	2026_10_09_01_hotfixes_socialclub_perks_delves.sql	RELEASED
```

`tools/observe/observe tp360 snapshot`:

```
readiness: ready (World initialized)
binary: TrinityCore rev. d7aaa36afcf9 2026-10-09 11:48:40 -0700 (bots branch) (Linux, x86_64, Release, Static)
bots: 2 bots online
migrations: world=2026_10_09_01_world_tradingpost_delves.sql characters=2026_10_09_01_characters_tradingpost_clubfinder.sql auth=2026_10_08_02_auth_bot_navlinks_command.sql hotfixes=2026_10_09_01_hotfixes_socialclub_perks_delves.sql
```

### 3. Boot log is free of table / block-guid errors

`tools/observe/observe tp360 logs --since-boot --grep 'DBErrors|ERROR|Table' --match count`:

```
0	DBErrors
0	ERROR
4	Table
```

The four `Table` hits are info lines only (`Initialized 14 GameTables`, `Loading Skill Discovery
Table...`, `Loading Skill Extra Item Table...`, `Loading Skill Perfection Data Table...`).

`DBErrors.log` is regenerated per boot: 3514 lines before the change, 3533 after (+19). Every
one of the 19 new lines was classified (none names a **new** table, a column, or a block guid):

* 17 × `Script '<name>' is referenced by the database, but does not exist in the core!` — the
  DoomcoreCustom C++ scripts are deliberately **not** ported (see *C++ still needed*). Names:
  `npc_enter_delve`, `npc_perks_program_vendor`, `npc_fleek`, `npc_hexbound_ritualist`,
  `npc_consumption_of_nalorakk`, `npc_spiritflayer_jinma`, `npc_leave_o_bot`,
  `npc_lord_antenorian`, `npc_darkcaller`, `npc_void_focus_se`, `npc_valeera_companion`,
  `go_perks_collectors_cache`, `go_leave_delve`, `go_delve_campfire`, `npc_delvers_supplies`,
  `instance_atal_aman_delve`, `instance_shadow_enclave_delve`.
* 2 × value-level errors on the **existing** `gossip_menu_addon` table (not a new table):
  ```
  Table gossip_menu_addon: ID 39751 is using non-existing LfgDungeonsID 3025
  Table gossip_menu_addon: ID 40277 is using non-existing LfgDungeonsID 3069
  ```
  The fork's LFG dungeon ids (Atal'Aman / Shadow Enclave) are not in this core's
  `LFGDungeons` store; the rows are inert here and were kept verbatim.

No `Unknown column`, no `Table '…' doesn't exist`, no `duplicate`/`Duplicate entry`, no
`block guid`/orphan-guid line was added.

### 4. Tables exist and the catalogue is populated

`information_schema.tables` (characters):

```
character_perks_completed_milestones
character_perks_currency
character_perks_frozen
character_perks_purchases
club_finder_application
club_finder_posting
club_member_mention
club_mention_view_marker
club_message
club_stream_view_marker
guild_rename
```

`information_schema.tables` (hotfixes): `chat_profanity`, `chat_profanity_locale`,
`delves_season`, `delves_season_x_spell`, `guild_tabard_background`, `guild_tabard_border`,
`guild_tabard_emblem`, `player_companion_info`, `player_companion_info_locale`, plus the
`perks_activity_*`, `perks_ui_theme`, `perks_vendor_*` set. `information_schema.tables` (world):
`perks_vendor_items`, `perks_monthly_rotation`, `perks_activity_intervals`,
`perks_current_activities`.

Row counts / key rows:

```
world.perks_vendor_items	8
world.perks_monthly_rotation	6
world.perks_activity_intervals	8
world.perks_current_activities	74
hotfixes.delves_season	4
hotfixes.player_companion_info	5
characters.character_perks_currency	0   -- empty, schema created
world.creature_questender(185468)	1   -- Tour the Trading Post (66858)
world.world_state(delve ids)	13
```

The delve map registration is present:

```
2952	0	instance_shadow_enclave_delve
2962	0	instance_atal_aman_delve
2952	208	3154	3154
2962	208	3147	3147
```

## Adaptations

1. **Merged, not one file each.** The 10 source files became 3 migrations (one per DB), so the
   overlapping statements in `_toReview.sql` and the two `*_setup.sql` files run once.
2. **`perks_monthly_rotation` made idempotent.** The source used a bare multi-row `INSERT` into an
   `AUTO_INCREMENT` table, which duplicated rows on re-apply. A
   `DELETE FROM perks_monthly_rotation WHERE month_start = 1772377200 AND month_end = 1798642800;`
   guard was added before the insert.
3. **`ALTER TABLE guild ADD flags` made idempotent.** Wrapped in an `information_schema.COLUMNS`
   check + `PREPARE`/`EXECUTE` (`DO 0` when the column already exists); MySQL 8 has no
   `ADD COLUMN IF NOT EXISTS`. The `guild` table in this core had no `flags` column, so it is added.
4. **Spiritpaw Cage guarded.** `gameobject_template_addon` for entry `579108` is inserted only when
   the GO template exists (`INSERT ... SELECT ... WHERE EXISTS (...)`), because `579108` is absent
   from this core's TDB; the sibling `UPDATE gameobject_template ... WHERE entry = 579108` is a
   no-op. `go_spiritpaw_cage` is therefore not referenced and produces no script error.
5. **ScriptName values kept verbatim** (they are the fork's data), which yields the 17
   missing-script DBErrors lines above. Stripping them would silently lose the future C++ hook-up.
6. **`spell_script_names` insert left commented** exactly as in the source; only the source's
   `DELETE FROM spell_script_names WHERE ScriptName = 'spell_delve_entry'` is kept.
7. **Skipped `world/Delves/AtalAman/AtalAman_spawns.sql` (69 KB)** as instructed — a creature/GO
   spawn pack that `tools/tdb-port` can derive from the mine; it is the file that would carry the
   block guids, so skipping it is also what keeps the boot free of block-guid errors.

## C++ still needed (not ported, per the brief)

Fork sources that must land on the `bots` branch for these tables to do anything:

* `third-party-cores/stefalwow/src/server/scripts/Custom/DoomcoreCustom/Delves/DelveSystem.cpp`
  (`npc_enter_delve`, `go_delve_campfire`, `npc_delvers_supplies`, `npc_leave_o_bot`,
  `spell_delve_entry`)
* `.../Delves/AtalAmanDelve.cpp` (`instance_atal_aman_delve`, `npc_fleek`,
  `npc_hexbound_ritualist`, `npc_consumption_of_nalorakk`, `npc_spiritflayer_jinma`,
  `go_spiritpaw_cage`, `go_leave_delve`)
* `.../Delves/ShadowEnclaveDelve.cpp` (`instance_shadow_enclave_delve`, `npc_lord_antenorian`,
  `npc_darkcaller`, `npc_void_focus_se`, `npc_valeera_companion`)
* `.../PerksProgram/npc_perks_program_vendor.cpp` (`npc_perks_program_vendor`,
  `go_perks_collectors_cache`)
* `.../custom_script_loader.cpp` — the `AddSC_*` registrations
* SocialClub character side: `src/server/game/Guilds/ClubFinderMgr.cpp`,
  `src/server/game/Clubs/ClubStreamHistoryMgr.{h,cpp}`, `GuildRenameMgr.h`, `Guild.cpp`
* Hotfix DB2 loaders so the `perks_vendor_item` / `delves_season` / `player_companion_info` /
  `chat_profanity` / `guild_tabard_*` tables are read (this core has the DB2 metadata but only
  registers hotfix SELECTs for `perks_activity`/`perks_activity_locale`).

## Not done

* `AtalAman_spawns.sql` not ported (deliberate).
* No C++ ported (deliberate).
* The delve maps have no spawns yet, so they register (`instance_template`/`scenarios`) but do not
  "populate" with creatures until either the spawn pack is derived or the C++ lands.
