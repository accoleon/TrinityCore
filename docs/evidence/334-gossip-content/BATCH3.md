# Item 334 batch 3 — the 30 missing `npc_text` rows behind the `gossip_menu` TextID rejections

Slice `334-gossip-b3` (branch `slice/334-gossip-b3`), binary `TrinityCore rev. 6cc4893148fb`
(bots tip — **SQL only**, no code change), migration
`sql/updates/world/master/2026_10_02_10_world_gossip_npctext.sql`. A-arm = the slice's first boot
(batches 1 and 2 applied, batch 3 absent); B-arm = the restart after the **real updater** applied
batch 3 (`updates` row read back: `SELECT COUNT(*) FROM updates WHERE
name='2026_10_02_10_world_gossip_npctext.sql'` = 1). Both boots reach
`World initialized in 0 minutes 9 seconds`; each boot writes its own `SqlDetail.log` (17
`MySQL client library` banners in each arm), so the two arms are counted independently.

This closes the residual named in `BATCH2.md` §5: *"missing texts: 30 distinct `TextID`s with no
`npc_text` row"*.

## 1. Source and why it is build-compatible

`third-party-cores/stefalwow/sql/custom/world/Misc/0000_00_00_01_NpcText.sql` — the same local
retail-sniff store item 332 used for the hub's gossip/vendor content (its `gossip_menu` /
`npc_vendor` rows are already live and were client-verified).

* **Schema is byte-identical to ours.** The store's `npc_text` and `third-party-cores/stefalwow/
  sql/base/dev/world_database.sql` both define the grouped 18-column tuple
  `ID, Probability0..7, BroadcastTextID0..7, VerifiedBuild`, and `SHOW COLUMNS FROM npc_text` on
  the slice clone matches. The store therefore decodes directly: `P0 = 1`, `BT0 = <id>` — the
  store's own random-pick convention (e.g. its rows 25017 and 30513 use the same shape).
* **Two of its broadcast ids already resolve live**, which is the validity signal:

  | live `npc_text` row | `BroadcastTextID0` | `VerifiedBuild` |
  |---|---|---|
  | 2638 | 4957 | -15211 |
  | 15377 | 38483 | -15595 |

  Our 14 rows with `4957` copy the **same** `-15211`, and `15442` copies `38483` with the store's
  `26972`; both ids are already delivered to clients by live menus.
* **Pure inserts, no collision**: `SELECT COUNT(*) FROM npc_text WHERE ID IN (<the 30 ids>)` = **0**
  on the slice clone of the live schema (re-verified before writing). 12.x has no server-side
  `broadcast_text` table (the client resolves BroadcastText from its own DB2), and
  `dev-tools/wowdb2` cannot read BroadcastText records, so the *wording* is not checkable on the
  server side — §3 is the real proof.

The migration `DELETE`s the 30 ids first (free, since none exist), then `INSERT`s the 30 tuples
verbatim from that file. One migration, one `INSERT` block.

## 2. Per-row witness table

`src` = line in `Misc/0000_00_00_01_NpcText.sql`; `BT0` = `BroadcastTextID0`; menus/creatures are the
live values read from the slice DB. **"menu new"** = the menu had *no* other accepted
`gossip_menu` row before batch 3 (the other 16 menus already loaded through a different `TextID`,
shown in the last column), so only 15 of the 31 rows below make a menu newly loadable.

| TextID | BT0 | VB | src | MenuID(s) | creature(s) | menu new? (other loadable TextID(s)) |
|---|---|---|---|---|---|---|
| 2368 | 4957 | -15211 | 60 | 1964 | 7854 | **yes** |
| 5935 | 4957 | -15211 | 61 | 4861 | 6766 | no (5933, 5934) |
| 10278 | 4957 | -15211 | 64 | 8073, 8257 | 30231, 144063, 20120 | no (7642, 9979) |
| 11596 | 4957 | -15211 | 66 | 8881 | 24024 | **yes** |
| 11907 | 4957 | -15211 | 69 | 8927 | 24001 | **yes** |
| 13578 | 4957 | -15211 | 71 | 9829 | 29670, 29675, 32620, 32621 | no (13577) |
| 14699 | 4957 | -15211 | 72 | 10620 | 35126 | no (14697) |
| 14725 | 4957 | -15211 | 73 | 10632 | 35207 | **yes** |
| 14726 | 4957 | -15211 | 74 | 10633 | 35209 | **yes** |
| 14727 | 4957 | -15211 | 75 | 10634 | 35210 | **yes** |
| 14732 | 4957 | -15211 | 76 | 10636 | 35238 | **yes** |
| 14932 | 4957 | -15211 | 77 | 10771 | 5395 | **yes** |
| 16157 | 4957 | -15211 | 81 | 11573 | 3411 | **yes** |
| 16528 | 4957 | -15211 | 82 | 11788 | 2153 | **yes** |
| 15442 | 38483 | 26972 | 3009 | 11061 | 38553 | no (15377) |
| 15537 | 2872 | 26972 | 3010 | 11158 | 39084 | no (15530, 15539) |
| 15538 | 2872 | 26972 | 3011 | 11158 | 39084 | no (as above) |
| 16447 | 2872 | 26972 | 3014 | 11704 | 43187 | **yes** |
| 16558 | 2872 | 26972 | 3015 | 11809 | 44158 | no (16559) |
| 17625 | 2872 | 26972 | 3018 | 12548 | 50041 | no (17626) |
| 17676 | 2872 | 26972 | 3019 | 12568 | 50270 | **yes** |
| 61284 | 2872 | 26972 | 3027 | 13816 | 61724 | **yes** |
| 133574 | 2872 | 26972 | 3028 | 21307 | 121235 | no (32364) |
| 133576 | 2872 | 26972 | 3029 | 21307 | 121235 | no (as above) |
| 160710 | 2872 | 26972 | 3030 | 23171 | 142609 | no (35844) |
| 160740 | 2872 | 26972 | 3031 | 23172 | 142634 | no (35846) |
| 201865 | 2872 | 26972 | 3032 | 24885 | 156800, 167429 | no (41368) |
| 233159 | 2872 | 26972 | 3033 | 30243 | 215258, 219043, 219048, 235626 | no (600099) |
| 16330 | 42896 | 27547 | 130 | 11672 | 42953 | **yes** |
| 16954 | 46115 | 25961 | 1256 | 12078 | 44652 | **yes** |

Broadcast-id census of the 30 rows: `4957` ×14, `2872` ×13, `38483` ×1, `42896` ×1, `46115` ×1.

## 3. A/B

Both arms counted with the same commands; `what=worldserver` logs are the slice's own
(`stacks/active/334-gossip-b3/logs/worldserver/`).

| counter (source) | A-arm | B-arm | Δ | accounting |
|---|---|---|---|---|
| `Table gossip_menu: ID … is using non-existing TextID …` (SqlDetail) | **69** | **38** | **−31** | the 31 `gossip_menu` rows whose `TextID` is one of the 30 |
| `[aggregated] gossip_menu` (DBErrors) | 68 occ | 37 occ | −31 | same 31 rows |
| `>> Loaded … npc texts` (Server.log) | 15454 | **15484** | +30 | 30 new `npc_text` rows |
| `>> Loaded … gossip_menu IDs` (Server.log) | 12307 | **12338** | +31 | `_gossipMenusStore` is keyed per accepted row, so 31 new rows |
| `creature_template_gossip has gossip definitions …` (SqlDetail) | **827** | **812** | **−15** | the 15 links whose menu had no other accepted row |
| `[aggregated] creature_template_gossip` (DBErrors) | 826 occ | 811 occ | −15 | same 15 links |
| `>> Loaded … creature template gossip menus` (Server.log) | 6673 | **6688** | +15 | same 15 links |
| class B `has npcflag UNIT_NPC_FLAG_GOSSIP, but gossip menu is unassigned.` (SqlDetail) | **3163** | **3148** | **−15** | same 15 creatures (`npcflag & 1` after their only menu loads) |
| `World initialized` | yes | yes | — | B-arm: `in 0 minutes 9 seconds` |
| `MySQL client library` banners (boot marker) | 17 | 17 | — | one truncated `SqlDetail.log` per boot |

The A-arm **rejection, family and census** counters (69 / 68 / 826 / 827 / 3163) were measured
directly on this slice's first boot. The A-arm **`Loaded`** values are batch 2's B-arm
(`BATCH2.md` §4: 15454 / 12307 / 6673) — the identical tree+DB state, confirmed by the four
directly-measured counters matching `BATCH2.md` §4 exactly; the B-arm here minus the deltas
(15484−30, 12338−31, 6688−15) reproduces them.

**Every unit of change is accounted for:**

* **30 new `npc_text` rows** → `Loaded npc texts` **+30**.
* Those 30 `TextID`s sit on **31 `gossip_menu` rows** — `10278` on menus `8073`+`8257`, `15537`
  and `15538` both on `11158`, `133574` and `133576` both on `21307` — each previously rejected
  (`GetNpcText` null). All 31 become valid → rejection lines **−31**, `gossip_menu` family
  **−31**, `Loaded gossip_menu IDs` **+31**.
* **15** of those 31 rows are the **first** accepted row of their `MenuID`; the other **16** menus
  already had an accepted row with a different `TextID` (§2 last column), so those menus were
  already in `_gossipMenusStore` and their creature links were never rejected. The 15 newly
  non-empty menus → **15** `creature_template_gossip` links become valid → ctg lines **−15**,
  ctg family **−15**, `Loaded creature template gossip menus` **+15**.
* Those 15 links are one per creature, each creature's only link, all with the GOSSIP bit
  (`7854, 24024, 24001, 35207, 35209, 35210, 35238, 5395, 3411, 2153, 43187, 50270, 61724, 42953,
  44652`) → class B **−15**. (`38553` is linked to the *already* loadable menu `11061` and has
  `npcflag = 0`, so it was never class B.)

## 4. Client proof (P2)

The wording cannot be checked server-side (no `broadcast_text` table; `dev-tools/wowdb2` cannot
resolve BroadcastText), so it was read in the slice's own client (12.1.0.69933, account
`test@test`, character `Amelia`, Human level 17 — Alliance).

Target: creature **2153 Terl Arakor** (faction 123 → `FactionGroup 2` = Alliance side, so
interactable), whose only menu is **11788** — a menu batch 3 made loadable, and whose only
`TextID` is **16528** (→ `BroadcastTextID0 = 4957`). Commands (account has GM level 3):

1. `.go xyz -3286.55 -1523.95 9.22938 0` (chat, client-side GM command)
2. `/target Terl Arakor`
3. `/run SetBinding('F','INTERACTTARGET')` then key `F` (the client has keyboard input only)

Screenshot: **`docs/evidence/334-gossip-content/batch3-terl-arakor-gossip-2153.png`**
(1280x720, sha256 `dafd2707600f430c06079a71a29b2490a4274cb76387cb16d8684e2bec4083d1`). The gossip
window is open and renders:

> **Welcome to Stonemaul Hold, brave paladin.  How may I assist you this day?**

with a `Goodbye` option. Because menu `11788`'s only `TextID` is `16528`, this non-empty body
proves the server resolved `npc_text 16528` and sent its `BroadcastTextID 4957`, which the client
resolved from its DB2. In the A-arm that row was rejected (it is line 1 of the rejection list:
`Table gossip_menu: ID 11788 is using non-existing TextID 16528`), so `SendPreparedGossip` could
only fall back to `DEFAULT_GOSSIP_MESSAGE` with `BroadcastTextID = 0` — an empty frame.

## 5. P3 — `npc_text` 8332 (menu 7070 → 16012 Mokvar) and 13157 (menu 9690 → 26664 Kurzel)

**Blocked: no loadable replacement exists in the sniff store.** Both rows exist live with
`Probability0 = 0` and every `BroadcastTextID = 0`, so the loader zeroes them and their menus
(7070, 9690) are rejected (both are in the A-arm rejection list at lines 4 and 18). Searched, and
found nothing to cite as a witness:

* `Misc/0000_00_00_01_GossipMenu.sql` — no row for menu 7070 or 9690 (only substring hits `37070`,
  `27070`).
* `Misc/0000_00_00_01_NpcText.sql` — no row for `npc_text` 8332 or 13157.
* `TextsGossipStrings/0000_00_00_gossip_menu.sql` — only new 3-column menus (31704, 37653, …); no
  7070/9690.
* `TextsGossipStrings/0000_00_00_npc_text.sql` — only ids `16777216..16777392` (menus 31704+).
* Whole store grep for `8332` / `13157` in `third-party-cores/stefalwow/sql/custom/world/` — no
  `npc_text`/`gossip_menu` hit.
* The only historical row is `third-party-cores/stefalwow/sql/old/3.3.5a/TDB44_to_TDB45_updates/
  world/2012_01_04_15_world_gossip_menu.sql:19` — `INSERT INTO gossip_menu (entry,text_id) VALUES
  (9690,13157)` — i.e. it names the *same* unusable `TextID`, not a different one.

Nothing was changed for these two: the text → broadcast-id link needs a retail source (wowhead has
no `npc-text` pages and its NPC pages give wording but not the id).

## Reproducing the counts

```bash
L=stacks/active/334-gossip-b3/logs/worldserver
grep -c 'is using non-existing TextID'                     $L/SqlDetail.log   # 69 -> 38
grep -c 'creature_template_gossip has gossip definitions'  $L/SqlDetail.log   # 827 -> 812
grep -c 'gossip menu is unassigned'                        $L/SqlDetail.log   # 3163 -> 3148
awk '/aggregated.*(gossip_menu|creature_template_gossip)/' $L/DBErrors.log
grep -E 'Loaded [0-9]+ (npc texts|gossip_menu IDs|creature template gossip menus)' $L/Server.log
```
