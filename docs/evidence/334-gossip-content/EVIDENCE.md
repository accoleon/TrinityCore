# Item 334 batch 1 — creature gossip pairing content (TDB)

Slice `334-gossip` (branch `slice/334-gossip`), binary `TrinityCore rev. 36f9bfe1f499` (bots branch),
DB a reflink clone of the live one. The two boot-census lines are INFO on `sql.sql` emitted by
`ObjectMgr::CheckCreatureTemplateGossip` (ObjectMgr.cpp:538) and land in
`logs/worldserver/SqlDetail.log`:

| class | message | A-arm (no migration) | B-arm (migration applied) | delta |
|---|---|---|---|---|
| A | `has assigned gossip menu, but npcflag does not include UNIT_NPC_FLAG_GOSSIP.` | **224** | **122** | −102 |
| B | `has npcflag UNIT_NPC_FLAG_GOSSIP, but gossip menu is unassigned.` | **5577** | **5197** | −380 |

Both arms boot to `World initialized`; both `worldserver --version` banners are the slice's revision.

## 1. Census

The loader's own rule ("loaded gossip menu" = a `gossip_menu` row with `TextID <> 0` whose `npc_text`
row exists and has a positive probability sum) reproduces the boot's counters exactly:
`>> Loaded 15451 npc texts` = `npc_text` rows with positive sum; `>> Loaded 12299 gossip_menu IDs` =
qualifying `gossip_menu` rows. Driving the same predicate in SQL yields class A = 224 and class B =
5577 — the boot's numbers, so the split below is the loader's split, not an approximation.

### Class A (224 entries, 433 spawns; 147 spawned, 77 unspawned), `npcflag` distribution

| npcflag | decoded | entries |
|---|---|---|
| 0 | none | 140 |
| 2 | questgiver | 50 |
| 0x400000000 | (12.x flag) | 13 |
| 0x52 | gossip-less trainer/vendor bits | 9 |
| 0x82 | vendor+questgiver | 3 |
| 0x80 | vendor | 2 |
| 0x100000 | battlemaster | 2 |
| 0x1080 | vendor+repair | 2 |
| others | 0x400000, 0x80, 0x400000000\|0x80 | 1 each |

Type: 205 humanoid (7), 5 undead (6), 4 each demon/beast/critter, 1 elemental.
Every one of the 224 has an assigned **loaded** menu — the menu side is real; the flag is the missing half.

### Class B (5577 entries, 2259 spawns over 989 entries; 4588 have no spawn at all)

`npcflag` top: 2502 gossip-only (1), 2015 gossip+questgiver (3), 125 gossip+vendor (129),
106 (0x2001), 98 (0x400001), 78, 76, 69, 58 (0x400000001), 56 (131)… — gossip-only dominates.
Type: 5000 humanoid, 172 undead, 123 (10), 88 beast, 76 critter.
Top zones by spawns: zoneId 0 (1525 spawns / 697 entries), 4922 (166/47), 14771 (116/10), 616 (84/20),
2597 (56/15), 4720 (40/15), 4737 (28/7), 5042 (20/12), 4714 (20/13), 10565 (17/10).

Row split, and for the entries that *have* a `creature_template_gossip` row, why the menu is not loaded:

| subset | entries |
|---|---|
| **B0** has no `creature_template_gossip` row at all | 4805 |
| **B1** has a row whose MenuID is absent from `gossip_menu` | 752 |
| **B2** has a row whose MenuID is in `gossip_menu` but its `TextID` is unusable | 20 |

B2 detail: 15 point at a `TextID` with no `npc_text` row; 5 point at an `npc_text` row the loader skips
for a zero probability sum (e.g. `npc_text` 4118, 4133, 8332 — BroadcastTextIDs set, all probabilities 0).
Of B1's 734 distinct MenuIDs, 53 have `gossip_menu_option` rows and 681 have nothing at all.

### Client DB2 (`dev-tools/wowdb2`, `tables`)

The client files carry **no** `GossipMenu`, `NPCText` or creature→menu table; the only gossip-related
table is `GossipNPCOption` (7592 rows, gossip-option definitions keyed by `GossipOptionID`, no
creature link). So the client data cannot supply the missing menus or their text — every fix below is
sourced from TDB itself, and the residual subsets need an external source.

## 2. Subsets fixed (migration `2026_10_02_08_world_gossip_pairing.sql`)

| subset | rows | source / witness | change |
|---|---|---|---|
| **A1** | 53 | the entry's assigned loaded MenuID is also assigned to a creature that already carries `UNIT_NPC_FLAG_GOSSIP` — the same menu is demonstrably a gossip menu | `npcflag \|= 1` |
| **A2** | 58 | a `creature_template` row with the same `name` **and** `subname` already carries both the flag and a loaded menu (the same NPC re-IDed) | `npcflag \|= 1` (the entry keeps its own assigned menu) |
| **A1 ∪ A2** | **102** | | |
| **B0-witness** | **380** | a `creature_template` row with the same `name` **and** `subname` carries the flag and a loaded menu, and *every* such witness agrees on one MenuID (unambiguous) | `INSERT creature_template_gossip` with that MenuID |

Statement B runs after statement A, so A's newly flagged rows are among B's witnesses; that makes B
insert **380** (the same predicate measured before A's update gives 392). Both numbers were verified in a
rolled-back dry run of the migration file, and the applied boot confirms them.

## 3. A/B verification

Two slices off the same DB-template reflink: `334-ab-a` (branch from `bots`, migration absent) and
`334-gossip` (migration applied at the 2026-10-02 `sqlOnly` restart).

* class A **224 → 122**, class B **5577 → 5197**; both deltas equal the migrated row counts (102 / 380).
* Loader counters (`Server.log`): `creature template gossip menus` **6283 → 6663** (= +380, the only
  table the insert touches); `npc texts` 15451 → 15451, `gossip_menu IDs` 12299 → 12299,
  `gossip_menu_option entries` 9792 → 9792 — unchanged.
* `DBErrors.log`: 3562 lines in both arms, byte-shape-identical (`diff` over digit-normalised lines is
  empty).
* Digit-normalised `SqlDetail.log` shape census: the only non-runtime difference is the two lines above
  (224→122, 5577→5197). Every other difference is `SQL(p): …` runtime statements whose counts depend on
  wall-clock (the daily-reset `DELETE FROM pool_quest_save` / `REPLACE INTO world_variable` block fires
  in the A-arm's run) and on the number of bot sessions — same shapes, no new or lost message class.
* `Server.log` of the B-arm: `>> Applying update "2026_10_02_08_world_gossip_pairing.sql"` then
  `>> Applied 1 query. Containing 130 new and 0 archived updates.`
* No new gossip-specific error line: the `creature_template_gossip` "creature/menu doesn't exist" errors
  stay at zero (the inserts reference loaded menus).

## 4. Residual subsets (deliberately not touched)

| subset | rows | why left |
|---|---|---|
| A residual | 122 | The entry has a loaded menu but the flag is off, and there is no witness at all: the menu is used by no flagged creature and no identically named flagged gossip NPC exists. Which half is wrong (flag forgotten vs. spurious TDB assignment) is not derivable from the DB — needs an external source (wowhead: does this NPC gossip?). |
| B1 | 752 | The row *numbers* a menu that does not exist in `gossip_menu`; 681 of those MenuIDs have no options either. The intended menu's text/options are needed → external source (wowhead). Repointing them at another menu would overwrite TDB's own intent. |
| B2 | 20 | The menu header exists but its `npc_text` is unloadable (15 missing row, 5 zero-probability row). Fixing this means authoring the missing/again-broken text → external source. |
| B0 without an unambiguous witness | 4425 | No `creature_template_gossip` row and no same-name+subname creature with flag+loaded menu (or the witnesses disagree on the menu) → cannot know the menu; needs an external source. |

## 5. Sources checked

* the slice DB itself: `creature_template`, `creature_template_gossip`, `gossip_menu`,
  `gossip_menu_option`, `npc_text`, `creature` (spawn counts/zones) — the witnesses in §2;
* `trinitycore/src/server/game/Globals/ObjectMgr.cpp` (`LoadGossipMenu`, `LoadNPCText`,
  `LoadCreatureTemplateGossip`, `CheckCreatureTemplateGossip`) — the loader rule and the emitters;
* the client DB2 via `dev-tools/wowdb2` — no gossip/npc-text data (§1);
* not available to this slice: the browser relay / wowhead, which the residual subsets need.
