Restoration Druid Keeper of the Grove, raid finder Nek'zali (3470), slice i1716kg. Breltok is staged from the Keeper reference
player Yr#1 Resto 1 (YrXcwT3CxzbGtPQg#1, actor 14, fight 156.1 s, raw 146.30 k/s; ../rdruid/ref-abilities.txt).

## Keeper of the Grove nodes in Breltok's stage (talent string of q.stage/p.stage decoded with stage-library's DecodeExportString port)

| node | spell | name | state before | now |
|---|---|---|---|---|
| 94600 (granted keystone) | 433831 | Dream Surge | dummy aura, no script | scripted: Dream Bloom 434141 on the Swiftmend/Wild Growth target at each Grove Guardian summon |
| 94592 | 434220 | Power of the Dream | data (label 3140 flat modifier on 433831 s2) | read by the Dream Bloom target filter: 3 + 1 = 4 allies |
| 94593 | 433748 | Protective Growth | dummy aura, no script | not implemented (damage taken while Regrowth is on the druid; no healing) |
| 94595 | 429402 | Grove's Inspiration | data-only percent modifiers (Regrowth, Wild Growth, Swiftmend +9%) | unchanged, works without code |
| 94599 | 428544 | Treants of the Moon | dummy aura, no script | not implemented (treant Moonfire: damage only) |
| 94601 | 429433 | Blooming Infusion | dummy aura (ProcFlags2 cast successful), no script | not implemented (instant Wrath / Regrowth counter) |
| 94602 | 429399 | Expansiveness | data-only (max mana +5%) | unchanged |
| 94604 | 455797 | Cenarius' Might | effect 1 data-only Swiftmend +20%; effect 0 generated proc gave Restoration 455801's 6% haste on every cast | effect 0 gated to Balance Druid 137013 (the reference Keeper has no 455801) |
| 94605 | 429227 | Durability of Nature | data-only (label 3034 duration +20% on 102693) | unchanged |
| 94606 | 428731 | Harmony of the Grove | dummy aura, no script | scripted: each treant casts 428737 (+5% healing, data-only modifier) on its summoner |
| 94591 | 428937 | Early Spring | data-only (cooldown and charge recovery modifiers) | unchanged |
| 109712 | 1264899 | Spirit of the Thicket | dummy aura, no script | not implemented (Ironbark Dryad channel 1264905; no row in the reference) |
| 109713 | 1264776 | Dryad's Dance | dummy aura | its effect is 1264618 effect 2 (Swiftmend recharge -25%), data on the Dryad buff |
| 109714 | 1264614 | Sylvan Beckoning | dummy aura, generated proc (DEAL_HELPFUL_PERIODIC, SpellProcsPerMinute 86: 1.0, hasted), no script | scripted: proc grants 1264680; the empowered Swiftmend summons the Dryad 1264618 |
| class 82043 | 1226140 | Grove Guardians | passive, no script | scripted: Swiftmend / Wild Growth cast 102693 on the target |

Reference timeline (`wcl-ref events --ref YrXcwT3CxzbGtPQg#1 --ability 1264659,1264680,1264618,1264664,434141,428737,102693,142421`):
each treant summon casts 428737 and Swiftmend 142421 at once, then Nourish 422090 (92 heals / 19 treants, 110 begincasts); Dream
Bloom heals 75 times for 19 summons (4 each); each Dryad casts Regrowth 1264664 once and Tranquility 1264659 five times about a
second apart (hasted), and the 1264618 buff ends with the fifth. Dryad Tranquility per hit (2907 raw) fits the 0.9272 coefficient
with the 740 square-root diminishing beyond 5 targets. No proc chance was fitted: Sylvan Beckoning's rate is the DB2 PPM.

## Waves (each copy a fresh 25-player q or p roster, --suffix unique after the 12-character cut)
- wave 1 (8561105e76 + c5c82b532d): enc 1 q-k, enc 2 p-m. wave1/keeper.txt.
- wave 2 (87517ae853, Cenarius' Might gated): enc 5 q-r, 6 q-s, 8 p-t, 7 p-u. wave2/keeper.txt. (enc 3, 4 are wave-1 bots re-queued
  with 23 and 21 players: not counted.)
- wave 3 (7bae9a9deb, Keeper skips the raid Rejuvenation upkeep): enc 14 q-v, 15 q-w, 16 p-x, 17 p-z. wave3/keeper.txt.
- wave 4 = final build (ae0e32ac14, Dryad Tranquility on the group's players only): enc 28 q-b, 27 q-c, 30 p-d, 29 p-e.
  wave4/keeper.txt; final-wave.check (4 closed 25-player kills, 0 deaths; script bindings).
  (Every other encounter id is an earlier roster re-queued after its kill, with 21-25 players: not counted.)
keeper.py = per-ability raw k/s against the reference row, casts per minute, every healer's raw/effective ratio (from rawheal.py);
ourabil.py = Breltok's full ability table per copy (breltok-abilities.txt).

## Results (raw k/s ratio to the reference row; keeper.txt per wave)

Breltok raw / effective against Yr#1 Resto 1: before (i1716rd final, p-s / q-t) 0.95 / 1.27 and 0.76 / 1.52.
| wave | copies | Breltok raw | Dream Bloom | Grove Guardians | Sylvan Beckoning | dryads |
|---|---|---|---|---|---|---|
| 1 | q-k p-m | 1.05 1.04 | 1.02 1.02 | 0.78 0.64 | 1.30 0.39 | 3 1 |
| 2 | q-r q-s p-t p-u | 0.79 0.86 1.03 0.80 | 0.68 1.06 0.79 0.68 | 0.56 0.75 0.70 0.47 | 0.34 1.81 1.51 0.59 | 1 4 3 1 |
| 3 | q-v q-w p-x p-z | 1.15 1.00 1.07 0.96 | 1.80 0.91 1.07 1.12 | 1.06 0.74 0.76 0.92 | 2.32 2.18 0.76 1.39 | 5 4 2 3 |
| 4 final | q-b q-c p-d p-e | 0.96 0.99 0.92 0.92 | 0.94 1.42 1.23 1.07 | 0.69 0.98 0.85 0.87 | 0.97 0.94 0.27 0.26 | 3 3 1 1 |

Final wave pooled: Breltok raw median 0.94, worst 0.92; Dream Bloom median 1.15, worst 0.94; Grove Guardians median 0.86, worst 0.69;
Sylvan Beckoning median 0.61, worst 0.26.
Sylvan Beckoning is one Dryad per proc: 1-5 per pull over the 14 copies, 35 Dryads in 33.4 min = 1.05 a minute against the
reference's 3 in 156 s (1.15 a minute), at the DB2 rate (PPM 1.0, hasted). Per Dryad after the player filter: q-b 116 Tranquility
hits and 342 k raw against the reference's 123 and 399 k (Tranquility + Regrowth). A copy with one Dryad lands at 0.26-0.39 of the
reference row, one with four or five at 1.8-2.3: the per-copy band fails on the proc count, not on the Dryad's heal.
Casts per minute (final wave, ours / reference): Swiftmend 2.6-3.5 / 1.54, Wild Growth 2.6-4.1 / 3.07, Regrowth 3.0-6.2 / 5.38,
Rejuvenation 0-0.4 / 1.92, Lifebloom 3.0-3.9 / 1.54, Convoke 0.4-0.9 / 1.15. Grove Guardians summons (Dream Bloom hits / 4): 16, 23,
19, 21 against the reference's 19.
