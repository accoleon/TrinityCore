# i1903kd: Arms, Outlaw and Feral at Loa Speaker Nanea 244889 (Den of Nalorakk, map 2825, +24)

Branch slice/i1903kd on slice/i1903kc f0314a73101. Reference 26582959, Nanea at 1301.3 to 1397.6 s. Raw files: `RAW-WINDOWS.md`. `+-` is the error of the mean.

## What the counts are

The log counts triggered hits, our event log pressed casts.

| | reference, logged | of them pressed | ours pressed |
|---|---|---|---|
| Mortal Strike 12294 a minute | 18.1 to 19.3 | 9.3 (the rest Unhinged, in Bladestorm) | 8.1 to 8.6 |
| Pistol Shot 185763 | 28.0 | 9.3 (three hits each, Fan the Hammer) | 9.1 to 9.3 |

So both gaps are counting. Presses a minute and idle time are about equal on both sides (`tables/nanea-presses-after.txt`).

The k/s of i1903js were also read too low: she is beaten at 1 health and does not die, and bleeds strike her about 15 s longer. Here a fight ends at the last auto
attack on her (`readers/recut.py`). i1903js wave4 then reads Arms 226, Outlaw 193, Feral 169 beside the reference's 260, 223, 167. That was with creatures at 19 percent armor.

## Causes by damage lost (k/s, i1903js wave4 against the reference)

| spec | cause | lost | state |
|---|---|---|---|
| Arms | Lightning Bolt 1290205 was kicked, the reference reflects two of them (951k each) | 19.8 | corrected |
| Outlaw | the second Between the Eyes stack of a cast set both to 2 s; modelled 1.5 to 2.7 stacks up, reference 5.1, 4 percent damage each | about 17 | corrected |
| Outlaw | the critical damage aura 501 (Surprising Strikes, Fazed) missed melee and ranged abilities (2.08 for 2.68 times) and reached magic items | about 4, less 1.5 too much | corrected |
| Outlaw | Killing Spree 1.8 a minute for 2.5, Adrenaline Rush up .46 for .57 | up to 14.7 with the Between the Eyes share in it | open: the reference has Preparation 1277933 ready, ours spent it on the trash after the staged start |
| Arms | Bladestorm 446035, its Mortal Strikes and Deep Wounds: seldom ready at her pull | 6.5 | reach gate only |
| Arms | Perfected Guillotine 4.4, Execute 4.2, Slam 3.7, Deep Wounds 3.1 | 15.4 | attack power is 4398 for 4657; Execute: rows below |
| Arms | too high: Concussive Slam 1300660 also from Heroic Strike and on the slammed creature; Dreadnaught with Opportunist | -3.3 and the crits | corrected |
| Feral | Ravage 5.5, Frantic Frenzy 5.1, Rake 2.9 | none in total | no correction |

Not causes: no Bloodlust in this fight on either side; the planner holds neither Avatar nor Incarnation. A late first Avatar or Incarnation is one spent on the trash just before her.

## Corrections

Lone dealers, one large and three small dummies, 90 s, four bots, two rounds a side (`tables/spells-*.txt`). Before: the base's spell and critical strike code with the new
rows. After: both rounds of the corrected builds. The worst is the worst single fight.

| | before | after adcab7dadda | after 2cb736fe711 |
|---|---|---|---|
| Outlaw k/s | 353.4 +- 8.6, worst 305 | 391.4 +- 13.7, worst 356 | 393.3 +- 9.1, worst 355 |
| Arms k/s | 390.2 +- 9.1, worst 360 | 403.3 +- 4.6, worst 382 (without the Concussive Slam correction) | 403.0 +- 5.2, worst 387 (with it and the rows) |

Outlaw gains 11 +- 4 percent. Arms' 3 +- 3 percent is not told apart from none. The task asked for six bots a build: these rounds had four.

1. **Between the Eyes** (50e91f139f9, `spell_rogue.cpp`).
2. **Critical damage taken from the caster** (297203c48f2, `Unit.cpp`): Pistol Shot crits 2.08 before, 2.58 to 2.60 after, reference 2.68; Venomfang 1306635 3.12 to 2.09. It reaches every class with that aura.
3. **Spell Reflection** (adcab7dadda, `ReflectorOf`, `_kits/reflect_cast.dsl`, all three warrior specs). At Nanea 12 of the 13 bolts left to the warrior came back
   (`tables/deaths-wave2.txt`, last line), about 0.9 M each by the health her fight lacks. On the trash 23 Mystic casts were left: 5 reflected, 16 kicked after all, none
   landed on the warrior (`tables/casts-left-to-reflect.txt`). The telemetry credits reflected damage to nobody.
4. **Concussive Slam and Dreadnaught** (7474278f7a5): lowers our damage towards the reference's.
5. **Three Arms rows** (8b089ac89f5), below.
6. **The potion rule was wrong and is reverted** (af2b465f7b9, 5f852cc0fe7). The reference drinks on cooldown, every 302 to 348 s, and holds none for a boss
   (`tables/reference-potions.txt`). Nanea has no encounter, so the rule kept the potion for Nalorakk: two of four parties stood at her with it ready.

## Rows against the guides and SimulationCraft

A trio is the party's three dealers; its last round was read before its end, so its variants, given later, are read a little too low.

| difference | source | on one large dummy | on one large, three small | row |
|---|---|---|---|---|
| Arms: Master of Warfare's Heroic Strike first and without 50 Rage in reserve (alone, b) | both | trio +2.9 +- 3.0 % | | in c |
| Arms c: b, Overpower at two Opportunist stacks ahead of Mortal Strike, Execute ahead of a Bladestorm without Imminent Demise | the Execute both, the Overpower SimulationCraft | trio +7.5 +- 3.0 %; lone +3.1 +- 2.3 % (12 bots, 48 fights), worst bot 197 to 210 | -0.5 +- 1.2 % | taken |
| Outlaw: Between the Eyes ahead of Killing Spree | both | trio -5.8 +- 5.0 % | | not taken |
| Outlaw: Adrenaline Rush at 2 combo points or fewer | guide | lone -4.6 +- 2.3 % | | not taken |
| Feral: Rip and Rake wait for Tiger's Fury while they outlast its cooldown | both | lone +3.3 +- 3.0 % (7 bots) | +2.2 +- 1.4 % | not taken: not shown; the best candidate left |
| Feral: the same, Sudden Ambush Shred ahead of Rake, Frantic Frenzy to 4 combo points | SimulationCraft | lone -1.4 +- 1.9 % | | not taken |

Not staged, so without a cost: Arms Avatar only with Colossus Smash (SimulationCraft; the guide has it on cooldown), Charge for Rage in the fight (the reference 3.7 a minute, ours none), Storm
Bolt in Bladestorm, Feral energy spent before Chomp. The Outlaw guide, SimulationCraft and our rows agree on Roll the Bones, Keep It Rolling, Preparation and Blade Rush.
Ferals ran on lone dummies without the in-combat Prowl row (see What remains).

## At Nanea, +24, four parties a wave

| k/s | reference | i1903js wave4 (19 % armor) | here, five fights with nobody dead (30 % armor) |
|---|---|---|---|
| Arms | 260 | 226 +- 7 | 179, and 14 reflected: 194 +- 6, worst 173 |
| Outlaw | 223 | 193 +- 5 | 198 +- 9, worst 173 |
| Feral | 167 | 169 +- 8 | 151 +- 5, worst 132 |
| seconds | 97 | 84 to 98 | 98, 100, 101, 101, 110 |

The builds differ in the creatures' armor too (plain physical hits 0.85 to 0.9 of wave4's), so this is no before and after of the corrections; no wave was run at the base's
code. Outlaw holds its number against the higher armor, Feral loses it. No spec beats its reference player.

Wave 1 (2cb736fe711, with the potion rule): party pc lost four members, two to three Volatile Flames 1309931 at once. Wave 2 (5f852cc0fe7): qa, qc and qd wiped on the last
trash before her, qb at her, and qc lost three there. i1903js wave4 had no death at her in ten parties. The killers on the trash are Grizzled Warbringer 245146 strikes 1246957, 1247030
and 1311572 (`tables/deaths-wave2.txt`). None is a cast left to a warrior, but without a wave at the base it is not shown whether the base wipes as often.

## Arms after the stats, the proc data and the shared cooldown condition

Second reference: nMqTCFLx9XH31vG6#14. Its casts are cached, its damage by target is not. Over the six boss windows of the two references an Arms warrior presses Mortal Strike 8.3 to 9.4 a minute,
Overpower 5.0 to 8.8, Execute 11.4 to 14.5, Heroic Strike 3.3 to 6.2, Colossus Smash 1.7 to 2.5, Bladestorm 1.9 to 2.3. Hit sizes for equal attack power and buffs agree within 5 percent.

| correction | shown by |
|---|---|
| fdfc52fcf72 enchants with a combined primary stat (types 71 to 74) gave nothing, to players too (`Player.cpp`) | Strength 3043 before, 3162 after, retail 3159 with the same stamina |
| 34a748e3a82 Arcanoweave Lining counted one of two pieces (`spell_item.cpp`) | the aura's amount 67 before, 134 after |
| 1b2aab939d3 Battle Shout lost Battlefield Commander's 3 percent over a login | after a login 4301 = 1.05 x (3162 Strength + 934) before, 4576 = 1.08 x (3303 + 934) after |
| d9dd55e9a95 majors wait out a fight's last 10 s when the next stand is worth more (`BotStandOpener.h`) | first Avatar at Nanea 41, 37, 10 s before; 0, 9, 24, 1, 1 s after |
| the proc data of 334783 and 456120, taken from slice/i1903kg | Overpower on the dummies 11.6 a minute before, 9.7 after |
| bad9f5d1909 Avatar and Colossus Smash on `pack_stacked(8, 70)` | by the row; its spacing on a stand was not measured |

None of them shows as damage. Lone dealers, four bots, two rounds:

| k/s | 2cb736fe711 | 34a748e3a82 (stats) | 1b2aab939d3 with the hold | bad9f5d1909 (all) |
|---|---|---|---|---|
| Arms | 403.0 +- 5.2, worst 387 | 398.6 +- 5.6, worst 365 | 411.9 +- 6.6, worst 379 | 397.9 +- 4.3, worst 382 |
| Outlaw | 393.3 +- 9.1, worst 355 | 392.0 +- 9.6, worst 354 | 408.9 +- 12.5, worst 345 | 403.5 +- 10.0, worst 371 |

At 34a748e3a82 the redeploy had just taken the shout's 3 percent, so attack power was 4401 on average for 4337 (+1.5 percent). At 1b2aab939d3, with the shout, Arms reads 2 +- 2 percent above the
first column: in line with the stats, not told apart from none. bad9f5d1909 is 3 +- 2 percent below that. Its proc data ends an Opportunist that was never spent, so the dummy gain of the Overpower
row (rows c above) was measured with it always up. The row was not measured again with the proc data.

At Nanea, seven fights with nobody dead in waves 3 to 5 (three builds, pooled): Arms 167 +- 6, worst 139; Outlaw 194 +- 8, worst 170; Feral 163 +- 6, worst 143. Reflected damage is not in it and
was not counted. By target (`tables/arms-targets-nanea.txt`):

| Arms k/s | reference | ours |
|---|---|---|
| on her, without the reflected bolts | 208 | 155 +- 5 |
| reflected | 20 | not counted (14 in waves 1 and 2) |
| on other creatures | 32, of it 22 on two trash creatures it still has beside her for the first 14 s | 12, the totems |

So 22 k/s of the reference's 260 is trash. In the first 20 s it deals 7.6 M, ours 2.4 to 3.8 M (`tables/arms-opening-nanea.txt`): Bladestorm 23 hits for 10.6, Mortal Strike 10 for 5.4, one bolt reflected. It
comes to her with Mortal Strike, Heroic Strike, Overpower and two Executes pressed in the 6 s before.

## What remains

- Survival. Deaths up to the end of the fights read at Nanea in waves 3, 4 and 5: 3, 13 and 21; no wave ran at the base's code. Party rd of wave 3 dealt no damage: its tank stood 290 yd from the first pack and gave up every ranged
  pull (`no_sight_point`). In wave 5 three parties lost three members in one moment to one Arc Lightning 1297778 of a Stormbound
  Mystic 245139 (1.4 M for 0.91 M health). In two of them a kick was ordered 2 to 4 s ahead and not pressed: the Feral druid stood 10 yd off, the warrior at 1.6 yd. Arc Lightning
  chains and is never left to Spell Reflection. At Nanea parties tb and tc were lost, tb to Volatile Flames 1309931.
- Arms on Nanea 208 for 155 k/s. First to look at: Mortal Strike and Bladestorm in her first 20 s.
- From slice/i1903kg, not worked on: after Colossus Smash 38 to 51 percent of the single-target hits are on the Spirit of Hunger for 82 percent; Execute, Mortal Strike and Heroic Strike in the 31 s
  after; the second Bladestorm 10.3 s after the first, ours 12.5 to 30.7 s.
- Outlaw 25 k/s: Between the Eyes 110k a hit for 148k, Killing Spree, Preparation at her pull.
- Incarnation's in-combat Prowl 102547 takes a lone druid out of combat: the fight ends (7 to 30 s in). In a trio it still ended the druid's own fight.
- Reflected damage has no owner in the telemetry.

## Checks

At bad9f5d1909. Offline tests in a new directory: 827 cases passed. rotation-dsl-tree, dslcheck-pool, dslcheck-siblings, dslview-kits and `--verify-migrations` ok; bot-state-teardown and
bot-event-log-schema 0 failing; `wow-sql-migration check` ok for the slice and for live (two files re-applied: the class set file, edited in place, and the generated rotations). Tidy: 0 new and 56 existing findings against
f0314a73101; 30 files compared, 21 of the 95 that include a changed header among them (`tidy-final.log`).
