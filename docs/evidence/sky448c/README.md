# item 448 slice C - vigor regen fix, humans-only gate, two-arm client acceptance (sky448c)

Branch `slice/sky448c` from `slice/sky448b` (99a17df2a7).

## Vigor regen - path shipped: "debug cache" (stefalwow's model kept), no SetPower fallback
Root cause: `spell_dragonrider_energy` (372771, EFFECT_1 PERIODIC_DUMMY, 1000 ms) runs every second
(`AuraEffect::Update` calls `CallScriptEffectUpdatePeriodicHandlers` on every tick) and did
`AddAura(433547)` unconditionally. On an existing aura that is a refresh: `Aura::TryRefreshStackOrCreate`
-> `ModStackAmount` -> `SetStackAmount` -> `aurEff->ChangeAmount(aurEff->CalculateAmount(caster))`,
which resets all four 433547 dummy effects to their DB2 base 0 - wiping the EFFECT_1 accumulator that
`spell_af_energy` (372773, 10 s) had just raised by 20. Fix: create 433547 only when missing.

## Humans only (user 2026-10-12)
`WorldSession::IsBotSession()` gates: `adv_flying_check::CheckFlying`, `spell_dragonriding::OnApply`
(406095 -> 372771 driver), `HandleAuraMounted` skyriding block, `Player::UpdateDynamicFlight(true)`,
and the login vigor hook in `SendInitialPacketsAfterAddToMap`. Probe: `skyriding skip-bot <name>: ...`.

## Test character
The client entered as **Chana** (guid 1) whatever the character list was set to (lastCharacterIndex /
slot swaps did not move it), so Chana was made the test character in the slice DB while offline:
level 90, map 0 zone 1519 at -8831.31 555.59 95.42, spells 34090/368896/372610, skill 762 300.
The headless `type` worked once the "What's New" panel was closed (that panel ate sky448b's chat).

## Arm ON (Skyriding.Enable = 1) - measured
Bots: `skyriding skip-bot Furybot: adv_flying_check`, `skyriding skip-bot Trailbot: adv_flying_check`.

Vigor regen, grounded on the mount (10 s ticks; cache1 = 433547 EFFECT_1 read at tick start):
```
skyriding regen-tick Chana: should true flightCap 1 cache1 0
skyriding regen-tick Chana: should true flightCap 1 cache1 20
skyriding regen-tick Chana: should true flightCap 1 cache1 40
skyriding regen-tick Chana: should true flightCap 1 cache1 60
skyriding regen-tick Chana: should true flightCap 1 cache1 80
skyriding regen-energize Chana: ... vigor 1/3 ...      (~11:59:45, wait matched 36 s after 11:59:09)
skyriding regen-energize Chana: ... vigor 2/3 ...      (matched between 12:00:21 and 12:01:06)
```
= 0/3 -> 1/3 -> 2/3, one pip per 5 ticks (50 s). sky448b: cache1 stayed 0 forever.

Take-off (double jump, 12:01:13) - fires the ascent impulse script:
```
skyriding impulse-ascent Chana: pos -8831.31 555.59 95.42 ... vigor 2/3 advVel 0.00
skyriding sample Chana: pos -8821.37 555.59 118.94 ... advVel 43.55
skyriding sample Chana: pos -8802.62 555.59 148.23 ... advVel 26.65
skyriding sample Chana: pos -8793.81 555.59 155.64 ... advVel 19.94
```
z +60.2 (95.42 -> 155.64) in ~3 s.

Surge Forward (`/cast`, 12:01:16):
```
skyriding impulse-facing Chana: pos -8777.31 555.59 158.22 ... vigor 2/3 advVel 15.75
skyriding impulse dir 30.00 0.00 0.00
skyriding sample Chana: pos -8731.37 555.59 158.21 ... advVel 44.15
skyriding sample Chana: pos -8687.97 555.59 158.21 ... advVel 42.65
```
advVel 15.75 -> 44.15 (x2.8), horizontal +45.9 yd in the first ~1 s sample, z flat.

Skyward Ascent (`/cast`, 12:01:25):
```
skyriding impulse-ascent Chana: pos -8394.77 555.59 158.21 ... vigor 2/3 advVel 30.65
skyriding sample Chana: pos -8368.53 555.59 180.30 ... advVel 57.48
skyriding sample Chana: pos -8327.38 555.59 210.01 ... advVel 45.11
skyriding sample Chana: pos -8287.73 555.59 220.43 ... advVel 38.91
```
z +62.2 (158.21 -> 220.43) in ~3 s.

Vigor before/after each cast: **2/3 -> 2/3 (no vigor spent)**. Not a server bug: in this client's DB2
Surge Forward 372608 has SpellPower 312114 `PowerType=25 AltPowerBarID=631` with **no ManaCost**, and
both 372608 and 372610 carry `ChargeCategory=2391` "Skryriding Charges - Core" - 12.x spends a shared
charge, not vigor. Vigor (372773) is only the CasterAuraSpell gate (SpellAuraRestrictions 19278).

Opcode.log: `SMSG_MOVE_ADD_IMPULSE` count **3** (take-off ascent, Surge Forward, Skyward Ascent).

Glide turning: six `a` taps turned the drake round - the track curved smoothly from +x to
(-7863.33 559.70 196.85) -> (-7871.32 554.57 180.82), no snap or spin; the probe's `o`/`pitch` fields read
0.000 throughout (they read the stored orientation, not the adv-flying state), so the turn rates are
judged from the track only.

## Arm OFF (Skyriding.Enable = 0, worldserver restarted via `./dev-loop.sh --stack sky448c --sql`)
Same character/mount; Chana stood where arm ON ended (Elwynn edge, -7871.32 554.57). Mount, double
jump, `/cast Surge Forward`, `/cast Skyward Ascent` (12:19:52). Opcode.log (fresh per boot):
```
SMSG_MOVE_ADD_IMPULSE 0
SMSG_MOVE_SET_ADV_FLYING 0      (ON: the speed-burst params were sent on mount)
SMSG_MOVE_SET_CAN_ADV_FLY 2
SMSG_CAST_FAILED 0
CMSG_CAST_SPELL 1               (the mount; the client did not send Surge/Ascent at all)
SMSG_MOVE_SET_CAN_FLY 4
```
Server.log `skyriding` lines: 0 (no probe, no regen tick). After `saveall`, character_aura for guid 1
among 406095/372773/433547/372771/404468/368896: **368896 only** - no Dynamic Flight, no Vigor.
Position z 180.82 -> 185.97 after the jumps: phase-1 normal flight, no impulse.
Bots: no character holds 372773/406095/372771 (`SELECT ... FROM character_aura WHERE spell IN (...)` empty).

## Not done
- Per-cast vigor spend is 0 by this client's data (charges, above) - the charge count was not read.
- Glide turn rates were judged from the position track only (probe `o`/`pitch` stay 0.000).
- The first OFF mount cast (12:19:12) did not leave the aura (Chana had just fallen to the ground after
  login); the second one did.
