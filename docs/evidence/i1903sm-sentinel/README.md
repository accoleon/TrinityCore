# Sentinel of Winter: the way out of the Raging Squalls, the living Shivercore, Banish and the circle past the rim

Slice i1903sm from 290b00359b2. The wave ran on **b786256de7b** (14 parties staged at the Sentinel: 4 of `blood` +21, 4 of 24460440, 3 of 23320902 and 3 of
23351536 at +20). The tip holds one more code change, 29b5c16854e (the soaker's walk past the rim), which was built, unit-tested and booted but **no fight has run
on it**. Tables in `tables/`, readers in `readers/`, raw windows in `RAW-WINDOWS.md`.

## The wave (`tables/verdict.txt`, `tables/check.txt`)

| check | result | |
|---|---|---|
| 14 of 14 pull | 14 | met |
| 12 or more first-try kills without a death | 14 kills, 13 without a death | met |
| no Rime Detonation without a member in its circle | 2 waves (i1 at 114.8 s, i12 at 45.7 s) beside 85 soaked circles | not met |
| Banish lands in 90 percent of its orders | 16 of 16 | met |
| boss away from the Raging Squalls by second 24 of the cycle | 4 of 48 cycles later: i2 25.9, i8 31.6 and 38.4, i6 one with the boss beside a living core | not met |
| Raging Squall strikes at most 1 a fight | 8 fights at 0 or 1, four at 2, one at 3, one at 7 | not met |
| Glacial Torment 0.75 to 1.33 of the logs | rate 0.96 (23320902), 0.58 (24460440), 0.43 (23351536); damage 0.87, 0.52, 0.40 | cause shown below |

The death: i8 (24460440), 89.6 s, Krargaesarqh (Subtlety), Raging Squall 1235641. Two touches 0.5 s apart took 87 and 69 percent. The death record names one
thing ready, Blessing of Protection 1022 of the Paladin.

## What the archives and logs showed

1. **Banish**: 18 of 24 orders landed, as stated. In the misses that were traced the loose stop (Mortal Coil 6789) went to the Warlock 0.01 s before its Banish; the miss at 94.0 s of i1 was not explained.
2. **The corner**: no guide spot lies at (4611.5,-5190.3). The tank was driven there. `tables/leave-logs.txt`: the logged tank stands 13 to 20 yd away 4 s after the
   Raging Squall cast begins and the boss has gone 10 yd after 5.0 s (median of 59). Ours stepped off its own circle, waited out the other circles
   (`strike_hold`) and was then shut in by the creatures that rose from them, going to and fro between two ways round: median 7.25 s, p90 17.5 s, 15 of 103
   cycles over 11 s (`tables/leave-ours.txt`). In this wave: 6.5 s, p90 10.25 s, 4 of 48.
3. **Rime Detonation**: in every logged case but the noted ones a core that lives past 30 s has the boss brought to it, through the next Raging Squall. Ours left it for
   the cast's spot; 4 of the 6 waves of i1903rx came from that (one more, i1 at its fifth cycle, was not traced). Another cause is the arena's rim: a circle 39 yd out was never reached, because each leg of the soaker's walk was cut back to
   30 yd (`ArenaClamp`). It accounts for i5 of i1903rx and both waves here: the soaker stands at 30 to 32 yd from the centre, going to and fro.
4. **Glacial Torment**: the creature casts once a cycle on three members, at the same seconds in the logs and here. No timer is to be corrected, and neither the cores alive nor their life
   changes the rate. It depends on how soon each aura ends: ours are mostly gone after one tick (Stoneform, Cleanse), the +20 logs keep more of them for several ticks. A tick hits for 251 to 283k here, 269 to 286k in the +20 logs.
5. **Raging Squall on `blood`**: the arena's correction is not the explanation. The builds of i1903qt, i1903rh and i1903rz all had the same circle
   (4582,-5210 r29): at most 1 and 2 strikes a `blood` fight in the first two, 7 and 10 in the third. The
   many strikes fall in cycles in which the boss had not left the corner when the party gathered round it for Frozen Tempest. `blood` in this wave: 0, 1, 3, 0.

Open: the members other than the tank still step into Raging Squalls (i8: 7). A Brewmaster party whose boss stays beside a core has the next Squalls in the middle of the floor, not at a corner
(i8 cycles 1 and 3); whether that costs more than it saves was not separated.

The Felhunter (417) had no Spell Lock 19647: the client's SkillLineAbility row has it, but the spell has no SpellLevel and the core's level-up list skips it. The +20 log 24460440 has 15 interrupts by it. In the wave it
interrupted 35 casts; i1903rx had none.
The guide needs no patch: it already holds the arena (4587.5,-5209.5 r30).
