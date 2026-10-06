# 207-healaswap — item 207's scored picker under the heal-swap policy: the run reached no decision

Slice `healswap207d`. Arm N ("new picker", scored `ResolvePartyHealTarget`) binary under test, from
`wow_stack op=status` after `op=build`:

```
TrinityCore rev. a9e8e3c4de9f 2026-10-05 17:24:54 -0700 (slice/healpick207a branch) (Linux, x86_64, Release, Static)
```

**Branch note (checked before the run).** The round named `slice/healaoe207b` as arm N's branch. That
branch does **not** carry item 207's scored picker: `git diff --stat bots..slice/healaoe207b` is exactly
two added files (`docs/evidence/207-healaoe/EVIDENCE.md`, one characters migration) and **no C++**, and
`git merge-base --is-ancestor 491b9e8705 slice/healaoe207b` is false. The scored picker
(`rolePriority + (100 - health%)`, tank 100 / player 90 / healer 80 / else 50) exists in exactly one
branch tip, `slice/healpick207a` (`git branch --contains 491b9e8705` -> `slice/healpick207a` only; base
`1ffd013bd82a` = `bots`). Arm N was therefore run on **`slice/healpick207a`**. Arm O is `1ffd013bd82a`
(`bots`, the tank-first picker) — the same tip the slice was created from.

## 1. The fixture as applied

Party in the Stormwind Stockade (map 34, area 717), no LFG, all four at `66.84 0.82 -23.06 34`:

| character | guid | class/spec | part |
|---|---|---|---|
| Amelia | 2 | paladin, client GM (account 1, sec 3) | leader, the `.damage` driver (`.cheat god on`) |
| Trailbot | 6 | warrior 30, protection (73) | the tank |
| Everard | 10 | mage 42, frost (64) | the member below it |
| Hadrian | 11 | paladin 34, `primarySpecialization = 65` | the party healer |

Seeding (slice `characters`): `DELETE FROM character_bot_rotation WHERE guid=11; INSERT (11,65,'native')`;
`INSERT IGNORE INTO character_spell VALUES (11,633),(11,19750),(11,82326),(11,20473),(11,85673)` (all
`active=1`); `UPDATE character_bot_roster SET enabled = (guid IN (6,10,11))`. Party formed in-game by the
GM (`/target`+`.bots invite Trailbot|Everard|Hadrian`, then `.bots teleport <name> 66.84 0.82 -23.06 34`);
`group_member` confirmed guid 2/6/10/11 in one group. Auth: `INSERT INTO rbac_linked_permissions
(id,linkedId) VALUES (498,192)` (`.damage`; the command's `RBAC_PERM_COMMAND_DAMAGE = 498`,
`RBAC.h:372`) plus the bot verbs, then console `reload rbac` (`703 linked permissions`).

Conf under test, slice `configs/bots.d/bots.conf` (the keys moved out of `worldserver.conf` on
2026-09-30, item 303):

```
Bot.AutoLogin.Min = 3
Bot.AutoLogin.Max = 3
Bot.Assist.Enabled = 0
Bot.Heal.Enabled = 1
Bot.Heal.Range = 30.0
Bot.Heal.OpenWorld = 0
Bot.Heal.SwapEnabled = 1
Bot.Heal.SwapFloorMs = 700
Bot.Heal.SwapDeltaPct = 5
Bot.Heal.SwapIntervalMs = 1500
Bot.Questing.Enabled = 0
Bot.Dungeon.Enabled = 0
Bot.Rotation.Enabled = 1
Bot.Rotation.LearnSpells = 0
Bot.Rotation.Debug = 1
```

Boot: `Bot rotation manager loaded 2 strategy(ies), 91 spec ladder(s), 1672 step(s), 13 class default(s);
91 DSL ladder(s) of 1761 rule(s) and 0 refused; default strategy 'native'` — the spec-65 heal ladder is
present (`91 DSL ladder(s)`, and the healer reaches its first party rung below).

### 1.1 The addon

`SwapDamage.lua`/`.toc` are **not** preinstalled in this slice's client and were **not** in
`client/_retail_/Interface/AddOns.disabled/` (the launcher parks only what the template already carried),
so the two files were copied from this slice's *own* `tree/docs/evidence/232-heal-swap-clock/assets/`
into `client/_retail_/Interface/AddOns/SwapDamage/`, then `/reload`. The addon answered and streamed:
`/sd on` on the GM's selection produced **1053** `Command: damage 3000 ... Selected: (Player-1-00000006|
0000000A)` lines in `GM.log` — the stream itself is delivered (the round's known "an addon cannot select
a unit; the stream rides the GM's own `/target`" shape).

## 2. Arm N — `Bot.Heal.SwapEnabled = 1` (scored picker, `slice/healpick207a`)

Verbatim, the **only** two lines the healer's heal ladder ever printed (both "heals nothing", logged on
change; `Bots.log:348,373`):

```
Bot 'Hadrian' heals nothing: it is not in a party (ladder spell 20473, band 85%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 20473, band 85%)
```

| measure | arm N |
|---|---|
| `swaps its heal` + `heal swap:` lines | **0** |
| `Bot 'Hadrian' heals '<name>' with ladder spell` (the landed-heal line) | **0** |
| `Bot 'Hadrian' rotation cast` (any cast) | **0** |
| `Command: damage 3000` (the addon stream) | **1053** |
| `Command: damage 500000` / `650000` (reseed) | **26** / **25** |
| `Command: modify hp` (reseed) | **52** |

The healer's ladder **is** running and resolving `party_member` against `ResolvePartyHealTarget` (the
20473 band-85% rung is the one it reports on), but `ResolvePartyHealTarget` keeps returning null with
`nobody in the party is below its band` — i.e. every member is at 100 %. No target means no cast, no
in-flight cast, and therefore nothing for `TryHealSwap` to re-aim. Zero is the fixture, not the policy:
there is no swap *decision* to make.

## 3. Why the fixture held no spread — `.damage` did not reduce the targets

The 232 recipe is `.modify hp 1000000` (set current = max = 1,000,000) then `.damage 500000` (leave 500
000 = 50 %). Here the `.damage` half had **no effect** on the bots, measured three independent ways:

* **Saved health.** `/target Trailbot` -> `.modify hp 1000000` -> `.damage 500000` -> `.bots save
  Trailbot`, then `characters.health`:

  ```
  guid  name      health
  6     Trailbot  1000000
  10    Everard   1000000
  ```

  1,000,000/1,000,000 = 100 % after a 500 000 hit on a 1,000,000 pool — unchanged.
* **Kill test.** `/target Trailbot` -> `.damage 99999999` (`GM.log`
  `Command: damage 99999999 ... Selected: (Player-1-00000006)`), and `pinfo Trailbot` still reports
  `Alive ?: Yes`; no `DIED`/`SLAIN` line anywhere.
* **The client.** A capture of the party frame (`client-evidence/20261005-180412-diag.png`) shows
  Trailbot, Everard and Hadrian all at full green. Chat carries `You changed HP of [Trailbot] to
  1000000/1000000.` for the `.modify hp` but no damage response and no HP change for the `.damage`.

`.modify hp` works and is the two-into-one trap the round warned about: `cs_modify.cpp
CheckModifyResources` does `res = atoi(args); resmax = atoi(args);` — it parses **one** number, so
`.modify hp 500000 1000000` yields `500000/500000` = 100 %, not 50 %. Only `.damage` can leave a
fraction, and in this slice build it returns without reducing a bot's health (`Unit::DealDamage`, whose
only player short-circuit is the *victim's* `GetCommandStatus(CHEAT_GOD)`, `Unit.cpp:872`).

**Working hypothesis, not confirmed:** the fork's `.cheat god` on the group leader appears to make the
group's bots damage-immune as well — with Amelia's god on every `.damage` on the bots is a no-op, and the
moment it was switched off (`/tmp` capture `20261005-180456-godoff.png`, chat `Godmode is OFF. You can
take damage.`) Amelia herself died to the instance's trash within seconds and could no longer chat
(`You can't chat when you're dead!`), so no bot-side damage could be tested with her alive. If that is
the shape, the 232 fixture's own `.cheat god on` is what suppressed the stream there too and its
"137/344 `Command: damage`" counts are command lines, not confirmed health changes. This needs one probe
(a bot damaged with the leader un-godded but held out of the trash) before it can be stated as a fact.

## 4. Arm O — not run

Arm O (`1ffd013bd82a`, the tank-first picker) was **not run**: the blocker is upstream of the picker and
identical in both arms — with no member below band no cast is made, so neither picker is ever asked and
neither can be compared. This is the same decision `232-swap-gate` §3 records ("Arm A was not run ... off
switch counts would measure the fixture, not the policy"). The scored pick vs the tank-first pick can
only be discriminated once `.damage` leaves a real spread on this slice's bots.

## 5. What a next attempt owes

1. **Fix the damage handle first, and verify it before starting an arm.** The acceptance bar must be a
   *health change*, not a command line: after `.damage <N>` on a 1,000,000-pool bot, `characters.health`
   (or the party frame) must read `1000000 - N`. `232-swap-gate` §4 already names the two traps (the GM
   dead silently eating typed input; the addon parked) — this run adds the third: `.damage` on a bot is a
   no-op while the leader is `.cheat god on`.
2. **Then the comparison is cheap.** With the same fixture, arm N is `slice/healpick207a` and arm O is
   `1ffd013bd82a`; the line to compare is the `heals '<name>' with ladder spell <id>` immediately after
   each `swaps its heal` (the swap itself does not cast — it only interrupts; the ordinary ladder re-picks
   in the same tick through `ResolvePartyHealTarget`, which is exactly where the two arms can differ).

## 6. Conf/captures

Conf values: §1 (verbatim key = value list). Captures kept in the slice's `client-evidence/`:
`20261005-180412-diag.png` (party frames full), `20261005-180456-godoff.png` (`Godmode is OFF`,
`You have died`). Log windows: `logs/worldserver/{Bots,GM,Server}.log` at the counts in §2/§3.
