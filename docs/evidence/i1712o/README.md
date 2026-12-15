# Item 1712: Retribution Dawnlight and Shadow priest on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712o`, base bots bf33e5875b. Each wave is three concurrent raids (vNkX twice + YrXcwT3CxzbGtPQg#6, `worldstate 31740 5`),
composed by `mkwave.py` with two-letter suffixes; each wave's bots were logged out (`park-*.stage`) before the next restart.
`Bot.Debug.SpellHits = 1` and `Logger.spells.priest=2,Server` in the slice configs only.

| wave | build | pulls |
|---|---|---|
| before | bf33e5875b | 1 2 3 |
| after | 6c2babb391 (Dawnlight targeting/extension, Tentacle Slam) | 4 5 6 |
| final | 2c8477effb (+ Psychic Link, spell area check, Divine Toll Holy only) | 7 8 9 |
| final2 | e5f589a2ce (+ extension tick cap, Psychic Link target filter) | 10 11 12; Nek'zali 13 14 |

`pulls.txt`, `shadow-abilities.txt`, `ret-abilities.txt` (before vs final2), telemetry per pull `*-enc*.txt/json`
(`telemetry encounter N --ref`), retail Shadow events `retail-shadow-events.json`, `retail-shadow-tentacle-events.json`
(`wcl-ref events 3421`), `final.check` / `final.check.out`.

## Shadow (retail Priest-Shadow#8, 185.1 k/s)

| ability | retail /min, per hit | before | final2 | cause / fix |
|---|---|---|---|---|
| Tentacle Slam 1227621 | 10.5/min, 65k (11.4 k/s) | none | 8.3/min, 41.2k (5.7 k/s) | 1227280's effects are dummies; nothing cast 1227621 or applied Vampiric Touch. Script: slam 0.9 s after the cast, damage at the target, Vampiric Touch to up to 6 enemies within 8 yd, those without it first |
| Vampiric Touch 34914 | 95.5/min | 24.0/min (3.0 k/s) | 48.5/min (5.9 k/s) | same (retail: 0.4 hard casts/min, applied by the slam) |
| Shadow Word: Pain 589 (Misery) | 144.6/min | 40.4/min | 87.0/min | same |
| Shadowy Apparition 413231 | 64.4/min, 10.2k | 21.1/min, 9.6k | 53.8/min, 9.5k | same (one per Vampiric Touch target) |
| Shadeburst 1231479 | 83.5/min | 40.6/min | 102.7/min | same |
| Psychic Link 199486 | 109/min, 6.5k (11.8 k/s) | none | 57.5/min, 13.0k (12.4 k/s) | 199484 had no script. Linking spells = SimulationCraft's trigger_psychic_link callers; the damage strikes the other Vampiric Touch targets |
| Mind Flay 15407 | 10.5 casts/min | 1.0 | 0 | not fixed: the rotation casts Shadow Word: Madness 25.5/min (retail 9.0) |

Shadow per player: before 93.2 k/s, after 122.7, final 151.3 (Psychic Link struck every enemy, linked target included), final2 137.1.

## Retribution (retail #5 / #6, 277 / 218 k/s)

| ability | retail | before | final2 | cause / fix |
|---|---|---|---|---|
| Dawnlight 431380 | 52.8 / 47.2 ticks/min; each Wake of Ashes: one on each twin, third charge spent | 23.0/min, 8.6 k/s | 32.9/min, 11.8 k/s | (1) the 900 ms proc cooldown made it one charge per spender, always on the spender's first target: Brardulbb's Dawnlight was on Vexhul only, 17-21 s gaps; now an enemy in the spender's area without the paladin's Dawnlight, else the target's Dawnlight is extended by 8 s (SimulationCraft DOT_EXTEND). (2) Final Verdict's event on the paladin spent a charge on a self heal 431381 (5 in the before wave); refused for harmful spenders. (3) An extension raised the maximum duration only to the new remaining time, and an effect ticks maximum duration / period times, so extended Dawnlights (also Endless Gleam's) outlived their last tick; the maximum now grows by the extension. (4) Divine Toll gave Retribution charges; the talent names Divine Toll for Holy only |

Retribution per player (12 per wave, Templar included): before 139.2, after 139.1, final 138.0, final2 132.9 (final2 pulls 10/11: 5 Retribution deaths).
Herald of the Sun players alive through the pull: before 139.0 (10), final 143.1 (9).

## Open

- Retribution Holy Power: retail Hammer of Wrath casts twice per cast (2 resource gains 0.3 s apart, 4 hits on 2 targets; casts 4.1/min, hits 14.2/min), ours once (7.5 hits/min). The source is not identified (Second Sunrise is 15 % at 30 %; Divine Resonance 3 per fight).
- Shadow: Mind Flay 0 vs 10.5 casts/min with Shadow Word: Madness 25.5 vs 9.0 casts/min (insanity spent 2.8x retail's); Vampiric Touch ticks 48.5 vs 95.5/min.

## Pulls

| enc | wave | kill s | raid k/s | vs vNkX | Ret mean | deaths |
|---|---|---|---|---|---|---|
| 1 | before | 225.8 | 2430.1 | 0.71 | 131.1 | 0 |
| 2 | before | 233.2 | 2352.6 | 0.69 | 133.1 | 0 |
| 3 | before | 227.9 | 2407.2 | 0.70 | 153.4 | 1 |
| 4 | after | 221.3 | 2478.7 | 0.73 | 140.2 | 0 |
| 5 | after | 224.0 | 2449.6 | 0.72 | 121.2 | 2 |
| 6 | after | 213.7 | 2567.6 | 0.75 | 156.6 | 0 |
| 7 | final | 220.4 | 2489.3 | 0.73 | 123.2 | 0 |
| 8 | final | 219.7 | 2497.3 | 0.73 | 136.0 | 2 |
| 9 | final | 213.6 | 2568.4 | 0.75 | 155.2 | 0 |
| 10 | final2 | 230.1 | 2383.7 | 0.70 | 126.0 | 2 |
| 11 | final2 | 221.2 | 2479.6 | 0.73 | 136.9 | 4 |
| 12 | final2 | 222.8 | 2462.1 | 0.72 | 136.1 | 0 |

Nek'zali (YrXcwT3CxzbGtPQg#1, 156.1 s, 2042.5 k/s): enc 13 143.5 s, 2153.2 k/s, 1.05; enc 14 137.7 s, 2243.3 k/s, 1.10.
