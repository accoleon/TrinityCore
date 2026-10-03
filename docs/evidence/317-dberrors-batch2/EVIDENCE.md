# Item 317 residual, batch 2 — DBErrors boot families with a provable no-op fix

Slice `slice-317b2`, branch `slice/slice-317b2`, base `bots` @
`a26439959ca3b049d050034a43043c99ec7c1321` (a26439959c).
Migration: `sql/updates/world/master/2026_10_02_07_world_dberrors_batch2.sql`
(id allocated by `wow-sql-migration next --db world --stream tree --slug dberrors_batch2`).

Rule applied throughout: a family is DELETEd/UPDATEed **only** when the loader at boot
`continue`s past the row or overwrites the field in memory, so persisting the loader's own
value cannot change runtime behaviour. Every statement uses the loader's own logged row set
(the exact ids/spells/guids printed in `SqlDetail.log`), the same shape as the landed
`2026_10_02_03_world_dberrors_orphan_rows.sql` / `2026_10_02_04_world_dberrors_residual_families.sql`.

## Method

A-arm = the slice's first boot (migration absent). B-arm = the same DB after
`wow_stack op=build sqlOnly=true` (the updater applied the migration). `DBErrors.log` is
recreated per boot (so each arm's file is that boot's own output).

```
grep -oE "\[aggregated\] [a-z_.]+: [0-9]+ occurrence" <logs>/DBErrors.log | sort -u
```

A-arm raw log: `A-DBErrors.log` (3568 lines / 505471 bytes). B-arm: `B-DBErrors.log`
(3562 lines / 502251 bytes). Family list: `A-families.txt` / `B-families.txt`.

`[aggregated]` families are **occurrence counts**, not file lines: reaching a family's
count to 0 removes its one summary line, while the per-row detail lives in `SqlDetail.log`.

## A/B per family (occurrence counts)

| family | A | B | how |
|---|---|---|---|
| area_trigger | 20 | **0** | DELETE `areatrigger_teleport` (client DB2 id absent) |
| conversation_line | 40 | **25** | DELETE `conversation_line_template` rows for absent client ConversationLine (the 25 "missing template for line" content lines stay) |
| creature_addon_aura | 157 | **0** | remove the 157 unresolvable/temporary aura tokens |
| creature_display | 96 | **48** | DELETE 48 `creature_template_model` rows for absent client display ids (the 48 "no existing display id" content lines stay) |
| gameobject_addon | 26 | **0** | DELETE orphan `gameobject_addon` guids |
| npctext | 85 | **45** | zero the 40 masked Probability/BroadcastText columns (the 45 zero-probability-sum content rows stay) |
| quest_offer_reward | 61 | **0** | UPDATE `EmoteN = 0` |
| spawn_group_members | 104 | **26** | DELETE 78 `spawn_group` members whose spawn is absent (the 26 "already a member" rows stay) |
| spawn_tracking_state | 21 | **0** | DELETE `spawn_tracking_state` rows for spawns not in a spawn tracking |
| trainer_spell | 35 | **0** | DELETE `trainer_spell` rows with an absent client skill |
| conversation_actors | 194 | 194 | untouched — report (see below) |
| creature_template_gossip | 836 | 836 | untouched — report |
| gameobject_data | 655 | 655 | untouched — report |
| gossip_menu | 71 | 71 | untouched — report |
| pet_level_stats | 165 | 165 | untouched — report |
| quest_objective | 2638 | 2638 | untouched — report |
| quest_relation_creature | 2030 | 2030 | untouched — report |
| quest_relation_gameobject | 181 | 181 | untouched — report |
| quest_template | 990 | 990 | untouched — report |
| spawn_missing_template | 23 | 23 | untouched — report |
| ui_map_quest_line | 73 | 73 | untouched — report |
| vendor | 150 | 150 | untouched — report |

Total aggregated occurrences 8651 -> 8150 (**-501**). No family rose.

**Nothing else changed.** Normalising every non-aggregated class (digits -> `N`) and diffing
A vs B gives exactly ten A-only lines and four B-only lines: the six families that reached 0
and the four reduced families. No non-aggregated class appeared, vanished, or changed count
(`comm` of the two normalised class sets).

## Emitters for the families changed

1. `areatrigger_teleport` — `Globals/ObjectMgr.cpp:7163-7166`: logs "Area Trigger (ID: N) does
   not exist in AreaTrigger.dbc." then `continue` (never in `_areaTriggerStore`). 20 rows.
2. `creature_template_model` — `Globals/ObjectMgr.cpp:675-679`: "lists non-existing
   CreatureDisplayID id (N), this can crash the client." then `continue` (never in
   `CreatureTemplate::Models`). 48 rows.
3. `conversation_line_template` — `Globals/ConversationDataStore.cpp:52-56`: "has template for
   non existing ConversationLine (ID: N), skipped" then `continue`. 15 rows.
4. `gameobject_addon` — `Globals/ObjectMgr.cpp:1392-1396`: "... does not exist but has a record
   in `gameobject_addon`" then `continue`. 26 rows.
5. `spawn_group` — `Globals/ObjectMgr.cpp:2855-2859`: "Spawn data with ID (type,id) not found,
   but is listed as a member of spawn group N!" then `continue` (member never assigned). 78 pairs.
6. `spawn_tracking_state` — `Globals/ObjectMgr.cpp:11887-1191`: "... not part of a spawn
   tracking. Skipped." then `continue`. 21 rows.
7. `trainer_spell` — `Globals/ObjectMgr.cpp:9323-9328`: "references non-existing skill
   (ReqSkillLine: N) ... ignoring" then `continue` (never added to `spellsByTrainer`). 35 pairs.
   (ReqSkillLine=0 would instead make the loader ACCEPT the row -> a behaviour change; only the
   DELETE is neutral.)
8. `quest_offer_reward` — `Quests/QuestDef.cpp:229-234`: "has non-existing EmoteN (N) set for
   quest N. Skipped." then `continue` (`OfferRewardEmote[i]` stays 0). 61 rows.
9. `npc_text` — `Globals/ObjectMgr.cpp:6324-6332` zeroes Probability **and** BroadcastTextID for a
   non-existing BroadcastText; `:6334-6338` zeroes Probability when a non-zero probability has no
   BroadcastTextID. 40 rows.
10. `creature_template_addon` / `creature_addon` `auras` — `Globals/ObjectMgr.cpp:852-856`
    (template) / `1279-1283` (spawn) skip a token whose spell does not resolve;
    `:866-870` / `:1293-1297` skip a token whose spell has `GetDuration() > 0`. Removing exactly
    that token from the space-separated string leaves the tokenised in-memory aura list identical.
    157 rows.

Apply proof (`Server.log`): `>> Applying update "2026_10_02_07_world_dberrors_batch2.sql" 'EC29668'...`
`updates` row: `2026_10_02_07_world_dberrors_batch2.sql  EC29668111551DEC0A8D525A2313D52F3A5025A7  RELEASED  2026-10-03 04:47:04`.
Post-state: every targeted table/id/column now returns 0 affected rows (verified by SQL against
the slice's `world` DB).

## Families deliberately NOT touched (data for the next batch)

- **conversation_actors (194)** — `Globals/ConversationDataStore.cpp:90` (invalid creature guid)
  and `:118` (invalid creature id) both `continue`. The 193 logged guid rows are entirely empty
  (`ConversationActorGuid=0 AND CreatureId=0 AND NoActorObject=0 AND ActivePlayerObject=0`): the
  row's *intent* is unrecoverable (most likely `NoActorObject=1`), so this is a content bug in the
  row, not an absent counterpart. Left for a content pass.
- **creature_template_gossip (836)** — `Globals/ObjectMgr.cpp:516` `continue`s when the menu id has
  no `gossip_menu` row; a `gossip_menu` row TDB could author may legitimately exist -> content.
- **gossip_menu (71)** — `Globals/ObjectMgr.cpp:9583` `continue`s when `TextID` has no `npc_text`
  row; the `npc_text` row is world-DB content that could be authored.
- **gameobject_data (655)** — the four checks (`CheckGOLockId` `ObjectMgr.cpp:7531`,
  `CheckGOSpellId` `:7550`, SpellFocus `:7699`, PageText `:7717`) only log: there is **no**
  in-memory change, so no SQL edit is provably neutral. Missing lock/spell/page-text content.
- **pet_level_stats (165)** — `Globals/ObjectMgr.cpp:3807` copies the previous level in memory
  (`pInfo[level] = pInfo[level-1]`) because the DB row is absent; a missing-content row (could be
  authored), not a bad row.
- **quest_objective (2638)** — `Globals/ObjectMgr.cpp:5018/5068/5076` (and siblings) log then
  `break`: the objective stays loaded, no skip/mask. Missing areatrigger/gameobject/creature/item
  or an unhandled objective type (a code gap) -> content/code.
- **quest_relation_creature (2030)** — `Globals/ObjectMgr.cpp:8626/8640` log only; the relation
  **is** kept. The fix (add `UNIT_NPC_FLAG_QUESTGIVER` or drop the relation) is a content decision
  that changes behaviour.
- **quest_relation_gameobject (181)** — `Globals/ObjectMgr.cpp:8598/8612` log only; same shape.
- **quest_template (990)** — `Globals/ObjectMgr.cpp:5091` (`ItemDrop`), `:5246`
  (`RewardNextQuest`), `:4850` (`QuestSortID`) log only ("no changes, quest can't be done").
- **spawn_missing_template (23)** — `Globals/ObjectMgr.cpp:2558` skips a `gameobject` spawn whose
  entry has no `gameobject_template` row; the template is world-DB content a TDB update could
  author.
- **ui_map_quest_line (73)** — `Globals/ObjectMgr.cpp:11534` skips an empty/non-existing questline;
  questline content.
- **vendor (150)** — `Globals/ObjectMgr.cpp:9847` (no vendor flag -> ignore) and `:9890`
  (`maxcount` with `incrtime=0` -> `IsVendorItemValid` false). The flag fix changes behaviour and
  zeroing `maxcount` would make the item unlimited; content pass.
- **Remainder of the three partial families** (kept, content):
  - `conversation_line` 25 = `ConversationDataStore.cpp:266` (a `conversation_template` references
    a line with no template row).
  - `creature_display` 48 = `ObjectMgr.cpp:1099` (a template whose every model row is invalid).
  - `npctext` 45 = `ObjectMgr.cpp:6339-6341` (probability sum 0 -> row skipped; content).
  - `spawn_group_members` 26 = `ObjectMgr.cpp:2860` (already a member of another group; deleting
    would change which group wins).

## Acceptance checks

- `wow-sql-migration check --tree stacks/active/slice-317b2/tree --stack slice-317b2` — verdict **ok**;
  new file is `world files=130 applied=129 pending=1 newest=2026_10_02_06_...` (id free and newer).
- `worldserver --version` (slice container) = `TrinityCore rev. a26439959ca3 ... (bots branch)` = the
  slice's built revision.
- Both arms reached "World initialized" (A observed live before the restart; B = the boot that
  applied the migration).
