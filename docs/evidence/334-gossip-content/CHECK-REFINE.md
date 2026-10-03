# Item 334 — class-B check refinement: menu-less questgivers are not defects

Slice `gossip-check-refine` (branch `slice/gossip-check-refine`), worktree based on `bots` tip
`6cc4893148fb`. C++ only; no SQL content, no `Bot.*` key, no message/logger/level change.

## 1. The rule

`ObjectMgr::CheckCreatureTemplateGossip` (`src/server/game/Globals/ObjectMgr.cpp:538`).
Condition **(a)** is untouched. Condition **(b)** now logs only when the template's entry has **no**
quest relation:

```cpp
else if (cInfo.GossipMenuIds.empty() && cInfo.npcflag & UNIT_NPC_FLAG_GOSSIP)
{
    QuestRelationResult questStarters = GetCreatureQuestRelations(cInfo.Entry);
    QuestRelationResult questEnder    = GetCreatureQuestInvolvedRelations(cInfo.Entry);
    if (questStarters.begin() == questStarters.end() && questEnder.begin() == questEnder.end())
        TC_LOG_INFO("sql.sql", "Creature (Entry: {}) has npcflag ... gossip menu is unassigned.", cInfo.Entry);
}
```

The stores are the two loaded relation maps:

* `GetCreatureQuestRelations(entry)` — `ObjectMgr.h:1199` → `_creatureQuestRelations`, filled from
  table `creature_queststarter` by `ObjectMgr::LoadCreatureQuestStarters` (`ObjectMgr.cpp:8617`,
  via `LoadQuestRelationsHelper`, `ObjectMgr.cpp:8552`).
* `GetCreatureQuestInvolvedRelations(entry)` — `ObjectMgr.h:1200` → `_creatureQuestInvolvedRelations`,
  filled from `creature_questender` by `ObjectMgr::LoadCreatureQuestEnders` (`ObjectMgr.cpp:8631`).

This mirrors the real gossip path: `Player::PrepareGossipMenu` (`Player.cpp:13910-13911`) calls
`Player::PrepareQuestMenu` (`Player.cpp:14353`) when the unit `IsQuestGiver()`, and that fills the
menu from those same two maps — never from `gossip_menu`. `HandleQuestgiverHelloOpcode`
(`QuestHandler.cpp:63`) is the other entry point and never reads `gossip_menu` either.

### Load order (the item-333 trap, re-proved)

`World::SetInitialWorldSettings`:

* `World.cpp:1601` `sObjectMgr->LoadQuestStartersAndEnders();` → `LoadGameobjectQuestStarters/Enders`
  then `LoadCreatureQuestStarters` / `LoadCreatureQuestEnders` (`ObjectMgr.cpp:5405`, `:8617`, `:8631`).
* `World.cpp:1826` `LoadGossipMenu()` — only now are `_gossipMenusStore` / `GossipMenuIds` populated.
* `World.cpp:1835` `sObjectMgr->LoadCreatureTemplateGossip()` — runs the check.

The relation maps are therefore **already loaded** when (b) runs. The reload path
(`HandleReloadCreatureTemplateCommand`, `cs_reload.cpp:457`) runs with the world fully up, so the
maps are populated there too.

## 2. A/B on this slice (`logs/worldserver/SqlDetail.log`, 17 `MySQL client library` banners = one boot)

| counter | A-arm (before) | B-arm (after) | Δ |
|---|---|---|---|
| (a) `has assigned gossip menu, but npcflag does not include UNIT_NPC_FLAG_GOSSIP.` | 122 | **122** | 0 |
| (b) `has npcflag UNIT_NPC_FLAG_GOSSIP, but gossip menu is unassigned.` | 3163 | **1957** | −1206 |

`World initialized` is present on the B boot.

**Silent-set predicate (the same one the C++ applies, run against the DB).** With `class-B` =
`(npcflag & 1) <> 0` **and** no `creature_template_gossip` row whose menu survives the loader
(`gossip_menu` row + loadable `npc_text`, `LoadGossipMenu`→`LoadNpcText`, `ObjectMgr.cpp:9567-9602`
/ `:6280-6350`):

```sql
SELECT t.entry FROM creature_template t
WHERE (t.npcflag & 1) <> 0
  AND NOT EXISTS (SELECT 1 FROM creature_template_gossip g
                    JOIN gossip_menu m ON m.MenuID = g.MenuID
                    JOIN npc_text  n ON n.ID = m.TextID
                  WHERE g.CreatureID = t.entry
                    AND ((n.Probability0>0 AND n.BroadcastTextID0<>0) OR (n.Probability1>0 AND n.BroadcastTextID1<>0)
                      OR (n.Probability2>0 AND n.BroadcastTextID2<>0) OR (n.Probability3>0 AND n.BroadcastTextID3<>0)
                      OR (n.Probability4>0 AND n.BroadcastTextID4<>0) OR (n.Probability5>0 AND n.BroadcastTextID5<>0)
                      OR (n.Probability6>0 AND n.BroadcastTextID6<>0) OR (n.Probability7>0 AND n.BroadcastTextID7<>0)))
  AND (EXISTS (SELECT 1 FROM creature_queststarter q WHERE q.id = t.entry)
    OR EXISTS (SELECT 1 FROM creature_questender  q WHERE q.id = t.entry));
```

This predicate yields **1,206** entries — and the set of entries that actually stopped being logged is
exactly those 1,206 (`A_set \ B_set = 1206`; `B_set \ A_set = 0`; symmetric difference 0). The same
predicate with the loadability clause also reproduces the boot's own counts exactly (class A = 122,
class B = 3163), which validates the loader replication.

**Deviation from the ticket's expected 1,209 / 1,954.** The ticket's arithmetic is
`3,163 − 1,209 = 1,954`. On this DB snapshot the class-B set (byte-identical to the 3,163 the check
logged — every logged entry satisfies the predicate above, and the DB's class-B count is 3,163) has
**1,206** quest-relation entries, so the honest result is `3,163 − 1,206 = 1,957`. No predicate tried
on the logged set produces 1,209 (raw rows = valid-quest rows = 1,206; adding the QUESTGIVER bit =
2,084; game-event relations contribute 0; the 295 broken-`creature_template_gossip` entries are
already inside the 3,163). The 1,209 appears to be carried over from `BATCH2.md` §2, where it is the
quest-row count of that document's wider 5,197-entry "class B" census, not of the check's 3,163.

## 3. Three-direction proof (mutate one row → restart → read census → restore)

Each restart is `sqlOnly` (updater + container restart); the census is the `SqlDetail.log` of that one
boot.

| dir | mutation | entry | result |
|---|---|---|---|
| (i) | `INSERT INTO creature_questender (id,quest,VerifiedBuild) VALUES (1749,1,0);` — 1749 `npcflag=3`, no menu, was reported | 1749 | **silent**; (b) = **1956** |
| (ii) | `UPDATE creature_template SET npcflag=3 WHERE entry=2153;` — 2153 `npcflag=1`, no quest relation | 2153 | **still reported**; (b) = **1957** |
| (iii) | `INSERT INTO creature_template_gossip (CreatureID,MenuID,VerifiedBuild) VALUES (19622,999999,0);` — menu 999999 absent, loader rejects it (`creature_template_gossip has gossip definitions for menu id 999999 but this menu doesn't exist`) | 19622 | **still reported** |

All four mutated rows (1749 `npcflag=3`, 2153/13179/19622 `npcflag=1`, no `creature_questender` for
1749, no `creature_template_gossip` for 19622) were restored before the final boot.

## 4. Reload path still emits the check

`reload creature_template 2153 13179` (console) added exactly one new (b) line — 2153, reported — and
none for 13179 (it has quest 6825 "Call of Air - Guse's Fleet" → silenced). (b) count 1957 → 1958.
`HandleReloadCreatureTemplateCommand` (`cs_reload.cpp:457`) therefore keeps running the refined check.

## 5. Whole-file digit-normalised diff of `SqlDetail.log` (A vs B)

`sed 's/[0-9]\+/#/g' | sort | uniq -c`, then `diff`: 91 differing lines total. Categorised:

* the class-B counter line: `3163 … but gossip menu is unassigned.` → `1958 …` (1957 boot + 1 reload);
* 61 lines of character-session SQL (`character_*`, `battlenet_*`, `realmlist` SELECT count,
  `UPDATE characters SET … 'Furybot'/'Trailbot'`, `battle_pet_slots`) — the A-arm was captured after
  the two bots had logged in, the B-arm immediately at boot;
* 22 lines of first-boot-only bookkeeping (`REPLACE INTO \`updates\`` for the 16 updates applied at
  the first boot, `INSERT INTO uptime`, `UPDATE version SET core_version`, `START TRANSACTION` /
  `COMMIT` counts) plus the revision/branch string (`… (bots branch)` → `… (slice/gossip-check-refine
  branch)`);
* the deliberate reload's `SELECT … FROM creature_template … WHERE entry = # OR # = #` count (1 → 3,
  two extra reloads).

**No `>> Loaded …` counter, no class-(a) line, and no other `sql.sql` class differs.** The only
check output that moved is the class-B line.

## 6. Residual still-reported classes (the 1,957)

* `npcflag == 1`: **293** — 3 with a `ScriptName` script (`boss_kaelthas` 19622,
  `boss_felblood_kaelthas` 24664, `npc_announcer_toc5` 35005) and 290 whose
  `creature_template_gossip` row names an unloadable menu. 0 have neither.
* role bit (`npcflag != 1`): **1,664**, top values `3` 805, `129` 122, `8193` 102, `4194433` 89,
  `4225` 75, `65665` 72, `66177` 64, `17179869185` 46.
* quest-relation entries left in the census: **0** (the predicate emptied that class).
