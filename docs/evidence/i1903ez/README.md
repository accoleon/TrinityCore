# i1903ez: the Feral Energy budget at +24 (item 1903)

Offline: the Warcraft Logs cache, the i1903dj archive, client data and SimulationCraft's midnight branch. No party was staged, so
**no number below was measured on the fixed build**. Built on 70b270e0053 (`slice/i1903ea`, sixth merge round).

## Result

- The core's Energy regeneration is right: 15 a second for ours and for the reference, 20 in Savage Fury 449646. It is not changed, so
  Outlaw, Brewmaster and every other Energy class keep their income.
- Three Energy losses in the Feral scripts explain most of the missing Shreds. All three are fixed.
- The archives do hold Energy per cast: `power_before` in `cast_verified` and `cast_unverified`. No event field was added.
- i1903ek's 17.9 against 24.4 Shreds a minute counted Incarnation as 20 s. It lasts 30 s on both sides (Ashamane's Guidance). Over the real
  30 s the figures outside it are 21.3 Shreds and 1.1 Swipes against 26.4 Shreds.

## Causes and sizes (The Hoardmonger, runs 4, 6, 8, 9: 27 + 26 windows, 3005 s alive)

| cause | retail | ours before | loss outside Incarnation | fix |
|---|---|---|---|---|
| Clearcasting 135700: a Shred or Swipe spent both stacks | one stack a cast (`removebuffstack` in the log) | the aura's one proc charge removed it whole | 2.6 stacks a minute, 2.0 Shreds a minute after overflow (replay) | `spell_proc` attribute 16, world `2026_12_21_20` |
| Apex Predator's Craving's free bite took the extra Energy | Energy +10 after the regeneration | -25 | 47 Energy a minute | `spell_dru_ferocious_bite` |
| The free bite counted as 0 combo points | 5: Soul of the Forest gives 10 Energy | no Energy | 19 Energy a minute; with the row above about 1.3 Shreds | `GetFinisherComboPoints` |
| Incarnation's quarter off the bite's extra Energy was lost at the hit | a paid bite costs 28 net | 33 | inside only: 17 paid bites a minute x 5-6 Energy = about 95 Energy a minute | `spell_dru_ferocious_bite` |
| The bite waited for 50 Energy in Incarnation, where 38 pays the full bite | 7 of 140 bites at 38-49 | none | inside only, small | `103_feral.dsl` (SimulationCraft `max_energy=1`) |

Estimate: 22.4 Shreds and Swipes a minute outside Incarnation become about 25.5. The reference's 26.4 rests on 116 s (51 casts), an
error of 3.7 a minute, so the rest of the gap cannot be told from chance.

### The free bite counts as 5 combo points

The reference's log and SimulationCraft agree on each effect:

| effect | reference |
|---|---|
| Soul of the Forest 158476 | +10 Energy after 48 free bites, and in the +17 and +7 logs (`steps-ref.txt`) |
| Tiger's Tenacity 391873 | 36 of 37 free bites among the first three finishers after Tiger's Fury restored a point |
| Frantic Momentum 391875, Sudden Ambush 384667 | 9 of 25 and 9 of 24 free finishers, 13 of 34 and 12 of 32 paid ones |
| Halazzi's Fury 1301600 (12.1 2pc) | 74.995 s after an Incarnation with 10 paid and 10 free finishers: 100 points x 750 ms |
| Predatory Swiftness 16974 | 18 of 25 free, 27 of 34 paid |

These raise our damage too (Halazzi's Fury lasts longer), up to what the log shows.

## Budgets (`energy.py budget`; `budget-ref.txt`, `budget-ours.txt`)

Energy a second:

| | reference outside | ours outside | reference inside | ours inside |
|---|---|---|---|---|
| seconds read | 116 | 763 | 103 | 1103 |
| regeneration | 14.3 | 17.5 | 15.2 | 15.5 |
| Tiger's Fury, net of the cap | 1.39 | 0.65 | 0.97 | 1.11 |
| Soul of the Forest | 2.68 | 1.73 | 4.18 | 3.51 |
| Twin Claw 1271636 | 0.32 | in regeneration | 0.38 | in regeneration |
| spent | 20.6 | 18.9 | 21.7 | 21.6 |
| of it on Shred and Swipe | 9.7 | 8.2 | 4.7 | 4.0 |
| of it extra on free bites | 0 | 0.78 | 0 | 0.78 |
| free Shreds and Swipes a minute | 11.9 | 10.0 | 9.3 | 9.2 |
| free bites a minute | 4.7 | 1.9 | 1.2 | 1.9 |
| seconds a minute at the cap | 4.5 | 5.5 | 1.6 | 7.7 |
| global cooldowns unused, s a minute | 11.8 | 16.2 | 8.3 | 8.9 |
| of it with the next cast below 60 Energy | 4.4 | 8.4 | 3.5 | 5.6 |

- Ours' regeneration row is the remainder of the balance: it holds Twin Claw and extra haste.
- Tiger's Fury outside: ours comes at the pull, at full Energy, and again in Incarnation's last second. The short pulls cause this difference.
- No trinket gives Energy. Predator 202021 gives none in this client: it lengthens Tiger's Fury and scales builders with haste.
- Missed attacks: the reference's 1706 Shred, Rake and bite hits hold no miss, so a refund has no size. Shred and Rake carry the client's
  `SPELL_ATTR1_DISCOUNT_POWER_ON_MISS`, which `Spell.cpp` handles.

### Clearcasting's chance is right (`clearcasting.txt`, `procs-ref.txt`)

A replay of the logged auto-attacks and builders at 15.2 percent an auto-attack (7 a minute x 1.3), one stack a cast, gives 546 free
casts where the five logs hold 525. Spending the whole aura gives 446. Ours holds 475: 439 by the whole aura, 544 by one stack.

### Other players

**No other Feral at +22 or higher is cached.** Read instead: +17, +14, +7 and six raid finder players. The rules do not depend on the key
level: free builders an auto-attack are 0.125, 0.124, 0.125, 0.129 and 0.127 in the five logs that show both. The +14 player has no Clearcasting.
Their budgets cover the whole fight, trash and walks included, so compare their steps, not their totals.

## Cannot show

- Any effect of the fixes in play. (A two-stack Clearcasting adds its 15 percent damage once, in the core and in the archive: `../i1903fg/README.md`.)
- Energy between casts; the combo points at a cast (assumed 5 for a finisher).
- Packs: the Apex losses are larger there (the reference has 5.7 free finishers a minute over the run).

## What one combined party run can check

In this directory, `DB` = the run's bots-events `.sqlite` and its run numbers (`file.sqlite:8,9`), with
`uv run -q --with 'click>=8.5,<9' python -B`:

| check | command | before | expected |
|---|---|---|---|
| Free Ferocious Bite or Ravage, Energy step | `energy.py steps DB` | -25 | +10 |
| Paid bite in Incarnation | `energy.py steps DB` | -33 | -28 |
| Clearcasting stacks lost | `energy.py budget DB` | 2.6 / 3.2 a minute | not above 0.1 |
| Free Shreds and Swipes an auto-attack | `clearcasting.py DB` | 0.112 | 0.125-0.13 |
| Extra Energy on free bites | `energy.py steps DB` only: `budget` assumes it is taken | | |
| Shreds and Swipes a minute outside Incarnation | `energy.py budget DB` | 22.4 | about 25.5 |

`energy.py extract PKL` rebuilds the reference's file for the `PKL` forms.

## Offline checks on 7e96b045991

`worldserver` boots on it; 53 `did not pass Validate` lines, as before; `DBErrors.log` differs from i1903ea's boot only in
`couldn't load path` lines; `sixth-round.check` 9/9; 719540 assertions in 423 offline tests pass; `rotation-dsl-tree`, `dslcheck-pool`,
`dslcheck-siblings`, `dslview-kits`, `bot-event-log-schema` pass; `--verify-migrations` carries all 54 rows; SQL check `verdict: ok`.
