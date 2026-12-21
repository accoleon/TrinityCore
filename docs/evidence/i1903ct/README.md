# i1903ct: the +24 Brewmaster's attack power, crit, Celestial Infusion and Stagger at the first stand (item 1903)

Reference: mplus-ref 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1), tank Monk-Brewmaster actor 1. Base: slice/i1903cs
(Celestial Fortune absorbs taken, Lustrous Gleam ends with Liquid Luster). Staging: `den-key24.stage` / `den-key2.stage`
here (i1903co's with the Brewmaster's Light's Potential), fresh suffixes, no GM command.

| set | run_id | build | parties |
|---|---|---|---|
| `wave1/` | 4 | f032e4a66a9: potion and trinket at the stand, Light's Potential | xa-xi (+24), xj (+2) |
| `wave2/` | 5 | 9f1556f9a05: + crit rating auras on white rows (telemetry only) | ya-yi (+24), yj (+2) |
| probe | 6 | + `Logger.spells.ppm` | za-zc (+24, PPM lines only) |
| `wave3/` | 7 | 656e92d0e28: + Tendril procs from auto attacks and periodic ticks | va-vi (+24), vj (+2) |

Readers (DB RUN [--skip SFX]): `apcrit.py` (attack power, crit, Agility, Devastating Power rating per 5 s from the stand),
`ciuse.py` (Celestial Infusion per shield), `cirecast.py` (casts over the tank's own shield), `staggerref.py` (cleared share by
the reference's method and by our rows), `dprate.py`, `uses.sql` (potion, trinket, lust times against the stand).

## Potions and on-use trinkets (reference `wcl-ref events --ability 1236616,1295132,1297761,1236994,1291894`)

| member | reference (first stand at 31 s) | ours before (i1903cs wave 2) | ours now (`wave*/uses.txt`) |
|---|---|---|---|
| Brewmaster | Voracious Heart 29.8 (-1.2), Light's Potential 33.3 (+2.3); later Light's Potential every 310-330 s, Heart every ~90-120 s | Liquid Luster and Heart -17 to -30 s (gather start) | Light's Potential +0.0-1.1, Heart +0.1-1.5 (vg drank none in the window) |
| Feral | Heart and Potion of Recklessness 36.0 (+5) | -13 to +12 | +0.0-0.3 / +0.2-4 (wave 3: one Heart 27 s before the stand) |
| Arms, Outlaw | Liquid Luster +3.3, +1.7 | -7 to +7 | +0.0-0.2 |
| Restoration | Soulcoiler Ritual Vessel +5.2, Liquid Luster +24 | Liquid Luster -16 to -29 | Liquid Luster +0.1, Vessel +3-8 |

Light's Potential 241309 (item level 278): +590 Agility; the reference's 6271 -> 7386 attack power fits 278, not 295.
The reference tank's single Liquid Luster (1.7% uptime, no application in the fight's events) is a drink before the key.
All three items' effects are scripted (`spell_item_voracious_heart_of_ulatek`, `spell_item_twisted_horrors_tendril*`;
Light's Potential is a plain primary-stat aura, misc -2).

## First stand, against the reference

| term | reference | i1903cs wave 2 | wave 1 | wave 2 | wave 3 |
|---|---|---|---|---|---|
| attack power +0/+5/+10/+15 s | 7.4-8.4k | 5.6/5.5/5.5/5.5k | 7.1/7.6/7.8/8.1k | 6.9/7.6/7.9/8.2k | 6.9/7.4/7.8/8.0k |
| crit % at the stand | ~48 | 39 | 40-41 | 38-42 | 37-40 |
| Devastating Power stacks (35 rating each) | 11-17 | - | - | 10 -> 6 | 8-9 -> 4 |
| Celestial Infusion /s (survival) | 80.1k | 51.5k | 52.2k | 57.6k | 53.6k |
| CI shield absorbed / casts per 30 s | ~890k / 3 | 658k / 2.62 | 932k / 2.00 | 879k / 2.58 | 878k / 2.16 |
| CI casts over the tank's own shield | 0 | - | 11 of 30 | 6 of 26 | 10 of 29 |
| Elixir of Determination /s | 40.2k | 52.5k | 20.0k | 26.4k | 14.5k |
| Celestial Fortune /s | 71.5k | 45.5k | 44.0k | 35.4k | 35.5k |
| Refreshing Drink /s | 25.8k | 11.3k | 10.6k | 12.4k | 9.8k |
| Stagger cleared share, reference method | 0.76 | 0.82 | 0.85 | 0.84 | 0.85 |
| Stagger cleared share, survival (our rows) | 0.76 | 0.58 | 0.61 | 0.63 | 0.65 |
| incoming after mitigation /s | 1.56M | 1.54M | 1.47M | 1.33M | 1.41M |
| effective health loss /s | 155.5k | 375.6k | 334.6k | 283.5k | 286.4k |
| tank alive +15/+30/+60 s | - | 8/9, 4/9, 1/9 | 9/9, 7/9, 0/9 | 8/8, 7/8, 0/8 | 7/7, 7/7, 0/7 |

## Findings

- **Attack power**: closed by the stand gate and Light's Potential (`_shared/trinkets.dsl`: in a chained gather the damage potion
  and a non-healer's on-use trinket wait for `stand_ms`).
- **Celestial Infusion per second**: the shield size matches (878-932k against ~890k) and each is spent (remove mode 4, life
  ~7 s against the reference's ~4.5-10 s). The gap is casts: a third of ours land while the tank's own shield from the cast
  before is still up and replace it (Viadokxa: casts at +3.0 and +4.9 s, one shield), so the second charge is lost; the
  reference casts at +1.1, +11.6 and +24.4 s, each after the shield before ended. i1903cq's f0bcf170ca9 holds the
  `not has_aura(1241059)` gate on the Celestial Infusion rows (not on bots yet); not repeated here (its area).
  Stagger 115069 absorbs ahead of the shield on half the hits, as in the reference's order.
- **Stagger cleared share**: no gap. `mplus-compare survival` measures the reference as absorbed - ticks - pool change and
  ours as the stagger_cleared rows, which on this base exist for Purifying Brew only (Niuzao, Quick Sip and Mantra of Purity
  rows are i1903cq's f0bcf170ca9). By the reference's method ours is 0.82-0.85 against 0.76 (`staggerref.py`).
- **Crit / Devastating Power**: one stack is 35 rating. Ours enter the stand with 8-13 stacks from the gather's first strikes
  and fall to 2-5 by +15 s; the reference holds 11-17. The Tendril's check refused every event without a proc spell (auto
  attacks, periodic ticks); wave 3 counts them: `PPM proc 1310404` lines rise from 12 (3 tanks, probe) to 1583 (9 tanks),
  21.6 procs a minute while procing, at the 20 procs per minute of SpellProcsPerMinute 137 (no haste term: its one modifier is
  a spec type with no spec). Stand stacks did not move (wave 3 8-9 -> 4): in the stand Viadokva's procs come 5-9 s apart.
  The reference tank gains 30-56 stacks a minute (`wcl-ref events --ability 1310414`, 30 s buckets), above 20 procs a minute
  plus a first strike of 3 every 5 s on a never-struck target. Open: what retail counts as a new target for the first strike
  (ours: never struck before; the reference's gains suggest a looser rule) and why our in-stand procs slow.

## Still open

- Celestial Infusion casts over a standing shield (i1903cq's gate).
- Devastating Power in the stand (above).
- Elixir of Determination (14.5-26.4k against 40.2k) and Celestial Fortune follow how low the tank goes and its healing received
  (293k against 398k).
- Repeated `consumable used` rows: a damage potion's use is retried every 0.2 s while it fails (Tretrarreiwj in i1903cs: 13 rows
  in 4 s during Bladestorm 446035), no potion lost; the cast failure is not logged.
