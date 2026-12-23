# Subtlety, Arms and Elemental at eight and more creatures

Logs: Den of Nalorakk +24, mplus-ref 26968381 and the other stored runs. Ours: the recorded keys of `RAW-WINDOWS.md` (build before the
Goremaw's Bite order, Nimble Flurry on Coup de Grace and Instant Poison). No key ran on the changes below. 5 s windows, equal number of
creatures struck. Readers in `readers/` need the pickle that `docs/evidence/i1903nq/readers/load.py` writes, as `/tmp/nw/no.pkl`.

## Before, k/s, without the party haste spell (`tables/terms-before.txt`)

| | 8-13 ours / logs | 14 and more ours / logs |
|---|---|---|
| Subtlety | 901 / 981 = 0.92 | 1194 / 1674 = 0.71 |
| Arms | 738 / 823 = 0.90 | 889 / 1155 = 0.77 |
| Elemental | 728 / 787 = 0.93 | 934 / 1274 = 0.73 (6 log windows of one log) |

With the 90 s cooldown up at 14-18 creatures the ratio is lowest: 0.49 Subtlety, 0.53 Arms, 0.56 Elemental together with the haste spell
(8, 16 and 15 windows of ours; `tables/state-strata.txt`).

## Ranked factors, k/s ours less logs, 8-13 creatures, no haste spell (`tables/spells-at-equal-state.txt`)

| spec, state | factor | k/s | where it stands |
|---|---|---|---|
| Subtlety, Shadow Blades up | Nimble Flurry, damage per hit | -197 | landed before, not measured in a key |
| Subtlety, Shadow Blades up | Goremaw's Bite echo | -114 | order landed before, not measured in a key |
| Subtlety, Shadow Blades up | Ancient Arts Black Powder, casts and hit | -61 | partly the Black Powder gate here |
| Elemental, Ascendance down | Earthquake, hits a minute (650 / 797) and critical share (42 / 47) | -58 | open: 14.8 casts a minute against 18.0 |
| Subtlety, Shadow Blades up | Black Powder, creatures struck | -36 | gate here |
| Arms, Avatar up | Bladestorm | -31 | open: hits |
| Subtlety, Shadow Blades down | Secret Technique, Ancient Arts, damage per hit | -22 | open: 118k against 143k plain |
| Arms, Avatar down | Dreadnaught | -20 | corrected here |
| Arms, Avatar down | Cleave, hits | -20 | open |
| Arms, Avatar up / down | Heroic Strike, casts | -19 / -8 | open |

## Corrections

The k/s are replays of the recorded hits at 8-13 creatures, or stated as an estimate. Two of them lower the damage.

| change | source of the number | k/s |
|---|---|---|
| Black Powder waits for half of the target's pack round the rogue; Secret Technique, its Bite and its Dance for a target in the pack | 18 % of ours' Black Powders struck under half of the pack (logs 2 %), 13 % of Secret Techniques (logs 3 %); `tables/area-coverage.txt` | Subtlety about +35 and +9, an upper bound: a held cast is counted at the median full cast |
| Rite of the Hash'ey: 141 rating a weapon, not 71 | no SCALES_WITH_ITEM_LEVEL attribute; SimulationCraft `spelleffect_data_t::delta`; critical share under Halazzi's Rite | estimate Subtlety +12, Arms and Elemental +5 |
| Dreadnaught takes Opportunist's damage | logs 1.28 and 1.45 at one and two stacks; class mask of 456120 effect 2 | Arms +8 |
| Opportunist spent at the Overpower's end | logs' critical over plain 2.7, 2.9, 3.3 at 0, 1, 2 stacks; ours 2.70 before, 2.91 after on dummies (21 plain hits) | estimate Arms +2 |
| Heroic Might counted once | label 2443 of 1292058 on 208086; logs 1.42, ours 1.66 in Colossus Smash; dummies 1.30-1.42 after | Arms -45 |
| Stormfury's limit of 5 holds for the elemental | existing limit, never applied to a guardian | Elemental -12 |
| Acidbrood Scourge and Void Eruption follow sqrt(8/n) | fitted to the logged hits from 9 to 27 creatures; no text names the limit | about -1 |

## Critical share

Ratings are equal: the log's Arms snapshot (1330 critical, 1178 haste) is ours (1155, 1085) with five stacks of Devastating Power (35 each)
and one Rune of Burning Haste (94). The reference's share at that rating, its stacks and its buffs is 53.1 % expected, 54.0 % logged for
Arms and 49.5 / 50.2 % for Elemental (`tables/critical-share.txt`): no per-spell bonus is missing. The reference has 10.4-12.0 stacks of
Devastating Power at eight and more creatures; the keys do not record ours. Halazzi's Rite was half its size.

## Not a rotation fault

The cooldowns fall on smaller packs: Shadow Blades on 5.9 creatures against 11, Avatar 5.6 against 10, Ascendance 6.6 against 10.6. The
best start in the 60 s after the cast would have reached 6.7, 6.4 and 7.2 (`tables/cooldown-placement.txt`): the packs are not there.
At the first stand Gelveinab casts Avatar, then the controller's escort order sends it 30 yd off the pack during Bladestorm.

## Dummies (`tables/dummies.txt`)

Single bots, map 0 and 1. Runs 3 and 4 put Subtlety and Elemental on one spot, so each struck both rings (16 and 32 creatures); run 5 is
Subtlety and Arms at 10. Run 5: Subtlety 1053 k/s, Arms 1091; Shadow Dance and Secret Technique keep the interval they had.
