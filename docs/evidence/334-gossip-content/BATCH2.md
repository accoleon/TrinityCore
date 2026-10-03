# Item 334 batch 2 — class B: spurious GOSSIP flags, text/header gaps

Slice `334-gossip-b2` (branch `slice/334-gossip-b2`), binary `TrinityCore rev. 6dd16051e217` (bots
tip — SQL only, no code change), migration `2026_10_02_09_world_gossip_class_b.sql`. A-arm = the
slice's first boot (batch 1 applied, batch 2 absent); B-arm = the restart after the real updater
applied batch 2 (`>> Applying update "2026_10_02_09_world_gossip_class_b.sql"`).

## 1. P1 — what the GOSSIP flag does when there is no menu

For a creature with `npcflag == 1`, no `creature_template_gossip` row, no quest relation, no script:

1. `WorldSession::HandleGossipHelloOpcode` (NPCHandler.cpp:158) accepts the unit on the GOSSIP bit
   via `Player::GetNPCIfCanInteractWith(..., UNIT_NPC_FLAG_GOSSIP, ...)` (NPCHandler.cpp:160;
   Player.cpp:1828; `hasNpcFlags` at Player.cpp:1845). A hostile creature is already refused at
   Player.cpp:1861.
2. `unit->AI()->OnGossipHello(_player)` (NPCHandler.cpp:186) is false for a plain creature.
3. `Player::GetGossipMenuForSource` (Player.cpp:14268): no script menu id, empty `GossipMenuIds`
   → **0**.
4. `Player::PrepareGossipMenu(unit, 0, true)` (Player.cpp:13901): `GetGossipMenuItemsMapBounds(0)`
   (Player.cpp:13905) is empty, and `showQuests && IsQuestGiver()` (Player.cpp:13910) is false
   (no QUESTGIVER bit) → no gossip item and no quest item.
5. `Player::SendPreparedGossip` (Player.cpp:14002): the single-quest shortcut needs
   `GetMenuItemCount() == 1` (Player.cpp:14007) — it is 0 — so it falls through to
   `GetGossipTextId(source)` (Player.cpp:14020) → `GetGossipTextId(0, source)`, which returns
   `DEFAULT_GOSSIP_MESSAGE` (Player.cpp:14246-14250) because `menuId` is 0. That value is
   `0xffffff` (GossipDef.h:35), not an `npc_text` row, so `packet.BroadcastTextID` stays 0
   (GossipDef.cpp:230-232).
6. `PlayerMenu::SendGossipMenu` (GossipDef.cpp:220) sends `SMSG_GOSSIP_MESSAGE` with `GossipID = 0`,
   **zero** `GossipOptions`, **zero** `GossipText`, `BroadcastTextID = 0`.

**Verdict: the client opens an empty gossip window** — no text, no options, no quests, and the
packet is well-formed (nothing broken). Clearing the flag removes exactly that empty frame; for a
hostile spawn the server already dropped the interaction. → clearing is behaviour-neutral.

**Questgivers (the second false alarm).** `PrepareGossipMenu` calls `PrepareQuestMenu` when the unit
`IsQuestGiver()` (Player.cpp:13910-13911); `Player::PrepareQuestMenu` (Player.cpp:14353) fills the
quest menu from `GetCreatureQuestRelations`/`GetCreatureQuestInvolvedRelations` — the
`creature_queststarter`/`creature_questender` tables, **not** `gossip_menu`. `SendPreparedGossip`
then either auto-opens the single quest (`SendPreparedQuest`, Player.cpp:14413,
`SMSG_QUESTGIVER_*`) or embeds the list in the same `SMSG_GOSSIP_MESSAGE` (`GossipDef.cpp:262-300`
fills `GossipText`). The other entry point `HandleQuestgiverHelloOpcode` (QuestHandler.cpp:63)
calls `PrepareQuestMenu`/`SendPreparedQuest` directly (QuestHandler.cpp:79-80) and never reads
`gossip_menu`. **So the 1,209 class-B entries that have quest rows are a check false alarm** — the
flag is what makes them right-clickable, the options come from the quest system.

## 2. Classification of class B (5,197 entries)

`npcflag` top values: `1` 2343, `3` 1872, `129` 122, `8193` 102, `4194433` (1|0x400000) 89, `4225`
(1|VENDOR|REPAIR) 75, `65665` (1|0x10000|VENDOR) 72, `66177` 64, `131` 54, `17179869185`
(1|0x400000000) 47 … (73 distinct values).

| group | rule | entries |
|---|---|---|
| **spurious-flag (fixed)** | `npcflag == 1`, no `creature_template_gossip` row, no quest row, `ScriptName = ''`, no `SMART_ACTION_SEND_GOSSIP_MENU` (98) | **2024** |
| spurious but scripted (left) | same, `ScriptName <> ''` (boss_kaelthas 19622, boss_felblood_kaelthas 24664, npc_announcer_toc5 35005) | 3 |
| gossip-only + quest rows (left) | `npcflag == 1` but a quest row exists (the QUESTGIVER bit is off, so `IsQuestGiver()` is false → the quests are unreachable too) | 21 |
| role-needs-menu (residual) | `npcflag & ~1 != 0`, no quest rows, no loadable menu | **1666** |
| questgiver / has-quest-rows (false alarm) | class B with a `creature_queststarter`/`creature_questender` row | **1209** (= 1188 with role bits + 21 above) |
| of the 2322 `npcflag==1`/no-quest: has a broken `creature_template_gossip` row | menu assigned but unloadable (header/text gap at entry level) | 295 |

Role-needs-menu by `npcflag` (top): `3` 807 (GOSSIP|QUESTGIVER **without** quest rows), `129` 122,
`8193` 102, `4194433` 89, `4225` 75, `65665` 72, `66177` 64, `17179869185` 46, `1048577` 33,
`65537` 31, `641` 31, `131` 28, `4227` 15, `131073` 14, `65667` 11 … (62 distinct values).
Has-quest-rows by `npcflag`: `3` 1065, `131` 26, `1` 21, `4227` 19, `643` 12, `68719476739` 10 …

Menu-level gaps among the 796 MenuIDs referenced by `creature_template_gossip` with no loadable
header: 51 have `gossip_menu_option` rows and no `gossip_menu` row; 20 have a `gossip_menu` row whose
`TextID` is unusable (5 zero-sum `npc_text`, 15 no `npc_text` row at all); 725 have neither a row
nor options.

## 3. What the migration changes (witness / rule per row)

**P2(b) — clear the spurious flag** (`npcflag = npcflag & ~1`), 2024 rows. Rule: §1 — the flag
renders nothing (empty gossip frame) and is provably inert; the 2024-row predicate was reproduced
against the untouched live DB. Excluded and shown inert: the 3 `ScriptName <> ''` entries, and the
only `SMART_EVENT_GOSSIP_HELLO` (64) usage reachable by this set — **0** of the 2024 has any
`event_type = 64` row (the 14 event-64 entries whose `npcflag` is 0 already had `npcflag` 0 before
batch 2; the single negative-guid script, `-59434` → entry 17056 Eversong Partygoer, has a
`creature_template_gossip` row and is outside the set). 1372 spawns across these entries.

**P2(c) — 3 `npc_text` rows**, own data only, weight 1 on each populated slot (table convention,
e.g. `npc_text` 879 = 1,1,1,1):

| npc_text | own BroadcastText slots | set | witness / rule |
|---|---|---|---|
| 4118 | 6817, 6818, 6819, 6820, 6821 | `Probability0..4 = 1` | LoadNPCText skips it (ObjectMgr.cpp:6338-6340); its menus' `gossip_menu` rows are rejected (ObjectMgr.cpp:9583) |
| 4119 | 6822, 6823, 6824, 6825, 6826 | `Probability0..4 = 1` | idem |
| 4133 | 6863, 6864, 6865, 6866 | `Probability0..3 = 1` | idem |

Not fixable without authoring text (left): `npc_text` 8332 and 13157 — every
`BroadcastTextID0..7` is 0, so there is nothing to weight (a non-zero probability with no
BroadcastTextID is zeroed by the loader anyway).

**P2(d) — 5 `gossip_menu` headers**, witness = same-name **and** same-subname creatures whose own
menu is loadable and all agree on one `TextID`; `VerifiedBuild` copied from the witness row:

| MenuID | TextID (witness) | referencing creature | witness creature(s) / menu |
|---|---|---|---|
| 10797 | 15244 (VB 30706) | 36077 Assistant Greely | 38124 Assistant Greely / menu 10966 |
| 10836 | 5721 (VB 0) | 36651, 38793 Sergeant Cleese | 50500 Sergeant Cleese / menu 12513 |
| 12716 | 14841 (VB 42010) | 50499 Myriam Spellwaker | 35872/36631/38465/38794/44465 Myriam Spellwaker / menus 10698+10837 (same TextID) |
| 12833 | 15971 (VB 26972) | 52444 Thisalee Crow | 41006/78187 Thisalee Crow / menu 11454 |
| 13360 | 18851 (VB 27843) | 54751 Nozdormu | 54476 Nozdormu / menu 13053 |

## 4. A/B

| counter | A-arm | B-arm | Δ | why |
|---|---|---|---|---|
| class A `has assigned gossip menu, but npcflag does not include …` | 122 | **122** | 0 | no flag added, no menu removed |
| class B `has npcflag UNIT_NPC_FLAG_GOSSIP, but gossip menu is unassigned.` | 5197 | **3163** | −2034 | −2024 flags, −6 (5 headers cover 6 creatures), −4 (3 npc_text rows cover 4 creatures) |
| `>> Loaded … npc texts` | 15451 | 15454 | +3 | P2(c) |
| `>> Loaded … gossip_menu IDs` | 12299 | 12307 | +8 | +5 new headers, +3 previously rejected rows now valid |
| `>> Loaded … creature template gossip menus` | 6663 | 6673 | +10 | the 6 + 4 `creature_template_gossip` links whose menu became loadable |
| `Table gossip_menu: ID … is using non-existing TextID …` (SqlDetail) | 72 | 69 | −3 | the 3 rows referenced by 4118/4119/4133 |
| `creature_template_gossip has gossip definitions` (SqlDetail) | 837 | 827 | −10 | same 10 links as above |
| `World initialized` | yes | yes | — | B-arm: `World initialized in 0 minutes 9 seconds` |

Nothing else moved: the migration touches only `creature_template.npcflag`, `npc_text` (3 rows) and
`gossip_menu` (5 inserts); no new message class, and every counter delta equals its causing row
count exactly.

## 5. Residual for the wowhead pass

* **role-needs-menu: 1666 entries** (no menu, no quest row, but a role bit). Per role bit (top):
  `2` (QUESTGIVER) 807, `128` (VENDOR) 122, `0x2000` 102, `0x400000` 89, REPAIR|VENDOR 75,
  `0x10000`|VENDOR 72 … 62 distinct `npcflag` values. Not derivable from TDB (needs to know whether
  the NPC gossips; the role bit says the menu should exist).
* **missing texts: 30 distinct `TextID`s** with no `npc_text` row (2368, 5935, 10278, 11596, 11907,
  13578, 14699, 14725, 14726, 14727, 14732, 14932, 15442, 15537, 15538, 16157, 16330, 16447, 16528,
  16558, 16954, 17625, 17676, 61284, 133574, 133576, 160710, 160740, 201865, 233159); 15 of them are
  on a menu with no other loadable row. Plus **`npc_text` 8332 and 13157** (rows exist, every
  BroadcastTextID 0 — text must be authored).
* **headers left: 788 menus** — 725 referenced MenuIDs with no `gossip_menu` row and no options,
  46 of the 51 option-bearing menus with no witness, and 17 of the 20 bad-text menus (the 3 fixed
  above + 5 header rows done = 8 menus closed).
* scripted/ambiguous: 3 `ScriptName`-scripted `npcflag==1` entries, 21 `npcflag==1` with unreachable
  quest rows, 295 `npcflag==1` with a broken `creature_template_gossip` row, 2 ambiguous
  sibling-witness menus (13163, 13362 — siblings disagree on the `TextID`).
