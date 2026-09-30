# healswap232-verify-b — item 232, acceptance bullet 2 (the positive swap), second attempt

Slice `swapverify232b`, branch `slice/swapverify232b` @ `f881991f75`, based on `slice/swapverify232`
(= the same code as `slice/healswap232` @ `33cf4ee4f7`, the policy under test).

Binary under test (from `wow_stack op=status` right after the build; note the pre-build banner was
`520abbc693f8 … (bots branch)`, a server with **no policy at all** — the same trap attempt 1 hit):

```
TrinityCore rev. f881991f7507 2026-09-30 00:14:33 -0700 (slice/swapverify232b branch) (Linux, x86_64, Release, Static) (worldserver-daemon)
```

## Result in one line

**Zero `swaps its heal` lines again — but this run reaches the policy's *second* decision point and
measures the reason from the policy's own mouth**: with a cast-time heal in flight and a member
25+ points below the cast's target, the swap is refused because *every* rung of the healer's shipped
ladder is unusable at that tick — LoH fails its own 25 % band, and the other four are on the
in-flight cast's **global cooldown** (the log prints `spell 0`). §4 turns that into the arithmetic.

| arm | `Bot.Heal.SwapEnabled` | swaps its heal | `heal swap:` | `heals ` | `cast 19750` | `cast 20473` | `cast 633` | DIED | corpse-held |
|---|---|---|---|---|---|---|---|---|---|
| **B** (floor 700, delta 5, interval 1500) | **1** | **0** | **3** | 158 | 21 | 45 | **0** | 17 | 17 |
| **A** (same fixture, off switch) | **0** | **0** | **0** | 25 | 2 | 11 | 0 | 0 | 0 |

Windows: `assets/armB-window.log` (2274 lines, ~26 min of the fixture), `assets/armA-window.log`
(69 lines, after `reload config` truncated the log; the `Bot.Heal.SwapEnabled` flip is the only
difference). `assets/run1-server.log` is the first window (post-build).

## 1. The fixture

| character | guid | class / spec | part |
|---|---|---|---|
| Amelia | 2 | (client, account 1, GM 3) | group leader, the `.damage` driver |
| Hadrian | 11 | paladin, `primarySpecialization = 65` (holy) | the party healer |
| Trailbot | 6 | warrior 73 (protection) | tank |
| Everard | 10 | mage 64 (frost), level 40 | third member |

No LFG anywhere (the group is GM-led, so `Result: 6` cannot arise).

Seeding, all in the slice's own `characters` DB, all **while the bot was parked** (a live session
saves over it - attempt 1 measured this; `.bots logout` is *not* used here because it disables the
roster row):

```sql
UPDATE characters SET primarySpecialization = 65 WHERE guid = 11;
REPLACE INTO character_bot_rotation (guid, spec_id, strategy) VALUES (11, 65, 'native');
INSERT IGNORE INTO character_spell (guid, spell, active, disabled) VALUES
  (11,633,1,0),(11,19750,1,0),(11,82326,1,0),(11,20473,1,0),(11,85673,1,0);
UPDATE character_bot_roster SET enabled = (guid IN (11,6,10));
```

(`GetRotationSpec` reads `character_bot_rotation` first — `BotRotationMgr.cpp:1055` — so the
`65` row is what seats the paladin heal ladder; the roster rows are what stop the auto-login pool
from seating three warriors instead, which is what it did on the first boot of this slice.)

Config (`stacks/swapverify232b/configs/worldserver.conf`):

```
Bot.AutoLogin.Min = 3
Bot.AutoLogin.Max = 3
Bot.Rotation.Debug = 1
Bot.Heal.Enabled = 1
Bot.Heal.Range = 30.0
Bot.Heal.SwapEnabled = 1        # arm A: 0, then `reload config`
Bot.Heal.SwapFloorMs = 700
Bot.Heal.SwapDeltaPct = 5
Bot.Heal.SwapIntervalMs = 1500
```

Party + instance (client-driven where `Console::No` forces it; no LFG):

```
client  (Lua)  /run local f=C_PartyInfo and C_PartyInfo.InviteUnit or InviteUnit
               for _,n in ipairs({"Hadrian","Trailbot","Everard"}) do f(n) end
console        bots teleport Trailbot creature 46252          # creates instance map 34
console        bots teleport Everard 66.84 0.82 -23.06 34
console        bots teleport Hadrian 66.84 0.82 -23.06 34
client         .go xyz 66.84 0.82 -23.06 34                   # the group leader joins them; the
                                                              # bots then follow her and hold
                                                              # position (their guide route freezes)
```

The Stockade's own trash supplies the combat (needed: LoH's row is `in_combat = 1`), and the GM's
`.damage` shapes the health spread. Verbatim command/selection pairs are in
`assets/armB-gm.log` / `assets/armA-gm.log`, e.g.

```
2026-09-30_07:11:14 Command: damage 2500 [Player: Amelia (Player-1-00000002) (Account: 1)
  X: 66.84 Y: 0.82 Z: -23.063433 Map: 34 (Stormwind Stockade) Area: 717 (The Stockade) … Selected: Everard (Player-1-0000000A)]
```

Client text quoted from the screenshots (they survive `rm` in
`stacks/swapverify232b/client-evidence/`: `20260930-002751-state-check.png` shows
`All spell cooldowns removed for [Hadrian].` and `You changed HP of [Everard] to 60000/60000.`;
`20260930-003355-final-state.png` shows the party dead with `Trailbot has died.` /
`Everard has died.` / `Hadrian has died.`):

### 1.1 The healer is the shipped one and the cast in flight is real

```
Bot 'Hadrian' heals 'Hadrian' with rotation spell 19750 (band 70%; it is the lowest-health member; 1 member(s) below the band; 'Hadrian' at 70%)
Bot 'Hadrian' rotation cast spell 19750 on 'Hadrian'
Bot 'Hadrian' heals 'Trailbot' with rotation spell 19750 (band 70%; it is the party's tank; 2 member(s) below the band; 'Trailbot' at 69%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (rotation spell 633, band 25%)
```

`633` is the paladin ladder's **first rung** (`HEALER_STEPS` = `65: [633, 20473, 85673, 19750,
82326]`, `tools/rotation-compiler/compile_rotations.py`), i.e. Lay on Hands is walked on every tick
and 71 such "band 25 %" lines are in the window. `rotation cast spell 633` **never appears in the
run (0)** - the off-GCD rung was never spent, so it stayed ready for the whole fixture.

## 2. Arm B — the policy's decision point, live, three times

`assets/armB-window.log`:

```
:1427  Bot 'Hadrian' heal swap: it casts heal 19750 at 'Hadrian' (70%), but no member is 5 point(s) or more below that (1 not that far down, 1 out of range, 0 already covered) - the cast is kept
:2154  Bot 'Hadrian' heal swap: 'Everard' (35%) is far enough below 'Trailbot' (69%), but the ladder's next heal for it is not an instant cast (spell 0) - the in-flight 19750 is kept
:2160  Bot 'Hadrian' heal swap: it casts heal 19750 at 'Trailbot' (34%), but no member is 5 point(s) or more below that (2 not that far down, 0 out of range, 0 already covered) - the cast is kept
```

What each line measures:

* **:1427** - the first window: a **cast-time heal in flight** (`rotation cast spell 19750`), the
  scan ran, and **no candidate existed**: `1 not that far down, 1 out of range, 0 already covered`.
  The "out of range" member is honest - at that moment the GM was still in Kalimdor (`Map: 1`, per
  `GM.log`), i.e. not on the healer's map, and the other member was above `fromPct - 5`.
* **:2154** - the shape the item is about, fully reached: the healer is **mid-cast of 19750 at
  Trailbot (69 %)** and `Everard (35 %)` is 34 points below it, alive, in range, uncovered. The
  scan passes; the **instant-only half** then fails - and it fails with **`spell 0`**: no rung of
  the ladder could be returned for that member at all. That is the measurement: at that tick
  `NextLadderHeal` walked the whole ladder and every entry was rejected -
  `633` by its own band (35 % > 25 %), and `20473`/`85673`/`19750`/`82326` by
  `GetSpellHistory()->HasGlobalCooldown(spellInfo)`, because the in-flight cast owns category 133
  (`BotRotationMgr.cpp:328`; the same gate at `:2674`).
* **:2160** - the counters one tick later, with the cast now on a different target
  (`2 not that far down, 0 out of range`).

The mapping of the counters to the living bodies (`1 not that far down, 1 out of range` =
2 counted; the group holds 4, `from` is excluded, so 2 of the 3 others were skipped - `Amelia` was
off-map) is the same accounting attempt 1 documented. During the *later* windows the dead members
are the reason a candidate is missing again: **17 `DIED` lines and 17 corpse-holds** are in the
window, e.g.

```
:1446  Bot 'Trailbot' DIED: killer 'Riverpaw Slayer' (entry 46249, level 31), map 34 at (141.0, 83.0, -33.2) (instance)
:1449  Bot 'Trailbot' died on dungeon map 34: the dungeon death rule holds its corpse for 24.9 s with no group resurrection in sight before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 0)
:1495  Bot 'Hadrian' DIED: killer 'Petty Criminal' (entry 46382, level 30), map 34 at (99.3, 2.7, -24.7) (instance)
```

and `TryResurrectPartyMember` short-circuits `UpdateBot` *before* the swap block
(`BotRotationMgr.cpp:2258` vs `:2274`) for as long as a groupmate is dead - so every death window
is also a window in which the policy is not evaluated at all.

## 3. Arm A — the same fixture, the switch off

`Bot.Heal.SwapEnabled = 0`, then `reload config` (which re-reads the conf and truncates
`Server.log`), the fixture left running (the GM's damage ticker kept firing; `armA-gm.log`):

```
window lines = 69   swaps its heal = 0   heal swap: = 0   heals  = 25
rotation cast spell 19750 = 2   rotation cast spell 20473 = 11   DIED = 0
```

`heal swap: = 0` is the exact signature of the off switch: `TryHealSwap` returns on its first line
(`BotRotationMgr.cpp:1766`) and the decline lines live *inside* the enabled path, so arm A can
never print one. The A/B is therefore not a coincidence of the fixture: arm B prints the policy's
evaluations, arm A prints none, and neither prints a swap.

## 4. The measured reason no swap is reachable with this healer

The gate that refuses at **:2154** is the instant-only half. Its arithmetic, from the client's own
data (read with the repo's reader, `dev-tools/wowdb2` - **by the parent lookup `SpellID`, not by row
id**: `SpellMisc` rows carry a separate row id, and reading `--id <spell>` returns a *different*
spell's row, which is the trap attempt 1 fell into):

| spell | ladder | cast (`SpellMisc.CastingTimeIndex` -> `SpellCastTimes.Base`) | `SpellCategories.StartRecoveryCategory` | `SpellCooldowns.StartRecoveryTime` |
|---|---|---|---|---|
| 19750 Flash of Light | paladin 65 | **1500 ms** (cti 16) | 133 | 1500 |
| 82326 Holy Light | paladin 65 | **2000 ms** (cti 5) | 133 | 1500 |
| 2061 Flash Heal | priest 256/257 | **1500 ms** (cti 16) | 133 | 1500 |
| 8004 Healing Surge / 8936 Regrowth / 116670 Vivify | shaman/druid/monk | 1500 ms | 133 | 1500 |
| 124682 Enveloping Mist | monk 270 | 2000 ms | 133 | 1500 |
| 139/17/20473/85673/61295/774/33763/18562/115151/366155/360995 | (the instant rungs) | 0 ms | 133 | 1500 |
| **633 Lay on Hands** | paladin 65, band 25 %, `in_combat = 1` | 0 ms | **0** | **0** (cooldown 600000) |
| 116849 Life Cocoon | monk 270 | 0 ms | **0** | 0 |
| 2060 Heal / 596 Prayer of Healing (not in any ladder) | - | 2500 ms | 133 | 1500 |

and the two mechanisms, verbatim from the tree:

* the **GCD is started at cast start** and keyed by `StartRecoveryCategory`:
  `TriggerGlobalCooldown()` is called from `SendSpellStart` (`Spell.cpp:3599`); it returns early when
  `gcd == 0ms || !m_spellInfo->StartRecoveryCategory` (`Spell.cpp:9184`) and stores the clamped
  [750, 1500] value under the spell's category (`Spell.cpp:9227`);
  `SpellHistory::HasGlobalCooldown` looks that category up (`SpellHistory.cpp:1019`). A spell whose
  category is **0** can never be found there - which is exactly why `633` (and only `633` in any
  shipped ladder) is not GCD-blocked.
* **haste scales both** the cast time and the GCD by the same `ModSpellHaste`, so the *difference*
  is invariant: `Holy Light 2000 - 1500 = 500 ms`, `Flash of Light/Flash Heal 1500 - 1500 = 0 ms`.
  The floor gate requires `remaining >= Bot.Heal.SwapFloorMs` (`BotRotationMgr.cpp:1799-1801`), i.e.
  `t <= cast - 700 ms`: `t <= 1300 ms` for Holy Light, `t <= 800 ms` for Flash of Light. The instant
  rungs only come off the GCD at `t = 1500 ms`. **The two windows do not overlap for any cast-time
  heal in any shipped ladder** - and `Holy Light`, the longest cast-time heal any ladder carries, is
  200 ms short of the `GCD + floor = 2200 ms` a category-133 rung would need.

So the positive is **arithmetic-limited, not fixture-limited**, and the only rung that escapes it is
**Lay on Hands (`633`, category 0)**, which is why the paladin ladder was chosen for this run: at
**:2154** the swap needed a member at **<= 25 %** (LoH's band) to be the emergency, not 35 %.
That is the one shape this run did not hold long enough to observe: the `633` band line says
"nobody" 71 times and the member that did get low was healed out of it by the ordinary ladder
(which owns LoH for the same band) before a tick with a cast in flight could catch it.

## 5. What was *not* reached (stated, not hidden)

* **No `swaps its heal` line in either arm (0 and 0)** - acceptance bullet 2 is **not met**; the
  deliverable is §4's measured reason.
* The other negatives - "never twice for one cast" (`_lastSwapCastId`), "never chain cancels"
  (`_nextSwapMs`), the floor, "never onto a covered member" - were **not exercised**: nothing
  reached the swap. They remain proven only by their code paths.
* A member at `<= 25 %` **with a cast-time heal in flight in the same tick** was never observed:
  the deaths in §2 emptied the candidate list repeatedly (the tank alone died three times), and the
  healer's own instant rungs (20473/85673, both off cooldown most ticks) pull a low member back up
  inside the same tick in which the policy would have had to pick them.

### 5.1 Measurement traps for the next reader (all measured here)

1. **The decline lines are throttled**: `_skipLogged[guid].insert(0xF0000050u)` / `0xF0000051u`,
   one line per bot per key, cleared only by a **level change** (`EnsureSpellsKnown`). The first
   line of the run is therefore the only one for a long time; `character level Hadrian 29` (console)
   clears it and gave the `:2154` / `:2160` lines above.
2. **A dead GM silently eats every client-typed command** - `.damage` and `.modify` never reach the
   server ("You can't chat when you're dead!" is client-side, so nothing at all is logged);
   `GM.log` is the only place that shows it. `revive <name>` (console) + `.cheat god on` (client)
   is what made the driver reliable.
3. **`.modify hp X` sets *both* current and max health** to `X` (`cs_modify.cpp`,
   `CheckModifyResources`: `res = resmax = atoi(args)`), and a death/revive resets the max - which is
   how a "60000 HP punching bag" fixture reverted to a 2500 HP mage and was one-shot.
4. **Lua `SendChatMessage(".damage N","SAY")` on a `C_Timer.NewTicker` works** for a damage stream
   that no client-side dead check can swallow (`GM.log` shows the exact cadence), and it is the only
   way found to land several hits inside a 1.5 s cast window; but it *competes with* `client.sh type`
   for the chat box, so the ticker must be stopped before typing interactively.
5. `.npc add` of Stockade trash (entries 46252/46248/46382) is *not* survivable by a level-30 tank
   with a level-28 healer: it produced two full wipes, which is exactly the arm-invalidating mode
   attempt 1 hit.

## 6. Reproduce

```
wow_stack op=new slice=<name> bots=3 withClient=true from=slice/swapverify232b
# conf: Bot.Rotation.Debug 1; Bot.AutoLogin.Min=Max=3; Bot.Heal.SwapEnabled per arm; Floor 700; Delta 5; Interval 1500
# DB:   primarySpecialization=65 + character_bot_rotation(11,65,native) + character_spell 11->633,19750,82326,20473,85673
#        + character_bot_roster enabled = guid in (11,6,10)      (all while the bot is parked)
# build it (the banner must read slice/<name>), then:
# client: invite the three bots -> console `bots teleport Trailbot creature 46252` -> teleport the rest
#        to 66.84 0.82 -23.06 map 34 -> client `.go xyz 66.84 0.82 -23.06 34`
# damage: client `/target <name>` + `.damage <n>` (GM must be alive), or a Lua ticker
# watch:  grep -c 'swaps its heal' Server.log ; grep 'heal swap:' Server.log
#         `character level Hadrian 29` (console) re-arms the two decline lines
```

## 7. For the item's owner

The row's own design needs the change that §4 names, in the policy's own terms: either

* a healer ladder that carries a cast-time heal of **>= 2200 ms** (so `cast - GCD - floor > 0`; 2500 ms
  would give a 300 ms window), or
* an off-GCD instant rung that is *not* band-limited to 25 % (the only off-GCD *heal rung* today is
  Lay on Hands: `116849` Life Cocoon is category 0 as well, but its effects are `SPELL_AURA_SCHOOL_ABSORB`
  (aura 69) + a DUMMY and no HEAL/PERIODIC_HEAL, so `IsHealingSpell` (`BotRotationMgr.cpp:195-202`)
  rejects it before the GCD is ever consulted), or
* a floor below `cast - GCD` for the casts actually shipped (i.e. `<= 0` for Flash of Light/Flash Heal
  at 1500 ms with a 1500 ms GCD, `<= 500 ms` for Holy Light/Enveloping Mist).

Until one of those holds, `swaps its heal` cannot be observed with the shipped ladders - which *is*
the verification result of this attempt, and this time it is measured rather than argued.
