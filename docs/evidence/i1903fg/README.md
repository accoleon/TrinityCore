# Buffs that stack and have proc charges: what one cast spends (item 1903)

Offline. No party ran. Base: c38aad0972a (`slice/i1903ea`) merged with de58f0b7269 (`slice/i1903ez`).

An aura with proc charges loses the whole aura at its last charge, unless its `spell_proc` row has attribute 16
(`PROC_ATTR_USE_STACKS_FOR_CHARGES`). Then one proc takes one stack (`Aura::ConsumeProcCharges`).

**There is no general core rule to add.** The client gives Bulwark of Righteous Fury 386652 one charge and 5 stacks, as it does
the one-stack-a-cast auras, and retail drops all 5 at once. Each aura needs its own row or script.

A charge aura whose type is not a proc trigger and has no `spell_proc` row is never spent. The boot reports it in `DBErrors.log`
("non-proc aura type, it probably needs an entry").

## Changed

SQL: `sql/updates/world/master/2026_12_21_21_world_spell_proc_stacks_and_charges.sql`. "Log" is the Warcraft Logs cache.

| spell | spec | before | retail | now |
|---|---|---|---|---|
| Sudden Ambush 384667 | Feral, our build | two scripts rolled and both had to pass: 9 percent for 5 combo points, never on a free bite | log: 9 of 17 free and 12 of 42 paid finishers | one script, 30 percent, free bites count |
| the same script, also Frantic Momentum 391875 | Feral, our build | Primal Wrath rolls on every enemy hit | log: 3 and 4 of 15 Primal Wraths; Ravage 11 of 16, both buffs together each time | Primal Wrath rolls once a cast; Ravage and Ferocious Bite still roll per enemy hit |
| Stormstream Totem grant 1267089 | Restoration Shaman, our build | the totem removes the whole grant | log: 2 to 1 in 3 of 30 totem casts of the +24 reference | one stack a totem |
| Unleash Life 73685 | Restoration Shaman, our build | never spent: every Chain Heal and Healing Wave of 10 s gets the bonus, Riptide none | log: 48 removals, by Riptide 16, Chain Heal about 21, Healing Wave 10; Riptide's direct heal is about 25 percent larger | the next of the three spends one stack; Riptide gets the bonus |
| Essence Burst 369299 | Preservation Evoker | whole aura | log: 2 to 1 (one case); 359618 of the other specs already has 16 | one stack a cast; the set bonus flame fires per stack spent |
| Crushing Combo 1261056, 1261189 | Arms, not our build | any melee ability gives it, never spent | log: 2 stacks at Colossus Smash, 2 to 1 in 8 of 8 Cleaves | from Colossus Smash 167105, 2 stacks, one a Cleave |
| Burst of Power 437121 | Mountain Thane | 1 stack, dropped by any melee ability | tooltip: next 2 Bloodthirsts or Shield Slams | 2 stacks, one each |
| Lightweaver 390992, 390993 | Holy Priest | any helpful spell gives it, never spent | tooltip: Flash Heal gives it, the next Prayer of Healing uses it, up to 4 | so |
| Ashen Juggernaut 392536 | Warrior | attribute 16 on the passive talent: its first proc removes the talent | tooltip | attribute removed |
| Cold Blooded Killer 382245, 1264297 | Rogue | the row stood on the talent, so it never procced (the boot said so) | log: gained from Backstab and Shadowstrike, spent by Eviscerate and Secret Technique | the talent procs on a generator's critical strike; the finisher spends the buff |

The last two are the reverse case: attribute 16 where it does not belong.

No rotation row worked around a loss, so no `.dsl` changed. Rows read: 264 lines 73, 138, 170 and 181; 103 line 120.

## Estimated effect for our five specs

Projections from the i1903dj runs, not measurements.

| spec | effect |
|---|---|
| Feral | Sudden Ambush grants from about 660 to about 1370 in 3494 finishers, before overlap with a standing buff. Each makes a Rake, Shred or Swipe 50 percent stronger and a critical strike. Frantic Momentum falls on Primal Wrath, from 65 percent of casts to about 30 |
| Restoration Shaman | **Healing goes down.** In 324 Unleash Life windows 422 Chain Heals and Healing Waves had the bonus. Now the first spender does: 152 Riptides and 133 of the other two. So 289 casts in 443 minutes lose 25 percent. Stormstream: about one more totem per ten casts if our stacks match the reference; the archive does not record the grant |
| Arms, Outlaw, Brewmaster | none: their stacking buffs are right (Executioner's Precision, Sudden Death, Opportunity) |

The party's trinkets, runes, enchants and set bonuses hold no aura with both charges and stacks.

## All candidates (`candidates.tsv`)

List A: class auras with proc charges that can stack. List B: rows with attribute 16. Columns: client data, our row, script, what the
logs show (`rs` = one stack removed, `r_from2+` = removed from two or more), verdict.

The log writes `removebuffstack` and then `removebuff` at the same moment when a whole aura goes. `group.py` joins events within
150 ms. The retail column of the table does not, so read it with the verdict.

- **One stack a cast, right already**: 135700, 53390, 191634, 191877, 263725, 264571, 117828, 1253591, 435615, 52437, 1300219, 44544,
  114255, 116680, 195181, 1262830, 1216314, 359618, 85739, 373183, 472433; by script 195627, 116768, 441416, 1263962, 391401,
  1279437, 1263382.
- **Whole aura, right already**: by log 386633 (25 of 25 Mortal Strikes), 470077 (57), 390787, 273947, 393951 (one case), 59052; by
  tooltip 393931, 1265399, 1259486, 395006, 453329, 390617; 198300 by its script.

## Unknown, not changed

- 107 rows without a cached log are marked so in the table, with what ours does.
- 108839 Ice Floes, 386029 Brace for Impact, 372152, 390636, 409479 and old tier or PvP auras: no log decides them.
- 445206 Blessing of An'she: the logs show both 2 to 1 and 2 to 0.
- Never spent in ours, single charge, no stacks: 458689, 381668, 385842, 1244860, 1266735, 333889, 1301286, 1269322, 383009. None is in our builds.
- Talent effects missing in ours: 387154, 394203, 457167, 417282, 327510, 182104, 386652, 1266308, 446334, 334581; and Burst of Power's "no cooldown".

## Free casts and changed values (work point 3)

- **Free cast counted as nothing**: only the second Sudden Ambush script, now off. The other Feral, Outlaw and Paladin scripts already count
  a free finisher in full. Anger Management 152278, Critical Thinking 389306 and Frothing Berserker 392792 use the Rage paid, as
  their tooltips and SimulationCraft do. Runic Empowerment and Icy Talons with Sudden Doom, and Elemental's Aftershock: unknown.
- **Value changed at launch, read again at the hit**: none besides the Ferocious Bite that i1903ez fixed. Every `SetEffectValue` call was read.

## A two-stack Clearcasting adds its damage once

- **Code**: effect 2 of 135700 has the client attribute SuppressPointsStacking (64). `AuraEffect::CalculateAmount` then does not multiply by stacks.
- **Archive** (`cc2.txt`): non-periodic Shred and Swipe hits, compared within one run, bot, target, critical strike and buff state.

| stacks | damage ratio (two standard errors) |
|---|---|
| 1 against 0 | 1.159 (1.148 to 1.170) |
| 2 against 0 | 1.148 (1.125 to 1.171) |
| 2 against 1 | 0.989 (0.969 to 1.010) |

The line in `../i1903ez/README.md` is corrected.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fg` | builds, boots |
| `run-offline-tests.sh` in the slice's builder container | 719744 assertions in 452 cases pass |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits`, `bot-event-log-schema`, `bot-state-teardown` | pass |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `boot.check`, `../i1903ea/sixth-round.check` | 7/7, 9/9 |
| `DBErrors.log` against the merged base's boot | no new line but `couldn't load path` GUIDs; five lines about these spells are gone |
| failed `Validate()` lines | 53, as before |
| `wow-sql-migration check` | ok, 0 pending |

## What one combined party run can check

`DB` = the run's bots-events `.sqlite`, `RUNS` = its run numbers. Run in this directory.

| command | expected |
|---|---|
| `python3 amb.py DB` | second part, `free 22568 1244483` near 0.30 (was 0); `paid 285381` near 0.30 for 1244483 and 391876 (was 0.28 and 0.65) |
| `python3 effect.py DB RUNS` | `buffed CH/HW` no larger than the windows whose first spender is 1064 or 77472 (was 422 against 133) |
| `python3 cc2.py DB` | the ratios above |

Stormstream needs the totem casts per Riptide and Nature's Swiftness grant; the archive records no grant.

The scripts that read Warcraft Logs events (`extract.py`, `cand.py`, `candlist.py`, `table.py`, `group.py`, `tip.py`, `heal.py`, `ul.py`, `fin.py`)
keep their work files in `/tmp/fg`, which also needs tab-separated dumps of the slice's `spell_proc` (`proc.tsv`) and `spell_script_names` (`scr.tsv`).
