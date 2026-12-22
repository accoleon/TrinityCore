# i1903jo: the Spirit of Hunger's life and the Starvation Effigies, Den of Nalorakk +24

Second 0 is the tank's collapse to the stand of the first gather (reference 26582959: fight second 31). Waves of twelve +24 parties (`wave.sh`,
`docs/evidence/i1903ea/den-key24.stage`), the route's gathers whole, cut map, `GatherMaxCreatures = 0`. Raw archive: `RAW-WINDOWS.md`.

**Result: the Effigies die as in the pooled references, the wipes do not go down.** The complete build wiped 6 of 12 parties at this gather, the build
before the corrections 5 of 11. No Spirit of Hunger died by +31, every party had a second Feast of Misery, and the Spirit dies later than before.

## 1. Waves (`waves.txt`, `effigies.txt`)

| | reference | gh: before | ij: Effigy rule | kl: + orders obeyed | mn: + tank and cooldowns | **ps: complete, the branch head** |
|---|---|---|---|---|---|---|
| parties that stood | 1 | 11 | 11 | 12 | 12 | 12 |
| wiped | 0 | 5 | 3 | 5 | 5 | **6** |
| Spirit dead by +31 / +60 / +90 | 1 / 1 / 1 | 0 / 5 / 8 | 0 / 4 / 9 | 0 / 1 / 7 | 0 / 2 / 9 | **0 / 2 / 7** |
| its death, s, median of the dead | 31 | 56 | 73 | 71 | 66 | **70** |
| damage on it to +31, M (median) | 40.3 | 24.2 | 22.6 | 20.2 | 25.6 | **23.2** |
| Feasts to +60, all parties | 1 a party | 23 | 25 | 31 | 29 | **29** |
| tank's lowest maximum health to +40, M (median); parties below 1.2 | not read | 1.24; 5 | 1.24; 4 | 1.46; 2 | 1.46; 4 | **1.26; 3** |
| damage to +20 / +60, M (median) | 154 / 349 | 118 / 289 | 126 / 314 | 119 / 302 | 130 / 313 | **126 / 310** |

ha of gh and ie of ij have no stand of this gather in the read; why was not read. In all waves an Effigy is alive at nearly every Feast, as in the reference:
the Feast begins 3.6 s after the summon. A wave of twelve does not tell 3, 5 and 6 wipes apart, and the damage medians of kl, mn and ps differ by as much as the
corrections between them were sized at.

## 2. The Effigy target choice, by itself (first table of the coordinator's correction)

| | Effigies / killed | life, s, median / 75th percentile | finished Insatiable Hunger casts 0 / 1 / 2 / 3+ | share of single-target casts on it, Spirit and Effigy both within 9 yd: Outlaw / Feral / Brewmaster / Arms |
|---|---|---|---|---|
| pooled references, +20 to +25 | 24 | 8.3 | 15 of 24 finished one, none two | 40 / 36 / 42 / 19 % |
| i1903ip n, before the i1903is rule | 17 / 13 | 9.4 / 13.8 | 6 / 8 / 1 / 2 | 61 / 38 / 8 / 20 |
| i1903is f | 12 / 9 | 14.3 / 16.7 | 1 / 5 / 3 / 3 | 4 / 10 / 0 / 6 |
| i1903iw o, p | 26 / 21 | 13.8 / 17.1 | 2 / 13 / 8 / 3 | 2 / 0 / 0 / 6 |
| i1903je v, w | 27 / 23 | 13.6 / 17.1 | 0 / 16 / 7 / 4 | 2 / 0 / 0 / 0 |
| gh, before | 25 / 20 | 12.3 / 16.2 | 2 / 14 / 5 / 4 | 3 / 5 / 0 / 5 |
| **ij, the rule alone (57161d7e126)** | 32 / 31 | 9.3 / 13.8 | 8 / 17 / 7 / 0 | 45 / 24 / 0 / 35 |
| **kl, + orders obeyed (27d9686a06a)** | 38 / 35 | 7.9 / 11.0 | 20 / 10 / 4 / 4 | 54 / 55 / 27 / 42 |
| mn | 32 / 29 | 7.5 / 10.9 | 18 / 9 / 3 / 2 | 44 / 39 / 23 / 21 |
| ps, complete | 35 / 30 | 8.6 / 10.1 | 15 / 14 / 3 / 3 | 42 / 41 / 26 / 52 |

- ij also carries nothing but the rule. It showed two defects that kept it from working: while the gather still owned the members, a dealer with an accepted
  order on an Effigy kept its own pick among the creatures that attack a member, which an Effigy never does; and the tank's threat view leaves kill-first
  creatures out, so its pick of an Effigy never applied (0 of 58 casts). Both are corrected in 27d9686a06a, measured in kl. kl and later also carry the Astral Shift rows.
- **What it costs.** On paper 0.7 to 1.5M priority damage an Effigy, 1 to 3 s of the Spirit's life. Measured, the Spirit's median death is 10 to 17 s later in
  all four waves with the rule (66 to 73 s against 56); it is dead by +60 in 5 parties before and in 4, 1, 2 and 2 after. The paper size was too small.
- 6 of 35 Effigies in ps still finish a second cast. In mn the first Effigies that lived 18 s and longer (mc, md, nb, ne) were summoned 13 to 27 yards from the tank; the dealers struck them first 5 to 10 s after their order.

## 3. Causes, with the damage at stake to +31, and what was done

Gap to the reference on the Spirit in gh, by member (`spirit-gap.txt`, `seconds.txt`), medians of the parties: "late" is the reference's damage before our first strike, "hits" fewer
strikes at the reference's damage a hit, "a hit" less damage a hit. The parts are medians of their own and do not add up exactly.

| member | gap, M | late | hits | a hit | the same gap in ps |
|---|---|---|---|---|---|
| tank | 2.9 | 0.2 | 1.4 | 0.6 | 2.1 |
| Feral | 3.7 | 0.1 | 1.0 | 0.4 | 3.5 |
| Arms | 5.8 | 0.7 | 3.3 | 0.9 | 6.7 |
| Outlaw | 4.8 | 0.9 | -1.0 | 3.7 | 4.9 |

| cause | at stake | correction | seen after it |
|---|---|---|---|
| Damage a cast: Outlaw's Between the Eyes and Killing Spree hit for less, Arms has 3 Slayer's Strike hits to the reference's 17 and 7 Execute casts to 11 | about 7M of the 17M | none here: rotations and talents are i1903jl's and i1903jk's | unchanged |
| The tank walks to the Effigy while the Spirit stands in its cast and cannot follow, so the Spirit is out of its reach (at 6 to 13 yd in seconds 7 to 13) | 1 to 1.5M of the tank | bce28b3196c: the step waits while it would leave a casting summoner's reach | the tank's gap 2.9 to 2.3 (mn), 2.1 (ps) |
| `stand_ms` read 0 from the moment the last drawn creature had arrived (0 to 30 s after second 0), because the gather's end clears the stand's kind. Rows for the stand stopped, rows for outside it passed, and the tank's own pick of the summoner ended | Fortifying Brew at +41 to +49 instead of +20; Astral Shift at 73 to 89 % | 24aea0a9a36 | Astral Shift at 41 to 54 % in all four casts of ps. Fortifying Brew at +20 in 4 of 12; the other eight cast it at +38 to +50, six of them after one in the draw or at second 0 |
| Area cooldowns opened with one to five creatures in the melee member's own reach (`burst-reach.txt`), because `pack_stacked` counted the pack round the tank | 11 to 22M less of the Feral's damage to +20 in three of eleven parties of ij, little on the Spirit | 5461c619b54 | median damage to +20 118 to 130 (mn), 126 (ps) |
| An order on an Effigy with no allowed melee spot kept the member standing between the two | 123 of 774 ordered seconds in kl | caba2a17ac3: the member refuses it | 2 of 707 s (mn), 21 of 585 s (ps) |
| A dealer escorts a Tender that stands off at the opening: 0.3 to 1.3M a second instead of 1.6 to 2.3M, 5 to 9 s a party (`escorts-gh.txt`) | about 2M on the Spirit | none: the Tender would stand out of the stack | |
| The draw stops before the Spirit is drawn, on the tank's health at 23 to 45 % (ge, hb, kd, le, sd) or on time (nf); the Spirit is first struck at +9 to +31 (`spirit-arrival.txt`) | the opening on the Spirit in 6 of 58 parties | none | |
| Bloodlust fires 3.0 s after its order (`bloodlust-gh.txt`), at +3.7 to +13.7, reference +3.3 | under 1 s of damage in most | none; the 3 s delay's origin was not read | |

Holds were 0 to 2 s a party. **Berry basket** (`errands.txt`): the Outlaw's errand to the Berry Bush does start while the tank draws, and ends 17 to 39 s before second 0. None started at the stand of this gather.
The reference makes the same detour on its way to its first gather.

**Celestial Infusion** (i1903je's open point): the first one at the stand comes later because the draw now casts one. The tank's lowest health in seconds 0 to 5 was 34 to 92 % (median about 72) in v and w against
13 to 71 % (about 43) in t and u. No cost, no change.

**Astral Shift** (i1903je's open point): d321295c983 gives the `self_deadly` row the bounds of the stand and takes the 25 % aura clause out of the other's. That alone did not hold (73 to 89 % in mn):
the stand's clock was the second cause (`defensives.txt`).

## 4. Ordinary map, the build at the branch head, `GatherMaxCreatures = 10` (`ordinary-map-tu.txt`)

Seconds count from the keystone's start. Route pull 12 began in 11 of 12 parties by its own row; ua's forces are past it.

| | +20: ta | tb | tc | td | te | tf | +24: ua | ub | uc | ud | ue | uf |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| route pull 12 begins, s | 378 | 349 | 378 | 360 | 392 | 422 | no row | 534 | 534 | 529 | 494 | 547 |
| next route pull begins, s | none by 943 | 460 | 559 | 494 | 597 | 484 | none by 873 | 700 | none by 830 | none by 807 | none by 786 | none by 767 |
| deaths | 0 | 0 | 0 | 0 | 1 | 0 | 1 | 1 | 2 | 3 | 0 | 1 |
| wiped | | | | | | | | | | +149 | | |

One of twelve wiped. There is no wave of the build before on this map, so this says what the build does, not what the corrections changed.

**Five parties stood still after route pull 12** (`ordinary-map-stalls.txt`): ta, ua, uc, ud and ue. Their tank's walk to the boss's offerings answers "hold" (`carry.round`, caller `dungeon_gate`) and the
run changes the offering every two minutes. In ta the nearest unpulled creature's reach already covers the place it stands at (rim -3.8 yd, spawn 11000557). Not corrected here, and whether earlier builds do it was not read.

## 5. What remains

1. **The Spirit's life.** 17M are missing on it by +31. About 7M are damage a cast of Outlaw and Arms. The Effigy rule adds to it: 585 to 780 dealer seconds a wave go to Effigies.
   The rule now follows the pooled references; whether letting each Effigy finish one cast, as 15 of their 24 did, would be the better trade is open: 15 of 35 finish none here against 9 of 24 there.
2. **First Effigies far from the stand** live 15 to 26 s in some parties, and one beside an unpulled creature lived 34 s.
3. **The draw that stops on the tank's health** before the Spirit is drawn, 5 of 58 parties.
4. **Fortifying Brew**: cast in the draw or at second 0 in six of twelve, so it is not ready at +20.
5. The stall at the offerings.

## 6. Reproduce

Before: `slice/i1903jo-wave-base` ab6b4421e56. Each wave branch is a commit of this branch plus the per-run gather switch and the map cut (455dd61183d, e481e050f35), never merged. `wave.sh LETTERS route` stages, `delete-*.stage` deletes.
Offline checks: `offline-tests.txt`. Final state: `final-check.txt`.
