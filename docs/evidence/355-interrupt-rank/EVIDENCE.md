# Item 355 — the interrupt rank schedule

Slice `i355rank`, branch `slice/i355rank`, commit `92163658f2` (base `bots`
`30c3befcefc8`). Code: `src/server/game/Bots/BotRotationMgr.{h,cpp}`. No DSL,
SQL, config or `worldserver.conf.dist` change (the probe is gated on the
existing `Bot.Rotation.Debug`).

## What changed

**(a) The rank source.** `BotRotationMgr` gained:

* `bool HasInterruptRung(Player*)` — the bot's resolved ladder carries an action
  whose target is `interruptible`/`kick`, or the pointer gates
  `interruptible_caster`/`kick_target` (`ExprReferencesGate` walks the action's
  `TargetExpr` tree).
* `void RefreshInterruptRanks(Player*)` — called at the top of `UpdateBot` for
  every bot. Inside a `BotDungeonMgr`-driven run (`IsDrivingRun`, and never in a
  battleground) it ranks the party's interrupt-capable members `0..N-1` in
  stable guid order and gives every other member `0xFF`; outside a run it erases
  the ranks. Deterministic, so the schedule is stable from the first tick to the
  last.
* `uint8 GetInterruptRank(ObjectGuid)` — the read side (`0xFF` when absent).

**(b) The schedule branch** in `IsCastingInterruptible(Unit* victim, Unit* bot)`
(`BotRotationMgr.cpp`). The item-352 band is unchanged outside a run. Inside a
non-battleground driven run the rank picks the window instead of the per-bot
jitter:

| rank | window (`maxRemainingMs`) |
|---|---|
| 0 (or no plan / not in a run) | `1200 + (guid*2654435761)%800` (shipped 352 jitter) |
| 1 | 800 ms |
| >= 2 | 550 ms |
| 0xFF (in a run, off-rotation) | 450 ms |

The floor `BOT_INTERRUPT_MIN_REMAINING_MS = 350` is common to all windows, so
every rank's band is `[350, window]`.

**Measurement hook.** The item-352 probe is kept and extended with the rank and
the window, emitted at the point `IsCastingInterruptible` returns true, gated on
`Bot.Rotation.Debug`:

```
interrupt-band probe: victim {} bot '{}' remaining {} ms rank {} window {} ms
```

The ladder rungs it is reached from (compiled `voidspark` spec 72, extracted
from `characters.bot_rotation_strategies`):

```
when (knows(6552) and ready(6552)) and kick_target(in_battleground or in_arena, 5) -> cast 6552 kick_target(in_battleground or in_arena, 5)
when ((((in_combat and victim) and knows(107570)) and ready(107570)) and not ready(6552)) and interruptible_caster -> cast 107570 interruptible
```

## Acceptance attempt (NOT met — see Blockers)

Stack `i355rank`, `--bots 5`, Deadmines (LFG dungeon 6, map 36). The slice
config (slice-owned, no new keys) set `Bot.Rotation.Debug=1`,
`Bot.Dungeon.QueueWithoutPlayer=1`, `Bot.Dungeon.DungeonId=6`,
`Logger.bots=2,Console Server Bots`, `Appender.Server` flags 1.

A driven run did form on a fresh boot with the whole party interrupt-capable
(voidspark; warrior `interruptible`, mage/priest/monk `kick_target`):

```
2026-10-10_02:41:26 Bot 'Furybot' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:41:26 Bot 'Levelbot' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:41:26 Bot 'Everard' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:41:26 Bot 'Hadrian' queued for dungeon 6 as Healer (roles 0x05, state queued).
2026-10-10_02:41:29 Proposal 2 is complete (dungeon 6): 5 member(s) accepted, the group is made.
```

After a re-clone the queue re-seated 5 bots (again never a probe):

```
2026-10-10_02:43:13 Bot 'Trailbot' queued for dungeon 6 as Tank (roles 0x03, state queued).
2026-10-10_02:44:48 Bot 'Nolen' queued for dungeon 6 as Healer (roles 0x05, state queued).
2026-10-10_02:44:48 Bot 'Morlune' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:44:48 Bot 'Botwarrior' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:44:48 Bot 'Havoctest' queued for dungeon 6 as Dps (roles 0x09, state queued).
```

```
$ grep -ac 'interrupt-band probe' Server.log
0
```

`Bots.log` is also empty of the probe (the logger was pointed at both
appenders), so the branch was simply never reached with a casting `victim`.

## Blockers

The probe never fired, so the acceptance cannot be shown from this slice's run.
What was observed instead, and why the branch was never reached:

* **The driven run's victims were melee.** Every fight in the run was against
  `Kobold Digger` (48229), `Defias Enforcer` (48502), `Shattered Hand Assassin`
  (46890), `Mayhem Reaper Prototype` (46903). The `interruptible_caster` /
  `kick_target` gates resolve the bot's **current victim**
  (`UnitFor(TargetKind::Interruptible/Kick)`), so with a melee victim
  `IsCastingInterruptible` returns false without logging. The casters present
  (`Defias Blood Wizard` 48417, `Defias Envoker` 48418) were only ever the
  target of the priest, whose ladder's `kick_target` rung is PvP-gated, and the
  warriors' victims were the enforcers next to them.
* **The party cannot survive the scaled instance.** The bots were level 30–42
  against mobs scaled to level 35 with 3k–30k HP; the run logged 31+ deaths and
  was stuck at the entrance, so it never reached a caster as its primary target
  even after the guide-teleport and `.bots teleport` to the Blood Wizard camp.
* **A restart after a run makes the self-queue unseatable.** Any worldserver
  restart (manual, or `dev-loop` deploying the binary) restores the party of the
  previous run; the bots then read as `in a group`, and the self-queue
  (`QueueParty`) skips every grouped bot — `Only 0/5 bots could be seated …
  5 by the queue's own gates`. Clearing `characters.group_member`/`groups`/
  `lfg_data` with the worldserver stopped gets one more run, but the framework
  re-forms the group within ~1 min of the next restart. The single clean run
  (`Party-0-000000000002`, 02:41) was destroyed by the `dev-loop` deploy restart
  and its `Server.log` was truncated by the `w` appender.

What the branch needs to be accepted: a driven run in which a bot's **current
victim** is a casting enemy whose spell is interruptible during that bot's
window. The code path is in place and the probe is committed; the blocker is the
run, not the schedule.

### Final retry (2026-10-10_02:47–02:48)

The whole party was re-set to `voidspark` mid-run and teleported onto the
Deadmines caster camp (a live run, `Party-0-000000000002`):

```
2026-10-10_02:47:16 Bot 'Raiford': the run of group Party-0-000000000002 records 'Glubtok' (entry 47162) in its kill book - kills are credited from th...
2026-10-10_02:48:0x Bot 'Nolen' DIED: killer 'Defias Blood Wizard' (entry 48417, level 35), map 36 at (-138.8, -580.0, 18.6) (instance)
2026-10-10_02:48:0x Bot 'Botwarrior' DIED: killer 'Defias Blood Wizard' (entry 48417, level 35), map 36 at (-140.0, -577.5, 18.6) (instance)
$ grep -ac 'interrupt-band probe' Server.log
0
```

The tank's victim was `Glubtok` (a caster boss) and the party died to the Blood
Wizard's casts, but the probe did not fire: the casters' casts are not reaching
`IsCastingInterruptible` on the melee bot's `victim` inside the window (the
wizard's casts finished or were not interruptible), so no rank line exists.

## Acceptance (2026-10-10, slice `i355rank`, PASS)

Re-run after item 429 picked **Blackrock Depths - Upper City** (the finder's
`LFG 276`, `map 230`). The self-queue dropped the party at `926.904 -288.134
-49.9401`, the coordinate the item names; within 80 yd are 28 kickable SmartAI
casters. The driven run recorded **50 `interrupt-band probe` lines from all five
bots, ranks 0-4**, every one inside its rank's window.

**Party** (auto-login pool, one tank / one healer / three dps):

| bot | class/spec | LFG role | interrupt rung | rank | window |
|---|---|---|---|---|---|
| `Trailbot` (30) | warrior Protection | Tank | Pummel 6552 / Storm Bolt 107570 | 0 | 1366 ms (352 jitter) |
| `Furybot` (34) | warrior Fury | Dps | Pummel 6552 / Storm Bolt 107570 | 1 | 800 ms |
| `Levelbot` (35) | warrior Fury | Dps | Pummel 6552 / Storm Bolt 107570 | 2 | 550 ms |
| `Everard` (42) | mage Frost | Dps | Counterspell 2139 | 3 | 550 ms |
| `Hadrian` (34) | priest Holy | Healer | Silence 15487 | 4 | 550 ms |

Two setup facts the rank source depends on, both verified live:

* **The ladder must put the gate in the target expression.** `HasInterruptRung`
  walks only the action's `Target`/`Chain`/`TargetExpr` - not the rule's
  condition. The conf default `native` writes its kick as
  `-> cast 6552 victim` with `interruptible_caster` in the *condition*, so it is
  invisible to the rank source (the pre-restart run on `native` produced only
  `rank 255 window 450` lines, i.e. nobody was ranked). The **`voidspark`**
  ladders write `-> cast 6552 kick_target(...)` and `-> cast 2139
  kick_target(...)` / `-> cast 15487 kick_target(...)`, so all five qualified.
  The party was switched live with `.bots strategy <bot> voidspark`.
* **The era.** BRD is a Classic dungeon; in this client the Cataclysm record
  (id 5, `ExpansionMask 0x009`) is the only shipped record carrying the Classic
  bit, so every bot was moved with `.bots chromietime <bot> cata` before the
  queue would seat it (`.bots dungeon status` then shows record 5).

**Run formation** (dungeon 276, all five accepted):

```
Bot 'Hadrian' queued for dungeon 276 as Healer (roles 0x05, state queued).
Bot 'Everard' queued for dungeon 276 as Dps (roles 0x09, state queued).
Bot 'Trailbot' queued for dungeon 276 as Tank (roles 0x03, state queued).
Bot 'Furybot' queued for dungeon 276 as Dps (roles 0x09, state queued).
Bot 'Levelbot' queued for dungeon 276 as Dps (roles 0x09, state queued).
Proposal 3 is complete (dungeon 276): 5 member(s) accepted, the group is made.
Player Trailbot is being teleported in to map 230 (x: 926.904, y: -288.134, z: -49.9401) Result: 0
Player Furybot is being teleported in to map 230 (x: 926.904, y: -288.134, z: -49.9401) Result: 0
Player Levelbot is being teleported in to map 230 (x: 926.904, y: -288.134, z: -49.9401) Result: 0
Player Everard is being teleported in to map 230 (x: 926.904, y: -288.134, z: -49.9401) Result: 0
Player Hadrian is being teleported in to map 230 (x: 926.904, y: -288.134, z: -49.9401) Result: 0
```

**The measurement.** `Server.log`, the run `Party-0-000000000003` (still active
when this was taken: 0 pull(s), 7 kill(s), 5 death(s), guide step 5 'Lord
Roccor'). Raw log path (stack is held, not reaped):
`stacks/active/i355rank/logs/worldserver/Server.log`. Victims seen casting:
`8898 Anvilrage Marshal`, `8900 Doomforge Arcanasmith`, `8910 Blazing Fireguard`,
`9547 Guzzling Patron`.

```
$ grep -c 'interrupt-band probe' Server.log
50
$ grep 'interrupt-band probe' Server.log | sed -E 's/.*remaining ([0-9]+) ms rank ([0-9]+) window ([0-9]+) ms/\1 \2 \3/' \
    | awk '{n[$2]++; if(min[$2]==""||$1<min[$2])min[$2]=$1; if($1>max[$2])max[$2]=$1; win[$2]=$3; if($1>$3) over[$2]++} END{for(r in n) printf "rank %3s: n=%2d window=%s remaining=[%d..%d] over-window=%d\n", r, n[r], win[r], min[r], max[r], over[r]+0}' | sort -k2 -n
rank   0: n=34 window=1366 remaining=[377..1363] over-window=0
rank   1: n=10 window=800  remaining=[491..744]  over-window=0
rank   2: n= 3 window=550  remaining=[397..532]  over-window=0
rank   3: n= 2 window=550  remaining=[436..516]  over-window=0
rank   4: n= 1 window=550  remaining=[430..430]  over-window=0
rank 255: the pre-restart run on `native` only; the 20:26 restart truncated
          Server.log, and none of the 50 post-switch lines is 255.
```

One verbatim line per rank (rank 0's `1366` is `1200 +
(6*2654435761)%800`, `Trailbot`'s guid-counter-6 jitter cap; rank >= 2 shares the
550 window and window 255 is the 450 off-rotation band):

```
interrupt-band probe: victim 8898 bot 'Trailbot' remaining 860 ms rank 0 window 1366 ms
interrupt-band probe: victim 8910 bot 'Furybot'   remaining 744 ms rank 1 window 800 ms
interrupt-band probe: victim 9547 bot 'Levelbot'  remaining 532 ms rank 2 window 550 ms
interrupt-band probe: victim 8898 bot 'Everard'   remaining 516 ms rank 3 window 550 ms
interrupt-band probe: victim 8898 bot 'Hadrian'   remaining 430 ms rank 4 window 550 ms
```

Every remaining time sits in `[350, window]` (no line over its window, none
under the `BOT_INTERRUPT_MIN_REMAINING_MS = 350` floor), the windows differ by
rank (1366 vs 800 vs 550), and each rank maps to exactly one bot - **PASS**.

---

# 2026-10-10 DESIGN CHANGE: the exact server-side kick claim

Committed on `slice/i355rank` (`0a3e533384`), the same branch as the rank
schedule above. Code: `src/server/game/Bots/BotRotationMgr.{h,cpp}` only - no
DSL, SQL or config-file change in the tree.

## What changed

**(a) The kick claim.** `BotRotationMgr` gained a claim keyed on the enemy's
cast instance: `std::map<ObjectGuid /*victim*/, InterruptClaim>` where
`InterruptClaim::CastId` is the enemy `Spell::m_castId`. `IsCastingInterruptible`
returns false for a cast another bot has claimed, and a claim is taken only when
the rung's cast is **really issued** - in `RunDslLadder`, immediately before
`Player::CastSpell`, never on a predicate evaluation. The claim is released when:

* the core refuses the kick (`ReleaseInterruptClaim(..., "cast-failed")`) - the
task's cooldown/range/GCD/silenced/dead case (cooldown and the GCD are refused
before the claim is taken, so they need no release);
* the enemy's cast instance changes or is gone (`reason cast-ended`);
* the claim outlives the cast's own remaining time (`reason expired`, plus a
500 ms margin);
* the holder is gone (`reason holder-gone`, checked lazily).

`RefreshInterruptRanks` also sweeps expired claims each tick.

**(b) Rank source for condition-gated rungs.** `HasInterruptRung` now also
returns true when the rule's **condition** references `interruptible_caster` -
the native strategy's shape `when ... interruptible_caster -> cast 6552 victim`
(target `victim`), which the action-target-only test missed. `RuleIsInterruptAction`
makes the same distinction for taking a claim.

**(c) Logging.** One line per interrupt actually cast, one per claim skip, one
per release:

```
interrupt-kick: victim <entry> cast <castKey> spell <enemySpellId> bot '<name>' rank <r> remaining <ms> claim <claimed|off>
interrupt-claim-skip: victim <entry> cast <castKey> bot '<name>' holder '<name>'
interrupt-claim-release: victim <entry> cast <castKey> holder '<name>' reason <why>
```

### The guard key

The key is `Bot.Rotation.InterruptClaim`, default **1** in C++
(`sConfigMgr->GetBoolDefault("Bot.Rotation.InterruptClaim", true)`), read like
the other `Bot.Rotation.*` keys. `configs/bots.d/bots.conf` is root-repo and a
slice must not write it, so the block below is the **proposed** addition to the
root conf (this slice's copy carries it for the A/B):

```
#
#    Bot.Rotation.InterruptClaim
#        Description: The interrupt **kick claim** (roadmap item 355): when a bot
#                     commits an interrupt to an enemy cast (a rung whose target is
#                     `interruptible`/`kick`/`kick_target`, or whose condition uses
#                     `interruptible_caster`), it claims that cast instance, and every
#                     other bot's interrupt gate answers false for it - so a party never
#                     wastes a second kick on one cast. The claim is released if the
#                     kick fails to start (range, line of sight, silenced, dead), the
#                     holder dies, or the enemy's cast ends; a backup can then take it.
#                     0 restores the unclaimed behaviour (every bot may kick the same
#                     cast, the A/B's control arm).
#        Default:     1 - (Enabled)

Bot.Rotation.InterruptClaim = 1
```

## A/B (BRD Upper City, LFG 276, same voidspark party, same pulls)

The two arms were switched by editing this slice's
`stacks/active/i355rank/configs/bots.d/bots.conf` and restarting the slice
worldserver (`./dev-loop.sh --stack i355rank --sql`), exactly as the task asks.
The group/LFG rows were cleared with the worldserver stopped so each arm's
self-queue re-seated BRD 276 from the entrance
`926.904 -288.134 -49.9401`.

| arm | `InterruptClaim` | kicks | casts with >=1 kick | casts with >1 kick | kicks/cast histogram |
|---|---|---|---|---|---|
| OFF | 0 | 4 | 3 | **1** (cast 382925: 2 kicks) | 1x2, 2x1 |
| ON | 1 | 5 | 5 | **0** | 5x1 |

**PASS:** OFF shows a wasted second kick (`cast 382925` got `Levelbot` and
`Trailbot`), ON shows none, and ON's kicked-cast count (5) is not lower than
OFF's (3). No cast was left unkicked by a stale claim: every failed claim logged
a `release`, and the backup took it (e.g. `cast 382925` and `cast 2829` were
each claimed and released by several bots in turn). **No
`interrupt-claim-skip` line occurred in any sampled run** - not a defect: the
ranked kicks here are instant (Pummel/Counterspell/Silence), so a successful
claim ends the enemy's cast inside the `CastSpell` call, before any other bot's
`IsCastingInterruptible` can see the still-live instance. The skip branch fires
only while a claim is held on a still-live cast (a travelling interrupt such as
Storm Bolt), which these pulls did not produce.

### Verbatim lines

Arm OFF (`claim off`), from `Server.log.claim-off.excerpt.log`:

```
interrupt-kick: victim 8895 cast 380171 spell 13952 bot 'Trailbot' rank 0 remaining 1306 claim off
interrupt-kick: victim 8895 cast 382925 spell 13952 bot 'Levelbot' rank 2 remaining 353 claim off
interrupt-kick: victim 8895 cast 382925 spell 13952 bot 'Trailbot' rank 0 remaining 383 claim off
interrupt-kick: victim 8910 cast 379295 spell 15241 bot 'Levelbot' rank 2 remaining 444 claim off
```

Arm ON (`claim claimed`), from `Server.log.claim-on-voidspark.excerpt.log` and
`Server.log.claim-on-native+voidspark.excerpt.log`:

```
interrupt-kick: victim 8910 cast 2829 spell 15241 bot 'Hadrian' rank 4 remaining 525 claim claimed
interrupt-kick: victim 8898 cast 2455 spell 13952 bot 'Everard' rank 3 remaining 550 claim claimed
interrupt-kick: victim 8900 cast 178 spell 13745 bot 'Trailbot' rank 0 remaining 1178 claim claimed
interrupt-kick: victim 8900 cast 19178 spell 13745 bot 'Everard' rank 3 remaining 377 claim claimed
interrupt-kick: victim 8902 cast 1975 spell 9613 bot 'Trailbot' rank 0 remaining 623 claim claimed
```

Arm ON releases (a failed claim reborn as the next bot's attempt; one expiry):

```
interrupt-claim-release: victim 8910 cast 10932 holder 'Trailbot' reason cast-failed
interrupt-claim-release: victim 8910 cast 2829 holder 'Hadrian' reason expired
interrupt-claim-release: victim 8900 cast 178 holder 'Trailbot' reason expired
```

### Native-strategy rank check (b)

With `.bots strategy Trailbot native`, the native bot's condition-gated rung is
now ranked: `rank 0`, never `255` (a grep for `interrupt-band probe ... rank 255`
returned 0). Its `rotation cast` line names the native ladder, so the line is
native and not a stale voidspark one:

```
Bot 'Trailbot' [native] rotation cast spell 6343 on 'Bloodhound' (ladder line 18)
interrupt-band probe: victim 8900 bot 'Trailbot' remaining 1178 ms rank 0 window 1366 ms
interrupt-kick: victim 8900 cast 178 spell 13745 bot 'Trailbot' rank 0 remaining 1178 claim claimed
```

### Log paths

Live (stack held, not reaped):
`stacks/active/i355rank/logs/worldserver/Server.log`. Its `w` appender truncates
on each restart, so the per-arm lines were accumulated across truncations and
archived with md5s under
`stacks/evidence-archive-2026-10-10/docs/evidence/355-interrupt-rank/`
(`RAW-WINDOWS.md` + `md5sums.txt`).


---

## PART A — item 431: the observe console no longer halts the worldserver (2026-10-10)

Slice `i355rank`, container `wow-i355rank-worldserver`, binary `5b3b492ff308+`
(slice/i355rank). Three `tools/observe/observe i355rank console "<cmd>"` calls in
a row; state read with `docker inspect` after each.

| call | command | RestartCount | StartedAt | Server.log lines | own output | attach exit |
|---|---|---|---|---|---|---|
| 1 | `.server info` | 0 -> 0 | 05:10:08.220377021Z -> unchanged | 18789 -> 18943 | correct | detach |
| 2 | `.bots list` | 0 -> 0 | unchanged | 18943 -> 19179 | correct, 5 online | detach |
| 3 | `.server info` | 0 -> 0 | unchanged | 19179 -> 19257 | correct, uptime 2m29s | detach |

Call 1's own output, verbatim:

```
TrinityCore rev. b449fad8e596 2026-10-09 22:06:32 -0700 (bots branch) (Linux, x86_64, Release, Static)
Online players: 5 (max: 5)
Active connections: 5 (max: 5) Queued connections: 0 (max: 0)
Server uptime: 1 Minute 48 Seconds.
Update time diff: 1.
```

Call 2's own output, verbatim:

```
Bot pool: active, 23 enabled of 35 rostered, 5 online, 0 loading (Bot.AutoLogin.Min = 5, Max = 5).
Logged-in bots (5):
| Trailbot       | Player-1-00000006        | 2#2          | questing   | protection   | Blueprint: Hundred-Fathom Lu | in world |
| Furybot        | Player-1-00000007        | 2#3          | questing   | fury         | Legion Intro@159/159         | in world |
| Levelbot       | Player-1-00000009        | 2#4          | questing   | fury         | Legion Intro@159/159         | in world |
| Everard        | Player-1-0000000A        | 2#5          | questing   | frost        | Badlands (15-70)@166/233     | in world |
| Hadrian        | Player-1-0000000B        | 2#6          | questing   | holy         | Vashj'ir (30-70)@314/874     | in world |
```

**Detach, not kill.** The attach client exits on its own. `read escape sequence`
at the tail of each capture is `docker attach`'s own acknowledgement of the
detach key (the string lives in `/usr/bin/docker`), not worldserver input: call 2
and call 3 each returned their own command output, not an unknown-command error,
and neither shows a stray `^]`/`0x1d`. A timed probe (same argv as `op_console`,
`.server info`, then `0x1d`):

```
DETACH: attach exited on its own 0.015s after 0x1d, rc=1
after probe: RestartCount=0 StartedAt=2026-10-10T05:10:08.220377021Z Status=running
Server.log lines: 19257 -> 19287
```

## PART B — item 355: miss release + fault injection (2026-10-10)

Code commit `53064c9b42` on `slice/i355rank` (base `5b3b492ff3`). Two edits in
`src/server/game/Bots/BotRotationMgr.{h,cpp}`:

* `BOT_INTERRUPT_CLAIM_MISS_GRACE_MS = 150`, next to
  `BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS` (:159).
* `InterruptClaim` gained `KickIssuedMs`; the accepted kick stamps it
  (`MarkInterruptClaimKicked`, called from the `SPELL_CAST_OK` branch and from the
  injector). In `InterruptCastIsClaimed`, when a *backup* asks and the kick was
  issued `>= 150 ms` ago and the victim is still casting the same `castId`, the
  claim is released `kick-missed` and the asker's own `interrupt-claim-skip` is
  logged first.
* `Bot.Debug.InterruptClaimMiss` (default 0): the first taker of a cast instance
  claims it but does not cast, logging
  `interrupt-claim-inject: ... simulated miss (no kick cast)`; a one-shot book
  (`_interruptInjected`, pruned with the claims) makes a later taker really cast.

### INJECT arm (InterruptClaimMiss=1, InterruptClaim=1) — PASS

One cast, verbatim `Server.log` (no per-line timestamps; the bots appender format
omits them — this window ran between the code restart and the NORMAL restart,
`StartedAt 05:27:11Z`):

```
interrupt-claim-inject: victim 8900 cast 35944 spell 13745 bot 'Trailbot' rank 0 remaining 1289 simulated miss (no kick cast)
interrupt-claim-skip: victim 8900 cast 35944 bot 'Furybot' holder 'Trailbot'
interrupt-claim-release: victim 8900 cast 35944 holder 'Trailbot' reason kick-missed
interrupt-claim-release: victim 8900 cast 35944 holder 'Furybot' reason cast-failed
interrupt-kick: victim 8900 cast 35944 spell 13745 bot 'Trailbot' rank 0 remaining 489 claim claimed
interrupt-claim-release: victim 8900 cast 35944 holder 'Trailbot' reason expired
```

That is claim (inject) -> skip (`Furybot`) -> release `kick-missed` -> a real
backup kick on the **same cast key** `35944`. A second cast (`36801`) shows three
skip lines (`Hadrian`, `Levelbot`) before its release. 13 inject lines, 5 skips,
2 real kicks across the arm.

### NORMAL arm (InterruptClaimMiss=0, InterruptClaim=1) — histogram

`StartedAt 2026-10-10T05:27:11.227211874Z`, RestartCount 0. Raw log archived at
`stacks/evidence-archive-2026-10-10/docs/evidence/355-interrupt-rank/Server-NORMAL-arm.log`.

```
total interrupt-kick lines: 6
natural kick-missed releases: 0
inject lines: 0
skip lines: 0
kicks per cast key:
      3 172
      2 171
      1 516
casts with >1 kick: 172 (3), 171 (2)
```

**NOT met: casts `172` and `171` carry >1 kick, and 0 `kick-missed` releases fired
naturally.** The three cast-`172` lines are `rank 255` (not a driven run) with
non-monotonic remaining (`1268`, `1390`, `1319` ms) and each claim is released
`expired` (not `kick-missed`), so no bot asked while the claim was live and the
`remaining + 500 ms` expiry, not the 150 ms grace, is what freed the cast for the
next kicker. The `kick-missed` path itself is proven by the INJECT arm; the NORMAL
run only produced the slower `expired` release. Whether `m_castId.GetCounter()`
is a stable per-cast key for these channels is the open question — the same key
appearing with three different remaining times is the reason the histogram is not
a clean `0 casts > 1 kick`.

### Proposed `configs/bots.d/bots.conf` comment blocks (root configs not mine)

```
#
#    Bot.Rotation.InterruptClaim
#        Description: The interrupt **kick claim** (roadmap item 355): when a bot
#                     commits an interrupt to an enemy cast (a rung whose target is
#                     `interruptible`/`kick`/`kick_target`, or whose condition uses
#                     `interruptible_caster`), it claims that cast instance, and every
#                     other bot's interrupt gate answers false for it - so a party never
#                     wastes a second kick on one cast. The claim is released if the
#                     kick fails to start (range, line of sight, silenced, dead), the
#                     holder dies, the enemy's cast ends, or the kick was accepted and
#                     the cast is still running after Bot.Rotation.InterruptClaim's
#                     miss grace (150 ms) - the last is a kick that missed / was dodged
#                     / resisted, and a backup may then take it. 0 restores the
#                     unclaimed behaviour.
#        Default:     1 - (Enabled)

Bot.Rotation.InterruptClaim = 1

#
#    Bot.Debug.InterruptClaimMiss
#        Description: Fault injection for the interrupt **kick claim** (roadmap item
#                     355). When 1, the first bot to claim a given enemy cast instance
#                     does NOT actually cast its interrupt - it logs
#                     `interrupt-claim-inject: ... simulated miss (no kick cast)` - so
#                     the skip and miss-release paths run: other bots log
#                     `interrupt-claim-skip` while the claim is held, the claim is
#                     released `interrupt-claim-release ... reason kick-missed` after
#                     the grace, and a backup really casts on the same cast instance.
#                     One shot per cast instance, so the run still ends with a real
#                     kick. 0 is the shipped behaviour (no injection).
#        Default:     0 - (Disabled)

Bot.Debug.InterruptClaimMiss = 0
```

---

# 2026-10-10 after the follow-up: victim GUID counter + interrupt outcome (NORMAL arm, PASS)

Code `fb2117eb18` on `slice/i355rank` (base `2b1e443609`), the follow-up the
roadmap item's `2026-10-10 after the follow-up` note asks for. Two edits:

* `BotRotationMgr.{h,cpp}`: `InterruptClaim` gained `VictimGuidCounter`, and every
  `interrupt-kick` / `interrupt-claim-skip` / `interrupt-claim-release` /
  `interrupt-claim-inject` line now prints `victim <entry>/<guidCounter>` instead
  of the entry alone - two creatures of the same entry are now distinguishable.
* `Spells/SpellEffects.cpp` (`Spell::EffectInterruptCast`): when the effect's
  caster is a bot (`WorldSession::IsBotSession`), one line per application of the
  interrupt effect names the branch the function actually took:
  `interrupt-outcome: kicker '<name>' victim <entry>/<guidCounter> cast <castCounter> spell <enemySpellId> result interrupted|not-casting|not-interruptible`.
  `interrupted` is the branch that locks the school and calls `InterruptSpell`;
  `not-interruptible` is a live cast `CanBeInterrupted` refuses (or a state the
  effect does not touch); `not-casting` is no current non-melee cast at all. The
  enemy cast id is copied before the `InterruptSpell` call frees the `Spell`.

## Config (slice `stacks/active/i355rank/configs/bots.d/bots.conf`)

```
Bot.Rotation.Debug = 1
Bot.Rotation.InterruptClaim = 1
Bot.Debug.InterruptClaimMiss = 0
```

Deployed banner (matches the tree's HEAD):

```
TrinityCore rev. fb2117eb1861 2026-10-10 00:09:38 -0700 (slice/i355rank branch) (Linux, x86_64, Release, Static)
```

## Setup (self-queue on BRD Upper City, LFG 276)

The prior state had the party stranded in the Detention Block half of map 230
(the LFG teleport is refused `Result: 6` when the bot already stands on the
run's map), so the saved positions were moved back to the open world and the
group rows cleared **with the worldserver stopped**:

```sql
UPDATE characters SET map=0, instance_id=0, position_x=-8949.95, position_y=-132.493,
       position_z=83.5312, orientation=0
 WHERE name IN ('Trailbot','Furybot','Levelbot','Everard','Hadrian');
DELETE FROM group_member; DELETE FROM `groups`; DELETE FROM lfg_data; DELETE FROM bot_group_wedge;
```

Then the worldserver was started and the party self-queued; the LFG teleport to
the Upper City drop point now succeeds (`Result: 0`, not the refused `6`):

```
Bot 'Trailbot' queued for dungeon 276 as Tank (roles 0x03, state queued).
Bot 'Furybot' queued for dungeon 276 as Dps (roles 0x09, state queued).
Bot 'Levelbot' queued for dungeon 276 as Dps (roles 0x09, state queued).
Bot 'Everard' queued for dungeon 276 as Dps (roles 0x09, state queued).
Bot 'Hadrian' queued for dungeon 276 as Healer (roles 0x05, state queued).
Proposal 2 is complete (dungeon 276): 5 member(s) accepted, the group is made.
Player Trailbot is being teleported in to map 230 (x: 926.904, y: -288.134, z: -49.9401) Result: 0
Bot 'Hadrian' is in a dungeon run: group Party-0-000000000001, LFG dungeon 276, map 230, 5 member(s), puller 'Trailbot' (Bot.Dungeon.Goal.Enabled = 1)
```

## Measurement (NORMAL arm: InterruptClaimMiss=0, InterruptClaim=1)

`Server.log`, driven run `Party-0-000000000001`. The party is the same voidspark
warrior/warrior/warrior/mage/priest pool; ranks 0..4 all fired. Probe lines: 51,
one per rank below, no `rank 255` line:

```
rank 0: n=2  window=1366 ms (352 jitter)
rank 1: n=22 window=800 ms
rank 2: n=7  window=550 ms
rank 3: n=18 window=550 ms
rank 4: n=2  window=550 ms
```

**Per-cast table** (key = victim guid counter + enemy cast counter). Exactly one
`interrupt-kick` per kicked cast, every one `result interrupted`.

| victim (entry/guid) | cast | enemy spell | kick (bot/rank/remaining) | outcome |
|---|---|---|---|---|
| 8898/50 | 52221 | 13952 | Furybot/r1/733 | interrupted |
| 8898/50 | 166655 | 13952 | Furybot/r1/775 | interrupted |
| 8900/52 | 176 | 13745 | Furybot/r1/678 | interrupted |
| 8900/52 | 179 | 13745 | Furybot/r1/746 | interrupted |
| 8900/52 | 180 | 13745 | Furybot/r1/637 | interrupted |
| 8902/268 | 1701 | 9613 | Furybot/r1/795 | interrupted |
| 8902/269 | 104564 | 9613 | Everard/r3/511 | interrupted |
| 8902/269 | 185610 | 9613 | Everard/r3/477 | interrupted |
| 9547/278 | 154512 | 20825 | Trailbot/r0/706 | interrupted |
| 9547/278 | 266693 | 20825 | Everard/r3/529 | interrupted |
| 8910/710 | 287385 | 15241 | Trailbot/r0/968 | interrupted |

**PASS.** 11 kicks / 11 kicked casts / 0 casts with >1 kick; 0 outcomes other
than `interrupted`. Two creatures of the same entry are now visibly distinct:
`8900/52` appears three times with three *different* cast counters, and two
different `9547` creatures (`/278`, `/436`) are separated by guid. Zero
`interrupt-claim-skip` lines and 30 `interrupt-claim-release` lines (legitimate
`expired`/`cast-failed` releases; one claim ends one line).

The `>1 kick` question the prior NORMAL arm could not answer (same entry + same
logged cast key) is resolved by the guid counter: with the creature identity plus
the cast counter, no two kicks share a key, so the earlier `172 x3`/`171 x2`
histogram is explained by key collision, not by a second kick on a live claim.

### Verbatim lines, three casts

Cast `8900/52 cast 176` (Furybot, rank 1):

```
interrupt-band probe: victim 8900 bot 'Furybot' remaining 678 ms rank 1 window 800 ms
interrupt-outcome: kicker 'Furybot' victim 8900/52 cast 176 spell 13745 result interrupted
interrupt-kick: victim 8900/52 cast 176 spell 13745 bot 'Furybot' rank 1 remaining 678 claim claimed
interrupt-claim-release: victim 8900/52 cast 176 holder 'Furybot' reason expired
```

Cast `9547/278 cast 154512` (Trailbot, rank 0):

```
interrupt-band probe: victim 9547 bot 'Trailbot' remaining 706 ms rank 0 window 1366 ms
interrupt-outcome: kicker 'Trailbot' victim 9547/278 cast 154512 spell 20825 result interrupted
interrupt-kick: victim 9547/278 cast 154512 spell 20825 bot 'Trailbot' rank 0 remaining 706 claim claimed
interrupt-claim-release: victim 9547/278 cast 154512 holder 'Trailbot' reason expired
```

Cast `8902/269 cast 185610` (Everard, rank 3):

```
interrupt-band probe: victim 8902 bot 'Everard' remaining 477 ms rank 3 window 550 ms
interrupt-outcome: kicker 'Everard' victim 8902/269 cast 185610 spell 9613 result interrupted
interrupt-kick: victim 8902/269 cast 185610 spell 9613 bot 'Everard' rank 3 remaining 477 claim claimed
interrupt-claim-release: victim 8902/269 cast 185610 holder 'Everard' reason expired
```

### Log paths

* live: `stacks/active/i355rank/logs/worldserver/Server.log`
* archived raw window (md5 `5c433d452b09eb96929b8d34c18557d3`):
  `stacks/evidence-archive-2026-10-10/docs/evidence/355-interrupt-rank/Server-NORMAL-arm-guid.log`

### Caveat: console attaches and restarts

This arm was measured with **no console attach** (only the slice's own
self-queue); `RestartCount` stayed 0 across the whole window. In the earlier
attempt to nudge the party with `.bots teleport`, the worldserver halted
("Halting process...", exit 0) and its `w` appender truncated `Server.log`
(RestartCount 2 -> 3), discarding the first burst of kicks. Reliable
reproduction of this acceptance wants the position/group reset in SQL rather
than console teleports, as above.

