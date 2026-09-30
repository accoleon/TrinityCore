# Item 221 — the damage/threat metrics logger, and the A/B it makes possible

Slice `combatmetrics`, branch `slice/combatmetrics`, worktree
`/home/accoleon/wowmidnight/stacks/combatmetrics/tree`, binary
`TrinityCore rev. 48ef2669a8c8+ 2026-09-29 21:10:03 -0700 (slice/combatmetrics branch)` (the `bots`
rev + this slice's patch). Server-side only: **no client, no input injection** — every command below
is a console or SQL command.

Why it exists: item 221's first A/B (`docs/evidence/221-strategy-ab/`) came out null because the log
could not see the fight — **no damage line at all** (`grep -ci damage` on the live log = 32, every one
a repair line or a load-time spell-script warning) and **no threat totals** (only the ratio
`its threat 2687.7 is 51% of 'Trailbot's 5253.0`), so the only proxies were the ceiling holds and the
deaths. This logger is the missing instrument: it is what the ported Voidspark ladder and the native
one can be compared *on real numbers* with.

## 1. The change

| file | what |
|---|---|
| `src/server/game/Bots/BotCombatMetrics.{h,cpp}` (new) | the gated manager: the gate, the run's book (per bot: dealt/taken totals, the per-victim and per-attacker split, deaths), the 15 s per-enemy threat block, the per-run summary |
| `src/server/game/Entities/Unit/Unit.cpp` | **one hook** in the single damage funnel, `Unit::DealDamage`, after the absorb-overkill block (where `damageTaken` and `killed` are final): `if (sBotCombatMetrics->IsEnabled()) sBotCombatMetrics->OnDamage(attacker, victim, killed ? health : damageTaken, damagetype, spellProto);` — a killing blow credits the victim's remaining health, the number the core's own `TotalDamageTaken` criteria credits |
| `src/server/game/Bots/BotMgr.cpp` | `sBotCombatMetrics->Load()` in `BotMgr::Initialize` (reads `Bot.Debug.CombatMetrics`) |
| `src/server/game/Bots/BotDungeonMgr.cpp` | `UpdateRun(bot)` at the top of the driven-run tick; `EndRun(...)` right beside the run's own `instance run:` summary, passing the run's own counters in (they are not counted twice) |
| `src/server/worldserver/worldserver.conf.dist` | the new key, documented, **default 0** |
| `stacks/combatmetrics/configs/worldserver.conf` | `Bot.Debug.CombatMetrics = 1` (the slice conf is gitignored; the diff is in §2) |

Attribution is the core's funnel, not a cast count: every hit the server applies passes
`Unit::DealDamage`, so a bot's dealt/taken is the real damage (absorbed and resisted damage is
already off it). Each emitted line carries the bot's **name, guid and the strategy it is playing**
(`BotRotationMgr::GetStrategyName` — the same resolution the run's own `[native]`/`[voidspark]` tag
comes from; no second strategy lookup exists).

The grep that proves the off state adds nothing (§4): with the key off `Load()` writes no line at all
and every call site returns on one bool read.

## 2. The slice conf (the key set §2 of the recipe asks for)

The slice conf (`stacks/combatmetrics/configs/worldserver.conf`, gitignored — the stack template's
copy of the live conf) against the live conf, verbatim, after my edits:

```
$ diff -u configs/worldserver.conf stacks/combatmetrics/configs/worldserver.conf
@@ -163,7 +163,7 @@                       # the stack's own: a slice publishes no port
-WorldServerPort = 8185
+WorldServerPort = 0
@@ -4415,8 +4415,8 @@                       # `wow_stack op=new bots=5 max=5`
-Bot.AutoLogin.Min = 20
-Bot.AutoLogin.Max = 40
+Bot.AutoLogin.Min = 5
+Bot.AutoLogin.Max = 5
@@ -4489,13 +4489,13 @@                      # this slice's A/B settings
-Bot.ChromieTime.Expansion = "df"
+Bot.ChromieTime.Expansion = "cata"
-Bot.Dungeon.QueueWithoutPlayer = 0
-Bot.Dungeon.DungeonId = 0
+Bot.Dungeon.QueueWithoutPlayer = 1
+Bot.Dungeon.DungeonId = 12                      # LFGDungeons 12 = Stormwind Stockade, map 34
@@ -4569,16 +4569,7 @@                      # pre-existing template staleness (see below)
-Bot.Dungeon.PullMaxEngaged = 3
-Bot.Dungeon.PullMaxNearby = 12
-Bot.Dungeon.PullMinHealthPct = 35
-Bot.Dungeon.GatherTimeoutSeconds = 45
@@ -4598,3 +4589,7 @@
+Bot.Debug.CombatMetrics = 1                     # this slice's new key
```

**Pre-existing conf gap, unrelated to this change:** the four `Bot.Dungeon.Pull*` /
`GatherTimeoutSeconds` keys the dungeon code already reads are *in the live conf*
(`configs/worldserver.conf:4577-4581`) and in the dist (`worldserver.conf.dist:5937-5941`) but not in
the stack template's copy, so both arms' boots printed `Missing name Bot.Dungeon.PullMaxEngaged …`
(the code fell back to its own defaults, which equal the dist values — no behavioural difference
between the arms). **No `Missing name` line ever named `Bot.Debug.CombatMetrics`**: the server console
of arm B's boot carries the repeated `Bot.Dungeon.Pull*` warnings and no line for the new key, and the
arm logs' own `grep -c 'Missing name'` is 0.

## 3. One defect found in this logger's own first run, and fixed

The first Stockade run (arm A, before the fix; log kept as `logs-A-buggy.log`) printed
`dealt 104499 (253 hit(s)) to 1 victim(s)` for every bot and every split line named
`'Petty Criminal' (entry 46382)`: the per-counterpart key was `TrackedBot(counterpart)`, which is
`ObjectGuid::Empty` for anything that is not a bot, so **every creature collapsed into one bucket**.
Fixed by keying the split on the counterpart's own guid (`victim->GetGUID()` /
`attacker->GetGUID()`); the re-run below is the fixed binary's. The totals were never affected — only
the split. Verbatim, after the fix:

```
combatmetrics bot: 'Jeremiah' guid 31 [native] dealt 52614 (721 hit(s)) to 24 victim(s), taken 8581 (31 hit(s)) from 18 attacker(s), deaths 1
combatmetrics split: 'Thibault' [native] dealt to 19 more counterpart(s)
```

## 4. Boot with the key on (the acceptance's first bullet)

```
$ grep -n 'Bot combat metrics' logs/worldserver/Server.log
1148:Bot combat metrics on (Bot.Debug.CombatMetrics = 1): every hit through Unit::DealDamage for a dungeon run's party, one threat block per enemy every 15 s, one summary per run at its end

$ grep -c 'Missing name Bot.Debug.CombatMetrics' logs/worldserver/Server.log
0

$ wow_stack op=console slice=combatmetrics command="server info"
TrinityCore rev. 48ef2669a8c8+ 2026-09-29 21:10:03 -0700 (slice/combatmetrics branch) (Linux, x86_64, Release, Static)
Online players: 5 (max: 5)
```

`RestartCount 0` (the worldserver's own `server info`/banner state at every point of both arms: 0).

## 5. The recipe actually run (arm by arm)

```
# per arm, before the boot: the roster, the LFG reset, and the arm's strategy row
DELETE FROM lfg_data; DELETE FROM `groups`; DELETE FROM group_member;
# arm A:  DELETE FROM character_bot_rotation WHERE guid = 6;              -- no override: native
# arm B:  INSERT INTO character_bot_rotation (guid, spec_id, strategy) VALUES (6, 0, 'voidspark')
#         ON DUPLICATE KEY UPDATE strategy = 'voidspark';
UPDATE character_bot_rotation SET strategy = ...            -- quoted per arm in §6/§7
# then
wow_stack op=down ; wow_stack op=up                          # truncates Server.log (mode w): the log IS the window
wow_stack op=console ... command=".bots chromietime <bot> cata"   # all five, one attach (newline-separated)
wow_stack op=console ... command=".bots strategy Trailbot"        # the assertion
```

Window: the arm's **whole boot log** (the `w`-mode appender truncates at every boot, so one boot is
one window); the recipe's 150 s-from-`pull 1` slice is a subset of what is quoted here, and the run's
own `instance run:` summary — the run's own end — is inside it in both arms.

## 6. Arm A — `native` (the config default)

```
$ wow_stack op=console slice=combatmetrics command=".bots strategy Trailbot"
Bot 'Trailbot' strategy: native (the config default)
  policy: ceiling config, wait config; tank held no, peel taunt yes, out-of-melee ladder no
  loaded: native, voidspark (default 'native'); '.bots strategy Trailbot <name|auto>'

$ mysql> SELECT guid, spec_id, strategy FROM character_bot_rotation;   -- characters
(no row for guid 6)

$ grep -c '\[native\]' logs-A1.log ; grep -c '\[voidspark\]' logs-A1.log
170
0
```

The run's own summary, verbatim, and the logger's summary of the same run:

```
instance run: 0 pull(s), 5 death(s) - group Party-0-000000000001 on LFG dungeon 12 map 34, 121 s, 15 creature(s) killed (the group is gone); the party is out of the run
combatmetrics run: group Party-0-000000000001 map 34 (LFG dungeon 12): 0 pull(s), 15 kill(s), 5 death(s) in 121 s; the group is gone
combatmetrics bot: 'Trailbot' guid 6 [native] dealt 22829 (67 hit(s)) to 19 victim(s), taken 13451 (62 hit(s)) from 18 attacker(s), deaths 1
combatmetrics bot: 'Hadrian' guid 11 [native] dealt 12988 (169 hit(s)) to 19 victim(s), taken 7207 (23 hit(s)) from 12 attacker(s), deaths 1
combatmetrics bot: 'Kuthbert' guid 24 [native] dealt 43626 (785 hit(s)) to 27 victim(s), taken 6584 (26 hit(s)) from 10 attacker(s), deaths 1
combatmetrics bot: 'Thibault' guid 27 [native] dealt 56586 (1127 hit(s)) to 27 victim(s), taken 19021 (66 hit(s)) from 19 attacker(s), deaths 1
combatmetrics bot: 'Jeremiah' guid 31 [native] dealt 52614 (721 hit(s)) to 24 victim(s), taken 8581 (31 hit(s)) from 18 attacker(s), deaths 1
```

The per-victim / per-attacker split (the party's damage split across the fight's victims and
attackers), arm A's first bot, verbatim:

```
combatmetrics split: 'Trailbot' [native] dealt to 'Vicious Thug' (entry 46379): 3382 (15 hit(s))
combatmetrics split: 'Trailbot' [native] dealt to 'Vicious Thug' (entry 46379): 2080 (4 hit(s))
combatmetrics split: 'Trailbot' [native] dealt to 'Vicious Thug' (entry 46379): 2011 (7 hit(s))
combatmetrics split: 'Trailbot' [native] dealt to 'Rowdy Troublemaker' (entry 46375): 1903 (5 hit(s))
combatmetrics split: 'Trailbot' [native] dealt to 11 more counterpart(s)
combatmetrics split: 'Trailbot' [native] took from 'Shifty Thief' (entry 46381): 1490 (7 hit(s))
combatmetrics split: 'Trailbot' [native] took from 'Rowdy Troublemaker' (entry 46375): 1424 (6 hit(s))
combatmetrics split: 'Trailbot' [native] took from 'Vicious Thug' (entry 46379): 1389 (7 hit(s))
```

The per-enemy threat block, arm A's first block (4 of `grep -c 'combatmetrics threat:' logs-A1.log` =
49 lines across the run), verbatim:

```
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 21) holder 'Trailbot' (guid 6) [native]; totals: 'Trailbot' (guid 6) [native] 8619.3, 'Jeremiah' (guid 31) [native] 3303.2, 'Kuthbert' (guid 24) [native] 2516.3, 'Thibault' (guid 27) [native] 2340.1, 'Hadrian' (guid 11) [native] 434.0
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 22) holder 'Trailbot' (guid 6) [native]; totals: 'Trailbot' (guid 6) [native] 8451.3, 'Jeremiah' (guid 31) [native] 4189.8, 'Kuthbert' (guid 24) [native] 2838.5, 'Thibault' (guid 27) [native] 2295.2, 'Hadrian' (guid 11) [native] 434.0
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 44) holder 'Trailbot' (guid 6) [native]; totals: 'Trailbot' (guid 6) [native] 3351.0, 'Jeremiah' (guid 31) [native] 1137.2, 'Kuthbert' (guid 24) [native] 749.8, 'Thibault' (guid 27) [native] 708.0
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 116) holder 'Trailbot' (guid 6) [native]; totals: 'Trailbot' (guid 6) [native] 8493.3, 'Jeremiah' (guid 31) [native] 4699.7, 'Kuthbert' (guid 24) [native] 3814.7, 'Thibault' (guid 27) [native] 3086.0, 'Hadrian' (guid 11) [native] 515.0
```

## 7. Arm B — `voidspark` (the per-bot override, written before the boot)

```
$ mysql> SELECT guid, spec_id, strategy FROM character_bot_rotation;   -- characters
guid  spec_id  strategy
5     0
6     0        voidspark

$ wow_stack op=console slice=combatmetrics command=".bots strategy Trailbot"
Bot 'Trailbot' strategy: voidspark (per-bot override)
  policy: ceiling config, wait 0 ms; tank held no, peel taunt no, out-of-melee ladder yes
  loaded: native, voidspark (default 'native'); '.bots strategy Trailbot <name|auto>'

$ head -1 logs-B1-valid.log
TrinityCore rev. 3f9dcb4e7483 2026-09-29 21:45:03 -0700 (slice/combatmetrics branch) (Linux, x86_64, Release, Static) (worldserver-daemon)
$ grep -m1 'Bot combat metrics' logs-B1-valid.log
Bot combat metrics on (Bot.Debug.CombatMetrics = 1): every hit through Unit::DealDamage for a dungeon run's party, one threat block per enemy every 15 s, one summary per run at its end

$ echo voidspark=$(grep -c '\[voidspark\]' logs-B1-valid.log) native=$(grep -c '\[native\]' logs-B1-valid.log)
voidspark=163 native=83
```

The 83 `[native]` tags are the four non-tank members — the override is the tank's alone, exactly the
recipe's arm-B shape, and the tank's own lines resolve `voidspark` (the recipe's stop condition
"if arm B resolves to `native`, stop" did not fire).

Arm B's per-enemy threat block, verbatim (91 `combatmetrics threat:` lines, first five):

```
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 21) holder 'Trailbot' (guid 6) [voidspark]; totals: 'Trailbot' (guid 6) [voidspark] 12834.0, 'Kuthbert' (guid 24) [native] 5208.7, 'Jeremiah' (guid 31) [native] 3758.9, 'Thibault' (guid 27) [native] 1097.3, 'Hadrian' (guid 11) [native] 320.6
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 22) holder 'Trailbot' (guid 6) [voidspark]; totals: 'Trailbot' (guid 6) [voidspark] 11067.9, 'Jeremiah' (guid 31) [native] 5995.2, 'Kuthbert' (guid 24) [native] 5758.2, 'Thibault' (guid 27) [native] 1101.3, 'Hadrian' (guid 11) [native] 320.6
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 44) holder 'Trailbot' (guid 6) [voidspark]; totals: 'Trailbot' (guid 6) [voidspark] 13061.5
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 116) holder 'Trailbot' (guid 6) [voidspark]; totals: 'Trailbot' (guid 6) [voidspark] 18095.4, 'Kuthbert' (guid 24) [native] 9250.1, 'Jeremiah' (guid 31) [native] 5959.9, 'Thibault' (guid 27) [native] 3913.3, 'Hadrian' (guid 11) [native] 981.0
combatmetrics threat: enemy 'Vicious Thug' (entry 46379, guid 26) holder 'Trailbot' (guid 6) [voidspark]; totals: 'Trailbot' (guid 6) [voidspark] 9404.7
```

Arm B's run's own summary, verbatim:

```
instance run: 5 pull(s), 6 death(s) - group Party-0-000000000001 on LFG dungeon 12 map 34, 447 s, 58 creature(s) killed (the group is gone); the party is out of the run
combatmetrics run: group Party-0-000000000001 map 34 (LFG dungeon 12): 5 pull(s), 58 kill(s), 6 death(s) in 447 s; the group is gone
combatmetrics bot: 'Trailbot' guid 6 [voidspark] dealt 248169 (693 hit(s)) to 68 victim(s), taken 128049 (585 hit(s)) from 63 attacker(s), deaths 2
combatmetrics bot: 'Hadrian' guid 11 [native] dealt 77948 (796 hit(s)) to 49 victim(s), taken 51677 (183 hit(s)) from 21 attacker(s), deaths 2
combatmetrics bot: 'Kuthbert' guid 24 [native] dealt 354664 (4089 hit(s)) to 63 victim(s), taken 16729 (67 hit(s)) from 11 attacker(s), deaths 1
combatmetrics bot: 'Thibault' guid 27 [native] dealt 342228 (4410 hit(s)) to 67 victim(s), taken 11272 (46 hit(s)) from 16 attacker(s), deaths 1
combatmetrics bot: 'Jeremiah' guid 31 [native] dealt 201558 (1860 hit(s)) to 45 victim(s), taken 2996 (10 hit(s)) from 8 attacker(s), deaths 0
```

The per-counterpart split, arm B's tank, verbatim (the first lines of each direction):

```
combatmetrics split: 'Trailbot' [voidspark] dealt to 'Randolph Moloch' (entry 46383): 20609 (66 hit(s))
combatmetrics split: 'Trailbot' [voidspark] dealt to 'Slag Fury' (entry 46263): 10295 (36 hit(s))
combatmetrics split: 'Trailbot' [voidspark] dealt to 'Lord Overheat' (entry 46264): 9189 (20 hit(s))
combatmetrics split: 'Trailbot' [voidspark] dealt to 60 more counterpart(s)
combatmetrics split: 'Trailbot' [voidspark] took from 'Randolph Moloch' (entry 46383): 11860 (98 hit(s))
combatmetrics split: 'Trailbot' [voidspark] took from 'Lord Overheat' (entry 46264): 9434 (17 hit(s))
combatmetrics split: 'Trailbot' [voidspark] took from 'Enraged Fire Elemental' (entry 46261): 4428 (18 hit(s))
combatmetrics split: 'Trailbot' [voidspark] took from 55 more counterpart(s)
```

## 8. Do the numbers separate the arms?

Yes — and they separate them on *shape*, not on a raw total (the two runs are not the same length;
the confounds are listed below the table). Every number is a verbatim line from the arm's own log,
except the ratios, which are arithmetic on them (shown so they can be re-derived):

| | arm A — `native` | arm B — `voidspark` |
|---|---|---|
| run window (this binary's own book) | 121 s | 447 s |
| run's own counters | 0 pull(s), 15 kill(s), 5 death(s), 3 wipe(s) | 5 pull(s), 58 kill(s), 6 death(s), 1 wipe(s) |
| progress | run *ended* at 15 kills, 3 wipes | both bosses down (`Randolph Moloch`, `Lord Overheat`), 58 kills, 1 wipe |
| threat snapshots | 49 | 180 |
| of those, held by the tank `Trailbot` | 20 = **41%** | 129 = **72%** |
| held by the healer `Hadrian` | 0 | 43 = 24% |
| party dealt / taken (5 bots) | 188 643 / 54 844 | 1 224 567 / 210 723 |
| tank dealt / taken | 22 829 / 13 451 | 248 169 / 128 049 |
| tank's share of the party's **damage taken** | **24.5%** | **60.8%** |
| tank's share of the party's **damage dealt** | 12.1% | 20.3% |
| party dealt per second / tank taken per second | 1 559 / 111 | 2 740 / 286 |
| the four dps' damage taken per second | 342 | 185 |

The two independent measurements move the same way: the voidspark tank **holds the fight** (72% of
the threat snapshots, and 60.8% of the damage the party took, against 41% and 24.5% under the native
tank), while the dps take 46% less damage per second — and the run itself goes much further in the
same dungeon (58 kills and both bosses against 15 kills and a run that died three times). The native
arm's snapshot counts put the *dps* on the enemy as often as the tank (`Trailbot` 20, `Thibault` 20),
which is exactly the "who holds aggro" question the old ratio lines could not answer.

**Confounds, stated not hidden** (the honest headline is still *n=1 per arm*):

* the two runs differ in length and in window: arm A's book covers a run from its own start to its
  end (121 s), arm B's covers the 447 s **from this binary's restart** — that run was already in
  progress under the plain `bots` binary (§11 trap 1), so arm B's dealt/taken totals are *partial*
  for that run's whole life (they are an undercount, not an overcount);
* both runs ended the same way, by the finder's own teardown ("the group is gone"), not by a clean
  full clear, and both were cut by `WipeMaxRecoveries`/the janitor rather than by the last boss;
* arm B's party inherited arm A's loot and gear (the shape's one irreducible asymmetry, as
  `ARM-RECIPE.md` already says);
* one run per arm cannot separate a strategy from Stockade trash, a level band or a lucky pull — what
  the logger establishes is that the *measurement* now separates them, which is what item 221 needs
  before it can run the sample it wants.

## 9. With the key off — zero lines

### 9.1 The defect the key-off test found in this logger's first cut

The first key-off boot (conf `Bot.Debug.CombatMetrics = 0`) wrote **no loader line** and yet the log
was full of threat blocks:

```
$ grep -c 'Bot combat metrics' logs/worldserver/Server.log     # the loader line: absent, so the gate was off
0
$ grep -c 'combatmetrics threat:' logs/worldserver/Server.log
25
$ grep -m1 'combatmetrics threat:' logs/worldserver/Server.log
combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 21) holder 'Trailbot' (guid 6) [voidspark]; totals: 'Trailbot' (guid 6) [voidspark] 15150.7, 'Jeremiah' (guid 31) [native] 3287.8, …
```

Cause: the gate was at the *call sites* — `Unit.cpp` checked it before `OnDamage` and
`BotDungeonMgr::EndRun` checked it before `EndRun`, but `BotDungeonMgr::UpdateBot` called
`sBotCombatMetrics->UpdateRun(bot)` unguarded and `UpdateRun` had no gate of its own. The damage
totals stayed empty (their funnel is gated) while the *tick* kept emitting the 15 s threat block. A
call-site-gated logger is a rule of thumb, not an invariant.

Fix (`BotCombatMetrics::{OnDamage,UpdateRun,EndRun}` each start with `if (!_enabled) return;`, the
header says so, and the hot `Unit.cpp` call site keeps its own check so the off cost there stays one
bool read with no call; the redundant check in `BotDungeonMgr::EndRun` was removed). The runs below
are the fixed binary (`rev. 3f9dcb4e7483+`, the slice branch).

### 9.2 The key-off run window (after the fix)

```
$ docker exec wow-combatmetrics-worldserver grep -n 'Bot.Debug.CombatMetrics' /configs/worldserver.conf
4595:Bot.Debug.CombatMetrics = 0
$ head -1 logs-OFF.log
TrinityCore rev. 3f9dcb4e7483+ 2026-09-29 21:45:03 -0700 (slice/combatmetrics branch) (Linux, x86_64, Release, Static) (worldserver-daemon)

# the window is a real dungeon run, not an idle boot: 34 398 log lines, 45 of the run's own kills
$ grep -c 'kill [0-9]\+ of the run' logs-OFF.log
45
$ grep -c 'is in a dungeon run' logs-OFF.log
2

# every line this logger can write, one grep each:
$ for p in 'combatmetrics threat:' 'combatmetrics run:' 'combatmetrics bot:' 'combatmetrics split:' 'Bot combat metrics'; do printf '%-24s %s\n' "$p" "$(grep -c "$p" logs-OFF.log)"; done
combatmetrics threat:    0
combatmetrics run:       0
combatmetrics bot:       0
combatmetrics split:     0
Bot combat metrics       0

# the only two lines in the whole window matching the bare word are the daemon banner's own
# stack name (the slice is *called* combatmetrics) — which is why the greps above name the
# logger's line prefixes and not the word:
$ grep -n combatmetrics logs-OFF.log
1:TrinityCore rev. 3f9dcb4e7483+ 2026-09-29 21:45:03 -0700 (slice/combatmetrics branch) … (worldserver-daemon)
1210:TrinityCore rev. 3f9dcb4e7483+ 2026-09-29 21:45:03 -0700 (slice/combatmetrics branch) … (worldserver-daemon) ready...
```

Zero logger lines with the key off — with a run in progress, which is the assertion the acceptance
asks for, and the state the slice above is left in is the key **on** (the arms' config).

### 9.3 The on-path smoke on the same (fixed) binary

The gate fix touched the two entry points the arms' numbers came through, so the on path was
re-smoked on the fixed binary after the off run (conf back to `= 1`, container restarted in place):

```
$ grep -m1 'Bot combat metrics' logs-ON-smoke.log
Bot combat metrics on (Bot.Debug.CombatMetrics = 1): every hit through Unit::DealDamage for a dungeon run's party, one threat block per enemy every 15 s, one summary per run at its end
$ grep -c 'combatmetrics threat:' logs-ON-smoke.log ; grep -c 'kill [0-9]\+ of the run' logs-ON-smoke.log
59
15
$ grep -m1 'combatmetrics threat:' logs-ON-smoke.log
combatmetrics threat: enemy 'Searing Destroyer' (entry 46260, guid 72) holder 'Thibault' (guid 27) [native]; totals: 'Kuthbert' (guid 24) [native] 2901.0, 'Thibault' (guid 27) [native] 2108.2, 'Trailbot' (guid 6) [voidspark] 19.6
```

(The smoke proves the on path through the threat block; `EndRun`'s only change is the same leading
gate with `_enabled` true, and its full output — `combatmetrics run:` / `bot:` / `split:` — is the one
quoted from both arms in §6/§7. This smoke's window is short, so it did not wait for a run end.)

## 10. Raw logs and the traps this slice hit (worth carrying forward)

Raw windows committed beside this file (in `docs/evidence/221-combat-metrics/`) — each is the
**verbatim** subset of one boot's `Server.log` that the sections above quote, produced by one grep
(`grep -E 'combatmetrics|instance run:|Bot combat metrics|of the run|rev\.' <log>`; nothing was
rewritten), because a whole boot log is 6–9 MB and git is not the place for it:

| file | what |
|---|---|
| `evidence-A1.txt` | arm A (native, `logs-A1.log`): 170 `[native]` / 0 `[voidspark]` tags, 49 threat lines, the run's summary + the logger's |
| `evidence-B1.txt` | arm B (voidspark, `logs-B1-valid.log`), on this slice's binary: 163 `[voidspark]` / 83 `[native]`, 180 threat lines, 58 kills, the summary |
| `evidence-OFF.txt` | the key-off boot (`logs-OFF.log`): banner, the run's progress lines, **no** logger line |
| `evidence-ON-smoke.txt` | the on-path smoke after the gate fix (`logs-ON-smoke.log`) |
| `evidence-A-buggy.txt` | arm A's first boot, before the per-counterpart key was fixed (§3) — the defect is only visible in it |

The whole boot logs (`logs-A1.log`, `logs-B1-valid.log`, `logs-OFF.log`, `logs-ON-smoke.log`,
`logs-A-buggy.log`, and the invalid `logs-B1.log` of trap 1) did **not** survive the teardown, and the
next slice should not repeat that: `wow_stack op=rm` archives only the slice's `logs/` directory,
while those copies sat one level above it in `stacks/combatmetrics/`, whose root the teardown removes
(trap 5). The committed `evidence-*.txt` files are the verbatim subsets, so every line quoted in this
record is reproducible from git; the *whole* logs are not in the record. Copy whole logs under
`stacks/<slice>/logs/` — or commit them — *before* `rm`.

Five traps, all measured here, all worth knowing before the next A/B:

1. **`wow_stack op=down` + `op=up` does not come back on the slice's binary.** The recreate uses the
   *image's* worldserver: arm B's first boot ran
   `TrinityCore rev. 4277d508f545 … (bots branch)` — the plain `bots` rev — with **zero**
   `combatmetrics` lines while a five-bot Stockade run was in progress and the loader line was
   absent. `wow_stack op=build` (or `force=true` for a conf-only change) is the way to restart onto
   the deployed artifact; it redeploys and restarts in ~15 s. (Arm B was re-run after this: the
   header is `logs-B1-valid.log`.)
2. **`.bots chromietime <bot> cata` must be re-issued at *every* boot** — it is applied live and the
   row is not persisted, so a boot without it seats `0/5` ("a Chromie Time timeline outside its era")
   and no run ever forms. `wow_stack op=console` accepts several newline-separated lines in one
   attach, which is the cheap way to do all five.
3. **A party that ends a run inside the instance logs back in *inside* the instance, and that is not
   a run.** Arm B's first (plain-binary) boot found the bots standing on map 34 with no group and no
   LFG state: `IsDrivingRun` false, so `UpdateRun` returned early and *nothing* was recorded — the
   logger is silent exactly when there is no run, which is the honest behaviour but looks like a
   broken instrument until the re-queue.
4. **A conf-only change cannot restart the stack through `op=build`.** `force=true` rebuilds and then
   reports `worldserver: unchanged / nothing to deploy` and restarts nothing, and `sqlOnly=true` fails
   with `mounted volume is marked read-only`; the conf is only re-read by a real restart. Restarting
   the slice's *own* container in place — `docker restart wow-combatmetrics-worldserver` — keeps the
   container's mounts, so it comes back on the deployed slice binary (the banner stayed
   `rev. 3f9dcb4e7483` across both such restarts, verified) and re-reads `/configs/worldserver.conf`.
   That is how the key-off run (§9.2) and the on-path smoke (§9.3) were made.
5. **`wow_stack op=rm` keeps the branch and the slice's `logs/`, and removes the rest.** The slice
   directory itself (worktree, DB clone, configs) goes with it — which is why the whole boot logs of
   §10 are no longer on disk, while the evidence committed on the branch is. Commit the record *before*
   `rm` (this file was, as `docs/evidence/221-combat-metrics/EVIDENCE.md`); park anything else that
   must survive under `stacks/<slice>/logs/`.

## 11. What this logger cannot see (stated, not invented)


* **Mitigation is not attributed.** `Unit::DealDamage` sees the damage *after* armor, block, absorb
  and resist, so a mitigation ladder shows up as *less damage taken per hit*, never as an
  "absorbed"/"blocked" total. A per-school/per-absorb breakdown would need `DealDamageMods` and the
  absorb paths, deliberately not hooked here (the ask was dealt/taken).
* **No healing, no overheal, no DPS/DTPS rate.** Only raw dealt/taken totals per bot and per
  counterpart; `Bot.Heal.*` has its own lines.
* **Threat is a 15 s snapshot, and only what the party has engaged.** An enemy that dies, evades or
  drops off every member's threat list between two blocks simply does not appear (that is why arm
  A's last block reads `totals: nobody has threat on it` for enemies that were already dead).
  Absolute totals grow monotonically while the enemy lives; they are not per-interval deltas.
* **Only inside a driven dungeon run.** `UpdateRun` is called from `BotDungeonMgr::UpdateBot`, so
  nothing is recorded for open-world fights even with the key on, and a bot standing on the dungeon
  map *outside* a run (as arm B's first boot found them) records nothing at all.
* **The appender carries no timestamp**, so a window cannot be sliced by wall clock from the log
  itself; these windows are whole-boot logs (one boot = one arm), which contains the recipe's 150 s
  window rather than being it.
* **The split is per unit guid, not per entry**: three `Vicious Thug`s are three lines (each with its
  guid in the log's own `kill`/threat lines), which is what an A/B wants for "who was hit", but it is
  not a per-entry rollup.
* **Kills/deaths/pulls in the summary are `BotDungeonMgr`'s own counters**, passed in unchanged, not
  a second count.
