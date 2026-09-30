# Item 221 — A/B of the party tank's strategy: `native` vs `voidspark` (Stormwind Stockade, map 34)

Slice `strategyab221`, branch `slice/strategyab221`, worktree `stacks/strategyab221/tree`, binary
`TrinityCore rev. ef730357f27d 2026-09-29 20:02:58 -0700 (bots branch)` — the rev the live image runs.
Server-side only: **no client, no input injection** (nothing in this slice used either).

* recipe (commands, verbatim): `ARM-RECIPE.md`
* per-run numbers, machine-readable line + the raw greps behind each: `ARM-RESULTS.md`
* raw windows: `logs-A1.log`, `logs-A2.log`, `logs-B1.log` (each is one boot's whole
  `Server.log` — the `w`-mode appender truncates at every boot, so a run's window is a slice of it)
  and the timestamped event streams `evidence-A1.watch`, `evidence-A2.watch`, `evidence-B1.watch`
  (`runwatch.sh`, because the appender carries **no timestamp field**)
* tools: `runwatch.sh` (event stream), `runmetrics.sh` (counts), `finish_runs.sh` (windows)

## 1. What is compared, and the only difference

Fixed party (guid order = the seat order; `BotLfgMgr::QueueParty` iterates `BotMgr::GetBotInfos()`,
a `std::map<ObjectGuid,...>`): `Trailbot` guid 6 / warrior / 30, `Hadrian` guid 11 / paladin / 28,
`Kuthbert` guid 24 / warrior / 26, `Thibault` guid 27 / warrior / 26, `Jeremiah` guid 31 / warrior / 28.
Every run logs the same seats:

```
Bot 'Trailbot' role Tank (spec protection, shield tank yes) set: 10 slot(s) provisioned ...
Bot 'Hadrian' queued for dungeon 12 as Healer (roles 0x05, state queued).
Bot 'Kuthbert' queued for dungeon 12 as Dps (roles 0x09, state queued).
Bot 'Thibault' queued for dungeon 12 as Dps (roles 0x09, state queued).
Bot 'Jeremiah' queued for dungeon 12 as Dps (roles 0x09, state queued).
```

The **only** difference between the arms is one row (`characters.character_bot_rotation.strategy`
for guid 6) and the `.bots strategy` call that writes it:

| | arm A (`native`) | arm B (`voidspark`) |
|---|---|---|
| `.bots strategy Trailbot` | `Bot 'Trailbot' strategy: native (the config default)` — `policy: ceiling config, wait config; tank held no, peel taunt yes, out-of-melee ladder no` | `Bot 'Trailbot' strategy: voidspark (per-bot override)` — `policy: ceiling config, wait 0 ms; tank held no, peel taunt no, out-of-melee ladder yes` |
| `SELECT guid, spec_id, strategy FROM character_bot_rotation` | `6  0  (empty)` — quoted in `ARM-RESULTS.md` | `6  0  voidspark` — quoted in `ARM-RESULTS.md` |
| per-line resolution tag in the run log | `[native]` | `[voidspark]` |

**Arm B's ladder actually resolved** — asserted, not assumed. `voidspark` has `bot_rotation` rows for
**exactly one spec, 73 (Protection Warrior)**:

```
mysql> SELECT strategy, spec_id, COUNT(*) steps FROM bot_rotation GROUP BY strategy, spec_id;
native    ... 52 spec ids, 575 steps ...        voidspark 73  24
```

`BotRotationMgr::SetBotStrategyByName` *refuses* the switch when the bot's live rotation spec has no
ladder under that strategy ("Strategy 'voidspark' compiles no ladder for 'X's rotation 'Y' ... it
would leave the bot auto-attacking only"), so `Bot 'Trailbot' strategy set to 'voidspark'` succeeding
is itself the proof that the tank was on spec 73. The seat line says so independently
(`role Tank (spec protection ...)`) — the tank seat respecs the seated warrior
(`ApplyRoleSpec` → `GetRoleSpec` → 73), which is why a warrior must be the party's tank for this A/B
to mean anything. The roster guarantees it: `Trailbot` (guid 6, warrior 30) is the lowest-guid
tank-capable candidate of the online pool, and the pool contains exactly one such class
(the paladin at guid 11 is seated as the healer).

## 2. Procedure defect found and fixed (worth carrying forward)

The per-bot override is applied **at login** (`BotRotationMgr`, "logs in on strategy '...' (per-bot
override)"), so `.bots strategy` issued *after* the party has formed leaves the run's first seconds on
the previous strategy. Measure 1 of each arm did exactly that and is therefore **discarded** (it is
kept in the table below labelled *contaminated*, with its evidence).

The recipe's fix: write the row **before the boot** (`UPDATE character_bot_rotation SET strategy =
'voidspark' WHERE guid = 6` for arm B, `= ''` for arm A), then boot, then the `.bots chromietime`
calls. The clean arm A boot then carries **zero** `[voidspark]` tags in its whole log:

```
$ grep -c '\[voidspark\]' logs-A2.log
0
```

## 3. What the log supports, and what it does not

Measurable, and measured: **pulls**, **kills**, **deaths**, **wipes** (each is the run's own
`... N of the run` counter), the **threat ceiling lines** (holds / resumes + `threat holder: 'X'`),
the **run summary** (`instance run: ...`), the **guide-step cursor** (`walks the party to guide step N
('name', ...)`) and, from the timestamped stream, wall-clock to the first/second boss kill
(`killed 'Randolph Moloch'` = guide step 2; `killed 'Lord Overheat'` = guide step 4).

**Not measurable — stated, not invented:**

* **damage taken** — there is no damage line at all. `grep -c -i damage logs/worldserver/Server.log`
  on the **live** stack returns **32**, and every one is either
  `Bot 'X' repaired damaged equipment` or a load-time spell-script warning
  (`Spell '60864' ... did not match dbc effect data`); no per-hit or per-unit damage line exists at
  any logger. Measuring it would take a new logger that sums `Unit::DealDamage` per victim
  (a code change), or the client's combat log (a client — excluded here).
* **DPS / absolute threat totals** — the threat lines give only a *ratio* of one bot's threat to
  another's (`its threat 2687.7 is 51% of 'Trailbot's 5253.0`) plus the holder's name. Threat *totals*
  are nowhere logged; the same new logger would be needed. The proxies used here are the ceiling
  lines (holds/resumes, and *who* holds) and the deaths.
* **`pull N of the run` is not a reliable progress counter in this dungeon**: a run can fight at the
  instance entrance without ever registering a pull (arm A's clean run: 10 kills, 3 deaths, 2 wipes,
  **0 pulls**; the mixed run: 28 kills over 2 pulls). `kills` is the robust progress counter;
  pulls are reported but must be read beside kills.

## 4. Result

The per-run table (`ARM-RESULTS.md`) carries the `RUN arm=... strategy=... pulls=... kills=...
deaths=...` lines with the raw greps behind each number, the window bounds, the threat holders, the
boss-kill timestamps and the verbatim run summary lines.

Read it with this caveat, which is the honest headline: **the sample is one clean run per arm**
(the second clean run of arm B, and the repeats of arm A, were cut by the slice's 50-minute clock),
so **no difference between the arms is discernible as signal**. Stockade trash at this level kills
bots regardless of the tank's strategy — arm A's clean run lost 3 members and wiped twice in its
first 150 s to `Vicious Thug` (level 31) — and a single run cannot separate that from the tank's
ladder. Item 221's port stage therefore gets, from this slice: (a) the mechanism proven end to end
(a protection warrior tank resolving `voidspark`, its 24-step ladder live, policy
`peel taunt no, out-of-melee ladder yes`); (b) the repeatable single-slice A/B recipe; (c) the
metric set the log actually supports, and the list of what it would need to support the rest.
