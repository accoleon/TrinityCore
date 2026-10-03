# Item 317 — DBErrors boot flood residual: core-side `CreatureModelInfo` synthesis

Slice `modelinfo`, branch `slice/modelinfo`, base `bots` @
`a1d202cd30a185337a3dd4d60409c2ab44400ebf` (a1d202cd30). Compiles and runs as
`TrinityCore rev. a1d202cd30a1+ ... (slice/modelinfo branch)`.

DB data note: the slice's database is a reflink of the DB template, captured at
`1fe1a99b3a`. Its counts differ by a handful from the live `world` DB quoted in the task
context (e.g. distinct displays missing a model row: 14,992 here vs 14,982 in the live
reference count once the non-existent-display carve-out is removed — see below). All
numbers in this file are the slice's own, measured end to end.

## The change

`src/server/game/Globals/ObjectMgr.cpp` (only file changed):

1. **One file-scope trigger list.** The former local
   `uint32 trigggerCreatureModelFileID[5]` inside `LoadCreatureModelInfo` is hoisted to
   `static constexpr uint32 TriggerCreatureModelFileIDs[5] = { 124640, 124641, 124642,
   343863, 439302 };` plus `static bool IsTriggerCreatureModelFileID(uint32)`. Both sites
   (`LoadCreatureModelInfo` and the new synthesis) call the helper — one list, one file,
   no config knob.
2. **Synthesis instead of the flood.** In `LoadCreatureTemplateModels`, the
   `if (!modelInfo) TC_LOG_ERROR(... "No model data exist ...")` branch is replaced by an
   insert into the same `_creatureModelStore`:

   | field | source |
   |---|---|
   | `gender` | `CreatureDisplayInfoEntry::Gender` (mirrors `LoadCreatureModelInfo`'s `GENDER_UNKNOWN → GENDER_MALE`) |
   | `is_trigger` | `CreatureModelData(displayEntry->ModelID).FileDataID` ∈ `TriggerCreatureModelFileIDs` |
   | `bounding_radius` | `CreatureModelData.CollisionWidth / 2` (init `DEFAULT_PLAYER_BOUNDING_RADIUS` if the model-data row is absent) |
   | `combat_reach` | `DEFAULT_PLAYER_COMBAT_REACH` (1.5f) |
   | `displayId_other_gender` | 0 |

   Because the entry is inserted into `_creatureModelStore`, every consumer
   (`Creature::SetDisplayId`, `Creature::SetObjectScale`, `Creature::HasInvisibleModel`,
   `CreatureTemplate::GetFirstVisibleModel/GetFirstInvisibleModel`, `Unit::SetDisplayId`)
   sees it through the unchanged `GetCreatureModelInfo`. The insert is done once per
   display: the next row referencing the same display finds it and does not re-log.
3. The `!displayEntry` ("this can crash the client") path and the
   displays-with-a-DB-row path are untouched. `displayScale`/`Models` push behaviour is
   unchanged.

### Log channel (deviation from the brief, deliberate)

The brief asked for `TC_LOG_INFO("sql.sql", ...)`. The repo's log config is
`Logger.sql.sql=5,DBErrors` (Error-only; the dist carries `5,Console DBErrors`), so an INFO
line on `sql.sql` is **silently dropped** — measured: after the first build the per-display
INFO count in `DBErrors.log`, `Server.log` and everywhere else was **0** while the
synthesis had in fact run (the ERROR class had already fallen to 0). To keep the derivation
auditable, the per-display line is emitted as
`TC_LOG_INFO("server.loading", ...)` — the same Info logger every other loader audit line
uses, which reaches `Server.log` (`Logger.server=3,Console Server`). No config knob was
added or changed; this is the one existing-convention deviation, and it is what makes the
"count equals …" acceptance checkable.

## A/B census (paired boot of the same slice, same DB)

Census command from the task (whole-file, numbers normalised):

```
awk '{t=$0; gsub(/[0-9]+/,"N",t); n[t]++; b[t]+=length($0)+1} END{for(k in n) printf "%d|%d|%s\n", b[k], n[k], k}' logs/worldserver/DBErrors.log | sort -rn
```

`DBErrors.log` is opened `w`, so each boot is a fresh file.

| arm | build | total lines | classes | ``No model data exist for `CreatureDisplayID` = N listed by creature (Entry: N).`` |
|---|---|---|---|---|
| A (pre-change) | `a1d202cd30a1` | **68,555** | 696 | **28,219** |
| B (post-change) | `a1d202cd30a1+` | **40,336** | 695 | **0** |

Drop: **28,219 lines (−41.17 %)**, class count −1. (The live reference log at
`logs/worldserver/DBErrors.log` shows the same class at 28,219 of 68,556 lines; the slice's
A file differed by one unrelated line.)

**No other class changed** — full per-class count diff (not just `comm -3` on class names):

```
classes A: 696   classes B: 695
total A lines: 68555   total B lines: 40336
classes with changed counts: 1
  28219 -> 0 (-28219)  No model data exist for `CreatureDisplayID` = N listed by creature (Entry: N).
```

The pre-existing ``Creature (Entry: N) lists non-existing CreatureDisplayID id (N), this
can crash the client.`` class is unchanged at 48 lines (untouched `!displayEntry` path).

## Synthesized count == the DB gap

`Server.log`, post-change: **14,982** lines `No `creature_model_info` row for
`CreatureDisplayID` = N (creature Entry: N). Synthesized fallback from client DB2: …`.

SQL against the slice `world` DB:

```
creature_template_model rows                        = 378,683
creature_template_model distinct CreatureDisplayID  = 104,940
creature_model_info rows (== distinct DisplayID)    = 98,609
(missing pairs, missing distinct)
  SELECT COUNT(*), COUNT(DISTINCT ct.CreatureDisplayID) FROM creature_template_model ct
    LEFT JOIN creature_model_info cmi ON cmi.DisplayID=ct.CreatureDisplayID
   WHERE cmi.DisplayID IS NULL;                     = 28,232 pairs / 14,992 displays
same, excluding the 36 known non-existent displays  = 14,982 displays
```

14,982 is exactly the synthesized count. The 10-display difference between 14,992 and
14,982 is the subset of the 36 referenced display ids that are absent from client
`CreatureDisplayInfo` *and* absent from `creature_model_info`; those hits are intercepted by
the `!displayEntry` guard first and never reach the synthesis. The arithmetic in the flood
also closes exactly: the emitter fired once per (creature, display) pair reaching it, i.e.
28,232 missing pairs − 13 pairs belonging to those non-existent displays = **28,219**.

### Sample INFO lines (verbatim)

```
No `creature_model_info` row for `CreatureDisplayID` = 145208 (creature Entry: 267907). Synthesized fallback from client DB2: BoundingRadius 0.30555555, CombatReach 1.5, trigger false.
No `creature_model_info` row for `CreatureDisplayID` = 143721 (creature Entry: 263487). Synthesized fallback from client DB2: BoundingRadius 0, CombatReach 1.5, trigger false.
No `creature_model_info` row for `CreatureDisplayID` = 147245 (creature Entry: 262353). Synthesized fallback from client DB2: BoundingRadius 0.30555555, CombatReach 1.5, trigger true.
```

Cross-checked against client DB2 (`dev-tools/wowdb2`):

* display 145208 → `CreatureModelData` 7576 → `CollisionWidth 0.6111111044883728`;
  `0.6111111/2 = 0.30555555` ✔ (the task's 0.6111 → 0.306 example), `FileDataID 986648` not
  a trigger id → `false` ✔.
* display 143721 → `CreatureModelData` 17388 → `CollisionWidth 0.0` → `0` ✔ (faithful; some
  models genuinely carry no collision box).

Value distribution over the 14,982 synthesized displays: bounding radius 0.30555555 for
11,961 (the dominant 0.6111-width pattern), 0.25666666 for 448, 0 for 167, …; combat reach
1.5 for all; trigger `true` for 246, `false` for 14,736.

## Offline assertion: the synthesized set can never carry a bad id

* The synthesis branch is only reachable *after* `sCreatureDisplayInfoStore.LookupEntry`
  succeeded, so no synthesized entry can reference a display the client lacks.
* Checked exhaustively, not just by construction: the 14,982 display ids parsed out of the
  `Server.log` synthesized lines were all looked up in the client's `CreatureDisplayInfo`
  (120,984 rows, `dev-tools/wowdb2`): **0 absent**.
* The 36 referenced display ids that *are* absent from `CreatureDisplayInfo` were confirmed
  absent (reported present: `[]`); they belong to the pre-existing `!displayEntry` class
  (48 lines), which is untouched and unchanged in the B arm.

## Behaviour proof (spawned affected entry, in the client)

Chosen spawn: `creature` guid **294005**, entry **8664** (`Sunwalker Saern`), map 1 at
`(-1408.14, -142.071, 159.337)`, whose `creature_template_model` display is **145208** — a
synthesized display (BR 0.30555555 / CR 1.5 / trigger false, INFO line above).

Client (headless compositor), account `test@test`, character **Amelia/17**:

1. `wow_client launch --no-harness` → world socket; `enter-world` → `in world: Amelia is online`.
2. `.go creature 294005`, then `.go offset 0 -6` to stand the camera facing it;
   `/target Sunwalker Saern`.
3. `shot` → `shot-affected-spawn-targeted.png` (target frame `Sunwalker Saern`, models
   rendered, no client crash, no disconnect).
4. Resurrected via the console (`revive Amelia`) and re-shot →
   `shot-affected-spawn-revived.png` — character alive, target still `Sunwalker Saern`, the
   NPC model rendered.

`client.sh status` afterwards: container `running`, `inputd: ready`, geometry `exact`,
`sockets 8181 8185`, `in world: Amelia/17`, `processes: Wow.exe … sway …`. No client or
worldserver error mentioning the model/display id; `World initialized` once.

**Harness limit (stated explicitly):** the in-game test addon's `read` bar exposes the LFG
quartet only, and `.npc info` prints `DisplayID`/`NativeDisplayID` but not bounding radius /
combat reach; the chat burst scrolls its first line off before a capture. So the
bounding-radius/combat-reach values are proven by (a) the INFO lines, (b) the DB2
`CollisionWidth` cross-check above, and (c) the fact that `Creature::SetDisplayId` /
`SetObjectScale` read exactly the store entry written here — not by a captured unit field.

## `world` DB untouched

* No SQL file added: `git -C tree status --porcelain` shows only
  ` M src/server/game/Globals/ObjectMgr.cpp`.
* `creature_model_info` rows: 98,609 before (A arm) and 98,609 after (B arm); distinct
  DisplayID 98,609 == 98,609.
* `creature_template_model` rows: 378,683 before and after.
* No matching `updates` row was introduced.
* Nothing is hand-applied: the boot is the only writer, and it wrote nothing.

## Callers re-checked

`GetCreatureModelInfo` / `_creatureModelStore` references (grep over the tree) are all read
sites of the same store; the signature is unchanged, so no call site needed editing:

* `Entities/Creature/Creature.cpp:151,161` (`GetFirstInvisibleModel`/`GetFirstVisibleModel`,
  consume `is_trigger`)
* `Entities/Creature/Creature.cpp:2859` (`HasInvisibleModel`, `is_trigger`)
* `Entities/Creature/Creature.cpp:3659,3670` (`SetObjectScale`/`SetDisplayId`, consume
  `bounding_radius`/`combat_reach`)
* `Entities/Unit/Unit.cpp:10881` (gender)
* `Events/GameEventMgr.cpp:1369,1375` (guards)
* `Globals/ObjectMgr.cpp:1621` (definition), `:1691,1698` (`GetCreatureModelRandomGender`),
  `:1733,1749` (`LoadCreatureModelInfo`), `:2246` (`creature` spawn validation)
* `Globals/ObjectMgr.h:1042,1809` (declaration, `CreatureModelContainer`)

Build is clean (`worldserver` link, `bnetserver` untouched).

## Reproduce

```
wow_db2 / stack A: boot the slice at a1d202cd30a1, capture DBErrors.log, run the census awk
change: stacks/active/modelinfo/tree/src/server/game/Globals/ObjectMgr.cpp
stack B: ./dev-loop.sh --stack modelinfo, capture DBErrors.log + Server.log, rerun census
```
