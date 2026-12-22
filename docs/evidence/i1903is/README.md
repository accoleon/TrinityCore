# The dealers' damage on the first Spirit of Hunger (item 1903, slice i1903is)

Base slice/i1903ip fea55208e59. Second 0 = the tank's collapse to the stand. Reference 26582959 (+24). Six parties are counts, not rates. `GatherLearn = 0`,
`GatherMaxCreatures = 0`. "Before" is i1903ip's wave n, read with the same readers as "after".

## Task 1: what lands on the Spirit, -10 to +31 s (`members-table.txt`, `members-before.txt`, `members-after.txt`, `targets-after.txt`)

Medians of six parties, damage on the first Spirit in millions:

| | reference | before (n) | after (f) |
|---|---|---|---|
| Brewmaster | 5.2 | 1.8 | 2.6 |
| Feral | 10.8 | 4.4 | 7.3 |
| Arms | 12.7 | 5.2 | 5.9 |
| Outlaw | 11.4 | 4.7 | 5.9 |

The hypothesis (area rotation where the reference strikes one target) holds for the Brewmaster's Tiger Palm: its line sent it to the creature with the most others round it, 0 of 4.5
casts at the Spirit against 6 of 6. Arms and Outlaw choose the same abilities (Cleave 10 and 10 casts); what differs is their targets and the seconds they do not strike.

Causes, largest first:

1. `Bot.Assist.ThreatCeilingAoe` 0.5 stopped the Feral 3 to 34 of 41 s and Arms 4 to 8: one creature of sixteen on which it had half the tank's threat held it. An enemy turns at 1.1.
2. Target orders took dealers off the Spirit: Starvation Effigy focus, Tender escorts, another focus while the Spirit stood over 8 yd from the tank.
3. Members left late for the stand: median 44 yd from the tank at 0, the reference's four 5 to 30.
4. The tank stopped its draw at 45 percent health with the Spirit not drawn.

## Task 2: SimulationCraft and the other references (`other-references.txt`)

The midnight lists for Outlaw, Arms (slayer) and Feral have no `priority_rotation` condition. Over ten stored +16 to +25 runs, dealers' targeted casts while the first Spirit lives:
+21 and +23 no Arms cast at an Effigy, +24 none by any member; at most 10 by one dealer elsewhere. No other stored run has a Brewmaster; the +17 Windwalker casts 12 of 12
Tiger Palms at the Spirit.

## Task 5: the Gatherers

They leave because the puller never struck them: in waves d and f, 23 of 24 creatures that hit a member up to +3 (one an Effigy) had no tank damage before it. Before, the healer's Flame Shock
and heals took them. Now the healer deals no damage while the tank draws. **Not solved**: in wave f creatures still hit the healer or Arms before the stand in every party
(fa healer dead at +6, ff Arms at +1).

## Changes

- area threat ceiling 0.9, kill-first creatures not counted; healer holds its damage during the draw
- while the summoner is the priority enemy: no dealer to an Effigy in cleave reach, one at most away from the stack; it is struck from 14 yd off the tank
- the Brewmaster's combo Tiger Palm stays on a victim with three enemies round it; the tank's target stays on the summoner
- members leave when the puller could be at the stand in its straight way plus 2 s; a melee member still on its way walks on
- at 45 percent health the puller draws the Spirit next, down to 25
- an escort refused by the floor gives its order back, and its walk goes round lasting ground

## Wave a, cleared map, whole route gather (`spirit-life.txt`)

| | reference | before n | c 4bcea6389fc | d, e 609ed27e41d | f 7ed7b8985c9 (head) |
|---|---|---|---|---|---|
| damage to +20, median | 154M | 82M | 86M | 92M, 116M | 118M |
| damage to +60, median (to a wipe) | 349M | 274M | 259M | 268M, 259M | 249M |
| damage on the Spirit to +31, by party | 40.3M | 19.7 9.2 17.3 15.8 9.8 25.8 | 12.2 27.2 11.2 21.0 14.7 26.0 | 26.3 19.0 14.4 25.3 17.8 23.2; 21.0 20.8 17.3 23.5 25.8 22.8 | 18.3 21.2 27.4 29.1 10.5 22.9 |
| Spirit dead within the party's life | +31 | nd +81, nf +55 | ca +76, cb +51, cc +75, cd +190, cf +68 | da +54, dc +67, dd +54, de +68, df +71; eb, ec, ee +54 to +65 | fd +50 |
| wiped in the window | 0 | 4 of 6 | 4 of 6 | 2 of 6; 5 of 6 | 5 of 6 |
| members' yards from the tank 0 / +5 / +10, median | 7 / 5.5 / 6 (i1903ih's reader) | 44 / 11 / 8 | 60 / 13 / 8 | 47 / 14 / 10; 47 / 21 / 14 | 24 / 8 / 9 |

Wave e ran on wave d's binary: the build before it had failed. Its numbers are more parties of that build.

Feasts of Misery begun, seconds (first Spirit and, after a wipe, later ones): `feasts.txt`. The reference has one, at +7; every party of f has two or more.

**The early damage rose, the wipes did not fall.** In f five tanks died, +37 to +64; in fb and fc the tank was the first death, in its last 4 s to Stagger and melee of Territorial Matriarch, while the tank took as much
as the reference's to +33 (40 to 60M against 54M). Damage to +60 is lower than before because four parties were down before +60. fd, the one without a death, did 145M and 345M.

## Wave b, ordinary map, the build's own gathers (`wave-b-g.txt`, `wave-b-h.txt`)

| | i1903ih +24 | i1903ip +24 | +24 (h) | +20 (g) |
|---|---|---|---|---|
| pull 5 dead | 6 of 6 | 4 of 4 | 4 of 4 | 4 of 4 |
| start to pull 5 dead | 173 s | 178 to 205, median 203 s | 208 177 165 186, median 181 s | 122 79 74 69, median 76 s |
| deaths up to then | 1 | 0 | 1 | 1 |

+24 takes longer where no second gather begins: hb and hc gather eight creatures 69 and 90 s after the first gather began; ha and hd kill them singly until five are left, then the row reads
`nothing_to_gather` with `added 0`. Three of i1903ip's four did the same. Past the window ga (+20) wiped on the later gather of 13.

## Files

Wave a needs the switch and map SQL: branch `slice/i1903is-wave-a`. `wave.sh`, `wave-b.sh`, `den-key2*.stage`, `delete-*.stage`, `readers/`, `final-check.txt`, `offline-tests.txt`, `RAW-WINDOWS.md`.
