# i1903ae: per-hit gaps of Brewmaster, Feral and Arms, offline (item 1903)

Base slice/i1903ab 5df5319baac. No staged fight: the inputs are i1903ab's archived windows (`docs/evidence/i1903ab/RAW-WINDOWS.md`:
the `spells.dmgcalc` lines of parties e/f, their Server.log, Bots.log and telemetry run_id 6) and the reference fight
Rq8vjW6TXLaMwYPA#1 (`i1903q-ref-hoard.json.zst`, `i1903q-ref-casts.json.zst`; Hoardmonger window 278677-515079 ms).
`dmgcalc_summary.py <dmgcalc.log> [spell,...]` prints per bot/spell/effect medians of the dmgcalc terms.
Versatility factor (ours/reference damage done percent, i1903ab): Brewmaster 1.15, Feral 1.07, Arms 1.05; "x vers" below is the
ratio times that factor. Boot after the fix: `boot.check` / `boot-check.txt` 32/32 PASS.

## Measurement limits of the dmgcalc ratio (why several gaps are not damage defects)

1. The dmgcalc line is logged inside `Unit::SpellDamageBonusDone`. Script terms applied later are not in its `post`:
   Ferocious Bite / Ravage extra Energy (`spell_dru_ferocious_bite::HandleHitTargetDmg`, up to x2) and the rolling periodic
   carry (`AuraEffect::_rollingPeriodicAmount`, added at the tick, SpellAuraEffects.cpp HandlePeriodicDamageAurasTick) of
   Deep Wounds 262115 and Frantic Frenzy 1244079 (both SPELL_ATTR10_ROLLING_PERIODIC).
2. Our median pools trash packs and every effect index; the reference is the boss only. Keg Smash's first line per cast is the
   primary target (35-38k), the rest are the reduced secondary hits (15-17k); Ravage eff 2 is the arc (apc 0.845) beside eff 0
   (apc 2.042); Aspect of Harmony 450763 / Coalescence 1292919 split over 3-12 trash targets.
3. The dmgcalc line is also emitted by `CalculateEstimatedAmount` at every aura (re)application, so line counts are not tick
   counts (Purified Spirit 450820: 10 lines for one 4-tick application).

## Per ability (offline, before -> after)

| spec | ability | i1903ab ratio | like-for-like reading | after |
|---|---|---|---|---|
| Brewmaster | Tiger Palm 100780 | 0.54 | reference: Counterstrike 383800 on 43/47 Tiger Palms; ours on 25/50. Ours with Counterstrike median 132,426 vs 69,565 without. Cause: 383800 has no spell_proc row; its generated entry has no class mask (effect 1 is a dummy without one), so any melee ability hit (Keg Smash, Blackout Kick, Spinning Crane Kick 107270 pulses) took the charge. 383785 without a row procced on normal/critical hits taken, not dodges and misses | fixed (spell_proc): with the charge kept for Tiger Palm, 132,426 / 155,092 = 0.85, x vers 0.98. Uptime now depends on our dodge rate (unmeasured) |
| Brewmaster | Touch of Death 322109 | 0.32 | the reference's one hit is the kill (boss below the monk's maximum health: damage = maximum health 1,465,134); ours are the 35% branch (498,960 = 0.35 x 1.426M). 35% of the reference's maximum health = 512,797 -> 0.97 | no defect |
| Brewmaster | Coalescence 1292919 | 0.36 | boss only (telemetry encounter 1): 252,906 / 28 ticks = 9,032 vs 8,750 = 1.03 | no defect (trash split) |
| Brewmaster | Keg Smash 121253 | 0.45 | primary-target line 35-38k / 43,015 = 0.85, x vers 0.98 | no defect (secondary hits pooled) |
| Brewmaster | Aspect of Harmony 450763 | 0.12 | on a single target the residual climbs to 12-13k per tick (lines 1120-1229 of the archived dmgcalc log) vs 14,331; the draw (450508 EFFECT_5 40%) and pool match SimulationCraft `aspect_of_harmony_t::spender_t`. Boss window: only 8 ticks at the end of the 29.7 s kill | no defect found; see open |
| Brewmaster | Purified Spirit 450820 | 3.23 | per tick = left / enemies / 4 ticks, as SimulationCraft `purified_spirit_t::execute`. Our pools at expel are 184-543k: hits drew 1.76M of 2.71M drawn pools (Server.log `draws on` / `expels`). High because less of the pool is drawn per 10 s than the reference | consequence of the draw rate, see open |
| Feral | Ravage 441591 | 0.22 | eff 0 alone 108,988 before the Energy term; boss telemetry 4 hits 1,541,277 (2 crits), 385k mean after armor vs 241,145 unmitigated | no defect (arc hits pooled, Energy term after the log) |
| Feral | Ferocious Bite 22568 | 0.51 | boss telemetry 5 hits (1 crit) 765,506, 153k mean after armor; the Energy term is after the log | no defect |
| Feral | Frantic Frenzy bleed 1244079 | 0.30 | boss telemetry ticks 106,598 / 109,968 / 73,813 / 157,175 after the rolling carry vs reference 42,854-59,428 unmitigated; eff 2 never ticks (only its application estimate is logged) | no low gap; ours is higher on a lone target (5 flickers roll into one bleed; the reference spreads them over 3-6 targets) |
| Feral | Dreadful Wound 441812 | 1.42 | boss ticks 26-29k (55k crit) vs 16,814 | open (not traced) |
| Arms | Deep Wounds 262115 | 0.22 | boss ticks after the rolling carry: 2.3-18k, median about 4.6k vs 8,571 (0.54, x vers 0.57). The base tick is 0.2425 AP (1,898 median); the carry alternates 4.6k/10.2k, i.e. the bleed nearly expires between applications. SimulationCraft applies it from Mortal Strike crits (Mortal Wounds), Execute, Cleave/whirlwind and Demolish; the application rate is the gap | open: application sources (see below) |
| Arms | Perfected Guillotine 1306624 | 0.44 | damage = item amount x (1 + effect 1 % x missing health %). Reference at 94% boss health: 60,440-75,491 unmitigated; ours median base 62,473. The reference median is from a boss lower in health | no defect (target health mix) |
| Arms | Mortal Strike 12294 | 0.76 | reference: Master of Warfare 1269394 on 75/75 boss Mortal Strikes; ours on 34/85, at 2 stacks (p5; 2.5% per stack from 1269306, up to 10 stacks). Executioner 445584, Winding Up 1300670, Collateral Damage 334783 do not carry Mortal Strike's class mask | open: Master of Warfare stack uptime |

## Changes

- Leech (`Player::GetLeechPct`, `UpdateLeech`, `HandleLeech`; StatSystem.cpp): Leech rating (CR_LIFESTEAL through the rating
  table and its diminishing curve) plus SPELL_AURA_MOD_LEECH (443, new handler `AuraEffect::HandleModLeech`) set
  `UnitData::Lifesteal` and heal the player through Leech 143924 for that percent of the damage it deals (`Unit::DealDamage`,
  not NODAMAGE/SELF_DAMAGE, capped at the victim's health) and of its effective healing (`Unit::HealBySpell`); the Leech heal does
  not leech. Leeching Strikes and Leech gear now work.
- `2026_12_19_16_world_monk_counterstrike_procs.sql`: spell_proc 383785 HitMask MISS|DODGE (client flags, chance and 1 s
  recovery kept), 383800 SpellFamilyName 53 mask0 0x400 (Tiger Palm), DEAL_MELEE_ABILITY, damage, hit phase.

## Still open

- Counterstrike's Spinning Crane Kick half (383800 effect 1, +100% to Spinning Crane Kick) has no handler.
- Spinning Crane Kick 107270 pulses ran through the whole Hoardmonger kill on Viadoke without a rotation cast of 322729
  (telemetry run 6: 107270 every ~500 ms from +402 ms; encounter_spell counts 5 casts of 101546); source not found.
- Aspect of Harmony 450763 (Speed 30) and Coalescence 1292919 (Speed 30) are cast as missiles: `ApplyResidualPeriodic` reads
  the running copy at cast time, so a second draw cast while the first is in flight overwrites it on arrival. Minor at melee range.
- Deep Wounds application sources and Master of Warfare uptime (Arms Mortal Strike); Bloodletting 383154 effect 1 (label crit
  chance) still applies to every target, not only those with Rend: the core crit-chance spell modifier is not target-aware, it needs
  a target check in the crit chance path. Fearless 830 not read.
- Dreadful Wound 1.42 not traced.
