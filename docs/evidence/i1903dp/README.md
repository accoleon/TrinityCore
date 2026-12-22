# i1903dp - Restoration Shaman talents and passives against DB2 and the reference healer (item 1903)

Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, source 3 (`ref-facts.py`, output `ref-facts.txt`). Ours before the change: the i1903dj
telemetry (`RAW-WINDOWS.md`). No fight was run on this build: every "change" row is verified by code, DB2, build and boot only.
`passives.check` (output `passives-check.txt`) is the offline check. `fight-check.py` reads the next fight run's telemetry; on the
i1903dj telemetry all of its lines fail (`fight-check-before.txt`).

## Known defects

| spell | DB2 / retail | ours did | change |
|---|---|---|---|
| Ascendance 114052, Healing Wave 77472 critical | text only ("always critical heals"), no effect; reference 20 of 21 inside Ascendance, 82 of 165 outside | normal critical chance | `spell_sha_healing_wave`: critical chance 100 while the shaman has 114052, copies included |
| Ascendance's extra Healing Wave as a proc source | Resurgence 16196 and Ancestral Awakening 382309 have CAN_PROC_FROM_PROCS | `Aura::GetProcEffectMask` lets both proc from a triggered spell, so by code the reported defect does not exist | none for the procs |
| the same copy's heal, and Whirling Water 453407's | 50% effectiveness; reference copies at a median 0.41 of the larger heal | overrode base points, which are 0 in 77472 (its heal is all coefficient): copies healed at about 100% | the copies pass `ShamanCastEffectiveness`, applied in `spell_sha_healing_wave`. This lowers our healing |
| Primal Tide Core's Riptide and Deeply Rooted Elements 378270 | reference: two Ascendances start 0 ms after an extra Riptide and 22 and 31 ms after the cast (two others are ambiguous: both within 19 ms) | AttributesMask 0: never rolls | AttributesMask 2; the script keeps Lava Burst and Stormstrike to the shaman's own casts |
| Primal Tide Core 382045 cadence | DB2 effect 0 is 4; reference extras come 5 casts apart (20 of 27 gaps), else 6 or 7, never fewer | every 4th cast, and the count restarted when no ally was eligible | the cast after the 4th applies it, and the count is kept. DB2's number alone would read as every 4th: the log decides |

## Found by the audit

| spell | DB2 / retail | ours did | change |
|---|---|---|---|
| Healing Tide Totem 108280 | effect 1 pulses every 2 s, hasted, first at once; reference: 5 allies per pulse and a partial pulse at the end | nothing cast 114942: 114 casts in i1903dj, 0 heals | `spell_sha_healing_tide_totem`: the totem casts 114942 every period; the unfinished period heals at its share |
| Critical healing: Earth Shield 379 / 204290, Earthliving 382024, Spouting Spirits 462384, Tidewaters 462425 | reference criticals 130/298, 1318/3163, 5/21, 61/152 | never critical (defense type none) | DmgClass magic in `LoadSpellInfoCorrections`. Ancestral Awakening 382311 is CANT_CRIT (0/161), left alone |
| White Water 462587 / SPELL_AURA_MOD_CRITICAL_HEALING_AMOUNT | "215% instead of the usual 200%"; reference critical is 2.196 x = 1 + 1.15 x 1.04 (1.04 fits Might of the Mountain; the healer's race is not in the cached pages) | multiplied the whole heal (2.39 x); totem heals got 2.0 x | `Unit::SpellCriticalHealingBonus` raises the added part only, and a totem uses its owner's auras. Core change: applies to every healer with such an aura |
| Healing Rain 73921 from a Surging Totem | cast by the shaman; Earth Shield +20% and Earthsurge +15% apply | cast by the totem, so neither applied | the shaman casts it at the totem |
| Totem heals 52042, 1267745, 114942, 458357 | Earth Shield's +20% applies, Earthliving's +15% does not. Read from 52042/1267745; 114942 and 458357 follow by the same class mask | caster is the totem: not applied | `ApplyEarthShieldToTotemHeal` in their scripts |
| Tidecaller's Guard 457481 (Supportive Imbuements 445033) | enchants the shield (457493, enchant 7528, equip aura 457496: healing +2%, stream totems +3 s, both x1.2 by Enhanced Imbues); reference stream totems last about 21.6 s | dummy aura only | `spell_sha_tidecallers_guard` casts the enchant on the shield |
| Whirling Earth 453406 | Earthliving at 150% | scaled an amount that is 0 | `spell_sha_earthliving_heal` scales the calculated tick |
| Poison Cleansing Totem 383013 | removes all Poison effects from one ally every 1.5 s | the totem had no spell; 403922 unscripted | creature 5923 carries 383014; `spell_sha_poison_cleansing_totem` casts the dispel 383015 on one poisoned group member. Poison effects only: Toxic Spores was not tested |
| Jet Stream 462817 | Wind Rush speed +10% and "removes snares" | speed only (core modifier) | the Wind Rush area trigger removes movement-impairing auras |

## Checked, no change

| spell | why |
|---|---|
| Surging Totem 455630 | e2, e4-e8 are core spell modifiers; e0, e1, e3 are tooltip values |
| Oversized Totems 445026 | radius +15% by core modifier; e2-e4 are other totems |
| Imbuement Mastery 445028 | e2 (Earthliving +3 s) by core; the rest is Enhancement |
| Supportive Imbuements 445033 | e0/e1 are Flametongue; the Restoration part is Tidecaller's Guard above |
| Splitstream 445035 | e2 (30%) scripted, e1 (Healing Tide +25%) by core; e0 is Enhancement |
| Earthsurge 455590 | e2 raises 382024 effect 1 by core; e0/e1 are Enhancement |
| Totemic Momentum 1260644 | e2 (-3 s charge recovery) by core; e0/e1 are Enhancement |
| Restoration Shaman 137039 / 462110 / 1256945 | core class-mask modifiers / threat modifier of 0% / player-versus-player only |
| Spiritwalker's Grace 79206 | cast while walking by core auras; e7 is a periodic dummy with no value |
| Deluge 200076 | scripted (`spell_sha_deluge`, marker 200075) |
| Spouting Spirits 462383 | e0 by core, e1/e2 scripted; only its criticals were wrong (above). "Reduced beyond 5 targets" has no effect in a party of five |
| Enhanced Imbues 462796 | Earthliving +20% and 457496 +20% by core; the rest is Enhancement and Elemental |
| Quickstream 1253099 | period -13% on 5672 / 1267765 by core |
| Therazane's Resilience 1217622 | Earth Shield +15% by core; the shield keeps its charges |
| Totemic Focus 382201 | durations +3 s and radius +15% by core |
| Earth Shield 379 amount | reference heals are larger mainly where Earthliving is on the target (+15%); without it they are within about 13% of ours at equal health |

Not covered: "Healing reduced beyond 5 targets" of Healing Tide Totem is not applied (matters only in groups larger than five).
