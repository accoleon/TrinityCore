# Item 334 batch 4 — the headerless creature menus from the local retail sniff store

Slice `334-gossip-b4` (branch `slice/334-gossip-b4`), binary `TrinityCore rev. 05942a71c583` (bots
tip — **SQL only**, no code change), migration
`sql/updates/world/master/2026_10_02_11_world_gossip_headers.sql` (commit `82cc016f3a`).
A-arm = the slice's first boot (batches 1–3 applied, batch 4 absent); B-arm = the restart after the
**real updater** applied batch 4 (read back: `SELECT state FROM updates WHERE
name='2026_10_02_11_world_gossip_headers.sql'` = `RELEASED`; log line `>> Applying update
"2026_10_02_11_world_gossip_headers.sql" 'B2B7550'...`). Both boots reach
`World initialized`; each writes its own truncated `SqlDetail.log` (17 `MySQL client library`
banners per boot).

## 1. P1 — the exact needed set and its predicate

Measured on the slice's own clone of the live DB, before authoring:

* **M1** = `{MenuID : ∃ creature_template_gossip row} \ {MenuID : ∃ gossip_menu row}` — **771** menus.
  (`SELECT COUNT(DISTINCT ctg.MenuID) FROM creature_template_gossip ctg LEFT JOIN gossip_menu gm ON
  gm.MenuID=ctg.MenuID WHERE gm.MenuID IS NULL`.)
* **M2** = distinct `MenuID`s of the `gossip_menu` rows the loader rejects (`ObjectMgr::LoadGossipMenu`
  skips a row whose `GetNpcText(TextID)` is null, ObjectMgr.cpp:9595) — **37** distinct rows
  (the A-arm `SqlDetail` prints 38 occurrences over 37 distinct pairs; `DBErrors` family = 37).
* **Needed = M1 ∪ M2 = 808** (the two are disjoint: M2 menus have a row, M1 have none).
  `GetNpcText` is null either because the `npc_text` row is absent **or** because it was skipped for
  `probability sum 0` after the loader zeroes a slot whose `BroadcastTextID` is missing from the DB2
  (ObjectMgr.cpp:6327-6345) — the A-arm's `npctext` family (42, all `probability sum 0`, zero
  `non-existing BroadcastText`) is the exact skip list.

**Buckets by what the store can supply** (`header` = a `gossip_menu` row exists now or in the store;
`text` = the chosen `TextID` resolves from an already-loaded live `npc_text` row or from a store row;
`options` = the store has `gossip_menu_option` rows for the menu):

| bucket | rule | menus | ctg links | creatures |
|---|---|---|---|---|
| **a** | header + text + options | **0** | 0 | 0 |
| **b** | header + text, no options | **629** | 635 | 635 |
| **c** | header only (no resolving text) | **7** | 0 | 0 |
| **d** | nothing (no store header) | **172** | 176 | 176 |

Bucket **a = 0**: the store's option file (`TextsGossipStrings/0000_00_00_gossip_menu_option.sql`,
148 menus) is disjoint from the 808 needed menus — measured, not assumed. The store's 599 usable
headers all come from `Misc/0000_00_00_01_GossipMenu.sql`; 594 of them name a `TextID` that is
**already live** in our `npc_text` (the store link corroborates an existing row), 5 need a store
`npc_text` row, and the 30 fixed M2 menus need 24 store `npc_text` rows. Selection order was
live-text first, then store-text.

## 2. P2 — what the migration authors (bucket b only, 29 npc_text + 599 headers)

One migration, `DELETE` before `INSERT` (both tables' keys are absent live — verified: none of the
29 `npc_text` IDs is in `world.npc_text`; none of the 599 menus is in `world.gossip_menu`).
Every row is copied verbatim (numeric tuple) from the store paths quoted in the file header:

| piece | count | source |
|---|---|---|
| `gossip_menu` headers (`MenuID`,`TextID`,`VerifiedBuild`) | 599 | `third-party-cores/stefalwow/sql/custom/world/Misc/0000_00_00_01_GossipMenu.sql` |
| `npc_text` rows (18-col tuple) | 29 | `third-party-cores/stefalwow/sql/custom/world/Misc/0000_00_00_01_NpcText.sql` (all 29) |

Breakdown of the 599 headers: 594 carry a TextID already loaded live (0 new npc_text), 5 (menus
12754→17900, 13022→18293, 24514→155787, 23703→36865, 12054→12054) carry a store npc_text row.
The 29 npc_text rows cover those 5 plus the 24 rejected-text IDs of the 30 fixed M2 menus
(10955, 11694, 11696, 12588, 14289, 14569, 14638, 15299, 15554, 15608, 15609, 15917, 16665, 16952,
16953, 16955, 20031, 31558, 31560, 31561, 33891, 34185, 35378, 43674, 17900, 18293, 36865, 12054,
155787). No `gossip_menu_option` row was authored (bucket a = 0).

## 3. A/B — every unit of change accounted for

| counter (source) | A-arm | B-arm | Δ | accounting |
|---|---|---|---|---|
| `Table gossip_menu: ID … is using non-existing TextID` (SqlDetail, occurrences) | **38** | **8** | −30 | 30 of the 37 rejected rows now resolve (7 remain) |
| `[aggregated] gossip_menu` (DBErrors, distinct) | **37** | **7** | −30 | same 30 rows |
| `creature_template_gossip has gossip definitions` (SqlDetail) | **812** | **177** | −635 | the 635 ctg links whose menu became loadable |
| `[aggregated] creature_template_gossip` (DBErrors, occurrences) | **811** | **176** | −635 | same links |
| `>> Loaded … npc texts` | 15484 | **15513** | +29 | the 29 new `npc_text` rows |
| `>> Loaded … gossip_menu IDs` | 12338 | **12967** | +629 | 599 new headers + 30 previously-rejected rows now valid |
| `>> Loaded … creature template gossip menus` | 6688 | **7323** | +635 | the 635 newly-valid links |
| class A `has assigned gossip menu, but npcflag does not include GOSSIP` | **122** | **169** | +47 | 47 of the 635 creatures have no GOSSIP bit |
| class B `npcflag GOSSIP, but gossip menu is unassigned` | **1948** | **1559** | −389 | 588 of the 635 have the GOSSIP bit; **199 of those have a `creature_queststarter`/`creature_questender` relation and are therefore not reported** by the refined check → 389 |
| `[aggregated] npctext` | 42 | **42** | 0 | none of the 29 authored rows was skipped: every authored `BroadcastTextID` resolves in the DB2 |
| `gossip_menu` rows / distinct menus (DB) | 12375 / 10708 | 12974 / 11307 | +599 / +599 | the header insert |
| `npc_text` rows (DB) | 15526 | 15555 | +29 | the text insert |
| `World initialized` | yes | yes | — | B-arm `in 0 minutes 8 seconds` |
| `MySQL client library` banners | 17 | 17 | — | one truncated `SqlDetail.log` per boot |

The A-arm numbers reproduce the live boot census exactly (122 class A, 1948 class B, families
37 / 811 / 42). Every delta equals its causing row count; nothing else moved (the migration touches
only `gossip_menu` and `npc_text`).

## 4. P3 — in-client proof: **NOT obtained (blocked)**

Attempted per the batch-3 recipe on creature **45306 Chief Surgeon Gashweld** (Stormwind, Guid
314486, menu 12004 — one of the 599 authored headers): `.go xyz -8390.4 628.4 95.3 0` then
`/target Chief Surgeon Gashweld`. Verified through the client's own Lua printed to the chat frame and
read back by OCR of `client-evidence/20261003-000634-b4-target2.png`:

```
B4T=Chief Surgeon Gashweld P=-8390.4,628.4,…   (UnitName('target') and UnitPosition('player'))
```

so the teleport, target and the OCR oracle all work. **The gossip window never opened**: three
routes were tried — `key F` after `SetBinding('F','INTERACTTARGET')`, `/run
RunBinding('INTERACTTARGET')`, and `C_PlayerInteractionManager.InteractUnit('target')` — and the
worldserver log contains **0** `CMSG_GOSSIP_HELLO` for `Player: Amelia Player-1-00000002`;
frame-difference of the before/after captures is 0.3 % (no panel). `GossipFrame:IsShown()` probe and
the harness `addon dump` were both attempted; the harness is LFG-only (no gossip probe), and the
harness overlay is what the OCR reads in the frame.

The wording remains unverifiable server-side (no `broadcast_text` table; `dev-tools/wowdb2` cannot
resolve BroadcastText), so the client proof is the only wording oracle and it is still open. Nothing
misleading was committed: no screenshot was promoted as proof.

## 5. What remains (measured)

* **bucket d — 172 menus, 176 ctg links, 176 creatures** referenced by `creature_template_gossip`
  with no `gossip_menu` row and no store header (e.g. 5048, 6268, 9856, 12466, 12755, 13329, 13726,
  13928, 13929, 13932, 14022, 14025, 14026, 14162, 14193, 15131, 15133, 16638, 18732, 19556, 19595,
  20023, 22236, 22237, 22248, 22389, 22395, 22832, 23397, 23466, …, 25140).
* **bucket c — 7 rejected `gossip_menu` rows** whose `TextID` is zeroed and has no store `npc_text`:
  menus 7058 (8321), 7070 (8332), 7861 (9625), 7928 (9727), 9690 (13157), 10319 (14330),
  11361 (7114). These are the batch-3 residual (`8332`, `13157`) plus five more.
* bucket a (header + text + **options**) remains **0** — the store's option file never covers a
  needed menu; option-bearing menus must come from another store or a witness.

Reproducing the numbers:

```bash
L=stacks/active/334-gossip-b4/logs/worldserver
grep -c 'is using non-existing TextID'                     $L/SqlDetail.log   # 38 -> 8
grep -c 'creature_template_gossip has gossip definitions'  $L/SqlDetail.log   # 812 -> 177
grep -c 'gossip menu is unassigned'                        $L/SqlDetail.log   # 1948 -> 1559
grep -c 'has assigned gossip menu, but npcflag'            $L/SqlDetail.log   # 122 -> 169
grep -E 'Loaded [0-9]+ (npc texts|gossip_menu IDs|creature template gossip menus)' $L/Server.log
awk '/aggregated.*(gossip_menu|creature_template_gossip|npctext):/' $L/DBErrors.log
```
