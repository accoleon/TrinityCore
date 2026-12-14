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
- wave 3 (7bae9a9deb, Keeper skips the raid Rejuvenation upkeep): wave3/keeper.txt.
keeper.py = per-ability raw k/s against the reference row, casts per minute, every healer's raw/effective ratio (from rawheal.py);
ourabil.py = Breltok's full ability table per copy (breltok-abilities.txt).
