# i1712bl: Beast Mastery Hunter and Shadow Priest per-ability gaps against vNkXcCVTYx2p8BZD#1

Sources: reference-hunter-priest.txt (Warcraft Logs DamageDone and Buffs tables of the reference players, by
ref_abilities.py), before-/after1-/after2-{hunter,priest}.txt (ours per bot, pet entry and spell, ours.sh),
gap-{hunter,priest}.txt (gap.py: pets merged as Warcraft Logs does, median of the 3 pulls per side; KC 34026 = ours
83381, Shadowy Apparition 147193 = ours 413231). Pulls: before 1-3 (e81ab2a85b), after-1 4-6 (f7b3df1a1f, Beast
Cleave 4 s), after-2 10-12 (423edc7462). Pulls 7-9 are the previous bots re-pulling after the restart, cut by their
deletion: excluded.

## Beast Mastery causes
- Beast Cleave (115939) had no script: Wild Thrash never applied 268877 (0 of 61 Cobra Fang consumptions took the cleave
  branch before), so Beast Cleave 118459, Kill Cleave 389448 and Cobra Cleave 1299409 dealt nothing.
- 268877's +10 s (115939 effect 1, SpellModOp Duration) names class mask word 4 0x8000; 268877 has no class mask, so it
  lasted 4 s (after-1 log `Wild Thrash grants 4000 ms`); the script sets base + effect 1.
- Bestial Wrath's strike 344572 came from the pet only; the reference shows two sources per cast (30 hits on 5 casts,
  both twins hit, `wcl-ref events --ability 344572`). Companions now strike too. The second-twin hit at about half
  damage the reference shows is not modelled.
- The Animal Companion / Nature's Ally beast (271298) kept the creature template's level weapon damage: 30k per swing
  against the pet's 4.4k (before: Melee 18.4 k/s vs 5.1 retail). MakeHunterCompanion now gives it the hunter pet weapon.
- Left: Laceration 459560 (5.9), Stampede 201594 (5.7), Bear 471990 (3.9; HunterPackLeader comment: the Bear is not
  summoned), Boar Charge 471938 at half (6.4 vs 12.4), Cobra Shot 11.5 vs 17.2 (the 4-piece now goes to Cobra Cleave).

## Shadow causes
- Idol of Yogg-Saron (373273) had no script: no 373276 stacks, no Thing from Beyond (189988 had no AI). Stacks are per
  apparition (the reference's 125 stack applications / 79 conjurings on two Vampiric Touch targets = 8 summons).
  After-2: 373279 Void Spike 3.1 k/s vs Thing from Beyond 6.5.
- Not code-fixed (build or priority): Shadowy Apparition 9 vs 23.2 k/s; the reference damage id 147193 is absent from
  our DB2 and it conjured 79 times in 160 s against our one per Shadow Word: Madness; Madness 40-42 k/s vs 26.8 with
  ~3x the casts; Mind Flay 0 vs 10.3; Halo 0 cast vs 2; Idol of N'Zoth 4.1 and Idol of C'Thun 1.9 unscripted;
  Vampiric Touch 7 vs 14.8.

## Gear (`.bots stats`, staged bot vs reference combatant info)
- Hunter: agi 2708 / 2700, crit 1753 (with a 363 Venomcursed Critical Strike buff up) / 1205, haste 437 / 285,
  mastery 1081 / 1161, vers 21 / 236. Equal primary; not a gear gap.
- Priest: int 3272 / 3386, crit 621 / 440, haste 1112 / 1275, mastery 914 / 1032, vers 58 / 56: about 3-4 percent
  behind on int, haste and mastery (gear, item 1845 crafted secondaries), small against the ability gaps.
