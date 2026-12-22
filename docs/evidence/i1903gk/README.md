# i1903gk: the deaths before The Hoardmonger in party run 1

Offline reading of `i1903ea/party-run-1.sqlite`, run_id 50 (md5 of the archive in `../i1903ea/party-run-1/RAW-WINDOWS.md`). Twelve parties, 101 deaths, 28 first deaths of a stand
(the four others alive, nobody dead in the 30 s before). **No bot rule is changed here, nothing was replayed, and the references were not read for this set.**

| cause of the first death | of 28 | which |
|---|---|---|
| swings of a creature on a damage dealer; the tank had not hit it before it reached the member (9), or did not hold it (3) | 12 | tb336 tc667 td243 td720 te398 ua300 ub38 uc637 ue348; uf236 uf675 uf848 |
| Rotten Supplies, Razor Dive, Feast of Misery and Earth Bolt together, the party in one place | 12 | tb197 tc122 tc310 tc358 tc434 ua104 ub201 uc85 ud85 ue75 uf511 uf772 |
| the same spells on a Feral away from the healer (104, 43 yd) or the tank (36 yd) | 3 | tb50 tf523 ud705 |
| the tank | 1 | td318 |

- `causes.txt` one line a death, `deaths.txt` the hits, health, defensives, healer casts and creatures of 52 deaths with the four others alive, `away.txt` distances and errands, `melee-deaths.txt` and `contacts.txt` the swings and the way each creature came.
- Swings are only about 6% of the four's damage at +24 (`loose.txt`) but 12 of 28 first deaths. The tank was 23-121 yd away in 7 of the 9 (14 and 10 yd in uc637 and ue348); in `contacts.txt` it is on its way to the next pack of a draw. tc667 and td720 are members coming back from a gate or incense errand onto the three Keen-Eyed Strikers near (4215,-5150).
- Spell deaths in one place fall from 80% health in 0.5-5.4 s in all 12; in 10 of the 12 the member had no own defensive or potion ready but Bear Form or Frenzied Regeneration, so "defensives were ready" holds mainly for the swings.

## The wipes of tc and td

- **td, 318 s: the tank died at 25% of its maximum health.** Insatiable Hunger 1238801 of Starvation Effigy 245567 takes 15% each finished cast and stacks: 1464k at -22.6 s, 366k at -0.9 s, 12 casts finished in the last 60 s. A Spirit of Hunger's swing of 387k
  after absorbs then killed it from 88% shown health. Two more Spirits had joined at 255 s; all three outlived every other creature (`wipes.txt`), so new Effigies kept coming. The Arms, the Feral and the healer died within 9 s.
- **tc, 311-328 s: a gather of 17, chosen at 275 s**, began with Nature's Swiftness used at 270 s and the first Spirit Link Totem at 301 s. Two Spirits channelled Feast of Misery 4.6 s apart (304, 308 s): 601k/s on the four, the healer dead at 311 s, the Arms (322 s) and the Outlaw (328 s) killed by
  Earthwhisper Tenders, four of them alive. The healer died again at 358 s with 40% of its maximum health, after 26 finished Effigy casts.
- Effigies in the wave (`effigies.txt`): finished casts 205 at +20 with 80 killed, 97 at +24 with 90 killed. The tank's lowest maximum health is 25-28% in tb, tc, td and ue. `../i1903em` found the same tail (2.3 finished casts an Effigy, reference about 1).
  In `maxhealth.txt` a Feral at 87% is a change of form, not this spell.

## Not done

The replay on this tree, the split into prevented and not prevented, the comparison with the reference players, any rule, and the size that survives at +24. What the wave alone says: of five parties that took 16 at +24, ub, uc and ue wiped, ua lost two members, ud one.

## Reproduce

`extract.py DB 50` writes `/tmp/gk`, then each `X.py` writes its text file (`wipes`, `melee-deaths`, `contacts` cut at 900 characters a line).
