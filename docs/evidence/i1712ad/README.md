# Item 1712 slice i1712ad: Stir the Depths' travelling waves 1292807 (Twin Fangs 3421, raid finder)

Reference vNkXcCVTYx2p8BZD#1. Waves of concurrent copies of docs/reference/wcl/3421-raid-finder-twin-fangs.stage (mkwave.py):
- before (base bf1cc93e6f): Twin Fangs pulls 1-3, before-enc{1,2,3}
- after (f82ff23d6a, the waves): Twin Fangs pulls 4-6, after-enc{4,5,6}; Nek'zali pulls 7-8 in the same wave, after-nekzali-enc{7,8}
- waves.check: the after boot's check file (observe i1712ad check --since-boot)
Raw windows: RAW-WINDOWS.md.

## The reconstructed wave

| fact | value | source |
|---|---|---|
| creating spell | 1289521 Stir the Depths, 60 s, SPELL_EFFECT_CREATE_AREATRIGGER (179) EffectMiscValue 42316, target DEST_DEST (87) | DB2 (`wowdb2 spell 1289521`) |
| the damage | 1292807: periodic damage every 1 s, duration -1 (held while inside), 15 base points | DB2 (`wowdb2 spell 1292807`) |
| Eternal Venom | one 1290336 stack per entry, applied with the 1292807 debuff (all 32 reference applies match an Eternal Venom apply within 0.02 s); a player who stays in takes the 1 s ticks and no further stack (Mage-Frost#18 stayed 7 s, 7 ticks, one stack) | wcl-ref events 1292807,1290336 on vNkX#1 |
| timing | first player struck 15.2-18.8 s after the Stir the Depths cast, the last 62-67 s after it (six stored raid finder references, 22 Stir casts) | wcl-stir-hits.txt (archive) |
| count | 16-43 entries per Stir across a 25-player raid (median about 30); 32 applies, 21 damage ticks in vNkX#1 | wcl-stir-hits.txt |
| path and speed | hits at 57-77 yd from the venom hole at the centre of the platform ring (605, 2); within one log the players farther from the centre are struck later: (669.4, 3.2) at +18.4 s to (678.0, 4.2) at +19.9 s, the south-west group (579, -54) at +18.8 s to (566, -48) at +24.9 s; 5-7 yd/s outward from the centre | WCL damage events with includeResources (target position), wcl-stir-positions.json |
| shape | rolling mounds of venom about 8 yd wide sliding across the platform among the raid | raid finder video venomous-abyss-lfr-wing1 at 574-580 s (lfr-wing1-t574-580-waves.jpg); Icy Veins: "Waves will slowly travel from one side of the arena to the other" |

Implemented (proposed from the above; there is no sniff): from the end of the 6 s channel, every 2 s for 25 emissions (the 60 s of 1289521),
two waves (areatrigger 42316, a 4 yd sphere) rise at the venom hole (605, 2) and roll outward on random bearings at 5.5 yd/s for 100 yd
(18.2 s). Entering one casts 1292807 (template action, removed on leaving) and one Eternal Venom stack (at_venomous_abyss_ground);
the waves go when the encounter stops. Ours: the first wave entry 15.0 s after the cast (73.5 s against the cast at 58.5 s).

## Per pull (telemetry encounter N --ref; ratio = ours k/s / reference k/s)

| pull | kill s | raid k/s (ratio) | Eternal Venom tick 1290480 | 1292806 raid pulse | 1292807 wave | wave entries | deaths |
|---|---|---|---|---|---|---|---|
| before 1 | 203.2 | 2699.5 (0.79) | 61.4/160.8 = 0.38 | 31.1/45.9 = 0.68 | 0/5.1 missing | 0 | 0 |
| before 2 | 193.8 | 2830.7 (0.83) | 60.6/160.8 = 0.38 | 33.7/45.9 = 0.73 | 0/5.1 missing | 0 | 0 |
| before 3 | 191.0 | 2872.7 (0.84) | 60.9/160.8 = 0.38 | 32.8/45.9 = 0.72 | 0/5.1 missing | 0 | 0 |
| after 4 | 197.1 | 2783.6 (0.81) | 89.9/160.8 = 0.56 | 31.3/45.9 = 0.68 | 0.5/5.1 = 0.09 | 73 | 0 |
| after 5 | 200.3 | 2739.0 (0.80) | 93.7/160.8 = 0.58 | 36.3/45.9 = 0.79 | 0.3/5.1 = 0.07 | 32 | 0 |
| after 6 | 204.8 | 2678.5 (0.78) | 87.6/160.8 = 0.54 | 30.7/45.9 = 0.67 | 2.4/5.1 = 0.48 | 72 | 0 |

Median before / after: kill 193.8 / 200.3 s, raid 2830.7 / 2739.0 k/s, Eternal Venom tick 0.38 / 0.56 (worst 0.38 / 0.54).
Bots step out of a wave after it reaches them (136 `hazard avoid` events on 1289521 over pulls 4-6, a ring spot 8.3 yd away on average),
mostly before the first 1 s tick: 1292807 ticks 2, 2, 12 against 21 in the reference.

The Eternal Venom tick stays under 0.75: the tick hits (one per bearer-second) match the reference (3108, 3028, 3247 against 3072 in
160 s), the damage per hit is 0.68 of it (fewer stacks on each bearer at a time).
