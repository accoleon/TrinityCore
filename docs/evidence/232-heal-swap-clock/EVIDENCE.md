# 232-heal-swap-clock — item 232's clock half, ported onto the DSL resolver, and the A/B measured

Slice `healswap232`, branch `slice/healswap232`, worktree `stacks/healswap232/tree`, based on `bots`
@ `770c0211930c`. Binary under test, from `wow_stack op=status` after `op=build`:

```
TrinityCore rev. 770c0211930c+ 2026-09-30 11:30:32 -0700 (slice/healswap232 branch) (Linux, x86_64, Release, Static)
```

and the port's own strings in the deployed artifact (`strings -a stacks/healswap232/deploy/worldserver`):

```
the ladder's next heal for it (spell {}) is on its global cooldown for another {} ms - past the {} ms the in-flight cast has left
, whose own global cooldown still has {} ms to run - it ends {} ms before the {} ms cast would have landed
```

Boot, in the same window the arms ran in (`assets/armB-server.log`, which holds the boot that carried
this binary plus arm B):

```
Bot rotation manager loaded 2 strategy(ies), 53 spec ladder(s), 605 step(s), 13 class default(s); 53 DSL ladder(s) of 606 rule(s) and 0 refused; default strategy 'native'
```

`refused` 1 (that line), `Missing name` **0**, `Assertion` **0**, `did not match dbc` 159 - identical
count *and* content in the window kept from before the fixture (`Server.log.before-assist-off`), and
all of them are boot-time warlock script bindings (`Spell 603 ... of script spell_warl_doom`,
`Spell 755 ... spell_warl_health_funnel`), i.e. pre-existing client-data noise this change cannot
reach. `RestartCount` 0 for all four containers (`docker inspect -f '{{.RestartCount}}'` on
`wow-healswap232-{worldserver,client,bnetserver,db}`).

## 1. The port (semantics of `5acab30a0f`, re-expressed on the DSL ladder; that branch was read, not cherry-picked)

`BotRotationMgr::NextLadderHeal` is the *member* over `BotRotationDsl::Program`, and it gained the
margin and the refusal record:

```cpp
SpellInfo const* NextLadderHeal(Player* bot, BotRotationDsl::Program const& program, Unit* target,
    uint32 gcdBeforeMs = 0, LadderHealRefusal* refusal = nullptr) const;
```

* **Where the clock clause had to go.** A shipped heal rule carries its readiness test *inside* its
  guard - `when knows(19750) and self_level >= 10 and ready(19750) and target_hp_pct <= 70 -> cast
  19750 party_member` - so unlike the branch (whose walker tested `GetSpellHistory()` after the
  guard) the DSL walk cannot test readiness beside the guard: `G_Ready` would have refused the rung
  before the walk ever saw it. The clause therefore lives where the loop evaluates the guard, as one
  new field on the DSL's engine-facts bag: `BotRotationDsl::GcdClause` (`SpellId` +
  `IgnoreGcd`) on `BotRotationDsl::Context`, read by `case G_Ready`. Empty clause = the per-tick
  loop's rule (a running global cooldown is "not next"); a spell's *own* cooldown is never forgiven.
* **Per candidate rung, the walk asks twice.** First with the empty clause (the loop's rule). If that
  fails and it is a swap (`gcdBeforeMs > 0`), it asks again with *this rung's* cooldown out of the
  way - which is what tells "the clock held it back" apart from "a band, an aura, the power gate or
  its own cooldown held it back". Then the margin is applied in one place, beside the spell history
  the branch used: `gcdLeftMs < gcdBeforeMs` admits the rung, otherwise it is refused.
* **`LadderHealRefusal`** (`BotRotationMgr::LadderHealRefusal { uint32 SpellId; uint32 GcdLeftMs; }`)
  is filled *only* when a rung the guard otherwise accepted was held back by the global cooldown -
  the exact shape the branch's record had, so a band, an aura, a power gate or the spell's own
  cooldown is never blamed on the clock. `TryHealSwap` reads it and the decline line now names the
  rung and its remaining cooldown instead of the bare `spell 0`:
  `... the ladder's next heal for it (spell N) is on its global cooldown for another G ms - past the
  M ms the in-flight cast has left - the in-flight X is kept`, with a third wording
  (`no rung of its ladder can reach it`) for the genuinely-empty walk.
* **Accept line**: the swap line carries the clause when it is what fired -
  `... re-aims with instant spell N, whose own global cooldown still has G ms to run - it ends
  R-G ms before the R ms cast would have landed` - read *before* the interrupt (interrupting a
  PREPARING cast clears the cooldown it started), and empty for a rung that was simply ready.
* **Call site**: `int32 const remainingMs = cast->GetRemainingCastTime();` moved above the walk and
  is passed as `uint32(remainingMs)` (the branch's `uint32(remainingMs)`); 0 stays the loop's rule.
* **Dropped** (per the brief, nothing of the pre-cutover machinery): the anon-namespace
  `NextLadderHeal(Player*, std::vector<BotRotationStep> const&, Unit*)` walker and its second
  overload, the `DefaultGateOutcome` struct, and every reference to `DefaultGateResult` - the tree
  gains none of them (`grep` for `DefaultGateResult|DefaultGateOutcome` over
  `src/server/game/Bots/` matches nothing). `BotRotationStep` *itself* is untouched, because the DSL
  strategies still carry their per-spec **spell list** in `StepsBySpec` for `EnsureSpellsKnown` and
  the policy; what went is the walker that consumed such a list as a ladder.
* **`worldserver.conf.dist`**: the `Bot.Heal.SwapEnabled` description now says the instant may be one
  "whose own global cooldown ends before the in-flight cast would have landed (every instant heal
  shares the cast's cooldown category, so without that clause no instant rung of a shipped ladder is
  ever available mid-cast: a 2.0 s cast leaves 0.5 s of room, a 1.5 s one none)". No new keys; the
  key's default stays 0.

Files: `src/server/game/Bots/BotRotationMgr.cpp` (+148/-32 with the rest), `BotRotationMgr.h`,
`BotRotationDsl.h` (+27) and `src/server/worldserver/worldserver.conf.dist`.

## 2. The fixture (slice's own DB, conf and reflinked client - nothing outside `stacks/healswap232/`)

Party in the Stormwind Stockade (map 34), no LFG, the human client `Amelia` (guid 2, account 1, GM)
as group leader and the `.damage` driver:

| character | guid | class/spec | part |
|---|---|---|---|
| Amelia | 2 | paladin, client GM | leader, the damage driver (`.cheat god on`) |
| Trailbot | 6 | warrior 30, protection (73) | the tank - the band-70 pick, held at ~50-60 % |
| Everard | 10 | mage 40, frost (64) | the member below it (~35-45 %) |
| Hadrian | 11 | paladin 28, `primarySpecialization = 65` | the party healer (`character_bot_rotation (11,65,'native')`) |

Seeding (slice `characters`, while the bots were offline): `primarySpecialization = 65` for guid 11,
`REPLACE INTO character_bot_rotation (11, 65, 'native')`, the five heals in `character_spell`
(633/19750/82326/20473/85673), `character_bot_roster.enabled = guid IN (11,6,10)`. Conf under test
(`stacks/healswap232/configs/worldserver.conf`): `Bot.Rotation.Debug = 1`,
`Bot.Rotation.LearnSpells = 0`, `Bot.AutoLogin.Min = Max = 3`, `Bot.Assist.Enabled = 0` (so the bots
hold station instead of chasing the instance's trash into a wipe),
`Bot.Heal.SwapFloorMs = 700`, `Bot.Heal.SwapDeltaPct = 5`, `Bot.Heal.SwapIntervalMs = 1500`, and
`Bot.Heal.SwapEnabled` flipped between the arms (1 → 0 + `reload config`).

### 2.1 The addon (the fixture defect that blocked the parked run twice)

Installed the allowed way: `client.sh launch` parks every third-party addon by design (measured:
`addons: parked 165 third-party addon(s) -> Interface/AddOns.disabled`), so the two files were
hand-copied from the slice's *own* `Interface/AddOns.disabled/SwapDamage` back into the slice's *own*
`Interface/AddOns/` (a reflinked per-slice copy) and the UI reloaded. It answers - `assets/
20260930-114511-sd-usage.png`, quoted from the chat frame:

```
/sd on|off|dmg <tank> <low>|period <secs>
```

**A second defect, measured here and fixed in this slice:** the parked copy's `Hit` selected by
`TargetByName(name, true)`, which this client build does not have:

```
/run print("TBN",tostring(TargetByName),"RMT",tostring(RunMacroText),"TU",tostring(TargetUnit))
TBN nil RMT nil TU function: 0000000001374EE8            (assets/20260930-115311-api-probe.png)
```

so every tick raised and **no** `.damage` reached the server. `RunMacroText` is gone too, and
`TargetUnit` from addon code raises the taint popup "ForceTaint_Strong has been blocked from an
action only available to the Blizzard UI" - an addon *cannot* select the unit it damages. The fixed
copy (`assets/SwapDamage.lua`, the imported original kept beside it as `SwapDamage.original.lua`)
keeps the `/sd` surface and rides the GM's own selection (`/target <member>` once from outside), which
is the one handle `.damage` has anyway: it reads `handler->getSelectedUnit()`.

Proof the stream lands: the server answers every tick (chat: `You should select a character or a
creature.` while the selection was empty - `assets/20260930-115719-sd-on-2.png`), and with the tank
selected `GM.log` counts **137** `Command: damage 4000 ... Selected: Trailbot (Player-1-00000006)`
lines in arm B's window and **344** in arm A's.

### 2.2 The shape, and why the healths are reseeded

The swap needs the healer's cast-time heal *aimed at* a member another member has fallen
`SwapDeltaPct` below. The ladder's `party_member` selection takes the *tank* first while it is inside
the rule's band (`ResolvePartyHealTarget` -> `BotLfgMgr::IsPartyTank`, which answers by the LFG role
or by the specialization's own role - a protection warrior), so the tank has to sit *inside* 19750's
70 % band with a second member lower: left alone the ladder tops the tank above 70 % with its instant
rungs and the cast-time heal then goes to the *lowest* member, leaving nobody below the cast's target
(that is the other decline wording, `no member is N point(s) or more below`, and it is in the window
once). The tank was therefore reseeded to 50 % and Everard to 35 % with `.modify hp 1000000` (which
sets current = max) + `.damage`, while the addon's stream held the tank down between reseeds;
`assets/hold-spread.sh` is the scripted form of exactly those commands.

## 3. Arm B - `Bot.Heal.SwapEnabled = 1`

`assets/armB-server.log` (2474 lines) with the same fixture. All three lines the policy printed, verbatim:

```
Bot 'Hadrian' heal swap: it casts heal 19750 at 'Hadrian' (37%), but no member is 5 point(s) or more below that (2 not that far down, 0 out of range, 0 already covered) - the cast is kept
Bot 'Hadrian' heal swap: 'Everard' (35%) is far enough below 'Trailbot' (59%), but the ladder's next heal for it (spell 85673) is on its global cooldown for another 1491 ms - past the 1490 ms the in-flight cast has left - the in-flight 19750 is kept
Bot 'Hadrian' swaps its heal mid-cast (cast Cast-3-1-34-0-19750-0000000AA0): 'Everard' at 40% is at least 5% below 'Trailbot' at 64%, so it cancels spell 19750 with 1.5 s left and re-aims with instant spell 85673, whose own global cooldown still has 1478 ms to run - it ends 1 ms before the 1479 ms cast would have landed (0 ms since its last cancel)
```

* The **decline** line is the exact line the parked run measured as `spell 0` (`232-heal-swap-verify-b`,
  §2: `… but the ladder's next heal for it is not an instant cast (spell 0) - the in-flight 19750 is
  kept`). Same healer, same spell in flight, same 1500 ms cast; what changed is that the walk now
  names the rung it was refused on (`85673`, Word of Glory, category 133) and the clock
  (1491 ms left, past the 1490 ms the cast had). That is acceptance bullet 1's *either/or* satisfied
  twice over: `spell 0` is gone.
* The **swap** fired as well, and by the clock clause: the rung's own global cooldown had 1478 ms to
  run and the cast 1479 ms, so it ends 1 ms before the cast would have landed - the margin the branch
  wrote this for, at the only place a shipped ladder can leave it (a 1500 ms cast against a 1500 ms
  cooldown category is a ±1 ms race, which is why the two outcomes are the same tick's arithmetic).
  The re-aimed instant is `85673`; the tail names the cooldown that was beaten.
* Stream in this window: `grep -c 'Command: damage 4000' assets/armB-gm.log` = **137**.

## 4. Arm A - `Bot.Heal.SwapEnabled = 0` (the same fixture, `reload config`)

`assets/armA-server.log` / `assets/armA-gm.log`, after `reload config` (which re-reads the conf and
truncates `Server.log`, so the window is clean):

| measure | arm A |
|---|---|
| `heal swap:` + `swaps its heal` lines | **0** |
| `Command: damage 4000 ... Selected: Trailbot` (the addon's stream) | **344** |
| `rotation cast spell 19750` (cast-time heals in the same window) | **37** |
| the healer's own lines | `Bot 'Hadrian' heals 'Everard' with ladder spell 20473 (band 85%; 'Everard' at 44%)` … `19750 (band 70%; 'Everard' at 46%)` |

Zero policy lines is not a fixture accident: `TryHealSwap` returns on its first line
(`Bot.Heal.SwapEnabled`), so with the switch off the policy can neither print nor cancel *whatever*
the tick looks like. The fixture half of the negative is the 344 stream hits plus the healer's 37
cast-time casts and its own band lines over the same party/instance/stream.

## 5. Not verified, and the honest edges

* **The swap's own guard rails were not exercised** in either arm: the floor (`SwapFloorMs`), the
  delta (`SwapDeltaPct`), "never twice for one cast" (`_lastSwapCastId`) and "never chain cancels"
  (`_nextSwapMs`) all passed on the arms' ticks (`0 ms since its last cancel` is the first swap's
  gap), but no arm drove them to a refusal. They are unchanged by this port.
* **The decline line is throttled** per bot and key (`_skipLogged[...] = 0xF0000051`, cleared by a
  level change), so the window holds the run's *first* one - which is the line above.
* **The remaining 1491 ms / 1479 ms boundary** is the arithmetic of a 1500 ms cast against a 1500 ms
  global cooldown: with a *2.0 s* cast (Holy Light 82326, Enveloping Mist 124682) the same clause
  leaves 500 ms of room, but neither is reachable in a *shipped* ladder as the loop's cast - the
  paladin's 82326 sits behind `19750`'s wider band, and the mistweaver's ladder has no heal rung at
  all (the worldserver says so at every boot: `Bot rotation: healer spec 'mistweaver' (class 10, spec
  270) ... has no heal rung`). So the arms measure the clause at the boundary it can actually be
  reached at, on the same healer the parked run used.
* The client's own `TargetByName`/`RunMacroText` removal is recorded above but *not* worked around
  inside the addon (it cannot be); the stream rides the GM's selection, which the operator makes.
