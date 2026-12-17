# i1847a: The Twin Fangs (3421) raid finder, the Submerge

Slice i1847a, base `cb485f7557` (bots tip). Raw windows: `RAW-WINDOWS.md`. Scripts: `scripts/`.

## Retail (10 raid finder fights of docs/evidence/i1712/wcl-submerge, all past 190 s)

`scripts/submerge_damage.py` (DamageTaken + Deaths, friendlies, 158-190 s) -> `retail-window.json`;
`scripts/positions.py` (the same with positions, Noxious Slick 1309471 debuff events, enemy casts) was read for the
positions; `scripts/summarize_retail.py`, `scripts/slick.py`, `scripts/pos_an.py` print them.

- No player takes damage from Submerge 1308556 in any fight (0 rows; 4 fights also checked with every event type in
  i1712). Players stand at server x 640-684, y -22..22 (corner 0, Warcraft Logs x = y, y = x) through 162.5 s.
- The first Noxious Slick debuff lands at 168.35-169.03 s (per fight 168.68, 168.47, 168.39, 169.03, 168.42, 168.63,
  168.69, 168.43, 168.35, 168.84), on two or three players at the same instant in 4 fights, before the Vile Flood
  begincast (168.46-168.56): the slick forms under players standing still, ~5.8 s after the energy fills; it strikes
  nobody at the cast.
- Noxious Slick ticks 30-40 k; 162.5-190 s per raid member: median 6903, mean 7534, range 0-20190; victims 1-7 per
  fight; 1 death to it (qJghbZf3FC26KWny#20, 178.19 s). Deaths in the window are Vile Flood, Sanguine Storm, Eternal
  Venom and Toxic Fumes.

## Ours against retail, and the change

| | retail | bots tip | change |
|---|---|---|---|
| Submerge impact damage | none | 16 impacts (6 yd) at 162.5 s strike every player inside: 70759 average, 185984 largest hit (i1782c), 169-214 k here | `spell_twin_fangs_submerge` clears effect 0's targets |
| Noxious Slick forms | ~168.3 s, under standing players | at 162.5 s with the impact | effect 1's areatrigger prevented at launch; `FormSlicks` lays 44108 at the impact points 5.8 s after the submerge |
| A dead twin's slick aura | - | keeps ticking after the twin dies and its areas are removed (after1 enc 6, 8, 10: 9/33/57 ticks, 0.35/1.19/2.20 M) | `JustDied` removes the twin's own Noxious Slick from the players; `at_venomous_abyss_ground` takes back what an encounter-bound area laid once its caster is dead |
| Area, telegraph, tick | 6 yd, slick ticks 30-40 k | 6 yd, slick ticks 33.5 k base, 35-64 k taken | unchanged |

## Sets

| set | build | stage | encounters |
|---|---|---|---|
| before | `cb485f7557` (bots tip) | `3421-raid-finder-twin-fangs.stage` --suffix ba-be | 1-5 |
| after1 | `edb718ded4` (the prevention ran OnEffectHit: the slick still formed at 162.5 s) | same, ca-ce | 6-10 |
| after2 | `c5ca1da7f1` | same, da-de | 11-15 |
| after3 | `42db48fe11` | `twin-fangs-lower-gear.stage` (damage specs on `gear provision dps mythic`, item level 292) ga-ge | 16-20 |

`<set>/submerge-window.txt`: per pull, deaths and the 162.5-190 s damage per ability, Submerge + Noxious Slick per
raid member, against retail. `<set>/encounter-N-ref.txt|json`: `telemetry i1847a encounter N --ref`.
`abilities.txt`: every ability's damage taken against the reference per set (median and range).

| set | kills (s) | deaths (all / Submerge) | Submerge+Slick per raid member, median (worst) | ratio to retail median 6903 |
|---|---|---|---|---|
| before | 176.8, 167.8, 193.3, 192.4, 166.9 | 1 / 1 (Sharglouflba, 1308556 at 162.5 s) | 225426 (359066) | 32.7 |
| after1 | 187.7, 193.2, 183.5, 185.4, 176.0 | 0 / 0 | 57733 (159190) | 8.4 |
| after2 | 169.1, 169.9, 167.9, 185.8, 175.4 | 0 / 0 | 2956 (3347) | 0.43 (3 kills by 170 s: the slick formed ~1 s before the kill) |
| after3 | 307.6, 296.3, 315.2, 298.1, 299.2 | 4 / 0 (Eternal Venom 1303196 x2, Toxic Fumes, Corrosive Spit) | 38562 (71462) | 5.6 |

## Run 2: rebased onto bots `bd0acdad1d`; bots out of the slick; lower-gear before/after

Rebase: the only conflict was `EVENT_SUBMERGE` (`SubmergeLength` from i1782c kept, `EVENT_NOXIOUS_SLICK` at
`SlickDelay` added); `bot_boss_event_cast` regenerated with compile_boss_events.py. The pull timeline keeps Submerge
1308556 at 0 ms of the Submerge phase (the anchor of the guide's raid_cooldown 9-21 s); the slick is not declared: the
walk-out from areatrigger 44108 is the hazard detector's (it reacts inside the area), no plan entry reads it.

Why the bots stayed in the slick (after3, bots-events-after3.sqlite): not `still_home` (Dalithgd has no
`still_boss_home` row). `BotEncounter::FrontShapeDetour` pinned the bot where it stood: enc 20 Dalithgd
`front_detour what=wait` toward (590.1, 63.0) every second 168.5-185.7 s at (675, 2), 34 slick ticks; enc 18
Zargomungc `end_moved_out` to its own spot (660.4, -16.5) 173.9-179.2 s, 6 ticks; enc 17/19 Dalith the same `wait`.
Fix `e14036e586`: both branches end at the nearest point out of every ground hazard and front shape that the bot
reaches without entering a front shape (`front_detour what=wait_out_of_ground|end_out_of_ground`: 33 + 32 rows in after4).

| set | build | stage | encounters | kills (s) | deaths (all / Submerge) | Submerge+Slick per raid member, median (worst) | ratio |
|---|---|---|---|---|---|---|---|
| before2 | `bd0acdad1d` (bots tip) | twin-fangs-lower-gear.stage ha-he | 21-25 | 303.8, 308.4, 339.1, 301.8, 316.2 | 15 / 7 | 237927 (300344) | 34.5 |
| after4 | `e14036e586` | same, ia-ie | 26-30 | 293.8, 307.5, 309.3, 304.2, 299.3 | 1 / 0 (Corrosive Spit) | 28732 (37918) | 4.16 |

`abilities-lower-gear.txt`: before2 against after4. No ability is worse except Sanguine Storm 1306876 (1.28 -> 3.48 k/s,
about 0.39 M -> 1.04 M a pull; retail 168.5-190 s: 0.19-2.0 M a fight, median 0.84 M).

## Open: the slick catches 7-22 bots where it forms; retail catches about 2

after4: bots with the slick applied within 0.5 s of its forming: 10, 19, 22, 22, 7 (enc 26-30); retail: 1-3 per fight
(first debuffs at 168.35-169.03 s). The bots leave it as fast as retail players (first exit 0.0-1.7 s; retail
0.1-1.0 s), so most victims take one tick, but 11-17 victims a pull against retail's 1-7.
Retail positions (positions.py: damage events with positions): 12-21 of ~23 players stand in the zone the slick
covers (x 648-692, y -20..20) at 167-168.3 s, and the slick ticks land at x 649-681, y -13..18, the zone ours covers. With
the players where ours stand, retail's slick covers about a fifth of the ground ours does: fewer impacts or a smaller
area than the script's 8 per twin with the 6 yd radius (areatrigger 44108's radius is taken from 1308556 effect 0, the
impact; the area's own size has no source). Not changed in this run: it is a change to the slick, which the review said
not to weaken; the decision is the reviewer's.
