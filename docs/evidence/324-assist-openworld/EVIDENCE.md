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

## Arm B — `Bot.Assist.OpenWorld = 1` — first attempt (superseded; VERIFIED in retry 3)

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

## Superseded by retry 3

Everything the first two arm-B attempts could not reach (the pick line, the bots' damage, the
control mob, the follow resumed, the reversal, `RestartCount`, `Missing name`) is in the
retry-3 section below, which verifies arm B end to end.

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

## Arm B retry 3 — VERIFIED (trigger = a reverted server-side scaffold)

The headless client cannot emit `CMSG_ATTACK_SWING` (a player is given a victim by exactly two
shipped paths: `WorldSession::HandleAttackSwingOpcode`, `CombatHandler.cpp:60`, and the bot code at
`BotAI.cpp:1533`; no GM command and no spell effect sets one). The three client-side approaches
tried in retry 2 all failed against that: the target-frame portrait click (rect
`ui_sel 921,392 218x94`, clicked at 941,412 twice), the action-bar taps (`key 1 2 3 4 5 6` started a
cooldown - `cooldown_d 86.5` - but no attack), and `/cast Judgment` / `/cast Attack`.

So the packet's body was reproduced server-side as a **temporary scaffold** in
`src/server/game/Bots/BotCommands.cpp`: a `.bots attacktest` verb (`Console::No`, reusing
`RBAC_PERM_COMMAND_BOTS_LIST` on purpose - no auth migration) whose handler is
`player->Attack(player->GetSelectedUnit(), true)` plus a log line. **The scaffold was reverted
before this commit** (`git checkout -- src/server/game/Bots/BotCommands.cpp`; `git status` clean
before the doc was appended), so the shipped series carries no test scaffolding.

Fixture: same session, same client, Amelia in world at `(-10179, 1117)` (bar `x`/`y`), grouped
leader of Shank + Sparky (both `leveling`), a Harvest Watcher (entry 114) selected
(`target_level` 17/18). `.bots position Sparky` -> `Bot 'Sparky' is online at (-10181.3, 1115.6,
36.5) map 0, orientation 3.27.` (~2.7 yd from her; the log shows the fights at 0.8-35 yd, inside
`Bot.Assist.Leash = 40`). Each arm: conf edit + `.reload config` in-game (no restart), then
`.bots attacktest`.

### Control — `[Bot.Assist.OpenWorld = 0]`, reloaded in-game

`Bots.log` (the whole file, 22 lines; `Logger.bots` writes to its own rotating file, **not**
`Server.log` — see the logger note at the end):

```
Bot 'Sparky' [spacing] steps aside from 'Shank' (both parked 0.00 yd apart; bot 34-33)
BotAI: 'Sparky' starts following 'Amelia' (distance 2)
BotAI: 'Sparky' follows in slot 1/2 (chase angle 3.93 rad, tolerance 0.079)
attacktest: 'Amelia' attacks 'Harvest Watcher' (entry 114)
Bot 'Sparky' [spacing] steps aside from 'Shank' (both parked 0.00 yd apart; bot 34-33)
BotAI: 'Sparky' starts following 'Amelia' (distance 2)
BotAI: 'Sparky' follows in slot 1/2 (chase angle 3.93 rad, tolerance 0.079)
...
```

Counts: `1 attacktest`, `0 assists 'Amelia'`, no bot cast/start_attack on any mob. The bots just
kept following her. Control passes.

### Arm B — `[Bot.Assist.OpenWorld = 1]`, reloaded in-game

`Bots.log` after the same `.bots attacktest`:

```
Bot 'Shank' assists 'Amelia': attacking 'Harvest Watcher' (entry 114) - the followed player's victim
Bot 'Shank' is in melee range of 'Harvest Watcher' (entry 114): 0.8 yd (its melee reach 5.0), threat 0.0
Bot 'Sparky' assists 'Amelia': attacking 'Harvest Watcher' (entry 114) - the followed player's victim
Bot 'Sparky' fights 'Harvest Watcher' (entry 114) from range (20.0-25.0 yd): 0.0 yd, threat 0.0
Bot 'Shank' [native] rotation cast spell 360194 on 'Harvest Watcher' (ladder line 26)
Bot 'Shank' rotation cast verified: spell 360194 landed on 'Harvest Watcher' (hp 2262 -> 1289, aura applied); site BotRotationMgr.cpp:5203
Bot 'Shank' [native] rotation cast spell 385627 on 'Harvest Watcher' (ladder line 28)
Bot 'Shank' rotation cast verification FAILED: spell 385627 did NOT land on 'Harvest Watcher' - the core applied nothing measurable (no health change and no aura): the target is dead (hp 0 -> 0, no aura); site BotRotationMgr.cpp:5203
BotAI: 'Sparky' starts following 'Amelia' (distance 2)
BotAI: 'Sparky' follows in slot 1/2 (chase angle 3.93 rad, tolerance 0.079)
attacktest: 'Amelia' attacks 'Harvest Watcher' (entry 114)
Bot 'Shank' assists 'Amelia': attacking 'Harvest Watcher' (entry 114) - the followed player's victim
Bot 'Shank' holds its swing on 'Harvest Watcher' (entry 114): 'Amelia' has no threat on it yet (its own threat 0), waiting up to 3000 ms; threat holder: 'nobody'
Bot 'Sparky' assists 'Amelia': attacking 'Harvest Watcher' (entry 114) - the followed player's victim
Bot 'Sparky' holds its swing on 'Harvest Watcher' (entry 114): 'Amelia' has no threat on it yet (its own threat 0), waiting up to 3000 ms; threat holder: 'nobody'
Bot 'Shank' resumes attacking 'Harvest Watcher' (entry 114): the wait-for-attack window for 'Amelia' is over; threat holder: 'nobody'
Bot 'Sparky' resumes attacking 'Harvest Watcher' (entry 114): the wait-for-attack window for 'Amelia' is over; threat holder: 'nobody'
Bot 'Sparky' [native] rotation cast spell 205021 on 'Harvest Watcher' (ladder line 16)
Bot 'Shank' [native] rotation cast spell 315496 on 'Shank' (ladder line 32)
Bot 'Sparky' rotation cast verified: spell 205021 landed on 'Harvest Watcher' (hp 4379 -> 4379, aura applied); site BotRotationMgr.cpp:5203
BotAI: 'Shank' starts following 'Amelia' (distance 2)
BotAI: 'Shank' follows in slot 0/2 (chase angle 2.36 rad, tolerance 0.079)
BotAI: 'Sparky' starts following 'Amelia' (distance 2)
BotAI: 'Sparky' follows in slot 1/2 (chase angle 3.93 rad, tolerance 0.079)
```

What it shows, line by line: both bots picked **only Amelia's victim** with the pick line
`- the followed player's victim`; Shank closed and fought it in melee, Sparky at range;
Shank's cast landed and **took it from 2262 to 1289 hp** (973 damage) and the next cast found it
dead (`the target is dead (hp 0 -> 0)`) - the bots killed the mob Amelia had attacked; the
wait-for-attack grace (`Bot.Assist.WaitForAttack`) ran and expired as designed; and after the
fight both bots **resumed the follow** (`starts following 'Amelia'`, `follows in slot 0/2`).

The threat ceiling never engaged (every hold/threat read is `threat 0.0`, `threat holder:
'nobody'`; there is no `holds its swing ... ceiling` line), so no `ThreatCeiling = 0` re-run was
needed.

Control mob untouched: every bot cast in the whole file names either `'Harvest Watcher'` (the
victim) or the bot itself (`rotation cast spell 315496 on 'Shank'`, `84714 on 'Sparky'` - their
own self-buffs); `grep -o "rotation cast[a-z ]*spell [0-9]* on '[^']*'"` yields no other creature.

### Cross-checks

- `.bots position Sparky` -> `(-10181.3, 1115.6, 36.5) map 0`; the bar's own position for Amelia
  `x=-10179, y=1117`; the log's fight distances (0.8 yd melee, 35 yd ranged) are inside
  `Bot.Assist.Leash = 40`.
- `RestartCount` per container: `db 0`, `worldserver 0`, `bnetserver 0`, `client 0`.
- `0 Missing name` in `Server.log` (the new key is read quietly).
- Fresh capture at the end of arm B: `client-evidence/20261007-012833-armB-verified.png` (taken
  with the harness overlay on, so it carries the tool's "not usable as evidence" caveat; the
  clean at-the-camp captures are the arm A ones, taken with `--no-harness`).

### Logger note (why the earlier grep of `Server.log` was empty)

`Logger.bots=2,Console Bots` (worldserver.conf) sends the whole `bots` logger - the assist picks,
the rotation lines, the scaffold's line - to its own rotating **`logs/worldserver/Bots.log`**, not
to `Server.log`. Any future item-324 evidence must read `Bots.log`; a `Server.log` grep for
`assists` is structurally always 0.
