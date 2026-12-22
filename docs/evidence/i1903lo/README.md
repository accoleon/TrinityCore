# i1903lo: the Arms Warrior's first 20 s at Loa Speaker Nanea

Base efee4accab9, final beb0765be5d. Log: reference 26582959. Ours: seven stored fights of i1903kd (waves 3 to 5); the Spirit of Hunger's stand:
twelve parties of i1903kg's last wave. No party ran here: the party numbers are before the corrections.

## Where the 4.48 M go (log 7.64, ours 3.16)

| part | M | share | cause |
|---|---|---|---|
| two trash creatures beside her | 2.14 | 48 % | they came with her in the log; not a rotation gap |
| the reflected bolt at 2.5 s | 0.99 | 22 % | Spell Reflection is in the kit since i1903kd; our telemetry credits it to nobody, so our side is unknown |
| size of a hit on her | 1.05 | 23 % | Avatar, Colossus Smash and the potion not on the same hits, see below |
| number of hits on her | 0.28 | 6 % | Mortal Strike 7 for 4.9 (0.40 M), Bladestorm 10 for 8.1 (0.12 M), others the other way |

On her alone, without the bolt: 4.16 against 2.83 M. Cast by cast: `tables/nanea-log-casts.txt`, `nanea-our-casts.txt`; sums: `nanea-first-20s.txt`.

- **Cooldowns spent before her.** The log had Avatar and Colossus Smash ready 27.1 and 25.5 s before her and kept both, 30.6 and 29.0 s; in
  her fight it never kept one over 1.3 s. Ours pressed Avatar first at -0.2, 1.1, 8.7, 10.4, 24.3, 36.8 and 40.9 s; Bladestorm at 9 to 16.5 s
  in three of seven; the potion was recovering in all seven. In four stored waves 35 of 256 Colossus Smashes fell in a fight's last 10 s, 100 of
  177 Avatars had no Colossus Smash with them.
- **Bladestorm's strikes are not missing.** The log's 23 hits are ten strikes, 10 on her and 13 on the trash. With three stacks of Imminent Demise
  ours has ten strikes too; the last ones miss when the warrior walks out.
- **Movement.** In five of the seven he carries Earthquake 1296722 15 to 16 yd away from 6 to 7 s on: about two globals. The log's warrior stays near her.
- **Not causes.** First global: 0.2 to 1.2 s, the log's first hit at 2.4 s. Rage: under 50 only in the first 4 s, where the next presses are free
  (Colossus Smash, a Sudden Death Execute, Bladestorm), then near its cap; so no Charge for Rage row. Haste: a strike every 0.44 to 0.47 s in two
  fights looked at, 0.51 in the log.
- **Overpower** 10.1 a minute above 35 percent for 5.6: Tactician is right (23 to 32 percent a Rage cast in the log, 30 here, none from Unhinged
  in either). Its hits on her are as large as Mortal Strike's or larger. The row at two Opportunist stacks stays: it is SimulationCraft's slayer_st; no
  round without it was run.

## The first stand with the Spirit of Hunger (20 s: log 37.0 M, ours 24.1)

`tables/spirit-first-stand.txt`. 18 globals each. Bladestorm 5.6 M (43 percent: 273 hits for 130), Reap the Storm 2.5 M (19), Heroic Strike 0.9 M (7),
Overpower 0.8 M (6), Execute 0.7 M (6), Dreadnaught 0.7 M (5), swings 0.5 M (4, not in our count), Slayer's Strike 0.5 M (4). The log's second Bladestorm comes
10.3 s after the first, ours 12.4 to 30.7. Each Sudden Death Execute takes 5 s off it per stack of Executioner; a Slayer's Strike gives the stack and every third one a
Sudden Death. Slayer's Strikes: 10 for 6.8. One reason is corrected below; the other is pack size: per number of creatures struck, Cleave rolls about as in the
log (`tables/slayers-strike.txt`). The larger hits of Overpower, Heroic Strike and Execute
(6 to 7 percent of the gap each) were not traced: the log's side is one stand with four, two and five presses.

## Corrections

1. **Unhinged's Mortal Strikes gave no procs** (`2026_12_23_30_world_warrior_unhinged_mortal_strike_procs.sql`, `spell_warrior.cpp`). They are triggered
   spells, which the auras refused.

   | in Bladestorm | log | ours before | dummies base | dummies final |
   |---|---|---|---|---|
   | Slayer's Strikes for Unhinged's Mortal Strikes | 38 of 178 | 14 of 795 | 0 of 67 | 16 of 67 |
   | Bladestorms in which Slam is upgraded to Heroic Strike | 12 of 28 | 0 of 239 | 0 of 15 | 9 of 15 |
   | Bladestorms in which Winding Up 1300670 begins | 25 of 25 | | 0 of 15 | 11 of 15 |

   The first two rows' log and party counts take only Bladestorms begun without the upgrade; the dummies count all. Fervor of Battle's Slam rolls no Slayer's Strike in the log
   (156 of them, none half a second later, where the others land), nor here.
2. **Rows, `71_arms.dsl`.** Colossus Smash waits on `burst_waits_for_stand` like Avatar and Bladestorm; on one or two targets Avatar goes with Colossus Smash
   (slayer_st); in the execute phase Mortal Strike with two Executioner's Precision goes ahead of Overpower (slayer_execute). The first and the last cannot show on dummies.
3. **Outlaw, `260_outlaw.dsl`.** The log presses Preparation on cooldown (seven times, 243 to 267 s apart); at Nanea it was ready by chance and gives one of
   four Killing Sprees. The row stays on cooldown, but no longer in a fight's last 10 s (3 of 45 presses). This will not close 1.8 to 2.5 a minute.

Not changed: the log's 30 s of kept cooldowns. `burst_waits_for_stand` keeps them for a fight's last 10 s; keeping them longer moves damage from the trash to her.

## Dummies: eight copies, one large dummy each (`tables/dummies.txt`)

| | 20 s, M | worst | 60 s, M | worst |
|---|---|---|---|---|
| base | 5.37 +- 0.17 | 4.76 | 14.25 +- 0.49 | 11.91 |
| final, first round | 5.84 +- 0.19 | 5.30 | 15.17 +- 0.49 | 13.43 |
| final, second round | 6.18 +- 0.16 | 5.59 | 16.18 +- 0.47 | 13.08 |

The second round was given because wild Sandstone Golems had taken Colossus Smash from six of eight just before the first. Second round: **+15 +- 5 percent in
20 s**, +14 +- 5 in 60 s. Some of it is not the corrections: strikes were critical 52 percent for 49, and another core rune was active after the restart (+0.04 M).

| hits in 20 s | log, on her | base | final |
|---|---|---|---|
| Mortal Strike | 7 | 7.0 | 6.6 |
| Bladestorm | 10 | 8.0 | 8.1 |
| Execute | 3 | 3.4 | 3.6 |
| Heroic Strike | 1 | 1.8 | 2.0 |
| Overpower | 2 | 3.5 | 2.5 |
| Slayer's Strike | 1 | 3.5 | 4.6 |

**What limits it.** 25 percent is not reached. No global is idle (0.1 s of 20 in the base): 4.4 s of Bladestorm and 15 to 16 presses. All majors are up from the start on a
dummy, so the largest cause at Nanea does not show there; the base already deals 5.37 M on one target where the log deals 4.16 on her.

## To see in the next party run

- `readers/msroll.py`: Unhinged's Mortal Strikes followed by a Slayer's Strike, about 1 in 5 (was 14 of 795). `metrics/aura` events: 1269391 and 1300670 applied between
  446035's apply and remove.
- `readers/ends.py`: Colossus Smash and Preparation in a fight's last 10 s (was 35 of 256, 3 of 45); Avatar without Colossus Smash (was 100 of 177; packs of three or more keep their order).
- `readers/spirit.py`: the second Bladestorm's delay.
