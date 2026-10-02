# Roadmap item 237 — `DB2Manager::GetRedirectedContentTuningId` bit-test fix

Slice `237-cctuning`, branch `slice/237-cctuning`, worktree
`stacks/active/237-cctuning/tree`.

## The change (one line)

`src/server/game/DataStores/DB2Stores.cpp`, inside `DB2Manager::GetRedirectedContentTuningId`
(line 2200 before the edit), `block`/`flag` stay `RedirectEnum / 32` / `RedirectEnum % 32`:

```diff
-            if (flag & redirectFlag[block])
+            if (redirectFlag[block] & (1u << flag))
                 return conditionalContentTuning->RedirectContentTuningID;
```

`flag` is a bit *index*; the old predicate used it as a bit *mask*, so index 0 (`0 & x == 0`)
could never fire while an odd index fired whenever any of its bits was set. RoleplayCore's copy
(`third-party-cores/RoleplayCore/src/server/game/DataStores/DB2Stores.cpp:2383`) has the corrected
form and is identical apart from this line. Nothing else in the file changed.

Binary identification: pre-fix `TrinityCore rev. 644245c92548 … (slice/237-cctuning branch)`;
post-fix `TrinityCore rev. 644245c92548+ …` (the `+` marks the dirty tree carrying the one line).

## Arm A — witness (`ConditionalContentTuning`, read-only client DB2)

`dev-tools/wowdb2/bin/wowdb2 find ConditionalContentTuning --where ParentContentTuningID=18 --json`

```json
[
 { "ID": 62,   "OrderIndex": 0, "RedirectContentTuningID": 1796, "RedirectFlag": 1,    "RedirectEnum": 0 },
 { "ID": 1364, "OrderIndex": 2, "RedirectContentTuningID": 3011, "RedirectFlag": 8192, "RedirectEnum": 13 },
 { "ID": 3528, "OrderIndex": 1, "RedirectContentTuningID": 5087, "RedirectFlag": 0,    "RedirectEnum": 34 }
]
```

`dev-tools/wowdb2/bin/wowdb2 find ConditionalContentTuning --where ParentContentTuningID=44 --json`

```json
[
 { "ID": 1,    "OrderIndex": 0, "RedirectContentTuningID": 1744, "RedirectFlag": 1,    "RedirectEnum": 0 },
 { "ID": 1304, "OrderIndex": 2, "RedirectContentTuningID": 3011, "RedirectFlag": 8192, "RedirectEnum": 13 },
 { "ID": 3437, "OrderIndex": 1, "RedirectContentTuningID": 5087, "RedirectFlag": 0,    "RedirectEnum": 34 }
]
```

Resolution for parent 18 (viewer word 0 = bit 0 set, the only word the server writes):

* `flag & redirectFlag[0]` — child `enum 13` (`flag = 13`, any bit of 13 in `0x1`) → **3011**.
* `redirectFlag[0] & (1u << flag)` — child `enum 0` (`1u << 0 & 0x1`) → **1796**; parent 44 → **1744**.
* child `enum 34` (`block = 1 >= redirectFlag.size() == 1`) is skipped by both predicates.

### Table counts (whole `ConditionalContentTuning` = 2554 rows, measured)

| quantity | value |
|---|---|
| total rows | 2554 |
| reachable (`RedirectEnum < 32`) | 1720 |
| `RedirectEnum >= 32` (unreachable: `ConditionalFlags` is a one-word vector) | 834 |
| reachable, `RedirectEnum == 0` (fire **only** under the fix) | 638 |
| reachable, odd index (fire **only** under the current predicate) | 835 |
| reachable, even non-zero index (fire under neither) | 247 |
| overlap between the 638 and the 835 | 0 (disjoint by parity) |
| rows with `RedirectFlag == 1 << (RedirectEnum % 32)` | 1720 |
| rows with `RedirectFlag == 0` (all at `RedirectEnum >= 32`) | 834 |
| rows whose target is a Chromie-Time expansion tuning (1700-1705, 2570) | 129, all `RedirectEnum == 0` |

The 834/638/835/247 split is the reachable divergence; whole-table aggregates (875 odd, 657
`enum == 0`) are wrong because the 834 `enum >= 32` rows can never fire. Note the bit test in the
witness reader prints the DB2 `int32` signed: 3 rows at `enum 31` read `RedirectFlag -2147483648`,
which is `0x80000000 = 1u << 31` — hence 1720, not 1717.

## Arm B — live re-measure (`.bots scaling`, entry 701 *Bloodscalp Mystic*, parent tuning 18)

Viewers placed on the same spawn: **Botwarrior** (level 12, `.bots chromietime Botwarrior df`,
`flags[0] = 1`) and **Raiford** (level 40, `.bots chromietime Raiford off`, `flags[0] = 0`
control). One slice, one rebuild between the arms.

### Pre-fix (unmodified binary)

```
Creature 'Bloodscalp Mystic' (entry 701, guid Creature-0-1-0-0-701-000000284F): spawn level 30, content tuning 18 of the spawn, and per viewer:
  'Botwarrior' level 12, Chromie Time df (record 16, mask 0x200), flags[0] 1, sees the spawn: yes, attacking it: no
    spawn tuning 18 -> viewer tuning 3011, band [10..90] -> level 11, hp x0.110, dmg x0.129, armor x0.613, base kill XP 61
  block for 'Botwarrior' (25 bytes): 02 00 00 3b 01 0b 00 00 00 0b 00 00 00 0a 00 00 00 5a 00 00 00 00 00 00 00 
    decoded: Level 11, EffectiveLevel 11, ScalingLevelMin 10, ScalingLevelMax 90, ScalingLevelDelta 0
  'Raiford' level 40, Chromie Time off, flags[0] 0, sees the spawn: yes, attacking it: no
    spawn tuning 18 -> viewer tuning 18, band [10..30] -> level 30, hp x1.000, dmg x1.000, armor x1.000, base kill XP 0
  block for 'Raiford' (25 bytes): 02 00 00 3b 01 1e 00 00 00 1e 00 00 00 0a 00 00 00 1e 00 00 00 00 00 00 00 
    decoded: Level 30, EffectiveLevel 30, ScalingLevelMin 10, ScalingLevelMax 30, ScalingLevelDelta 0
```

The df row is byte-for-byte the `level 12, df timeline` row recorded in
`docs/history/framework-log.md` (item 45, patch 0073): 3011, band 10..90, 0.110 / 0.129 / 0.613,
base kill XP 61 — i.e. the recorded number is the bug's output, reproduced.

### Post-fix (the one line applied, rebuilt)

```
Creature 'Bloodscalp Mystic' (entry 701, guid Creature-0-1-0-0-701-000000049F): spawn level 30, content tuning 18 of the spawn, and per viewer:
  'Botwarrior' level 12, Chromie Time df (record 16, mask 0x200), flags[0] 1, sees the spawn: yes, attacking it: no
    spawn tuning 18 -> viewer tuning 1796, band [10..81] -> level 12, hp x0.140, dmg x0.158, armor x0.639, base kill XP 75
  block for 'Botwarrior' (25 bytes): 02 00 00 3b 01 0c 00 00 00 0c 00 00 00 0a 00 00 00 51 00 00 00 00 00 00 00 
    decoded: Level 12, EffectiveLevel 12, ScalingLevelMin 10, ScalingLevelMax 81, ScalingLevelDelta 0
  'Raiford' level 40, Chromie Time off, flags[0] 0, sees the spawn: yes, attacking it: no
    spawn tuning 18 -> viewer tuning 18, band [10..30] -> level 30, hp x1.000, dmg x1.000, armor x1.000, base kill XP 0
  block for 'Raiford' (25 bytes): 02 00 00 3b 01 1e 00 00 00 1e 00 00 00 0a 00 00 00 1e 00 00 00 00 00 00 00 
    decoded: Level 30, EffectiveLevel 30, ScalingLevelMin 10, ScalingLevelMax 30, ScalingLevelDelta 0
```

Notes:

* The tracked df viewer moves 3011 → **1796** and its band 10..90 → **10..81**, exactly as the
  witness predicts; the per-target multipliers and base kill XP move with it
  (0.110/0.129/0.613/61 → 0.140/0.158/0.639/75). `ScalingLevelMax` in the update block goes
  `5a` (90) → `51` (81).
* The **control** viewer (`flags[0] 0`) is byte-identical old vs new: tuning 18, band 10..30,
  capital level 30, hp/dmg/armor x1.000, base kill XP 0, and the identical 25-byte block
  `… 1e 00 00 00 1e 00 00 00 0a 00 00 00 1e …`. The fix changes behaviour only for viewers with
  bit 0 set.
* The projected level differs (11 → 12) between arms because of `ScalingPlayerLevelDelta`
  (the bot's XP fraction changed across the restart), not the predicate: it is
  `clamp(targetLevel + delta, min, max)`, and both bands contain target 12. **With no flags the
  `ConditionalFlags` word is `0`, so `redirectFlag[0] & (1u << flag)` is 0 for every child — the
  function returns `contentTuningId` unchanged, identical to the old predicate's result.**
* The spawn guid differs (`…284F` → `…049F`) because the restart re-created the spawn; same
  entry, same spawn tuning 18.
* Post-restart both viewers came back with the persisted `df` timeline; the control was reset
  off live (`.bots chromietime Raiford off`) before re-measuring.

## Are patch 0073's recorded numbers invalidated?

The **df-timeline rows** of the item-45 table (`docs/history/framework-log.md`, patch 0073) are
invalidated: `3011, band 10..90` was the bug's output. Under the corrected predicate that viewer
resolves `1796, band 10..81`, so the multipliers and the base kill XP recorded for those rows move
(the level-12 row: `0.110 / 0.129 / 0.613 / 61` → `0.140 / 0.158 / 0.639 / 75`; the level-60 df row
would move similarly). The **no-timeline rows** are *not* invalidated — the control above reproduces
them exactly. The *mechanism* patch 0073 introduced (`Creature::GetViewerScalingLevels` resolving
with the viewer's flags, per-redirect caching, the per-viewer projection) is unaffected; only the
tuning id a flags-carrying viewer resolves to changes. `framework-log.md` already carries the
`Correction 2026-10-02 (roadmap item 237)` paragraph stating this; this file is its A/B.

## Paths exercised by the fix that were NOT separately re-measured

`.bots scaling` exercises `Creature::GetViewerScalingLevels` only. The other callers of
`GetContentTuningData` (Item/`ItemBonusMgr`, `Player` quest/LFG/dungeon, `ConditionMgr`,
`GameObject`, `BotGuideMgr`/`BotLfgMgr`) share the same corrected function and were not individually
re-probed; each with `flags == 0` is unchanged by the parity argument above (a zero word still
yields `contentTuningId`).
