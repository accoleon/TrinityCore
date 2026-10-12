# item 448 slice B - skyriding spell scripts + HandleAuraMounted (sky448b)

Branch `slice/sky448b` from `slice/sky448a` (0a514cd54a). Source: `third-party-cores/stefalwow` @ 33d5265bc0.

## Ported
- `src/server/scripts/Custom/Spells/spell_advanced_flying.cpp` - all 13 stefalwow scripts + the
  `adv_flying_check` PlayerScript, registered in `Custom/custom_script_loader.cpp`. Every hook returns
  early while `Skyriding.Enable = 0` (CheckCast returns SPELL_CAST_OK = no-op, the DB2 CasterAuraSpell
  Vigor gate remains). `SPELL_VIGOR` -> `SPELL_SKYRIDING_VIGOR` (Player.h). Deviations from stefalwow:
  - `Unit::IsInAir` does not exist here: Thrill uses a floor-height helper; the Vigor ground-regen test
    reads the movement flags (FALLING|FLYING|ADV_FLYING) instead.
  - `spell_af_energy` regen bound to **OnEffectPeriodic** (stefalwow: OnEffectUpdatePeriodic, which
    runs only when the period is recomputed - measured 0 regen ticks in 150 s with it).
  - adv_flying_check resolves Skyriding/Steady style only where `IsAdvancedFlyableArea()` (phase 1's
    `UpdateFlightStyleAura` owns Steady Flight elsewhere).
  - Debug probe `LogSkyState` (logger `spells.skyriding`, debug) - position, vigor, adv velocity, auras.
- `SpellAuraEffects.cpp` HandleAuraMounted: riding skill (90265/34091/34090) and no Steady Flight 404468
  -> SetCanFly/AdvFly/DoubleJump, FlightCapability 1, SendAdvFlyingSpeedBurst, drop a non-406095 capability
  speed aura, UpdateDynamicFlight(true) (no double application: it adds 406095 only without an ADV_FLYING
  aura - e.g. capability 462 already casts 406095), cast Vigor 372773. Dismount: remove 372773,
  UpdateDynamicFlight(false), clear AdvFly/DoubleJump(/CanFly if no fly aura). MiscValue 32158/B 229 hook.
- world `2026_10_12_05_world_skyriding_spell_scripts.sql` (`next` allocated, `check`: verdict ok).
  386451 dropped vs stefalwow: its EFFECT_0 is APPLY_AURA 408, not DUMMY (boot warned
  `Spell 386451 ... did not match dbc effect data`).

## Acceptance - PARTIAL (runtime cap)
Target chosen by query: account 1 `Andra` (guid 4, level 90 Paladin, map 0 zone 1519 Stormwind) - given
Expert Riding 34090 + skill 762 300 + Renewed Proto-Drake 368896 + Skyward Ascent 372610 in the slice DB
(offline). DB2: Mount 1589 type 402 -> MountCapability 462 (ReqRidingSkill 75, ReqSpellKnown 376777,
ModSpellAura 406095, FlightCapability 1).

Arm ON (Skyriding.Enable = 1), measured:
- login: adv_flying_check taught Lift Off / Switch Flight Style / Second Wind (client chat lines).
- mounted: skyriding action bar + 3 vigor pips (screenshot `mounted`), Opcode.log 3x each
  SMSG_MOVE_SET_ADV_FLYING_* param (the speed burst).
- `skyriding sample Andra: pos -8831.31 555.59 95.42 ... vigor 0/3 advVel 0.00 vigorAura true cache true mflags 0x224080800000`
- `skyriding regen-tick Andra: should true flightCap 1 cache1 0` - every 10 s tick; **vigor never rose
  from 0**: the 433547 EFFECT_1 accumulator is read back as 0 on each tick (SetAmount does not stick -
  likely the cache aura is refreshed/recalculated between ticks). Open.
- Vigor 0 blocked every cast (the DB2 CasterAuraSpell/power cost), and `.modify power ALTERNATE 3` could
  not be sent: the headless client's chat box did not take the typed line (it went to keybinds and opened
  the PvP frame - screenshot `power`). So: **no Surge Forward / Skyward Ascent cast, no
  SMSG_MOVE_ADD_IMPULSE (Opcode.log count 0), no impulse deltas, no glide-turn check.**

Arm OFF: **not run** (cap).

## Next (for whoever resumes)
1. Fix the 433547 accumulator (or regen vigor directly with SetPower on the 10 s tick).
2. Give vigor without chat: e.g. a console path, or let the regen fix fill it (~50 s/pip at 20%/tick).
3. Then the two-arm run: mount, double-jump take-off, `/cast Surge Forward`, `/cast Skyward Ascent`,
   read `skyriding impulse-*`/`sample` lines and `grep -c SMSG_MOVE_ADD_IMPULSE /logs/Opcode.log`.
