# Item 207 — C++ halves (slice `healpick207a`)

Roadmap item 207, the two C++ halves only (the AoE-ladder SQL and the heal-swap
enablement belong to the sibling slice):

1. `BotRotationMgr::ResolvePartyHealTarget` picks by the urgency score
   `rolePriority + (100 - health%)` (tank 100 / real player 90 / healer 80 / damage 50),
   highest wins, ties to the first member seen (strict `>`); every filter
   (same map, alive, below band, `IsHealInFlightOn`, `Bot.Heal.Range` + LOS) and
   `++pick.Candidates` is unchanged. `pick.Why` names the reason.
2. The `TargetKind::PartyMember` case drops only the `Instanceable()` term when
   `Bot.Heal.OpenWorld` is 1; `= 0` (default) is the old gate byte-for-byte, and
   `IsPartyHealer(bot)`, the empty-map guard and `Bot.Heal.Enabled` are kept.

Files touched: `src/server/game/Bots/BotRotationMgr.cpp`, `BotRotationMgr.h`.

## Build seed (2026-10-05, second spawn)

The first spawn's `build/` was empty, so its build was a full from-scratch compile
that blew the cap. This spawn used the prepared host build tree:

```
cp -a --reflink=always /home/accoleon/wowmidnight/build/warm-207 \
   /home/accoleon/wowmidnight/stacks/active/healpick207a/build
find /home/accoleon/wowmidnight/stacks/active/healpick207a/tree \
   -exec touch -d '2026-10-01 00:00:00' {} +
```

- Arm A (`1ffd013bd82a`, detached): `op=build` recompiled 10 TUs and linked in
  **2 s** — the seed's binary *is* arm A, so this was effectively a deploy.
- Arm B (`slice/healpick207a`): **4 s** after the include fix below (one TU + link).
  The seed recipe was therefore essential: the real build wall-clock was seconds,
  not the ~40 min a fresh tree costs.

## Compile defect found in the committed branch (and fixed)

`491b9e8705` did **not** compile:

```
/src/src/server/game/Bots/BotRotationMgr.cpp:3514:19: fatal error:
  use of undeclared identifier 'sBotMgr'
```

`BotRotationMgr.cpp` used `sBotMgr->IsBotLoggedIn(...)` without including
`BotMgr.h` (the header that declares the global and the method — every other
`Bot*.cpp` that uses it includes it). Minimal fix, no semantic change:

```
 #include "BotRotationMgr.h"
 #include "BotLfgMgr.h"
+#include "BotMgr.h"
 #include "CellImpl.h"
```

The previous spawn's build never reached compilation, so this was not caught.

## Open-world probe — VERIFIED (half 2)

Arm B. Party: `Amelia` (client, real player) + `Trailbot` (tank) + `Furybot`
(fury) + `Hadrian` (holy paladin, `IsPartyHealer`). All at ElwynnForest
`(-9617.1, -288.9, 57.3) map 0`, out of combat, healer parked 2 yd away.

- **`Bot.Heal.OpenWorld = 0`** — tank and dps wounded via the client GM
  (`/target` + `.damage`); `Bots.log` gained **no** `heals '...'` line.
- **`Bot.Heal.OpenWorld = 1`** (`.reload config` after the slice conf flip) —
  healed:

```
Bot 'Hadrian' heals 'Trailbot' with ladder spell 20473 (band 85%; 'Trailbot' at 96%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 20473, band 85%)
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 100%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 85673, band 60%)
```

So `= 1` lifts the instance-only gate for `party_member` outdoors, and `= 0`
keeps it (no outdoor heal). The `heals nothing` lines are
`ResolvePartyHealTarget`'s own refusal reason.

Wound ground-truth (`characters.health` after `.bots save`): `Trailbot` 11624
max → 10403, `Furybot` 8768 max → 3199 (bots regenerate out of combat, so the
sampled values drifted above the intended 70 % / 17 %).

## Half 1 (urgency score) — NOT verified live (blocker)

The heal burst above is *sequential* (Trailbot wounded, healed, then Furybot
wounded, healed), so it does **not** discriminate tank-first from the score:
at no logged instant were the tank and the dps both inside the band. The
simultaneous probe (tank ≈70 %, dps ≈17 % → arm A tank, arm B dps) and the
~450-500 s LFG regression per arm were not reached before the 50-minute cap.
Arm A (the old tank-first rule) can only be observed in an instance, which that
probe still needs.

## Snapshot

- Arm A bin: `TrinityCore rev. 1ffd013bd82a ... (bots branch)` — deployed, 5 bots online.
- Arm B bin: same banner after `op=build` on `slice/healpick207a`.
- `RestartCount` / flood markers: not measured (regression not run).

## Picker probe (half 1) — second pass 2026-10-06

Party (Amelia's Stockade instance, map 34): `Amelia` (client, real player) +
`Trailbot` (tank, protection) + `Furybot` (dps, fury) + `Hadrian` (holy paladin,
`IsPartyHealer`). Wounds applied with the client GM (`/target` + `.damage`),
pre-heal state read back from `characters.health` after `.bots save` (the healer
was parked out of `Bot.Heal.Range` on map 34 while the wounds were set, so they
persisted). Out of combat, so the `633` Lay-on-Hands rung (`in_combat and
hp<=25`) is skipped and `20473` Holy Shock (band 85) is the first party-heal
rung.

### Arm B (the branch) — discriminating

Pre-heal state (both inside the 85 % band):

| member | role | health / max | % | score = role + (100-pct) |
|---|---|---|---|---|
| Trailbot | tank | 7904 / 11624 | 68.0 | 100 + 32 = 132 |
| Furybot  | dps  | 263 / 8768   | 3.0  | 50 + 97 = 147 |

Cast (Bots.log):

```
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 91%)
```

The healer picked the **damage member**, not the tank, with both eligible —
which the tank-first rule cannot do (it would have healed Trailbot). This is the
scored picker choosing correctly.

### Arm A (the unmodified `bots` tip, tank-first) — NOT captured cleanly (blocker)

With `1ffd013bd82a` checked out (`op=build`, 1 s) the same party was re-seated
and re-wounded. The tank heal that appears —

```
Bot 'Hadrian' heals 'Trailbot' with ladder spell 20473 (band 85%; 'Trailbot' at 95%)
```

— came from a *sequential* wound (the tank was damaged first while the healer was
already adjacent), so it does not distinguish tank-first from the score. A state
with the tank and the dps **simultaneously** in band could not be held on arm A:
the tank's wound (aimed at ~84 %) regenerates ~0.1 %/s and drifts back above the
85 % band over the seconds-to-minutes the `docker attach` console teleport and
the `reload config` take, and whenever `20473` was on its ~9 s cooldown the only
remaining party-heal rungs were the lower-band ones (60/50 %) that only the
deeply-wounded dps qualified for — so the observed casts named the dps either
way.

Net: arm B shows the scored picker beats tank-first; arm A's own "tank" cast is
not a controlled simultaneous comparison and is reported as such.
