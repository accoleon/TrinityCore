# Run 52: Hellcaller Affliction and Conduit of the Celestials Windwalker, hero-tree nodes on the core

Talent diff of the default builds (old most-common loadout -> best-median loadout group): `talent-diff.txt` (`scripts/diff.py`).
Warcraft Logs Nek'zali raid finder ability shares of 6 players per hero tree: `wcl-breakdown.txt` (`scripts/wclbreak.py`; the
"Wither 445468" group of a Hellcaller holds the ticks 445474, Blackened Soul 445736 and the direct hit: in a sampled table
Blackened Soul is 3.20 M beside 3.93 M of ticks).

Stage: `dummy.stage` (two Hellcaller and one Soul Harvester Affliction on Raider's Training Dummy 850249, two Conduit and one
Shado-Pan Windwalker on 850244, one Conduit Windwalker by Training Dummy 850245 with two more dummies within 9 yd). The stage's
`.bots target ... victim spawn` lines were re-sent from the console after staging, and again after the second boot (the
Windwalkers' first fight evaded).

## Windows (180 s from the first dummy hit, `scripts/dummy_mix.py`; bot damage only, pets not counted)

| bot | build | window 1 | window 2 | window 3 (second boot) |
|---|---|---|---|---|
| Joelcz | Affliction Hellcaller | 86404 | 87583 | - |
| Joeldz | Affliction Hellcaller | 90110 | 85419 | - |
| Joelez | Affliction Soul Harvester (same time) | 81318 | 84680 | - |
| Anderscz | Windwalker Conduit | 61258 | 53571 | 59804 |
| Andersdz | Windwalker Conduit | 48870 | 53033 | 51718 |
| Andersfz | Windwalker Shado-Pan (same time) | 62075 | 65195 | 67018 |
| Andersez | Windwalker Conduit, three dummies | 72359 | 69585 | 48250 |

Windows 1-2 ran on commit a854b787e2 (Hellcaller scripts, Heart of the Jade Serpent); window 3 on e25782c135 (Invoke Xuen
before Celestial Conduit). All Affliction bots out-damage run 50 because Dark Harvest 1257065 was cast this time (strike_hazard
refused it 10 times, not 34): 21-28% of every Affliction bot's damage against 3.6% on Warcraft Logs.

## Hellcaller nodes

| node | DB2 | before this run | now |
|---|---|---|---|
| Wither 445465 / 445468 / 445474 | replaces Corruption; 445474 CumulativeAura 99, SuppressPointsStacking | implemented (override, ticks) | a refreshed Wither keeps its stacks (`spell_warl_wither_refresh`) |
| Blackened Soul 440043 | UA adds 1 Wither stack; a stack gain may collapse: 445731 every 1 s deals 445736 until 1 stack | missing (no 445736 hit in run 50) | fixed: `spell_warl_blackened_soul_unstable_affliction`, `spell_warl_blackened_soul_collapse`; 23% collapse chance (SimulationCraft, not in DB2) |
| Malevolence 430014 / 442726 / 446285 | +6 Wither stacks and 446285 on every Wither host; +1 stack per UA while up; 8% haste | buff only (3 casts, no damage in run 50) | fixed: `spell_warl_malevolence` (446285 3 hits per window, 54.6k per hit; Warcraft Logs 61.5k) |
| Seeds of Their Demise 440055 | collapse at 8 stacks or host <= 20% health | missing | fixed: checked on every stack gain and Wither tick |
| Mark of Xavius 440046 | Agony +30%, Wither +25% (spell modifiers); Blackened Soul +2% per Wither stack (dummy) | modifiers implemented | per-stack bonus fixed in `spell_warl_blackened_soul_damage` |
| Alzzin's Iniquity 1266803 | label modifiers: Malevolence haste +4, stacks +2 | implemented by label | read through `ApplyEffectModifiers` (9-stack collapses after Malevolence in the log) |
| Devil Fruit 1266805 | Wither periodic damage, RPPM 1.0 (haste): Malevolence for 8 s | missing (dummy aura) | fixed: `spell_warl_devil_fruit` (14 grants over two bots in about 5 min) |
| Through the Felvine 1266799 | UA +8%, Seed of Corruption +4% (masks); doubled during Malevolence (442726 EFFECT_3 label) | implemented by modifiers | unchanged |
| Xalan's Cruelty 440040, Xalan's Ferocity 440044 | school damage and crit modifiers | implemented by modifiers | unchanged |
| Hatefury Rituals 440048 | label 3445: Wither periodic +30%, duration -15% | implemented by label | unchanged |
| Mark of Peroth'arn 440045 | crit damage by label (Blackened Soul +25% shown by `.bots dmgmods Joelcz 445736`) | implemented | unchanged |
| Curse of the Satyr 440057, Zevrim's Resilience 440065 | utility | not measured | unchanged |
| spec tree: Shadow Bolt with Improved Shadow Bolt and Sacrolash's Dark Strike instead of Drain Soul; Foul Mouth, Blight of Tongues, Frequent Traveler, Frequent Donor | Warcraft Logs Hellcaller players cast Shadow Bolt (5.2%) and no Drain Soul | Shadow Bolt 686 cast | unchanged |

Hellcaller shares now against Warcraft Logs: Wither ticks 10.0-11.1% (retail about 8.7%), Blackened Soul 6.7-8.5% (retail about
7.1%), Malevolence 1.0-1.4% (retail 0.7%); Blackened Soul / Wither ticks = 0.82 on the bots and 0.82 in the sampled log.

## Conduit of the Celestials nodes (Windwalker)

| node | before this run | now |
|---|---|---|
| Celestial Conduit 1248989 (Windwalker keystone) | broken: its proc (ProcTypeMask2 cast, any spell) kept the override 1248992 (123904 -> 443028) up, so Invoke Xuen was never cast | fixed: `spell_monk_celestial_conduit_talent` (window 3: 123904 cast, then 443028 and 443591) |
| Celestial Conduit 443028 / 443038 | implemented (Mistweaver scripts) | unchanged; 2-4% of the damage |
| Unity Within 443589 / 443591 | implemented | unchanged |
| Heart of the Jade Serpent 443294 / 443421 | Mistweaver only (Thunder Focus Tea) | fixed for Windwalker: Strike of the Windlord and Whirling Dragon Punch call it for 443421's own duration |
| Yu'lon's Avatar 1262667 | Mistweaver only (Vivify / Sheilun's Gift) | fixed for Windwalker: every Zenith 1249625 cast, 4 s at 100% |
| Flowing Wisdom 1262672 | implemented (443421 EFFECT_7) | unchanged |
| Courage of the White Tiger 443087 / 457917 | implemented (Tiger Palm chance; 18 claws per window) | unchanged |
| Strength of the Black Ox 443110 | Mistweaver effect only (443112 Enveloping Mist cast time) | missing for Windwalker: the next Blackout Kick's Teachings refund and Niuzao's stomp 443127 (0.4% on Warcraft Logs) |
| Xuen's Bond 392986 | spell modifiers (damage +30%, cooldown -30 s) | unchanged; Xuen's damage is not in the bot windows |
| Temple Training 442743 | spell modifiers (Fists of Fury, Spinning Crane Kick +30%) | unchanged |
| Path of the Falling Star 1273154 | implemented (+40% at 4 targets in the log) | unchanged |
| Inner Compass 443571, Chi-Ji's Swiftness 443566, Niuzao's Protection 442747 | stat / utility | unchanged |
| spec tree: Harmonic Combo 1250041 (Fists of Fury -1 Chi, -10% damage), Communion With Wind, Singularly Focused Jade, Jadefire Stomp, Drinking Horn Cover, Tigereye Brew entry 1261844 | modifiers | unchanged |

Whirling Dragon Punch 152175 is talented in both Windwalker builds and was never cast in any window (no cast, no refusal,
`.bots aura Anderscz 196742`: absent), so the Heart of the Jade Serpent calls from it never happen; Warcraft Logs Conduit
players get 3.9% from it.
