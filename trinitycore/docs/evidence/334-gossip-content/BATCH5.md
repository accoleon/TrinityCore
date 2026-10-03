# Item 334 batch 5 — make the reachable gossip menus reachable

Slice `334-gossip-b5` (branch `slice/334-gossip-b5`), binary `TrinityCore rev. dfbad250f008`
(bots tip — **SQL only**, no code change), migration
`sql/updates/world/master/2026_10_03_01_world_gossip_flag_reach.sql`
(sha256 `7d06fecd9ce7736b208987fe5ecc63162cb1a81a2470eb8482e7691eadf8ec05`, commit `f47548c9d1`).

A-arm = the slice's first boot (batches 1–4 applied, batch 5 absent); B-arm = the restart after the
**real updater** applied batch 5 (`>> Applying update "2026_10_03_01_world_gossip_flag_reach.sql"
'CA205E2'...`; `SELECT COUNT(*) FROM updates WHERE name='…'` = 1). Both boots reach
`World initialized` (A `in 0 minutes 10 seconds`, B `in 0 minutes 9 seconds`); each boot writes its
own truncated `SqlDetail.log` (17 `MySQL client library` banners per boot).

This applies batch 2's inverse (`2026_10_02_02_world_creature_disallowed_flags.sql`, which
**de**-flagged templates whose gossip link did not load — an empty frame): the flag must match a
**loadable** menu, so here it is **added** where the loader accepted the link and the bit is missing.

## 1. P1 — the predicate, from the loader

`ObjectMgr::CheckCreatureTemplateGossip` (ObjectMgr.cpp:538) emits class A at 551-552:

```cpp
if (!cInfo.GossipMenuIds.empty() && !(cInfo.npcflag & UNIT_NPC_FLAG_GOSSIP))
    TC_LOG_INFO("sql.sql", "Creature (Entry: {}) has assigned gossip menu, but npcflag does not include UNIT_NPC_FLAG_GOSSIP.", cInfo.Entry);
```

`GossipMenuIds` is filled by `ObjectMgr::LoadCreatureTemplateGossip`, which accepts a
`creature_template_gossip` row only when the menu is in `_gossipMenusStore`:

```cpp
// ObjectMgr.cpp:513-518
GossipMenusMapBounds menuBounds = sObjectMgr->GetGossipMenusMapBounds(menuID);
if (menuBounds.first == menuBounds.second)
{
    TC_LOG_ERROR_AGG("creature_template_gossip", "creature_template_gossip has gossip definitions for menu id {} but this menu doesn't exist", menuID);
    continue;
}
```

`_gossipMenusStore` is filled by `ObjectMgr::LoadGossipMenu`, which skips a `gossip_menu` row whose
`GetNpcText(TextID)` is null (ObjectMgr.cpp:9595), and `GetNpcText` (ObjectMgr.cpp:6285) is null
unless `ObjectMgr::LoadNPCText` put the id in `_npcTextStore` — the `npc_text` row exists, TextID is
non-zero, and the probability sum is > 0 (ObjectMgr.cpp:6355-6360).

**SQL predicate used** (exactly the loader's accepted links):

```sql
entry IN (
    SELECT DISTINCT ctg.CreatureID
    FROM creature_template_gossip ctg
    JOIN gossip_menu gm ON gm.MenuID = ctg.MenuID
    JOIN npc_text   nt ON nt.ID    = gm.TextID
    WHERE gm.TextID <> 0
      AND (nt.Probability0+nt.Probability1+nt.Probability2+nt.Probability3
         + nt.Probability4+nt.Probability5+nt.Probability6+nt.Probability7) > 0)
```

Measured on the slice's clone of the live DB, before authoring (A-arm):

| probe | value |
|---|---|
| class A INFO count (`SqlDetail.log`) | **169** |
| predicate count, `(npcflag & 1) = 0` + predicate | **169** (exact match) |
| templates with a `creature_template_gossip` row whose menu row exists, no bit | **170** |
| → **excluded** (link exists but its `gossip_menu.TextID` does not resolve) | **1 template / 3 link rows** |
| templates with a ctg row but *no* menu row at all (not in the loose set) | 16 |
| `creature_template_gossip` links whose `TextID` has no `npc_text` row | **0** |
| ctg links whose `gossip_menu.TextID` resolves to a zeroed `npc_text` row | 3 |

The one excluded template links only to a `gossip_menu` row whose `TextID` resolves to an
`npc_text` row the loader zeroes (probability sum 0, the `npctext` DBErrors family — 42 rows, 42
distinct). Giving it the flag would create exactly the empty frame batch 2 removed, so it is left
alone. The other 16 templates point at menus with no `gossip_menu` row at all: not class A, also left
alone. Nothing else is class A.

## 2. P2 — the migration

One file, two statements (both `npcflag = npcflag | 1`, idempotent — a re-run matches nothing):

* `creature_template`: the bit on every template matching the predicate with `(npcflag & 1) = 0`
  → **169 rows**.
* `creature` (spawn rows): the same bit only where the spawn already carries a non-zero `npcflag`
  override (`npcflag IS NOT NULL AND npcflag <> 0`), 0 = "inherit from the template", never invented
  → **0 rows** in this DB (measured: 0 of the 169 templates has a spawn with a non-zero override; 97
  spawn rows in total carry an override, 83 of them already had the bit).

No `npc_text` / `gossip_menu` row is touched, so by construction the loader counters and the DBErrors
families are unchanged.

## 3. P3 — A/B (each arm's own `SqlDetail.log`)

| counter (source) | A-arm | B-arm | Δ | accounting |
|---|---|---|---|---|
| class A `has assigned gossip menu, but npcflag does not include …` | **169** | **0** | **−169** | the 169 flagged templates |
| class B `npcflag UNIT_NPC_FLAG_GOSSIP, but gossip menu is unassigned` | 1559 | **1559** | 0 | the 169 have a non-empty `GossipMenuIds`, so never class B |
| `>> Loaded … npc texts` | 15513 | 15513 | 0 | no `npc_text` write |
| `>> Loaded … gossip_menu IDs` | 12967 | 12967 | 0 | no `gossip_menu` write |
| `>> Loaded … creature template gossip menus` | 7323 | 7323 | 0 | no link write |
| `Table gossip_menu … non-existing TextID` (SqlDetail) | 8 | 8 | 0 | no menu/text write |
| `creature_template_gossip has gossip definitions …` (SqlDetail) | 177 | 177 | 0 | the 176 skipped links (174 distinct) are untouched |
| DBErrors `[aggregated]` lines | 16 | 16 | 0 | same 16 families |
| DBErrors `gossip_menu` | 7 occ / 7 distinct | 7 / 7 | 0 | |
| DBErrors `creature_template_gossip` | 176 occ / 174 distinct | 176 / 174 | 0 | |
| DBErrors `npctext` | 42 occ / 42 distinct | 42 / 42 | 0 | |
| `World initialized` | yes | yes | — | B-arm `in 0 minutes 9 seconds` |
| `MySQL client library` banners | 17 | 17 | — | one truncated `SqlDetail.log` per boot |

Every unit of change is the 169 template flag additions; both other loaders and the whole DBErrors
family set are flat.

## 4. P3 — live-shape read-back

* `updates` row for `2026_10_03_01_world_gossip_flag_reach.sql` = **1** (proves the updater ran it).
* The predicate's template set now has the bit: templates with a loadable link and the GOSSIP bit =
  **7316**, i.e. 169 more than the A-arm's `7316 − 169 = 7147`; the predicate's "no bit" count is **0**.
* Spawn override that gained the bit: **none** — `creature` rows with `npcflag <> 0`, without the
  bit, whose template is in the set = **0** (the same 0 measured before the migration).

## 5. P4 — in-client proof

Recipe = `BATCH3.md` §4 (`.go xyz` to the spawn, `/target`, `/run SetBinding('F','INTERACTTARGET')`,
key `F`). Client launched with `--no-harness` (the WowTestHarness overlay draws a 1180x300 box over
the window); one client restart was needed to unload the previously-launched harness. Distance and
`UnitExists('target')` are asserted in client Lua before the keypress. The client's `key F`/`type`
path is the only input path (no pointer), and the client renders into a container-local headless
compositor (captures via `grim`).

**Positive control first — creature 2153 Terl Arakor** (faction 123, Alliance-friendly, menu 11788 =
a batch-3 menu with `npc_text` 16528): `.go xyz -3283.55 -1523.95 9.22938 0` (live `creature` guid
261292), `/target Terl Arakor`, Lua printed `B5CTRL=Terl Arakor d=1`, key `F` → **window open**:

> Welcome to Stonemaul Hold, brave paladin.  How may I assist you this day?   (`Goodbye`)

Screenshot: **`batch5-control-terl-arakor-2153.png`** (1280x720). The control passed, so a content
claim may be made.

**Target — creature 55500 Illidan Stormrage** (the flagged set's only friendly creature with a live
spawn *and* a batch-4 menu; `creature_template.faction` 2386 → `FactionTemplate` 2386 FactionGroup 0,
FriendGroup 1 = friendly to players; live spawn guid 358831, map 939, 3294.2 −4981.97 181.16):
`.go xyz 3294.2 -4981.97 181.16 939`, `/target Illidan Stormrage`, Lua `B5TGT=Illidan Stormrage
e=true`, key `F` → **window open** (menu **13163**, one of batch 4's 599 authored headers):

> Anything outside of that circle around you will not be able to see you, but the Legion will not be
> able to see you… the mountains.
> I suggest you remain hidden until I say otherwise. Even the demons are not powerful to face head on
> and in full force.
> `<Let's go!>`   (`Continue`)

Screenshot: **`batch5-target-illidan-55500.png`** (1280x720).

**Batch-4 `npc_text` wording — creature 45752 Ambermill Dimensional Portal** (faction 35 →
`FactionTemplate` 35 FriendGroup 1 = friendly; live spawn guid 320912, map 0, −290.785 1010.78 113.675;
its menu 12054 carries **batch-4-authored** `npc_text` 12054, one of the store rows batch 4 inserted):
same recipe → **window open**, rendering that authored row:

> There's always a need for more kings at Diremaul!
> I'll lend you the reins to one of my personal talons.
> Every time you bring me a key, I'll give you… you… (I'll even let you use the talon for a bit
> longer for every key!)
> Take heed! Once you start this, you won't be able to do it again until…
> Are you sure you're ready to do this?   (`Continue`)

Screenshot: **`batch5-batch4-npctext-12054-ambermill.png`** (1280x720). This is the wording the
server side cannot check (no `broadcast_text` table; `dev-tools/wowdb2` cannot resolve BroadcastText),
so batch 4's open acceptance is closed by the render.

**Server-log witness.** This revision does **not** log handled opcodes: the worldserver log carries
`Received not handled opcode [CMSG_…]` lines only, and the whole `Server.log` has **0**
`CMSG_GOSSIP_HELLO` lines even with a window open (batch 4 read that 0 as "no interaction"; it is not
a witness — the opcode is handled and therefore not logged). The witnesses here are the client frame
(the rendered window) plus the Lua `UnitExists('target')`/distance assertion.

**Session-state note (not content).** Map 939 (Well of Eternity) is level-gated and the character was
in Chromie Time expansion 5; to reach the target the client used `.chromietime off`, `.character
level 60` and `.gm on` (`Map::CannotEnter` bypasses checks for GMs, Map.cpp:1823-1825). These change
this slice's disposable `characters` row, not world content; the control was taken before any of them.

## 6. What remains (measured)

* The 1 excluded template (its only link's `TextID` is a zeroed `npc_text` row) and the 16 templates
  whose links point at no `gossip_menu` row at all — no flag was added; they need content (headers /
  texts), batch 2/4's residual.
* No spawn override gained the bit in this DB (0 rows matched), by construction.
* `creature_template_gossip` loader-skipped links stay **176** (174 distinct) — untouched by design.

Reproducing the numbers:

```bash
L=stacks/active/334-gossip-b5/logs/worldserver
grep -c 'has assigned gossip menu, but npcflag'            $L/SqlDetail.log   # 169 -> 0
grep -c 'gossip menu is unassigned'                        $L/SqlDetail.log   # 1559 -> 1559
grep -E 'Loaded [0-9]+ (npc texts|gossip_menu IDs|creature template gossip menus)' $L/Server.log
awk '/aggregated.*(gossip_menu|creature_template_gossip|npctext):/' $L/DBErrors.log
```
