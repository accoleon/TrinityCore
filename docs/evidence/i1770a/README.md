# i1770a: Latent Cultist (1288554) hits on damage dealers, Nek'zali raid finder

Slice i1770a at bots 73e9d6581b (the slice's base; no code change). Five concurrent raid finder raids from
`nekzali-x5.stage` (`stage-library compose` of `docs/reference/wcl/3470-raid-finder-nekzali.stage` five times),
`finder 3316`; slice bots.conf Bot.Raid.Enabled=1, Bot.Raid.PartiesPerWing=5, Bot.Stage.SkipFinderItemLevel=1,
Bot.Debug.CombatMetrics=1, Bot.Debug.SpellHits=1.

## Result: inside the reference spread, no code change

Damage dealer = spec role `dps` (`encounter_player.role`; the two Holy Paladins seated as damage are healers by
spec, as in the reference count). `latent.py` (`before-summary.txt`, per hit `before-hit-rows.txt`):

| pull | kill s | hits on dps | per min | (queued-role dps) | 42081 / 42390 | deaths |
|---|---|---|---|---|---|---|
| enc1 | 143.1 | 30 | 12.6 | 32 | 1 / 29 | 0 |
| enc2 | 140.9 | 10 | 4.3 | 11 | 2 / 8 | 0 |
| enc3 | 143.8 | 45 | 18.8 | 47 | 4 / 41 | 0 |
| enc4 | 137.8 | 9 | 3.9 | 10 | 3 / 6 | 0 |
| enc5 | 139.2 | 64 | 27.6 | 73 | 1 / 63 | 0 |

Reference (`refs.py` over `wcl-ref events` of the 8 stored raid finder kills, damage events of 1288554 whose
target spec is not a tank or healer spec, `reference-dd-hits.txt`): 10-180 hits on damage dealers per kill (median
89.5), 4.4-53.8 per minute of kill (median 26.9). The default reference YrXcwT3CxzbGtPQg#1: 53 in 156.1 s (20.4/min).

i1748c before set: 19-31 per pull over 195.6-235.6 s kills (about 5-9.5 per minute); refusal-on 8-114.

All five pulls sit at or under the reference median per minute; enc2 and enc4 are a little under the lowest
reference kill (4.3 and 3.9 vs 4.4 per minute) - fewer hits, the opposite direction of the item's rise.
`telemetry encounter N --ref` damage of 1288554 vs the reference 47.9 k/s: 0.53, 0.20, 0.72, 0.17, 1.22.

## Where the hits are (positions)

- 42390 (the orbiting spirit's area) carries 147 of 158 hits; 42081 (the 5 s rise spot) 11.
- The hits cluster where the Echo of Jawae adds are fought: the tanks and melee stand ~47-50 yd from the well
  (Nek'zali's home 205.8, -0.2), at (202..214, +-41..50), and the spirits orbit at 40-47 yd with a 6 yd area,
  so a spirit's pass crosses the melee/tank pile on the add. enc5 90-100 s: six melee at (204.6, -47.4) under a
  `soak` claim, then a ranged pile at (205, -41.3), take 1-3 ticks each as a spirit passes; enc5 100-105 s the
  melee cross the ring on the way back to Nek'zali (`Combat.avoid.hazard` what=cross).
- Time in pull: the 90-120 s bin (the Echo of Jawae add) holds 23 / 0 / 30 / 0 / 46 of the per-pull hits.

## Walk-out

Every pull: `walk_out_landed` at 34.0 s (spot_yd 1.4-5.5), `walk_out_end` why=echoes_landed landed=true. The two
`prev_active_type=5` walk-out moves (enc4, enc5) are the walk's first order at 28.0-28.1 s (it starts from the
tank's chase), no mid-walk replacement.

## Kill time

137.8-143.8 s, under the reference band 156.1-195.2 s ("faster than the reference") on every pull; the i1748c
pulls were 195.6-235.6 s. Not traced here (outside this item).
