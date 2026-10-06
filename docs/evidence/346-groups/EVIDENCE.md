# Item 346 phase 2 · warband groups — acceptance evidence

Slice `slice346-groups`, branch `slice/slice346-groups` @ **`52b3f49f63`** (single realm, no config key).
Client: the slice's headless client, game account **1** (`test@test`), its five characters.

Fixture account-1 characters (`characters.characters`):

| guid | name | level/class |
|---|---|---|
| 1 | Chana | 9 Death Knight |
| 2 | Amelia | 17 Paladin |
| 3 | Kath | 10 Evoker |
| 4 | Andra | 90 Paladin |
| 8 | Rayna | 10 Warrior |

## Deployment note: the banner revision is stale, the phase-2 code is live

`./stack.sh status` prints `TrinityCore rev. 9a94b35b5559+ 2026-10-06 00:37:41 -0700 (slice/slice346-groups branch)`.
`9a94b35b55591…` resolves to the **phase-1** commit (*Item 346 slice 1: character-selection extras*), so the
banner does **not** name `52b3f49f63`. Cause: the revision string is baked into `<stack>/build/revision_data.h`
at cmake-configure time (file mtime 00:46) and the incremental dev-loop relink does not regenerate it; the
relinked `deploy/worldserver` is newer (mtime **2026-10-06 01:22**, 53 182 736 bytes) than the commit
(01:32:20), i.e. it was built from the then-uncommitted phase-2 tree that the 01:32 commit records
(worktree `git status` clean).

That the **running** process carries phase 2 is not inferred from the banner but proved functionally:
the process issues the phase-2-only statements at runtime (SqlDetail below) and it wrote auth rows through
the new `CMSG_SETUP_WARBAND_GROUPS` handler. No rebuild was performed (per the task).

---

## 1. The migration is applied — **VERIFIED**

Worldserver updater, `logs/worldserver/Server.log`, verbatim:

```
Updating Auth database...
>> Applying update "2026_10_06_01_auth_warband_groups.sql" '483C8E3'...
mysql: [Warning] Using a password on the command line interface can be insecure.
>> Applied 1 query. Containing 19 new and 0 archived updates.
Updating Character database...
```

`auth.updates` (the slice's own auth DB), verbatim:

```
name                                            hash                                              state      timestamp            speed
2026_10_06_01_auth_warband_groups.sql           483C8E35EAEBE34451F3811446E7ECD959D14792          RELEASED   2026-10-06 08:22:36  34
```

`SHOW CREATE TABLE` (slice's own auth DB), verbatim:

```sql
CREATE TABLE `account_warband_groups` (
  `id` bigint unsigned NOT NULL,
  `accountId` int unsigned NOT NULL,
  `realmId` int unsigned NOT NULL DEFAULT '1',
  `orderIndex` tinyint unsigned NOT NULL,
  `name` varchar(257) COLLATE utf8mb4_unicode_ci NOT NULL,
  `warbandSceneId` int unsigned NOT NULL DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`accountId`,`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci

CREATE TABLE `account_warband_group_members` (
  `accountId` int unsigned NOT NULL,
  `realmId` int unsigned NOT NULL DEFAULT '1',
  `groupId` bigint unsigned NOT NULL,
  `characterGuid` bigint unsigned NOT NULL,
  `placementId` int unsigned NOT NULL,
  `type` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`accountId`,`groupId`,`characterGuid`),
  CONSTRAINT `fk_warband_group` FOREIGN KEY (`accountId`, `groupId`) REFERENCES `account_warband_groups` (`accountId`, `id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
```

Row counts (after this evidence run): `account_warband_groups` **2**, `account_warband_group_members` **5**.

---

## 2. The load path on the client — **VERIFIED** (group headers drawn from server data)

### 2a. Fixture, verbatim (auth DB of the slice)

Baseline before any fixture: only the port's own default group, rows written by the worldserver itself
(`INSERT INTO account_warband_groups (id, accountId, orderIndex, name, warbandSceneId, flags) VALUES
(1, 1, 0, 'Favorites', 1, 1) ON DUPLICATE KEY UPDATE id = id` — SqlDetail 32047) plus four member rows the
client had synced.

Fixture 1 (the one whose capture is committed as the `Alts` header):

```sql
DELETE FROM account_warband_group_members WHERE accountId = 1;
DELETE FROM account_warband_groups WHERE accountId = 1;
INSERT INTO account_warband_groups (id, accountId, realmId, orderIndex, name, warbandSceneId, flags)
  VALUES (1, 1, 1, 0, 'Favorites', 1, 1),
         (2, 1, 1, 1, 'Alts',      1, 0);
INSERT INTO account_warband_group_members (accountId, realmId, groupId, characterGuid, placementId, type)
  VALUES (1, 1, 1, 1, 1, 0),   -- Favorites: guid 1  (Chana)
         (1, 1, 1, 8, 4, 0),   -- Favorites: guid 8  (Rayna)
         (1, 1, 2, 2, 2, 0),   -- Alts:      guid 2  (Amelia)
         (1, 1, 2, 4, 6, 0);   -- Alts:      guid 4  (Andra)
```

Fixture 2 (the discriminating re-run, inverted membership):

```sql
DELETE FROM account_warband_group_members WHERE accountId = 1;
DELETE FROM account_warband_groups WHERE accountId = 1;
INSERT INTO account_warband_groups (id, accountId, realmId, orderIndex, name, warbandSceneId, flags)
  VALUES (1, 1, 1, 0, 'Favorites', 1, 1),
         (2, 1, 1, 1, 'Alts',      1, 0);
INSERT INTO account_warband_group_members (accountId, realmId, groupId, characterGuid, placementId, type)
  VALUES (1, 1, 1, 3, 1, 0),                                       -- Favorites: guid 3 (Kath)
         (1, 1, 2, 1, 1, 0), (1, 1, 2, 2, 2, 0),
         (1, 1, 2, 4, 3, 0), (1, 1, 2, 8, 4, 0);                   -- Alts: guids 1,2,4,8
```

### 2b. Capture steps (exact)

```sh
# fixture 1 applied with `wow_stack op=db slice=slice346-groups database=auth`, then:
./client.sh slice346-groups restart                        # a fresh CMSG_ENUM_CHARACTERS
./client.sh slice346-groups launch --no-harness --wait 150 # the prefix is already patched past the launcher gate
./client.sh slice346-groups shot --name post-fixture-alts  # -> Favorites + 4 rows, second group below the fold
./client.sh slice346-groups click 1229 143                 # the first group header's collapse grip
./client.sh slice346-groups shot --name collapse-favorites # -> Favorites (collapsed) + Alts (expanded)
```

### 2c. What the client drew

* `charsel-groups-baseline-prefixture.png` (01:35:33, before any fixture) — one header **Favorites** with
  rows Amelia, Rayna, Andra, Chana (Chana selected).
* `charsel-groups-favorites-only.png` / `-zoom.png` (01:37:01, fixture 1 + restart) — the same one visible
  header and the same four rows: the second group is **below the fold** (the panel's scrollbar thumb sits in
  the top half of its track; the thumb drag and the track's down-arrow produced no scroll, so the header was
  reached by collapsing instead).
* `charsel-groups-alts.png` / `-zoom.png` (01:39:46, after the collapse click) — the list panel now draws a
  **`Favorites`** header (collapsed) and a second **`Alts`** header (expanded) whose member row is
  **Kath · Level 10 Evoker · The Forbidden Reach**, and one empty slot below.
* `charsel-groups-inverted-fixture.png` / `-zoom.png` (01:41:28, fixture 2 + restart) — the panel draws
  **Favorites = Amelia, Rayna, Andra, Chana** again (see 2d).

**Verdict:** the header **`Alts`** exists in exactly one place in this world — the row this port's migration
created in `auth.account_warband_groups` — and the client drew it as a group header, so the character-select
group list is drawn from `EnumCharactersResult::WarbandGroups` as the server sends it, not synthesised.
The string also came back from the client in `CMSG_SETUP_WARBAND_GROUPS`
(`INSERT … VALUES (2, 1, 1, 'Alts', 1, 0)`, SqlDetail 33149 — only the server can have put that name in the
client's model). **Acceptance met.**

### 2d. Finding: the *membership* the client draws is client-owned, not the server's rows

Two independent fixtures disagreed about membership and the client drew and re-saved the **same** layout both
times:

| | server rows fixture 1 | server rows fixture 2 | client drew + re-saved (both runs) |
|---|---|---|---|
| Favorites | guids 1, 8 | guid 3 | guids **2, 8, 4, 1** |
| Alts | guids 2, 4 | guids 1, 2, 4, 8 | guid **3** |

The placements it wrote back are the ones it already had after the first run (Favorites
1,4,6,8; Alts 1), so run 2 was not derived from the run-2 fixture at all. The server side is not the cause:
`EnumCharactersResult::Write` emits `Size<uint32>(WarbandGroups)` and each group's
`Size<uint32>(Members)` + members (`CharacterPackets.cpp:437-440, 478, 498-499`), and the load path fills
those members from the two auth SELECTs, which ran for both enums (SqlDetail 33132/33133 and 33139/33140).
[INFERENCE] the warband UI keeps its own layout locally and pushes it back to the server on entering the
character list, so the server's member rows are replaced by it; the mechanism itself is not observable from
the server side and the client's Lua is not available. **So: the group list is verified end to end; the
member→group assignment is not, and a client-side layout exists that overrides it.**

### 2e. The same layout survives deleting *both* stores, and the stores are mirrors of one blob

The client's layout also lives outside the auth tables, in the account-wide data blob: the local file
`client/_retail_/WTF/Account/1#1/character-list-order.txt` and its server mirror
`characters.account_data` `type = 16` hold the byte-identical blob

```
Version: 2
0 1-00000002 1
0 1-00000008 2
0 1-00000004 3
0 1-00000001 4
0 1-00000003 5
```

(characters `2, 8, 4, 1, 3` — the order the list draws them in — with 1..5). Two further runs:

* `DELETE FROM characters.account_data WHERE accountId = 1 AND type = 16` (verified 0 rows left) + fixture 1
  + restart (`exp-cleared-localblob`) — the client still drew its own layout.
* then the local file removed **and** the container restarted so nothing could rewrite it, **and** the
  `account_data` row verified gone, fixture 1 re-applied (`exp-clean-alts`, capture
  `charsel-groups-local-state-cleared.png` / `-zoom.png`) — the panel again drew
  **Favorites = Amelia, Rayna, Andra, Chana**, re-created `character-list-order.txt` with the same
  content, re-uploaded the `account_data` row (`time 1791276516`) and re-saved the same auth rows.

So the layout is not a mirrored server value the client reads back — the client **derives** it. [INFERENCE]
the rule looks like "characters in list order, the first group's scene taking the first four, the fifth
spilling into the second group"; the blob's leading field is `0` for all five entries, so it does not record
the group ids the panel drew. Untested explanations for why the server's member rows are ignored: the client
fills a group's scene slots itself and only persists explicit user moves, and/or `flags = 1` marks the
default group as the auto-populated one. Neither was proven within this run's budget.

Environment note (not a port effect): after two rapid `./client.sh restart`s the client container came back
with 0 compositor globals and the launcher exited before login; a second restart restored it (48 globals, a
seat and both input devices) and the launch then reached the character list normally.

### 2f. Two further negative experiments (and one by-product)

* **Distinct scenes.** Fixture 3 = fixture 1 but with `Alts.warbandSceneId = 2` instead of the shared `1`
  (`charsel-groups-scene2-test.png` / `-zoom.png`) — the panel still drew its own membership.
  **By-product:** the client rewrote what it received — the saved row is
  `(2, 1, 1, 'Alts', warbandSceneId = 29, 0)` and Kath's member row `placementId = 148`. So the client
  substitutes its own scene/placement when the ones it was sent are not ones it knows, and the handler
  accepted `29` (`sWarbandSceneStore.LookupEntry(29)` passes — no `invalid WarbandSceneID` line in
  `Server.log`): **scene id 2 is not in the client's `WarbandScene.db2`**, 29 is.
* **Moving a row.** `move 1050 232` (the Kath row) → `button left press` → `move 990 155`
  (the `Favorites` header) → `release` only selected the row (gold highlight,
  `charsel-groups-row-drag-attempt.png`); no move, no save. The management UI is reachable (headers
  collapse/expand, rows select) but the available pointer input did not move a character between groups
  within this run's budget.

---

## 3. The save path — **EXERCISED** (client-initiated); the create/rename/move UI was **NOT** driven

`CMSG_SETUP_WARBAND_GROUPS` is handled by `WorldSession::HandleSetupWarbandGroups`, which is the **only**
code in the tree that uses `LOGIN_DEL_ACCOUNT_WARBAND_GROUPS`
(`grep LOGIN_DEL_ACCOUNT_WARBAND_GROUPS src/` → declaration `LoginDatabase.h:189`, preparation
`LoginDatabase.cpp:209`, use `CharacterHandler.cpp:780`), and its shape is delete-all-then-insert-all.
Two such transactions exist in this slice's `SqlDetail.log`, verbatim:

```
32064|[0 ms] SQL(p): DELETE FROM account_warband_groups WHERE accountId = 1
32065|[0 ms] SQL(p): INSERT INTO account_warband_groups (id, accountId, orderIndex, name, warbandSceneId, flags) VALUES (1, 1, 0, 'Favorites', 1, 1)
32066|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 2, 1, 0)
32067|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 8, 4, 0)
32068|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 4, 6, 0)
32069|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 1, 8, 0)
32070|[0 ms] SQL: COMMIT
```

```
33143|[0 ms] SQL(p): DELETE FROM account_warband_groups WHERE accountId = 1
33144|[0 ms] SQL(p): INSERT INTO account_warband_groups (id, accountId, orderIndex, name, warbandSceneId, flags) VALUES (1, 1, 0, 'Favorites', 1, 1)
33145|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 2, 1, 0)
33146|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 8, 4, 0)
33147|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 4, 6, 0)
33148|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 1, 1, 8, 0)
33149|[0 ms] SQL(p): INSERT INTO account_warband_groups (id, accountId, orderIndex, name, warbandSceneId, flags) VALUES (2, 1, 1, 'Alts', 1, 0)
33150|[0 ms] SQL(p): INSERT INTO account_warband_group_members (accountId, groupId, characterGuid, placementId, type) VALUES (1, 2, 3, 1, 0)
```

Both fire immediately after an enumeration's group SELECTs (32053/32054 in the previous session's run,
33132-33140 in this one), i.e. the client sends the packet when it enters the character list, and line 33149
shows the name the server had just sent. The member guids written are all account-1 characters, which is
what the handler's `_legitCharacters` filter allows. **Verdict:** the packet → handler → auth-rows path is
exercised end to end by the client's own sync. Creating, renaming or moving a group/character through the
management UI was **not** driven — the only UI input made here was the collapse grip at (1229,143), which
produced no save (the last warband transaction in the log remains 33150). The save path is therefore not
asserted beyond what those two transactions show.

---

## 4. `Missing name` count = 0 — **VERIFIED**

`wow_stack op=logs slice=slice346-groups grep="Missing name" match=count` over the whole
`logs/worldserver/Server.log` (15 866 lines, covering the phase-2 boot at 01:22 through the end of this run):

```
0	Missing name
```

The port adds no `Bot.*`/config key (the commit's diff adds none), so 0 is the expected count and the check
that it stayed true.

---

## Files in this directory

| file | what it is |
|---|---|
| `charsel-groups-baseline-prefixture.png` | 01:35:33 — before any fixture: one `Favorites` header, four rows |
| `charsel-groups-favorites-only.png` / `-zoom.png` | 01:37:01 — fixture 1 loaded: same visible header; `Alts` below the fold |
| `charsel-groups-alts.png` / `-zoom.png` | 01:39:46 — **`Favorites` (collapsed) + `Alts` header + Kath row** ← headline acceptance |
| `charsel-groups-inverted-fixture.png` / `-zoom.png` | 01:41:28 — fixture 2 loaded: the client again draws its own membership |
| `charsel-groups-local-state-cleared.png` / `-zoom.png` | 01:48:41 — both the local file and the `account_data` blob removed: the client re-derives the same membership |
| `charsel-groups-scene2-test.png` / `-zoom.png` | 01:50:49 — distinct scene ids: same client membership, plus the client's scene rewrite `2 → 29` |
| `charsel-groups-row-drag-attempt.png` | 01:49:49 — dragging the Kath row onto the `Favorites` header selects the row, moves nothing |

## Reproduce

```sh
./stack.sh status   slice346-groups         # worktree @ 52b3f49f63, containers up, prefix already patched
# fixture (see 2a) via: wow_stack op=db slice=slice346-groups database=auth query="…"
./client.sh slice346-groups restart && ./client.sh slice346-groups launch --no-harness --wait 150
./client.sh slice346-groups shot  --name <label>          # the PNG path is printed; read it
./client.sh slice346-groups click 1229 143                # collapse the first group header
```

Observation note: the client's PNGs are 1280x720 (1.2-1.5 MB) and are **not** readable whole by the
read tool (size guard); a `magick <png> -resize 640x360 -quality 62 /tmp/x.jpg` thumbnail (or a
`-crop … -resize 250%` zoom) renders fine. The client's per-run Wine prefix is untouched (it stays patched
past the launcher's Windows-version gate); no rebuild was run for this evidence.
