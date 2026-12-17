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

## Open: the bots stay in the slick

after3 enc 20, Dalithgd (Vexhul's tank): Noxious Slick ticks 169.3-185.5 s (34 ticks to 260 s); `hazard ground`
Submerge rows at 177.8 and 186.1 s at (675, 2) with no escape move, until the `stand` order (order 427, cleave spot)
moves it at 187.8 s. Vexhul is away in the centre hole for Vile Flood (`still_home 257361` in the guide). Victims per
pull 10-21 against retail's 1-7. Not fixed in this run.
