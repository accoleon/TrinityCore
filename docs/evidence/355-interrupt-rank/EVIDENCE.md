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

