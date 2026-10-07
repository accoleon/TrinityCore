# Roadmap item 324 — open-world party assist (Leveling half): A/B evidence

Slice `assist324`, branch `slice/assist324`, one built binary
`TrinityCore rev. 1a2caa701cb1+ 2026-10-06 23:31:43 -0700 (slice/assist324 branch)`.
Source under test: `src/server/game/Bots/BotAI.cpp` + `BotAI.h` (see the commit below).

Fixture: the client character **Amelia** (test@test, SecurityLevel 3), grouped with two
roster bots on the `leveling` goal — **Sparky** (guid 34, level 18, frost) and **Shank**
(guid 33, level 16, assassination) — in the Westfall Harvest Watcher field at
`(-10217, 1117, 36)` map 0. `Bot.Assist.Leash` and `Bot.Assist.ThreatCeiling` left at
their defaults. `Bot.Rotation.Debug = 1` in both arms (a debug knob, not the arm variable),
so any bot attack would be visible in the log.

## Conf line per arm

The arm variable is one key in the slice's own `configs/bots.d/bots.conf` (a stack file,
never the root `configs/`):

```
arm A: 267:Bot.Assist.OpenWorld = 0
arm B: 267:Bot.Assist.OpenWorld = 1
```

The block written into the slice conf (for the root config to carry the same text):

```
#
#    Bot.Assist.OpenWorld
#        Description: Roadmap item 324. Enable the *open-world* party assist for
#                     a bot on the `Leveling` goal: grouped outdoors with a real
#                     player, it attacks the victim that player is fighting -
#                     and only that one, per bot (the real player the bot
#                     follows). It never picks an enemy of its own, so a
#                     follower never pulls, and the leash, the wait-for-attack
#                     grace and the threat ceiling apply exactly as they do
#                     in an instance. The `Questing` goal is not covered: its
#                     route owns its own target and its own walk (item 324's
#                     other half). 0 disables the assist - a follower just
#                     follows, and never fights.
#        Default:     0 - (Disabled)

Bot.Assist.OpenWorld = 0
```

`Bot.Rotation.Debug = 1` is also set in the slice conf (evidence aid; it prints
`rotation start_attack` / `rotation cast spell` lines per bot).

## Goal / roster

`.bots list`:

```
Bot pool: active, 2 enabled of 35 rostered, 2 online, 0 loading (Bot.AutoLogin.Min = 2, Max = 2).
Logged-in bots (2):
| Shank          | Player-1-00000021        | 2#27         | leveling   | assassinatio |                              | in world |
| Sparky         | Player-1-00000022        | 2#28         | leveling   | frost        |                              | in world |
```

Roster rows forced on (`UPDATE character_bot_roster SET enabled=0 WHERE guid NOT IN (33,34)`),
goal persisted in `character_bot_goal`:

```
guid  name     level  enabled  goal
33    Shank    16     1        1
34    Sparky   18     1        1
```

Group (`group_member`, guid 1 = leader Amelia guid 2):

```
1  2   0 0 0
1  33  0 0 0
1  34  0 0 0
```

## Client in world + camp capture

`wow_client enter-world` → `in world: Amelia is online`.
Captures at the camp: `client-evidence/20261007-005643-armA-camp2.png`,
`20261007-005709-armA-attack.png` (Sarden's Farm, Westfall, two+ Harvest Watchers;
the attack shot shows floating damage `365` on the target and its health bar dropping),
`20261007-011745-armB-camp-again.png` (arm B, Harvest Watcher present).

## Arm A — `Bot.Assist.OpenWorld = 0`

Amelia attacked a Harvest Watcher (`/target Harvest Watcher` + `/startattack`) and dealt
damage (capture above). Whole-`Server.log` counts:

```
0   assists
0   Sparky
0   Shank
0   rotation start_attack
0   rotation cast
```

And the bots stayed on their follow spots — `.bots position Sparky`:

```
Bot 'Sparky' is online at (-10220.8, 1113.8, 36.3) map 0, orientation 0.00.
```

(Amelia at -10217, 1117 — the bot is ~5 yd behind her, not at the fight.) Arm A passes:
no pick line, no bot attack, no bot damage, no motion.

## Arm B — `Bot.Assist.OpenWorld = 1` — NOT VERIFIED

The key was set to `1` and the worldserver restarted (the design's restart between arms):
`World initialized in 0 minutes 9 seconds`, and no `Missing name` line for the new key in
the boot. `.reload config` was also issued from the console after the edit.

In the arm-B session the attempt to reproduce arm A's attack FAILED: the client character
never held a victim again, so `anchor->GetVictim()` was null and the new pick had nothing
to adopt. Counts over the whole run (both arms, one log):

```
0   assists
0   Sparky
0   Shank
0   rotation start_attack
0   rotation cast
0   Harvest Watcher
```

NO pick line was produced. What was tried to give her a victim (headless client, one
session): `/target Harvest Watcher` + `/startattack` (3x, from different spots), a
right-click on the Harvest Watcher nameplate, action-bar taps (`key 1 1 2 3`),
`/cast Judgment`, autorun (`Num_Lock`) bursts of 0.8–2 s followed by re-target + attack,
and `.go xyz` to three Harvest Watcher spawn points. The nearest watcher nameplate was
always far up the screen (the character is a melee paladin; `/startattack` did not leave
the client), and the one long autorun burst ran her into a Coyote pack where she died
(`.revive` used to recover). The bots stood beside her the whole time (`Sparky` at
-10220.8, 1113.8 in the same session).

Diagnostics, in case the pick line's absence is not the fixture: `.bots list` goal lines
above are `leveling`; the conf line is `Bot.Assist.OpenWorld = 1`; the boot is clean
(no `Missing name`); `ResolveFollowTarget` returns Amelia (real-player group leader,
`BotAI.cpp:646`); `HasPartyMate()` is satisfied (2 party members on map 0). With a
non-null `anchor->GetVictim()` the pick must log, so the null victim is the working
explanation. Not proven beyond that.

## Not done

- Foreground/control-mob checks, follow-resumed-after-fight check, threat-ceiling re-run.
- `RestartCount` per container.
- Slice teardown: the stack is deliberately left up so arm B can be finished from the
  live state (client in world as Amelia at the camp).

## Commit

Code: `6b06f69603da2fa2ae72198e781b62c3b1eb0a97`
`Bots: open-world party assist for Leveling bots (roadmap item 324)`
Evidence doc: this commit.

## Arm B retry 2 — the harness bar (raw reads, no restart)

Main's retry-2 recipe, same session, no worldserver restart, no rebuild. The test addon was
installed (`addon install` → `WowTestHarness`) and the *client* container restarted so the bar
loads; `Bot.Assist.OpenWorld = 1` was already loaded in the running worldserver.

The bar works (`checksum_ok: true`, 30 cells). Verbatim reads (fields not listed are absent,
i.e. the encoder dropped them):

```
# no target
{"sequence": 11, "fields": {"health_max": 4270, "power_max": 1715, "x": -10217, "y": 1117,
 "z": 0.0, "facing": 0.0, "aura_count": 2, ...}}

# /target Harvest Watcher -> a target exists
{"sequence": 48, "fields": {..., "x": -10217, "y": 1117, "target_level": 18, "aura_count": 2, ...}}

# /wth ui select TargetFrame -> the target frame's rect
{"sequence": 122, "fields": {..., "ui_sel_x": 921, "ui_sel_y": 392, "ui_sel_w": 218,
 "ui_sel_h": 94, "ui_sel_enabled": 1}}

# two clicks at the portrait corner (941, 412): target gone, still no target_health
{"sequence": 170, "fields": {..., "ui_sel_x": 921, ...}}

# /target Harvest Watcher again -> target_level 17, pointer over the frame
{"sequence": 216, "fields": {..., "target_level": 17, "ui_sel_hover": 1, ...}}

# /startattack -> no target_health, aura_count back to 2 (nothing engaged)
{"sequence": 263, "fields": {..., "target_level": 17, ...}}

# key 1 2 3 4 5 6 -> cooldown_d 86.5 (an ability fired) and the target was lost
{"sequence": 312, "fields": {..., "cooldown_d": 86.5, ...}}

# .gm on + autorun 2.5 s -> she walked 38 yd east (x -10217 -> -10179)
{"sequence": 415, "fields": {..., "x": -10179, "y": 1117, "target_level": 17, "cooldown_d": 59.1, ...}}

# /cast Attack -> target lost again, nothing engaged
{"sequence": 461, "fields": {..., "x": -10179, "y": 1117, "cooldown_d": 46.8, ...}}
```

`target_health` / `target_health_max` (fields 9-10) never appeared in any read — the target's
health is a *secret* value until she is in combat, so their absence says she never entered combat.
At `x=-10179, y=1117` the world DB has a Harvest Watcher spawn at `(-10184, 1116)` — about 5 yd
away — so proximity was not the missing piece on that last attempt either.

Verdict reads over the whole log after the retry: `0 assists`, `0 Sparky`, `0 Shank`,
`0 rotation start_attack`, `0 rotation cast`, `0 Missing name`. Fresh capture at the end of the
retry: `client-evidence/20261007-012257-armB-final.png` (note: that shot was taken with the
harness overlay on, so it is not usable as evidence; the arm A captures were taken with
`--no-harness`).

`RestartCount` per container: `db 0`, `worldserver 0`, `bnetserver 0`, `client 0`.

No attack approach produced a victim, so NO pick line was produced: arm B remains unverified and
the stack is left running for a further retry.
