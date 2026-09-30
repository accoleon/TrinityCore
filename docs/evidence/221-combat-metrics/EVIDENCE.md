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


```
```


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


## 8. Do the numbers separate the arms?


## 9. With the key off — zero lines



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
