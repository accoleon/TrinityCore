# The three bosses of Den of Nalorakk: idle time, walks and avoidable hits of the reference group

Read offline from the stored parties (`RAW-WINDOWS.md`) beside eight logged +24 runs, the reference 26968381 among them. **No party ran on this branch.** It was
built and booted, and the four touched test files pass. `readers/` made every file of `tables/`.

What the stored parties are: at The Hoardmonger five pulls of the reference group at +20 (58 s each), at Nalorakk four at +20 (62-80 s) and thirteen at +24 that
end near 19 s; no Sentinel of Winter pull of that group. The longer rows are the earlier group (Brewmaster, Restoration, Arms, Feral, Outlaw). Subtlety's idle
time (49-72 %) is of builds before its present rotation and is not read.

## Ours beside the logs, idle seconds per 100 s (`tables/table.txt`)

| | ours | logs |
|---|---|---|
| Nalorakk Arms +24 / +20 | 19.1 / 22.0 (reference group +20: 12.8) | 4.2, reference 3.2 |
| Nalorakk Feral +24, Outlaw +24 | 26.6, 16.6 | 13.4, 8.2 |
| Nalorakk Elemental +20 (4 pulls) | 27.9 | 12.2 |
| Nalorakk Blood +20 (4 pulls) | 12.2 | 6.8, reference 4.3 |
| The Hoardmonger Blood +20 (5 short pulls) | 21.7 | 8.0, reference 7.2 |
| The Hoardmonger Arms +24, reference group +20 | 10.0, 5.0 | 3.4, reference 2.4 |
| The Hoardmonger Elemental, Holy +20 | 8.9, 7.1 | 7.1, 6.5 |
| Sentinel of Winter Arms +20 | 8.6 | 1.9, reference 4.4 |
| Sentinel of Winter Feral, Outlaw +20 | 20.6, 10.8 | 13.1, 6.9 |

## Corrections

| cause | correction | replay over the stored rows |
|---|---|---|
| Fury of the War God: the charge plan's clear duty weighed a spot out of the boss's reach by its yards only; melee dealers stood 5-15 yd from Zul'jarra, out of Nalorakk's reach | such a spot costs 32 more while the member keeps half its health after a hit (`BotChargePlan.cpp`) | 78 Furies, five starts each (`fury_replay.txt`): seconds out of reach 49 to 29-30 %, hits on melee dealers 497 to 622, members at no health 1 to 0 (hit 33 % of health) and 9 to 6 (45 %), none let through |
| ranged dealers held four fifths of their reach (32 yd) from an encounter boss and left a cast for it | a party keeps no inner band, for the stand and for the hazard escape (`BotHealerReach::KeepsBand`); raids as before | Elemental at Nalorakk, 540 s: 65 moves, 42 cancelled casts, 49 s idle up to the next cast, 9.0 per 100 s (`band_replay.txt`). An upper bound. The logs' Elemental stands 11-20 yd from Nalorakk, ours 22-34 (`band.txt`) |
| Echoing Maul: the bearer left as the mark came and stood on the drop | a melee dealer in reach strikes on until the walk brings it there 1 s early (`BotHazard::CarriedMayWait`) | 0.6 s a walk for Arms and Feral, 1.0 s for Outlaw (`carry_replay.txt`); 344 of 1183 walks leave at once as before. The logs' bearers arrive about 1.5 s before (`leave.txt`) |
| Forceful Slam: the tank stopped at the edge of the impact the knockback left it on, out of reach | it takes the spot of the impact in reach of its target (`BotTankRules::SoakSpotInReach`) | the tank was out of reach in 236 of 244 soaks; the boss is 10-11 yd from the centre, so a spot exists in most (`tank_soak.txt`). Idle in a soak 0.75 s Brewmaster, 1.4 s Blood |

## Limits of the replays

- `fury_replay.cpp` runs the real planner with walks at 7 yd/s, 5 % health back a second, no defensives and no healing orders. Its base puts 497 hits on melee
  dealers where the stored fights hold 220: compare its two sides, not either with a fight. Second hits on a member but the tank rise from 71 to 94-104.
  The logs' Arms and Subtlety take about 1.45 a Fury. The cost (32) and the health kept (half) were chosen on these same 78 Furies; 48 and 64 gave more time in
  reach and more members at no health.
- The band and carry replays count the time the rule covers, not damage gained.

## Read and left as it is

- Toxic Spores: 20 ticks a minute at +24, the reference 21 (88 in its pull). The median of the logs is 10.
- Way back after Ravenous Bellow: Arms idle 1.5 s of 7, logs 0.2; it already leaps or charges. Outlaw 2.5 against 0.5, walking round the Bonespikes (`bellow.txt`).
- Glacial Torment: the logs' second and third removals are Stoneform, which the base already has. Restoration kept its own for 7.4 hits (`torment.txt`).
- Rumbling Ward 1296519 and Shoot 1246847 in the logs' boss windows come from trash carried into the boss.
- Frozen Tempest: 38 yd a walk, 3-16 s idle of 812 s for the dealers; 58 s for Restoration, not traced.

## Open

- The Hoardmonger, Blood: the walk to the guide's pile (`tank_at`, 7.0 per 100 s) and mushroom soaks (8.9), on 288 s of fight.
- The Hoardmonger, Elemental: walks to the side of the cone after a leap (3.8 per 100 s, 286 s of fight).
- Sentinel of Winter for the reference group: no stored pull.
- Nalorakk +24: the first Echoing Maul at 9 s took 104-155 % of the maximum health of Holy, Subtlety and Elemental; the base has a correction no stored party ran.

## Rows that show the corrections in a full key

`avoid.hazard` `carried_hold` then `carried_leave` (`travel_yd`, `remaining_ms`); `avoid.hazard` `block_clear` spots within reach of Nalorakk and
fewer `not_cast` `out_of_range` rows in a Fury; no `dps_spot` with reason `inside_band` and no `cancel_cast` with source `boss_band` in a party; `encounter.stand`
`tank_soak` with `target_yd` and `reach`, then `encounter.move` `tank_soak` and no `spacing.out_of_melee` until the slam lands.
