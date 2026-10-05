# Item 207 — C++ halves (slice `healpick207a`, commit `491b9e8705`)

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

Files touched (only these, plus this file):
`src/server/game/Bots/BotRotationMgr.cpp`, `src/server/game/Bots/BotRotationMgr.h`.

## What was verified live

The slice's worldserver booted the **arm-A binary** — the unmodified `bots` tip:

```
TrinityCore rev. 1ffd013bd82a 2026-10-05 14:49:29 -0700 (bots branch) (Linux, x86_64, Release, Static)
```

Roster (`wow_stack op=console command="bots list"`): `Trailbot` protection (tank),
`Hadrian` holy (healer), `Furybot`/`Levelbot` fury, `Everard` frost. A client slice was
stood up and the GM character `Amelia` entered the world; the in-game GM path works
(a server-visible effect proved it):

```
Bot 'Furybot' accepting group invite
Bot 'Hadrian' goal set to 'none'.
Bot 'Trailbot' teleported to (128.0, -23.0, -30.0) map 34
Bot 'Trailbot' is inside instance map 34 (LFG state 'none'); holding guide route ...
```

The addon state bar (`./client.sh healpick207a read`) exposes health and LFG state and
was confirmed working:

```
{"version": 1, "sequence": 122, "checksum_ok": true, "field_count": 24,
 "fields": {"health_max": 3280, "power_max": 1605, "aura_count": 2,
 "bag_free": 155, "bag_items": 13, "lfg_state": 3, "lfg_role_queued": 4, "lfg_role_drawn": 2}}
```

## Blockers (not run within the 50-minute cap)

- **Compilation not observed.** The slice's `build/` was empty, so `wow_stack op=build`
  started a *full* TrinityCore build (`cmake configure (first-build)`, from 0 %), not the
  ~30 s incremental the brief assumed; it did not finish before the cap. The change is
  therefore committed but not yet compiled.
- **Picker probe (arm A vs arm B), open-world probe (OpenWorld 0 vs 1) and the
  ~450-500 s LFG regression run per arm were all not run.** The setup was mid-flight:
  the party formed and the tank reached map 34, but the GM (`Amelia`) was apparently not
  on the same instance (the teleported bot reported "its group has no real player on this
  map"), so the deterministic wound could not be placed before the build/cap. The
  compiled binary that must run these arms is the one this commit needs to produce.

The source diff is the deliverable; the verification recipe is unchanged and should be
run against the built arm B (and arm A = `bots` tip) in a fresh spawn with a warm build
directory.
