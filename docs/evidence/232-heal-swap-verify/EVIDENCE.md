# healswap232-verify — item 232, acceptance bullet 2 (the positive swap)

Slice `swapverify232`, branch `slice/swapverify232` (one commit on top of `slice/healswap232` @
`33cf4ee4f7`, the policy under test). Binary under test (see §0):

```
TrinityCore rev. 53e36ecd3920 2026-09-29 23:45:29 -0700 (slice/swapverify232 branch) (Linux, x86_64, Release, Static) (worldserver-daemon)
```

**Result in one line: zero `swaps its heal` lines in either arm.** The one decline line the policy
emitted is in §3; why no fixture can produce a swap with this healer's cast-time heal is in §4; what
the fixture *did* fix (the range gate) is in §6; what was not reached is in §5.

---

## 0. Boot / binary — and the trap that cost the first hour

```
$ head -1 logs/worldserver/Server.log
TrinityCore rev. 53e36ecd3920 2026-09-29 23:45:29 -0700 (slice/swapverify232 branch) (Linux, x86_64, Release, Static) (worldserver-daemon)
$ grep -c "Missing name"            Server.log  -> 0     # the Bot.Heal.Swap* keys are known to this build
$ grep -ci "assertion|SIGSEGV"      Server.log  -> 0
$ docker inspect wow-swapverify232-worldserver  -> restarts=0 status=running exit=0
```

`wow_stack new` gives a worktree on the branch but the *stack keeps running the pre-existing image
artifact*: the first `.server info` from the GM client printed
`TrinityCore rev. 5cd95a7a6d43 2026-09-29 23:24:20 -0700 (bots branch)` — a server with **no policy at
all** (its `Bot.Heal.SwapEnabled` was an unknown key). Everything measured before
`wow_stack op=build` is worthless; the build is a *full* build (~10 min) because a fresh slice's
builder container starts with an empty `/build` volume. **Check the banner first.**

`reload config` **reopens and truncates `Server.log`** (the appender), so every window below was
copied out to `assets/` before the next reload.

## 1. The fixture (Route B, GM-driven — no LFG, no `Result: 6` at all)

Party, all on map 34 (The Stockade), instance id **1** (`characters.instance_id`, after `saveall`),
stacked on one point:

| character | who | role |
|---|---|---|
| Amelia (client, account 1, GM 3) | the fixture's hands | group leader, `.damage` driver |
| Trailbot (prot warrior 30, spec 73) | bot | the tank (`IsPartyTank` by spec) |
| Everard (frost mage 40, spec 64) | bot | the victim |
| Morlune (priest 36, spec **256** after §1.1) | bot | the party's healer |

Built with, in this order (all verbatim in `assets/GM.log`, `.bots` = console, the rest = the client):

1. `.bots invite` ×3, typed as one client Lua line:
   `/run local f=C_PartyInfo and C_PartyInfo.InviteUnit or InviteUnit for _,n in ipairs({"Morlune","Trailbot","Everard"}) do f(n) end`
   (Morlune's first attempt was lost: the client prints `Cannot find player 'Morlune'.` while the bot
   is still loading — re-invited after it was up; `group_member` then held `Amelia, Trailbot,
   Everard, Morlune`).
2. `bots teleport Trailbot creature 46252` (console) — the only call that has to *create* the
   instance; it lands the group's first member on map 34, then the group binding carries everyone:
   `bots teleport Morlune|Everard <x> <y> <z> 34` and the GM's `.go xyz 190 -145 -33.94 34`.
   All four reported inside instance map 34, instance id 1.
3. A mob-free camp: the 143 map-34 spawns were dumped and an interior point **54.9 yd clear of every
   spawn** was computed — `(190, -145, -33.94)`. (The GM still fell out of the world to `z=-11041`
   there and died once — the *bots* stood on it fine, so the point is at the terrain's edge for a
   real player; the party was later moved onto a trash cluster instead, see §2.)
4. Damage, from the client only (`.damage` is `Console::No`):
   `type "/target <name>"` then `type ".damage <n>"` — the GM.log proves both halves
   (`Command: damage 5200 [Player: Amelia ... Selected: Trailbot (Player-1-00000006)]`).
   **While the GM is dead the client refuses chat** ("You can't chat when you're dead!") and the
   command is never sent — that is what silently ate the first damage batch.

### 1.1 Making the bot an actual healer (three measured traps)

The template roster has **no healer-spec bot** (`select name, class, primarySpecialization` — the one
priest, Morlune, is 258 = shadow). Making it the party's healer needed all three of:

* `characters.primarySpecialization = 256` (discipline; `ChrSpecialization.Role = 1 = Healer`) —
  set **while the bot is parked**. `.bots logout` *saves* the live session, so an SQL write made just
  before the logout is overwritten with the old spec; the first attempt did exactly that and the
  healer silently had no `PartyMember` steps at all (no `heals` line, no `heals nothing` line).
* `character_bot_rotation` `(guid 13, spec_id 256, strategy native)`, else the rotation stays shadow.
* `character_spell` rows for **17 (Power Word: Shield)** and **2061 (Flash Heal)**: a shadow
  spellbook does not carry them, and `Bot.Rotation.LearnSpells` did not add them
  (`select spell from character_spell where guid=13 and spell in (17,2061)` → empty before the
  insert). Without 2061 the healer *never* casts a cast-time heal, i.e. the swap has no window to
  exist in — this alone would have produced a bogus "no swap" answer.
* the auto-login pool churns: `Bot.AutoLogin.Min/Max` at 4/**10** logged ten bots in and parked
  Morlune; raising it and later dropping it to 3/3 with `UPDATE character_bot_roster SET enabled =
  (guid IN (6,10,13))` (Trailbot, Everard, Morlune) is what stops the pool from taking the healer away.

Only then does the log show the healer working:

```
Bot 'Morlune' heals nothing: nobody in the party is below its band (rotation spell 17, band 85%)
Bot 'Morlune' heals 'Everard' with rotation spell 17 (band 85%; it is the lowest-health member; 1 member(s) below the band; 'Everard' at 82%)
Bot 'Morlune' rotation cast spell 2061 on 'Morlune'
```

## 2. Arm A — `Bot.Heal.SwapEnabled = 0` (window `assets/armA-window.log`, 2409 lines)

```
swaps its heal              0
heal swap:                  0        # the policy returns on its first line when off
heals                       21
rotation cast spell 2061    1
rotation cast spell 139     2
rotation cast spell 17      2
```

The cast-time heal *is* in flight in this window (it is the thing the policy may cancel):

```
Bot 'Morlune' heals 'Morlune' with rotation spell 2061 (band 60%; it is the lowest-health member; 1 member(s) below the band; 'Morlune' at 39%)
Bot 'Morlune' rotation cast spell 2061 on 'Morlune'
```

## 3. Arm B — `SwapEnabled = 1`, `SwapFloorMs 700`, `SwapDeltaPct 5`, `SwapIntervalMs 1500`, `Bot.Rotation.Debug 1`

Window at the flip: `assets/armB-window.log` (403 lines); final window: `assets/armB-final-window.log`.

```
swaps its heal              0
heal swap:                  1
heals                       254
rotation cast spell 2061    24
heals nothing               190
```

**The policy's decision point ran live and declined** (verbatim):

```
Bot 'Morlune' heal swap: it casts heal 2061 at 'Morlune' (7%), but no member is 5 point(s) or more below that (0 not that far down, 0 out of range, 0 already covered) - the cast is kept
```

The fixture *did* reach the shape item 232's slice never got — a cast-time heal aimed at the **tank**
(tank-priority) with members below the band, in range:

```
Bot 'Morlune' heals 'Trailbot' with rotation spell 2061 (band 60%; it is the party's tank; 2 member(s) below the band; 'Trailbot' at 19%)
Bot 'Morlune' heals 'Trailbot' with rotation spell 2061 (band 60%; it is the party's tank; 2 member(s) below the band; 'Trailbot' at 37%)
Bot 'Morlune' heals 'Trailbot' with rotation spell 2061 (band 60%; it is the party's tank; 1 member(s) below the band; 'Trailbot' at 55%)
```

**Throttle trap for the next reader.** The decline lines are `_skipLogged[guid].insert(0xF0000050u)`
/ `0xF0000051u`, i.e. **once per bot per key**, and the set is cleared only in `EnsureSpellsKnown`
when the bot's *level* changes (`BotRotationMgr.cpp:2129`). The 0x50 line above is therefore the only
one in the whole run; a later, better-conditioned decline prints *nothing*. I cleared it once with
`character level Morlune 37` (the log confirms `You changed level of Morlune to 37.`) — after that the
windows still produced no second line, because the **scan never passed** (see §5), not the throttle.

## 4. Why no swap is reachable with this healer (the gate line the next reader needs)

`TryHealSwap`'s last gate is `NextLadderHeal(...)` — the rung the loop would next use on the new
target — required to be **instant**. That helper mirrors the loop **including the caster's own global
cooldown** (`GetSpellHistory()->HasGlobalCooldown(spellInfo)`). The numbers, from the client's own
data and the core:

| fact | value | source |
|---|---|---|
| Flash Heal 2061 cast time | **2000 ms** | `SpellMisc` 2061 → `CastingTimeIndex 517` → `SpellCastTimes` 517 `Base 2000` |
| 2061's GCD category | **133** (the standard one) | `SpellCategories` 2061 `StartRecoveryCategory 133` |
| GCD length | **1500 ms**, clamped to [750, 1500] | `Spell::TriggerGlobalCooldown`, `Spell.cpp:9179` |
| GCD starts | at cast start | `TriggerGlobalCooldown()` in `SendSpellStart`, `Spell.cpp:3598` |
| floor | `Bot.Heal.SwapFloorMs` = **700 ms** remaining | `TryHealSwap` |

All three heals of the discipline ladder share category 133, so while the healer casts, every instant
rung is GCD-blocked until `t = 1.5 s` into the cast; the floor closes the window at
`t = T - 0.7 s = 1.3 s`. **`t ∈ [1.5 s, 1.3 s]` is empty** — there is no moment at which the floor
passes *and* an instant rung is off the GCD, i.e. the instant-only guard cannot succeed for a 2.0 s
cast with a 1.5 s GCD and a 700 ms floor. It fails silently for the floor and reports `spell 0` (no
instant rung available) when the scan does pass — and the scan is exactly what §5 could not hold.

The three healer ladders' only cast-time heals are 2061 (2000 ms) and the holy paladin's 19750
(`SpellCastTimes` index 1 → `Base 0` in this client's data, i.e. no cast time read) and 82326 (no
`SpellMisc` row in the client files at all, `SpellCategories` missing too — it exists only in the
Spell name table). **No ladder in this build carries a cast time ≥ 2.2 s**, the value a 1.5 s GCD plus
a 700 ms floor would need (a 2.5 s Holy Light would give a 300 ms window). So a positive swap is not
*fixture-limited*: for the disc/holy priest rung it is arithmetic-limited, and the patch shipped
`SwapEnabled = 0` anyway.

## 5. What was not reached (stated, not hidden)

* **No `swaps its heal` line** in either arm (0 and 0). Bullet 2 of the acceptance is **not met**.
* **The 0x51 line ("not an instant cast (spell …)") was never reached** — it needs the *scan* to pass
  first, i.e. an alive, in-range, uncovered member ≥ `SwapDeltaPct` below the cast target. The one
  logged decline line reports `0 not that far down, 0 out of range, 0 already covered`: at that tick
  **no member qualified at all** (the other two members were dead). In the later tank-cast windows the
  healer's own tank-priority heals kept the tank the *only* member below the 60 % band
  (`1 member(s) below the band`), and the GM's `.damage` shots (5200 killed the tank once; 2500 + 5000
  + 8000 + 4000 on Everard, `assets/GM.log`) could not hold a *second* member five points under the
  tank while the tank was inside the band — the trash fight kept killing members (`DIED` ×13).
* Therefore the other rows' negatives — the floor (`SwapFloorMs`), "never twice for one cast"
  (`_lastSwapCastId`), "never chain cancels" (`_nextSwapMs`), "never onto a covered member" — were
  **not exercised either**; nothing reached them. They remain proven only by their code paths
  (item 232's own evidence) and by the arithmetic in §4. No decline line for them exists to quote.
* `bot->IsWithinLOSInMap` was not a factor: the party stood 1–2 yd apart.

## 6. The measured fixture spread (what *did* change vs item 232's slice)

Item 232's slice could not gather the party: its decline line counted **`2 out of range`** and its
evidence blames `Bot.Heal.Range` (30 yd). This fixture removes that factor by construction — all four
characters were teleported onto one point inside instance 1 and the healer healed the tank from a few
yards throughout (`heals 'Trailbot' … 'Trailbot' at 55%`, `2 member(s) below the band`). The policy's
own counters agree: the one decline line reports **`0 out of range`**. So the range story is dead as
an explanation, and the surviving explanation is §4's empty window (the floor vs. the caster's own
GCD) plus the fixture's inability to hold a qualifying *second* wounded member.

## 7. For Main — the `/wth queue` live line, and two driver facts

* `/wth queue 12`, read from a screenshot after `addon install` + a `/reload` (the slice's copy
  predated the fix): the row prints

  ```
  ScenarioQueueFrameFindGroupButton [Button "text"='Join as Group']  checked=  enabled=true shown=true screen=425,486-560,508 centre=493,497
  factor=1.0000
  ```

  **`factor=1.0000`, not `0.9375`** — i.e. on this client the row's own UI→screen conversion is 1:1
  (`UIParent:GetHeight()` and the render height it read agree). The block's *first* line
  (`queue: UI->screen factor=… (UIParent:GetHeight()=768 / screen height … via …)`) had already
  scrolled out of the chat frame and `/wth`'s prints are not persisted (they are not in
  SavedVariables), so that line could not be captured verbatim — flagging it because a factor of 1.0
  is exactly the case you asked to hear loudly about.
* **The first `type` landed first-try** after the launcher recovered (`/wth queue 12`, `/target
  Trailbot`, `.damage …` all took effect, `assets/GM.log`). The batches that went missing earlier were
  *not* the focus bug: one was a GM who was dead (the client refuses chat when dead) and one was a
  client wedged at the login form (2 × `launch` reported `NOT logged in … sockets:` empty after the
  worldserver restart; `op=restart` + `launch` fixed it).
* `./client.sh <slice> shot` printed `./client.sh: line 831: syntax error near unexpected token 'do'`
  *after* writing a valid PNG — a stray error in the shot path worth a look.

## 8. Reproduce

```
wow_stack op=new slice=<name> bots=3 withClient=true from=slice/healswap232   # then: build it first!
wow_stack op=build slice=<name>                     # full build; the banner must say slice/<name>
# conf: Bot.Rotation.Debug 1; Bot.AutoLogin.Min=Max=3; Bot.Heal.SwapEnabled per arm; Floor 700; Delta 5; Interval 1500
# DB:   primarySpecialization=256 (parked!), character_bot_rotation(13,256,native), character_spell 13→17,2061,
#        character_bot_roster enabled = guid in (6,10,13)
# client: /run InviteUnit x3 → console `bots teleport <bot> creature 46252` → console `bots teleport` to one point
# damage: client `/target <name>` + `.damage <n>`   (GM must be ALIVE)
```
