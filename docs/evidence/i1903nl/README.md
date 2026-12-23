# Why the packs of Den of Nalorakk stay smaller than the reference's (i1903nl)

Offline work over the recorded keys of i1903nb (nb) and i1903mj (mj): five +20 and three +24 each; reference Warcraft Logs nMqTCFLx9XH31vG6#14. No party ran on the changed code.
Readers in `readers/`, output in `tables/`, raw paths in `RAW-WINDOWS.md`.

## Reasons (`tables/causes.txt`)

Creature-seconds of the reference's gather fought outside the first decision, nb:

| reason | +20 | +24 |
|---|---|---|
| more than 11 creatures with the fight before (`OVERLAP_MAX_CREATURES`) | 2581 | 1455 |
| two party-wide casts meet (`PartySpikesMeet`) | 1847 | 396 |
| projection, a damage dealer | 106 (+308 beside a fight) | 1675 (+823) |
| projection, the tank | 76 | 341 |
| projection, the healer | 0 | 161 |
| fought before the gather was asked for | 351 | 237 |

Within one decision, while another of its creatures is struck: struck 20407 (+20) and 11252 (+24); dead already 7022 and 4165; not drawn yet 2723 and 825; in the fight but not struck 400 and 219.
Planned smaller is the main loss at both levels. Ranged creatures standing apart and dealers starting early are small: before the stand the dealers do 5 % (+20) and 3 % (+24) of the damage of its first 90 s.

## Projection (`tables/fitnew.txt`, `size.txt`, `hazard.txt`)

224 fights of both sets, 18 with a death. New: the corrected rows with the constants 1.0 and 8.0.

| | expected deaths | Brier |
|---|---|---|
| base | 41.4 | 0.082 |
| new | 22.0 | 0.066 |

| chance | base: gathers, expected, seen | new: gathers, expected, seen |
|---|---|---|
| 0-0.1 | 93, 2.3, 1 | 140, 4.5, 3 |
| 0.1-0.2 | 42, 6.1, 2 | 54, 8.0, 6 |
| 0.2-0.3 | 34, 8.5, 2 | 18, 4.2, 4 |
| 0.3-0.4 | 26, 8.8, 4 | 5, 1.7, 2 |
| 0.4 and more | 29, 15.8, 9 | 7, 3.5, 3 |

The corrections are fitted on the same fights they are scored on. Fitted on one set and tried on the other they beat the base on nb and are level with it on mj.
The real kill time is 1.01 (+20) and 0.91 (+24) of the projected (median). The new projection still expects too few deaths for 12 and more creatures at +24: 6 fights, 4 with a death, 2.6 expected.
So the limits 0.40 and 0.32 became 0.25 and 0.20: about the same danger on the corrected scale, not a looser limit.

Enemy healing (`tables/heals-*.txt`, `heal-lands.txt`): the casts were walked already, one in ten finishing although answered; recorded 22 finished Healing Breezes of about 260 begun. What was short is the
gain: `HEAL_LANDS` 0.55, while every finished heal reached all creatures in the fight. Projected 296 M over both sets, recorded 503 M; without the factor about 540 M (scaled, not projected again).
By level it stays uneven: +20 205 M projected and 473 M recorded, +24 91 M and 30 M.

## Before and after (`tables/keysim.txt`)

| set | creatures a gather | gathers a key | trash fight, s a key | 8 and more alive | expected deaths a key |
|---|---|---|---|---|---|
| nb +20 | 7.0 -> 9.0 | 11.6 -> 9.0 | 731 -> 620 | 40 -> 65 % | 1.31 -> 1.26 |
| nb +24 | 4.9 -> 5.7 | 12.0 -> 10.3 | 834 -> 769 | 31 -> 49 % | 1.90 -> 1.91 |
| mj +20 | 7.1 -> 9.2 | 11.2 -> 8.6 | 689 -> 577 | 46 -> 67 % | 1.37 -> 1.29 |
| mj +24 | 5.2 -> 6.3 | 7.3 -> 6.0 | 485 -> 423 | 23 -> 37 % | 1.26 -> 1.18 |

A model replay, both sides on the corrected projection. It counts creatures alive, not struck, and its base side is above the recorded share (22 to 31 % at +20, `tables/windows.txt`), so read the difference and not the level.
It leaves out the walk between pulls, the enemies' casts and healing, `NextBeside`, bosses, and 9 mj and 8 nb decisions whose packs could not be rebuilt. The replayed chance is off the stored one by 0.05 (median), nine of ten within 0.17.
