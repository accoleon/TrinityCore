# i1903as: spec gaps against the reference Hoardmonger fight, offline fixes and four staged +2 runs (item 1903)

Base: bots 5ee1be84b55 (slice/i1903aq landed). Staging: `../i1903ai/den-key2.stage`, one +2 party per build, through The
Hoardmonger. Each round's readings found the next defect, so the rounds ran one after the other (each a different build):

| round | party | build | what it adds |
|---|---|---|---|
| 1 | `--suffix c` | 46c16ff7431 | no Celestial Infusion during a draw, draw rows at melee reach, Circle of the Wild spec split |
| 2 | `--suffix d` | ca3121f68537 | Blackout Combo procs from Blackout Kick only, Ravage cone skips the primary target |
| 3 | `--suffix e` | f5d76155a531 | Aspect of Harmony / Coalescence carry the running copy's remainder once |
| 4 | `--suffix f` | e89e97a5d403 (binary f5d76155a531; DSL + SQL only) | Celestial Infusion filler at a 10 % pool |

Parties a and b were staged before a logger restart and a DSL change and were parked mid-route; their data is not used.
Slice loggers `spells.{rogue,monk,druid,dmgcalc}=2`, `spells.cast.hoardmonger=2`. Boot: `boot.check` 62/62
(`boot-check.txt`, last boot), `round2.check` 4/4 (`round2-check.txt`). Reference: report Rq8vjW6TXLaMwYPA fight 1, The
Hoardmonger window 278.7-515.1 s (`i1903q-ref-hoard.json`, `i1903q-ref-casts.json`, slice/i1903q's RAW-WINDOWS.md). Raw
windows: `RAW-WINDOWS.md`.

## Readers

- `prehit_taken.py`: i1903ai's `prehit_boss.py` reading DmgTaken `out` instead of DmgDone `post`. The reference's
  `unmitigatedAmount` carries the target-side taken modifiers (Fazed 441224, Mystic Touch, Sabertooth 391722, Colossus
  Smash), so the old reader put every spec 5-13 % low on the boss (`prehit-done-*.txt` is the old reader for comparison).
- `hit_telemetry.py`: per hit after armor from the telemetry damage events, normal and critical hits together (critical
  share printed on both sides). It holds what neither log line holds: the Ferocious Bite / Ravage energy multiplier
  (`spell_dru_ferocious_bite` sets the hit damage after both lines) and the rolling periodic carry (added at the tick,
  SpellAuraEffects.cpp `_rollingPeriodicAmount`). The i1903aq per-hit readings of Ravage 0.33, Ferocious Bite 0.60 and
  Deep Wounds 0.27 were these reader gaps, not damage.
- `census.py`: casts per minute; the reference's Pistol Shot is counted per volley (Warcraft Logs logs each Fan the Hammer
  bullet as a cast: 78 "casts" = 26 volleys of 3).

## Outcome per round (`encounter-<id>-<party>.txt/.json`, `casts-per-minute-*.txt`, `hits-after-armor-*.txt`, `prehit-taken-*.txt`)

Kill: i1903aq 26.0 s; c 26.9, d 29.3, e 31.7, f 30.4 s; 0 deaths in every round. Boss casts each round: Resourceful
Measures x3 and Bonespike Slam; no Ravenous Bellow lands in a 26-32 s kill (queued at 3.2 s, pre-empted by Resourceful
Measures).

| spec | i1903aq | c | d | e | f | ref boss (+24) |
|---|---|---|---|---|---|---|
| Brewmaster dps | 173,352 | 137,470 | 157,851 | 109,931 | 106,317 | 115,164 |
| Feral dps | 342,291 | 292,545 | 266,094 | 211,958 | 241,122 | 227,323 |
| Restoration dps / hps | 9,507 / 7,987 | 14,512 / 5,692 | 13,447 / 1,864 | 24,198 / 19,293 | 10,367 / - | 24,196 |
| Arms dps | 239,006 | 245,889 | 202,465 | 224,742 | 215,468 | 259,096 |
| Outlaw dps | 168,455 | 212,741 | 187,877 | 196,300 | 224,525 | 210,758 |

Per hit after armor, ours / reference median, boss only (`hits-after-armor-*.txt`, critical and normal hits together):

| spec | ability | c | d | e | f |
|---|---|---|---|---|---|
| Brewmaster | Tiger Palm | 0.90 | 0.40 | 0.72 | 0.78 |
| | Blackout Kick / Keg Smash | 0.87 / 1.41 | 0.79 / 1.09 | 0.83 / 1.12 | 0.87 / 1.06 |
| | Aspect of Harmony 450763 | 1.28 | 7.76 | 0.12 (n 2) | 1.40 |
| | Harmonic Surge | 1.15 | 1.11 | 0.82 | 0.99 |
| Feral | Shred / Rip / Rake | 1.43 / 1.10 / 1.21 | 1.35 / 1.33 / 0.92 | 0.93 / 0.99 / 0.80 | 0.77 / 1.01 / 1.29 |
| | Ravage / Ferocious Bite | 2.18 / 0.64 | 1.58 (n 2, both crit) / 0.84 | 0.85 / 0.78 | 0.74 / 0.84 |
| Arms | Mortal Strike / Overpower | 0.71 / 1.28 | 0.60 / 0.72 | 0.65 / 1.38 | 0.70 / 2.35 (n 3) |
| | Deep Wounds 262115 (with carry) | 0.53 | 0.38 | 0.48 | 0.60 |
| Outlaw | Sinister Strike / Dispatch / Between the Eyes | 0.63 / 1.12 / 1.02 | 1.10 / 0.75 / 1.12 | 0.70 / 0.93 / 0.57 | 0.69 / 0.91 / 1.07 |
| | Main Gauche / Killing Spree / Pistol Shot | 0.75 / 0.83 / 0.96 | 0.71 / 0.82 / 0.82 | 0.75 / 0.61 / 0.59 | 0.85 / 0.92 / 0.89 |

Casts per minute on the boss (`census.py`; reference Pistol Shot per volley):

| spell | i1903aq | c | d | e | f | ref |
|---|---|---|---|---|---|---|
| Tiger Palm 100780 | - | 22.3 | 16.4 | 15.2 | 15.8 | 11.9 |
| Blackout Kick 205523 | - | 11.2 | 12.3 | 9.5 | 9.9 | 11.7 |
| Celestial Infusion 1241059 | 4.6 | 2.2 | 2.0 | 1.9 | 3.9 (2 casts) | 2.3 |
| Mortal Strike 12294 | 11.5 | 11.2 | 12.3 | 11.4 | 9.9 | 19.3 (8.4 outside Bladestorm) |
| Pistol Shot 185763 | 9.2 | 11.2 | 8.2 | 7.6 | 7.9 | 6.6 volleys (19.8 bullets) |
| Shred / Ferocious Bite / Ravage | - | 24.5 / 6.7 / 8.9 | 22.5 / 10.2 / 4.1 | 22.7 / 5.7 / 5.7 | 27.6 / 5.9 / 7.9 | 19.3 / 10.7 / 7.4 |
| Chain Heal 1064 | 0 | 0 | 0 | 0 | 0 | 9.4 |

One party per round over 26-32 s: n per ability is 2-25 hits, so a single-round ratio moves by +-0.3 on crit luck (Overpower
f 2.35 is 3 hits, all critical). The pooled reading across c-f is the one to trust.

## Cause and fix per gap

### Brewmaster
- **Purified Spirit 6.11x (i1903aq)**: Celestial Infusion was recast while the 450711 draw ran. `StartAspectOfHarmonySpender`
  ends the running draw and expels the whole pool as Purified Spirit (as SimC's `spender_t::trigger`); i1903aq's 450711
  uptime was 915 ms, it drew 640k and expelled 624k. The reference casts none of its nine Celestial Infusions with 450711 up.
  A draw started while chasing expired almost whole (party b drew 482k, expelled 463k). Fix (rotation DSL,
  `268_brewmaster.dsl`): every Celestial Infusion row carries `not has_aura(450711)`, the draw rows `victim and
  target_distance <= 8`; the "continue a running draw" row is gone. c-f: no Purified Spirit lump on the boss.
- **Aspect of Harmony 0.07 (i1903aq)**: the pool was expelled before it could tick (above): c 1.28.
- **Aspect of Harmony 7.76 (d)**: `ApplyResidualPeriodic` (`spell_monk.cpp`) added the running copy's remaining damage
  into the new amount, and 450763 / 1292919 carry SPELL_ATTR10_ROLLING_PERIODIC, so `AuraEffect::CalculateAmount` added it
  again; each refresh doubled the tick (Server.log `RollingPeriodic 450763 ... carry`). Fix (spell script): the script adds
  the remainder only for a spell without SPELL_ATTR10_ROLLING_PERIODIC. e 0.12 (two ticks, one draw at 28 s), f 1.40.
- **Counterstrike on 63 % of Tiger Palms, Tiger Palm 22.3/min (c)**: Blackout Combo 196736 has no `spell_proc` row and DB2
  ProcTypeMask 0x10, so every melee ability re-granted 228563 (76 % uptime, 10 applications, 23 refreshes) and the filler
  Tiger Palm row kept firing. Fix (`2026_12_20_06_world_monk_blackout_combo_proc.sql`): SpellFamilyMask0 0x10, Blackout
  Kick 205523 only. d: 7 of 8 boss Tiger Palms carry Counterstrike 383800 (DmgDone `mods[383800:p100 ...]`), Tiger Palm
  15-16/min.
- **Celestial Infusion 4.6/min (i1903aq) then 1 cast in 32 s (e)**: the 30 % pool floor of the filler row left the pull
  with one cast at 28 s; the reference's draws spend 56k-415k (7-38 % of maximum health) every 10-40 s. Fix (DSL): filler
  floor 10 %. f: 2 casts in 30 s (3.9/min on a short window; the charge recovery is 90 s with one charge, so the long-fight
  rate is bounded at the reference's 2.3).
- **Tiger Palm 0.76 before armor**: Tiger Palm with Blackout Combo + Counterstrike is 21.4x spell modifier, plain 4.5x;
  after the proc fix a Tiger Palm without Blackout Combo is the normal case, and its value follows the crit roll (d 0.40 had
  0 crits in 8). Pooled d-f 0.63, crit 0.25 vs reference 0.40. Still open: Tiger Palm per hit and Blackout Kick 0.83.

### Feral
- **Shred / Rip / Rake 1.51 / 1.56 / 1.61 (i1903aq)**: Circle of the Wild 474530 applied both its Feral 5 % and its
  Restoration 25 % (`$?a137012[$s3][$s1]`; SimC masks effects 1-2 off for non-Restoration). Fix (spell script
  `spell_dru_spec_split_passive` for 474530, 474541, 1270592 Patient Custodian, `2026_12_20_05_world_druid_spec_split_passives.sql`):
  each spec keeps only its effect pair. Prehit Shred ours/ref 1.22 -> parity in c. The after-armor boss ratios that stay high
  in c-d come from Sabertooth 391722 taken (x1.474) and Incarnation over the whole short pull (98 % uptime vs the reference's
  42 %); e/f Shred 0.93 / 0.77, Rip 0.99 / 1.01.
- **Ravage 0.33 (i1903aq) / 2.18 (c)**: 0.33 was a reader gap (the energy multiplier is set by SetHitDamage after the log
  lines). After armor it was 2.18: the 441591 EFFECT_2 cone (TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY) also struck the primary
  target. Fix (`spell_dru_ravage_arc`, `2026_12_20_07_world_druid_ravage_arc.sql`): the cone drops the explicit target.
  e 0.85, f 0.74.
- **Ferocious Bite 0.60**: reader gap as Ravage; after armor 0.64-0.84. Open: the extra-energy multiplier is near 0.2 (the
  rotation bites at low energy); cast rate 5.7-6.7 vs 10.7.

### Outlaw
- **Pistol Shot 9.2/min vs 19.8**: counting artifact; the reference's 78 casts are 26 Fan the Hammer volleys of 3 bullets
  (6.6/min). Ours 7.6-11.2/min.
- **Adrenaline Rush share x1.20 vs x1.36-1.42**: the reference's clean share is x1.22 (Sinister Strike with no other buff
  2.369 vs Adrenaline Rush only 2.897); the earlier 1.33 was confounded by Venomcursed Ascendance. Client data: only
  Menacing Rush 1256630 modifies its effects 3 and 4. No defect.
- **0.48-0.72 per hit**: prehit reader gap (taken modifiers); after armor c-f Dispatch 0.75-1.12, Between the Eyes
  0.57-1.12, Pistol Shot 0.59-0.96, Main Gauche 0.71-0.85, Sinister Strike 0.63-1.10. Residual: attack power 0.95 and
  mastery (Main Gauche coefficient = mastery x 0.131 per SimC). Restless Blades works, including Triple Threat x1.4. No
  mechanic defect found; dps 188-225k vs reference 211k.

### Arms
- **Mortal Strike 11.5/min vs 19.3**: counting artifact; 43 of the reference's 76 casts fall inside Bladestorm (Unhinged
  auto-casts). Outside Bladestorm the reference runs 8.4/min, ours 9.9-12.3; Bladestorm 2.2 vs 2.3.
- **Mortal Strike per hit**: before armor at parity in c (118.5k vs 117.9k median); after armor 0.60-0.71 with crit
  0.09-0.30 vs reference 0.48 (n 10-11 per round). Open: crit share.
- **Deep Wounds 0.27**: reader gap (rolling carry at the tick); after armor 0.38-0.60. Open: uptime. Ours 20-25 ticks per
  29-32 s pull with 5 RollingPeriodic refreshes in d from 31 qualifying boss hits (Mortal Strike 11, Bladestorm 10,
  Execute 6, Cleave 2, Skullsplitter 2); the reference 233 ticks in 236 s (near-constant). Next read: the proc of
  262111/262304 (DB2 ProcTypeMask 0x10, `spell_proc` HitMask 1027) on Bladestorm 50622 strikes, cast with
  TRIGGERED_FULL_MASK (which carries TRIGGERED_DISALLOW_PROC_EVENTS; `Unit::TriggerAurasProcOnEvent` then sets
  SetCantProc), so Bladestorm strikes and Unhinged Mortal Strikes may not apply Deep Wounds.

### Restoration
- **Chain Heal 0 vs 9.4/min**: the fight, not the rotation. Every Chain Heal row needs 2-3 party members at 90 % health or
  less; in c-f only the tank takes damage (Hoardmonger melee and Stagger, nearly all absorbed; e also Feral 88k). The
  Hoardmonger spends a 26-32 s +2 kill on Resourceful Measures x3 and Bonespike Slam; Ravenous Bellow (the party-wide
  damage) does not land. No rotation change; it needs a +24 pull or a longer fight to judge.
