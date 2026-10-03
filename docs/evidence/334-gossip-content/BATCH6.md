# Item 334 batch 6 — the class-B residual: refine the check, clear the 94 dead flags

Slice `334-gossip-b6` (branch `slice/334-gossip-b6`), worktree based on `bots` tip `21f7f3e63a90`;
binary banner `TrinityCore rev. 21f7f3e63a90+ 2026-10-03 09:30:50 -0700 (slice/334-gossip-b6 branch)`.
Code change `551ac82d01` (this batch) + migration
`sql/updates/world/master/2026_10_03_02_world_gossip_class_b_final.sql` (check `verdict: ok`, 1 pending
on the pre-build tree). A-arm = the slice's first boot at creation (batch-5 migrations applied, this
batch absent); B-arm = the boot after the code build + the real updater applied the migration
(`>> Applying update "2026_10_03_02_world_gossip_class_b_final.sql"`, then the edited file re-applied
on the second restart). Both arms: `World initialized in 0 minutes 9 seconds`; 17
`MySQL client library` banners (one truncated `SqlDetail.log` per boot).

## 1. P1 — the source, the bits, and the split

### 1.1 What `Player::PrepareGossipMenu` actually builds (and where the bits come in)

`Player::PrepareGossipMenu` (Player.cpp:13901) appends options from **two** sources only:

| line | what | appends |
|---|---|---|
| 13905 | `GetGossipMenuItemsMapBounds(menuId)` — the resolved menu's `gossip_menu_option` rows | the gossip options |
| 13996-13998 | `if (canTalk) … AddMenuItem(gossipMenuItem, …)` | **the only `AddMenuItem` of the gossip menu** |
| 13910-13911 | `if (showQuests && source->ToUnit()->IsQuestGiver()) PrepareQuestMenu(…)` | the quest options (via `PrepareQuestMenu`, Player.cpp:14353, whose appends are 14388/14390/14405/14407/14409) |

`GetGossipMenuForSource` (Player.cpp:14268) returns `0` when the template has no loadable menu and no
script menu, so `GetGossipMenuItemsMapBounds(0)` is empty (the DB has **0** `gossip_menu_option` rows
for `MenuID = 0`, 0 `gossip_menu` rows for `MenuID = 0`). PrepareGossipMenu therefore builds **nothing**
for a menu-less creature that is not a questgiver: the frame is empty.

`PrepareGossipMenu` does not map npcflag bits to options — the *other* bits drive **their own client
interaction entry point**, each of which never reads `gossip_menu`: `UNIT_NPC_FLAG_VENDOR` →
`HandleListInventoryOpcode`, `UNIT_NPC_FLAG_BATTLEMASTER` → `BattleGroundHandler.cpp:46`,
`UNIT_NPC_FLAG_BANKER`/`TRAINER`/`AUCTIONEER`/`INNKEEPER`/… → their own handlers. So the only
template that can open the empty gossip frame is one whose **sole** npcflag is `UNIT_NPC_FLAG_GOSSIP`
(`0x1`, UnitDefines.h:320). That is the derivation encoded in the refinement.

### 1.2 The split (reproduced against the slice's clone of the live DB)

Predicate: `(npcflag & 1) <> 0` AND no `creature_template_gossip` link the loader accepts (row whose
menu has a `gossip_menu` row + a loadable `npc_text`) AND no `creature_queststarter`/`creature_questender`
relation.

| group | `npcflag` | templates |
|---|---|---|
| carries another bit | `npcflag <> 1` | **1,470** |
| GOSSIP bit alone | `npcflag == 1` | **89** |
| total = A-arm class B | | **1,559** |

`npcflag` distribution of the 1,470 (62 distinct): `3` 627, `129` 120, `8193` 99, `4194433` 89,
`4225` 75, `65665` 72, `66177` 64, `17179869185` 46, `1048577` 33, `65537` 31, `641` 30, `131` 28,
`4227` 15, `131073` 14, `65667` 11, `81` 9, `17` 8, `268435585` 5, `4194435` 5, `66179` 5,
`2199023255555` 5 … (then singles/doubles). Bit coverage across the 1,470 (`BIT_OR` =
`1657187722067923`): `0x2` (QUESTGIVER) 718, `0x80` (VENDOR) 546, `0x10000` (INNKEEPER) 185,
`0x200` 114, `0x2000` (FLIGHTMASTER) 103, `0x1000` (REPAIR) 97, `0x400000` (STABLEMASTER) 96,
`0x40000` 7 … plus the exotic 12.x bits.

### 1.3 The 89, and batch 2's keepers (per-row check)

Composition of the 89: **86** have a `creature_template_gossip` row naming a menu the loader rejects
(the store-unavailable header/text remainder), **3** have a `ScriptName`, **0** have a
`smart_scripts` `event_type = 64` (`SMART_EVENT_GOSSIP_HELLO`), 0 have any other npcflag bit.

| entry | ScriptName | gossip hook? | verdict |
|---|---|---|---|
| 35005 Arelas Brightstar | `npc_announcer_toc5` | **yes** — `npc_announcer_toc5AI::OnGossipHello` (trial_of_the_champion.cpp:458) and `OnGossipSelect` (:485) | keeper, flag kept |
| 19622 Kael'thas Sunstrider | `boss_kaelthas` | no — the script (boss_kaelthas.cpp) overrides no `OnGossip*` hook | genuinely empty |
| 24664 Kael'thas Sunstrider | `boss_felblood_kaelthas` | no — boss_felblood_kaelthas.cpp overrides no `OnGossip*` hook | genuinely empty |

**Survivors as genuinely empty: 88** (35005 keeps its flag). Witness per row is the *absence* of
(a) any other npcflag bit, (b) a gossip-hook `ScriptName`, (c) a `smart_scripts` gossip event.

### 1.4 Six the SQL predicate missed, caught by the loader

Boot surfaced six more: **62415/62416/62421/62422/62423/62424** ("Silvershard Emissary/Envoy", "Tushui
Emissary", "Huojin Envoy"). They declare `npcflag = 1048577` (`GOSSIP | BATTLEMASTER`) in
`creature_template` — so §1.2 counts them in the "other bits" 1,470 — but they have **no**
`battlemaster_entry` row, and `BattlegroundMgr::CheckBattlegroundTemplateBattlemasters`
(BattlegroundMgr.cpp:667-670) strips `UNIT_NPC_FLAG_BATTLEMASTER` from exactly those templates at load,
leaving them GOSSIP-only: an empty frame. They are de-flagged too (the loader's own reduction is the
witness). With them, the de-flag set is **94**.

## 2. P2 — the two changes

**(a) Code** — `ObjectMgr::CheckCreatureTemplateGossip` (ObjectMgr.cpp:538). Condition (a) is
untouched; condition (b)'s guard changed from `cInfo.npcflag & UNIT_NPC_FLAG_GOSSIP` to
`cInfo.npcflag == UNIT_NPC_FLAG_GOSSIP`. The message text, the `sql.sql` logger and the INFO level are
unchanged, and the questgiver exemption stays inside. The comment cites `Player::PrepareGossipMenu`
(Player.cpp:13905-13998, 13910-13911) as the frame's only sources.

**(b) Migration** `2026_10_03_02_world_gossip_class_b_final.sql` — `creature_template.npcflag &= ~1`
for the 94 explicit entries, plus the guarded `creature` override statement (0 rows qualified: no
spawn of the 94 has a non-zero `npcflag`). Each entry's witness is in the file header.

### Three-direction probe (reload path, `cs_reload.cpp:457`)

`reload creature_template …` on the B-arm (class-B counter in `SqlDetail.log`): boot = 1 (35005).

| dir | mutation | reload | result |
|---|---|---|---|
| (i) | vendor 264056, `npcflag 129` | `reload creature_template 264056 35005` | **silent** for 264056; 35005 reported (count 1 → 2) |
| (ii) | keeper 35005, `npcflag 1` | (same call) | **still reported** |
| (iii) | `UPDATE creature_template SET npcflag=1 WHERE entry=133820` (has a broken ctg link) | `reload creature_template 133820` | **still reported** (count 2 → 3) |

133820 was restored to `npcflag = 0`; class A stayed 0 throughout.

## 3. P3 — A/B, every unit accounted for

| counter (source) | A-arm | B-arm | Δ | accounting |
|---|---|---|---|---|
| class A `has assigned gossip menu, but npcflag does not include …` | 0 | 0 | 0 | no flag added, no menu removed |
| class B `npcflag GOSSIP, but gossip menu is unassigned` | **1,559** | **1** | −1,558 | see below |
| `>> Loaded … npc texts` | 15,513 | 15,513 | 0 | no `npc_text` touched |
| `>> Loaded … gossip_menu IDs` | 12,967 | 12,967 | 0 | no `gossip_menu` touched |
| `>> Loaded … creature template gossip menus` | 7,323 | 7,323 | 0 | no `creature_template_gossip` touched |
| DBErrors families / total occurrences | 16 / 7,423 | 16 / 7,423 | 0 | migration touches only `creature_template` |
| `World initialized` | yes | yes | — | B: `in 0 minutes 9 seconds` |
| `MySQL client library` banners | 17 | 17 | — | one truncated `SqlDetail.log` per boot |

**Piecewise arithmetic: 1,559 = 1,464 (silenced by the refinement) + 94 (de-flagged) + 1 (still
reported).**

* **1,464** of the 1,470 other-bit templates have their other bit survive the load → the refined check
  is silent for them.
* **94** flags cleared: the 88 genuinely-empty GOSSIP-only templates + the 6 battlemaster emissaries
  the loader reduces to GOSSIP-only.
* **1** remains: **35005** `npc_announcer_toc5` — a genuine gossip keeper (its script overrides
  `OnGossipHello`/`OnGossipSelect`), which the check deliberately does not know about. It is listed as
  the exact survivor; de-flagging it would break its scripted menu.

## 4. In-client control (client-first recipe of BATCH3.md §4)

Target: **264056 "Disguised Decor Duel Vendor"**, `npcflag 129` (`GOSSIP | VENDOR`), one of the 1,470
menu-less other-bit templates — exactly the class the refinement newly exempts. The template's spawn
is at the Midnight hub (map 0, 8339.9 / −4216.6 / 51.9); GM-spawned a copy with `.npc add 264056` at
that spot, `/target Disguised Decor Duel Vendor`, then `SetBinding('F','INTERACTTARGET')` + key `F`
(keyboard-only client, 12.1.0.69933, account `test@test`, character Amelia, Human level 17).

Result: the **merchant window** opens (title "Disguised Decor Duel Vendor", item list, `Page 1 of 2`,
Buyback, Repair) — a populated window, not an empty gossip frame. This is the positive control for the
refinement: a menu-less vendor's interaction is supplied by its VENDOR bit, so the class-B message was
a false alarm for it.

Screenshot (committed): `docs/evidence/334-gossip-content/batch6-control-vendor-264056.png`
(1280×720, sha256 `a8b5d289778afe6cc8529bf64b4a7d7a4b6b2e4260ff53456aea72bc76fc403a`).

## 5. What remains for item 334

The check work is done: class A **0** / class B **1** (the single scripted keeper 35005), DBErrors flat.
The remainder is content the local sources cannot supply (unchanged from batch 5, re-measured):

* **172 menus** referenced by `creature_template_gossip` with no `gossip_menu` row and no header in the
  sniff store (batch-4 bucket d).
* **7 rejected `gossip_menu` rows** whose `TextID` is zeroed and has no store `npc_text`
  (7058/8321, 7070/8332, 7861/9625, 7928/9727, 9690/13157, 10319/14330, 11361/7114).
* **46 of the 771** needed menus have any `gossip_menu_option` row (batch-4 bucket a = **0**); the 599
  authored headers are text-only windows.
* **2 blocked `npc_text` rows** 8332 / 13157 (every `BroadcastTextID` is 0 — the text must be authored;
  no local reader maps a text to a broadcast id).

Reproducing the counts:

```bash
L=stacks/active/334-gossip-b6/logs/worldserver
grep -ac 'has assigned gossip menu, but npcflag'   $L/SqlDetail.log   # class A: 0
grep -ac 'gossip menu is unassigned'               $L/SqlDetail.log   # class B: 1,559 -> 1
grep -aoE 'Loaded [0-9]+ (npc texts|gossip_menu IDs|creature template gossip menus)' $L/Server.log
grep -ao 'World initialized in[^,]*'               $L/Server.log
```
