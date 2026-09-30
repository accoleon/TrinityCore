# 232-swap-gate — item 232, the swap's replacement rung and the clock it is refused on

Slice `swapgate232`, branch `slice/swapgate232`, based on `bots` @ `cae655b06c` (the policy is already
in it: patch 0268, `BotRotationMgr::TryHealSwap` + `Bot.Heal.Swap*`, shipped `SwapEnabled = 0`).

Binary under test, from `wow_stack op=status` after `op=build`:

```
TrinityCore rev. cae655b06ce0+ 2026-09-30 01:19:37 -0700 (slice/swapgate232 branch) (Linux, x86_64, Release, Static)
```

and the policy's own strings in the deployed artifact (`strings -a stacks/swapgate232/deploy/worldserver`):

```
whose own global cooldown still has {} ms to run - it ends {} ms before the {} ms cast would have landed
heal swap: '{}' ({:.0f}%) is far enough below
is on its global cooldown for another {} ms - past the {} ms the in-flight cast has left
```

## 1. The change (commit `5acab30a0f`)

`BotRotationMgr::NextLadderHeal` used to refuse any rung whose *global* cooldown is still running
(`HasGlobalCooldown`), and `TryHealSwap` used to require the replacement rung to be an instant. Both
are right in isolation and together they made the swap unreachable: the in-flight cast's own global
cooldown is category 133, started at cast start, and every instant heal of every shipped ladder shares
that category, so the walk refused all of them until t = 1.5 s while the floor closes the window at
`cast - Bot.Heal.SwapFloorMs`. `…/232-heal-swap-verify-b/EVIDENCE.md` measured exactly that (the
decisive line: `… but the ladder's next heal for it is not an instant cast (spell 0) - the in-flight
19750 is kept`).

`NextLadderHeal` now takes the swap's clock margin and admits such a rung when its remaining global
cooldown is **strictly shorter** than the time the in-flight cast has left - an instant whose cooldown
ends at 1.5 s still puts its heal in before a 2.0 s cast with 1.4 s left, so it is not a reason to
finish the cast:

```cpp
SpellInfo const* NextLadderHeal(Player* bot, std::vector<BotRotationStep> const& steps, Unit* target,
    uint32 gcdBeforeMs = 0, LadderHealRefusal* refusal = nullptr)
…
            if (!bot->GetSpellHistory()->IsReady(spellInfo))          // a real cooldown is never beaten
                continue;
            if (bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
            {
                uint32 const gcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(spellInfo).count());
                if (!gcdBeforeMs || gcdLeftMs >= gcdBeforeMs)          // 0 = the loop's own rule
                {
                    if (refusal && gcdBeforeMs && !refusal->SpellId)   // name it for the decline line
                    { refusal->SpellId = step.SpellId; refusal->GcdLeftMs = gcdLeftMs; }
                    continue;
                }
            }
```

and `TryHealSwap` passes `cast->GetRemainingCastTime()` as that margin, reads the admitted rung's own
remaining global cooldown *before* the interrupt (interrupting a PREPARING cast clears the cooldown it
started - `Spell::cancel` → `CancelGlobalCooldown`, which is why the re-aimed instant then goes out at
once), and names the new case in the swap line:

```
… re-aims with instant spell 20473, whose own global cooldown still has 900 ms to run - it ends 500 ms
before the 1400 ms cast would have landed (0 ms since its last cancel)
```

The decline line names the new case too, instead of the bare `spell 0` that read as "no rung at all":

```
… but the ladder's next heal for it (spell 115151) is on its global cooldown for another 900 ms -
past the 1300 ms the in-flight cast has left - the in-flight 124682 is kept
```

Everything else is untouched: the instant-only half, the floor (`Bot.Heal.SwapFloorMs`), the delta
(`Bot.Heal.SwapDeltaPct`), "never twice for one cast" (`_lastSwapCastId`), "never chain cancels"
(`_nextSwapMs`), "never onto a covered member" (`IsHealInFlightOn`), and `Bot.Heal.SwapEnabled`'s
default (still 0). Files: `src/server/game/Bots/BotRotationMgr.cpp` (the walk + the policy),
`src/server/game/Bots/BotRotationMgr.h` and `src/server/worldserver/worldserver.conf.dist` (the prose
that described the old requirement).

## 2. The fixture (slice DB, slice conf - neither touches the live stack)

Healer: `Nolen` (guid 12, monk), `primarySpecialization = 270` (mistweaver),
`character_bot_rotation(12, 270, 'native')`, `character_spell` 115151/124682/116849/116670;
`Bot.Rotation.LearnSpells = 0` so the spellbook is exactly this. Party: `Trailbot` (6, warrior
protection - the party's tank), `Everard` (10, mage), plus `Amelia` (2, the GM client) as the group
leader; all teleported to `66.84 0.82 -23.06 34` (Stormwind Stockade) and holding there
(`Bot.Dungeon.Enabled = 0`, `Bot.Questing.Enabled = 0`; the bots' guide routes freeze on an instance
map - `holding guide route … - no step skips, no cursor write, no moves`).

Why the mistweaver: its shipped ladder is `116849 Life Cocoon → 115151 Renewing Mist → 124682
Enveloping Mist (2000 ms) → 116670 Vivify (1500 ms)` and the two rungs in front of the 2000 ms cast are
an off-GCD band-35 emergency and an aura-gated instant, so the ladder reaches its 2000 ms cast while a
*second* member still has 115151 as its next rung - the margin the change needs
(`SpellMisc`/`SpellCooldowns` through `dev-tools/wowdb2`: 124682 casting time index 5 = 2000 ms,
115151 index 1 = instant, `RecoveryTime 0` on both, `StartRecoveryTime 1500` on both).

Config under test (`stacks/swapgate232/configs/worldserver.conf`): `Bot.Rotation.Debug = 1`,
`Bot.Heal.Enabled = 1`, `Bot.Heal.Range = 30.0`, `Bot.Heal.SwapEnabled = 1` (Arm B; the conf ships 0
and Arm A is the same file with 0 + `reload config`), `Bot.Heal.SwapFloorMs = 700`,
`Bot.Heal.SwapDeltaPct = 5`, `Bot.Heal.SwapIntervalMs = 1500`, AutoLogin 0/0 (the roster is seated by
`bots login`, so no boot races the character rows).

## 3. What the run reached (and what it did not)

The healer is live, seated, in the instance party, running the shipped mistweaver ladder:

```
Bot 'Nolen' heals nothing: nobody in the party is below its band (rotation spell 116849, band 35%)
```

That line is the ladder's first rung and proves the three facts the policy needs to be *evaluated* at
all: the bot is the party's healer, the party is in an instance map, and the walk is running. Nothing
past it was reached, because the fixture never got a health spread to work with:

* `swaps its heal` = **0**, `heal swap:` = **0** - there was no decision to make.
* The damage stream that was supposed to hold the spread never landed: the `SwapDamage` addon
  (written for this slice into `client/_retail_/Interface/AddOns/SwapDamage/`) was **parked by the
  launcher** - it is in `client/_retail_/Interface/AddOns.disabled/SwapDamage` (the file and its
  `.toc` are in `assets/`, `assets/addon-parking.txt` names the directory) - because `client.sh launch`
  parks the third-party addon set (`addons: parked 166 third-party addon(s) ->
  Interface/AddOns.disabled`) and the parking sweep takes everything that was not there before. A
  parked addon cannot answer `/sd`, and `/run LoadAddOn…` printed nothing that reached the server. And
  after ~14:29 the client's typed input stopped reaching
  the server altogether: `logs/worldserver/GM.log` holds exactly two commands for the whole session
  (`go xyz …` and `cheat god on`), and neither `/sd on` nor the `/run TargetByName(…) … .damage …`
  recipe that followed them left a single `Command: damage` line. So the "living member at least
  `SwapDeltaPct` below the cast's target" clause had no input, and the healer spent the run healing
  nothing - the same fixture-limited outcome the previous attempt measured, from a different cause.
* No death: `DIED` = 0 in the window (the invalidating mode the brief warns about did not occur).

**Arm A was not run.** With Arm B unable to reach the decision at all, off-switch counts would measure
the fixture, not the policy; the off switch itself is already proven by the previous attempt
(`heal swap: = 0` with `Bot.Heal.SwapEnabled = 0`, `…/232-heal-swap-verify-b/EVIDENCE.md` §3).

## 4. What the next attempt owes

The change is landed and the binary is proven; the missing piece is a fixture that *holds a health
spread*, and the two routes measured here:

1. **The client driver is the weak link.** Fix it before anything else: enable the fixture addon
   (`EnableAddOn` + `ReloadUI`, or install it through `client.sh addon install`), and verify from
   `logs/worldserver/GM.log` that `Command: damage …` lines are arriving *before* starting an arm. If
   the typed input dies again, check `client.sh geometry` and whether the GM is dead (a dead GM eats
   every typed command silently - the previous attempt's trap 2).
2. **The mistweaver fixture is the one to keep** (shipped rows, no surgery): hold the tank at 45-70 %
   *with* its Renewing Mist aura (the aura gate is what makes the ladder reach Enveloping Mist) and a
   second member above 35 % (Life Cocoon's band, the off-GCD rung) and at least 5 points lower - that
   member's next rung is Renewing Mist, which is exactly the rung the new clause admits.
3. **A paladin fixture would need one DB row changed** (`bot_rotation_condition` band of 20473 from 85
   to 40 for spec 65) so `82326 Holy Light`, the other 2000 ms cast any ladder carries, is the rung the
   loop picks while Holy Shock stays ready for the emergency - and that row is loaded once per boot
   (`BotRotationMgr::Load` is `_loaded`-guarded), so it needs a restart, not a `reload`.
