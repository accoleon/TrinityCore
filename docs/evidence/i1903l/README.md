# i1903l: gear and stats, casts per minute and damage per cast on The Hoardmonger / Sentinel of Winter (+2) (item 1903)

Base: slice/i1903i b4d068676df (Restless Blades Validate fix, Sal'salabim's Strength, Brewmaster Tiger Palm). Staging:
`den-key2.stage` (the i1902a reference party with the reference's exact SimulationCraft gear, `keystone 586 2`), staged
three times at once (`--suffix a|b|c`, fresh instances), plus one gear-check copy `x`. Telemetry run_id 1 of this slice.

## 1. Gear and stats (stats at the pull, telemetry `Encounter pull stats`, copy a, encounter 1)

| spec | ilvl ours / ref | primary ours / ref | crit | haste | mastery | vers | stamina |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 335.8 / 335 | Agi 2883 / 2520 | 1486 / 1154 | 512 / 215 | 863 / 818 | 647 / 1486 | 66546 / 66597 |
| Shaman-Restoration | 338.4 / 338 | Int 3655 / 3762 | 1129 / 1154 | 753 / 621 | 459 / 634 | 839 / 1209 | 51969 / 52083 |
| Druid-Feral | 335.8 / 335 | Agi 2481 / 2676 | 869 / 788 | 837 / 917 | 1278 / 1481 | 328 / 164 | 45433 / 45516 |
| Warrior-Arms | 339.1 / 339 | Str 3042 / 3238 | 1038 / 1115 | 950 / 1167 | 947 / 830 | 264 / 543 | 49867 / 49976 |
| Rogue-Outlaw | 338.9 / 338 | Agi 2822 / 3035 | 1104 / 1359 | 773 / 958 | 561 / 514 | 741 / 747 | 47642 / 47746 |

Item level and stamina match to the point (the bonus ids, enchants and gems apply: `bots stats` lists every slot's
bonus list and stats, `gear-stats.txt`). Primary stat is 3-7% under the reference on four specs (the reference's
food/augment rune at the pull is the likely difference); secondaries are within the reference's spread except
Brewmaster and Arms versatility. **Gear is not the gap**; no gear fix.

## 2. The reference fights are not single-target

`damage_done.targets` of the reference windows: on The Hoardmonger the party does 1.55M/s, of which **837k/s on the
boss** and 714k/s on pulled trash (Thornclaw Gatherer, Earthwhisper Tender, Territorial Matriarch, Curious Yearling);
on Sentinel of Winter 1.72M/s, **804k/s on the boss** (Frostfang, Frigid Mauler, Terra Rumbler, Fractured Shivercore).
Our pulls are the boss alone (`1 targets` in the encounter close line). So the area abilities (Blade Flurry 170k/s of
the Outlaw's 294k/s, Bladestorm, Reap the Storm, Keg Smash, Healing Rain) and their casts per minute are not comparable
on these bosses; the fair party measure is damage on the boss: **ours ~489k/s vs 837k/s (0.58)**.

## 3. Changes

- `spell_rogue.cpp` `spell_rog_finisher_combo_point_damage`: Ace Up Your Sleeve 381828 (Between the Eyes hit, 3% per
  combo point: 394120's 4 combo points and a cooldown reset) and Gravedigger 1265863 (Dispatch hit, 12% per combo point:
  a Palmed Bullets 1265931 stack; at 6 stacks Gravedigger 1265935; the next Between the Eyes is free, deals damage for
  the combo points held, grants 1279356's 6 combo points, resets its cooldown and spends the stacks), as SimulationCraft's
  `between_the_eyes_t::execute` / `trigger_palmed_bullets`. SPELL_AURA_TRIGGER_SPELL_ON_STACK_AMOUNT (542) is not
  implemented in the core, so the script applies 1265935 at the stack amount.
- `spell_monk.cpp`: Overwhelming Force 451024 (Master of Harmony): Tiger Palm and Blackout Kick deal EFFECT_0 (15%) of
  their damage again to the target as 452333 (SimulationCraft `overwhelming_force_t::impact`; the splash to other
  enemies is not done).
- `Spell.cpp` (encounter report): a triggered cast of an active spellbook spell counts as a cast (Unhinged's Mortal
  Strike), as the combat log's SPELL_CAST_SUCCESS that Warcraft Logs counts; a spell's repeat of itself (Fan the
  Hammer's extra Pistol Shots: `m_originalCastId` entry == spell id) does not. Wave 1 ran before the second half (Pistol
  Shot counted 32-36/min there); wave 2 counts 9-10 casts for 27-30 Pistol Shot hits per pull. No root-repo telemetry
  diff is needed: the count is made where the telemetry reads it.
- `configs/worldserver.conf` (slice only): `Logger.spells.rogue=2,Server` so the Restless Blades / Ace Up Your Sleeve /
  Gravedigger debug lines are written.

## 4. Boot-time Validate() failures of the roster classes (read, not changed)

- `spell_gen_trigger_exclude_caster_aura_spell` on Tiger Palm 100780 / Blackout Kick 205523 (and 17 other spells): the
  current spell data has ExcludeCasterAuraSpell 0, so there is nothing to apply; no gameplay effect.
- `spell_warr_sweeping_strikes` on 18765/35429: both ids and the extra attacks 12723/26654 are gone from the client
  data. The current Sweeping Strikes 260708 has no script: its ChainTargets spell modifier (EFFECT_0) works natively,
  its 75% secondary-target damage (EFFECT_1 dummy) is not implemented. Irrelevant on a single boss.
- `spell_warr_improved_whirlwind_cleave` 394062/394063 (Fury), `spell_dru_eclipse_aura` 48517/48518 (Balance): not
  roster specs.


## 5. Runs (telemetry run_id 1, one slice; boot 1 = wave 1, boot 2 = wave 2 on the final build 64edd2a9a5b)

| wave | copy | encounter | boss | result | time |
|---|---|---|---|---|---|
| 1 | a/b | 1, 2 | The Hoardmonger | kill | 50.4, 48.9 s |
| 1 | b | 3 | Sentinel of Winter | kill | 44.8 s |
| 1 | b | 4 | Nalorakk | kill | 74 s (not used) |
| 2 | d/e/f | 5, 6 | The Hoardmonger | kill | 45.7, 50.5 s |
| 2 | e | 7 | Sentinel of Winter | kill | 38.4 s |

Copies run concurrently in their own instances. Copy c of wave 1 wiped on trash before The Hoardmonger and left the
instance (tank death, then all five; `Bots.log` combat_facing_end `why death`); copy a of wave 1 was cut by the wave-2
rebuild; one wave-2 copy had not reached Sentinel of Winter when the run stopped. Proc reads (wave 2, Server.log):
`Ace Up Your Sleeve 381828` 29 lines (`Saedragliaxe Between the Eyes at 6 combo points resets its cooldown`),
`Gravedigger 1265863` 89 (8 `free Between the Eyes at 7 combo points`), `Restless Blades 79096` 232; Overwhelming Force
452333 damage rows 356k and 414k in encounters 5 and 6.

## 6. Casts per minute, top-5 of the reference player (before = i1903d pulls 1-2 / 3-4; after = wave 2)

The Hoardmonger (`../i1903i/before-cpm.txt`, `cpm-wave2.txt`):

| spec | ability | ref | before | after | ratio after |
|---|---|---|---|---|---|
| Feral | Shred | 19.29 | 26.84 | 23.06 | 1.20 ok |
| Feral | Ferocious Bite | 10.66 | 6.87 | 7.48 | 0.70 |
| Feral | Ravage | 7.36 | 4.37 | 3.74 | 0.51 |
| Feral | Rake | 4.82 | 5.62 | 5.61 | 1.16 ok |
| Feral | Skull Bash | 3.55 | 0 | 0 | interrupt, no cast to kick |
| Arms | Mortal Strike | 19.29 | 9.99 | 22.44 | 1.16 ok |
| Arms | Execute | 14.21 | 17.48 | 14.34 | 1.01 ok |
| Arms | Overpower | 8.12 | 7.49 | 4.99 | 0.61 |
| Arms | Cleave | 5.58 | 3.75 | 6.86 | 1.23 ok |
| Arms | Heroic Strike | 5.08 | 4.99 | 4.99 | 0.98 ok |
| Outlaw | Sinister Strike | 17.00 | 21.85 | 15.58 | 0.92 ok |
| Outlaw | Between the Eyes | 12.18 | 2.50 | 6.23 | 0.51 |
| Outlaw | Dispatch | 10.66 | 17.48 | 15.58 | 1.46 |
| Outlaw | Blade Flurry | 7.11 | 0 | 0 | area: the reference pulls 4 trash packs into the boss |
| Outlaw | Pistol Shot | 6.60 | 11.24 | 11.84 | 1.79 |
| Brewmaster | Gift of the Ox | 26.14 | 0 | 0 | orb pickup heals, not a cast |
| Brewmaster | Tiger Palm | 11.93 | 3.12 | 12.47 | 1.04 ok |
| Brewmaster | Blackout Kick | 11.68 | 12.48 | 10.60 | 0.91 ok |
| Brewmaster | Keg Smash | 10.41 | 9.99 | 8.73 | 0.84 ok |
| Brewmaster | Breath of Fire | 10.15 | 4.37 | 9.35 | 0.92 ok |
| Restoration | Chain Heal | 8.63 | 0.62 | 5.61 | 0.65 |
| Restoration | Riptide | 6.85 | 4.37 | 5.61 | 0.82 ok |
| Restoration | Flame Shock | 4.57 | 8.11 | 6.86 | 1.50 |
| Restoration | Healing Wave | 4.31 | 1.25 | 0.62 | 0.14 |
| Restoration | Lava Burst | 3.05 | 9.99 | 8.73 | 2.87 |

Sentinel of Winter after (encounter 7, `cpm-wave2.txt`): Brewmaster 4/5 (Gift of the Ox), Arms 4/5 (Execute 0.64), Outlaw
3/5 (Between the Eyes 0.84, Dispatch 1.40, Blade Flurry 0.21), Feral 2/5, Restoration 2/5.

Pass rule (each spec's top-5 within 0.75-1.33): **fail**. Within the rule on The Hoardmonger: Brewmaster 4/5, Arms 4/5,
Outlaw 2/5, Feral 2/5, Restoration 1/5. The misses left are of three kinds: (a) not rotation casts (Gift of the Ox orb
heals, Skull Bash interrupts), (b) area/healing demand of a +24 fight with trash pulled into the boss that a +2 boss
alone does not have (Blade Flurry, Chain Heal, Healing Wave, Lava Burst filler), (c) Feral finishers (Ferocious Bite +
Ravage 11.2 vs 18.0 per minute) and Outlaw Between the Eyes (6.2 vs 12.2, Dispatch takes the other finishers: 21.8 vs
22.8 finishers in total).

## 7. Damage on the boss vs the reference (player output does not scale with the keystone level)

| boss | ref boss health / dps | ours boss health / kill / dps | ratio | ref kill scaled to our health |
|---|---|---|---|---|
| The Hoardmonger | 198.0M / 837k/s | 24.3M / 45.7, 50.5 s / 505k/s | 0.60 | 29.0 s (ours 48.1 s) |
| Sentinel of Winter | 177.8M / 804k/s | 21.9M / 38.4 s / 570k/s | 0.71 | 27.2 s (ours 38.4 s) |

Per spec on The Hoardmonger (all targets; `percast-wave2.txt`): Arms 0.69, Restoration 0.64, Brewmaster 0.49 (before
0.25), Feral 0.40, Outlaw 0.33.

## 8. Damage per cast (the gap that remains)

`percast_compare.py` (`percast-before.txt` i1903d, `percast-wave1.txt`, `percast-wave2.txt`). Single-target abilities whose
damage per cast is far under the reference's, The Hoardmonger: Feral Rip 0.15 (tick 35k avg), Ferocious Bite 0.22,
Ravage 0.43, Rake 0.42; Brewmaster Tiger Palm 0.39, Blackout Kick 0.45; Arms Overpower 0.28, Mortal Strike 0.69, Execute
0.65; Outlaw Dispatch 0.39, Between the Eyes 0.43, melee 0.52 of the reference's damage per second; Restoration
Lightning Bolt 0.79, Lava Burst 0.56. Missing damage sources: Unseen Predator 1263660 (Feral, 44k/s in the reference;
talents 1263657 and ranks 2/3 in SimulationCraft `unseen_attack_t`, no script), Tiger's Tenacity 391872 (Feral combo
points, no script). The reference's per-cast numbers on area spells include the pulled trash, so only single-target
spells compare.

## Next

- The largest remaining gap is damage per cast on single-target abilities (0.2-0.7) with matching gear and stats, not
  casts per minute. Rebuild one ability's damage from the spell data and SimulationCraft (Dispatch: AP coefficient
  0.6116 per combo point, `rogue_attack_t` multipliers; Rip: 0.3113 AP per 2 s tick) against a server hit with every
  multiplier listed (`bots stats` auras, `Unit::SpellDamageBonusDone`/`MeleeDamageBonusDone` factors) to find which
  multiplier is missing; the melee swing of the Outlaw (0.52) is the cleanest first case (weapon damage, AP, haste,
  versatility only).
- Feral: Unseen Predator (3 ranks) and Tiger's Tenacity are unscripted; Ferocious Bite + Ravage are 11/min vs 18.
- Outlaw: Between the Eyes 6/min vs 12 with Restless Blades, Ace Up Your Sleeve and Gravedigger working; check the
  45 s cooldown against retail's effective one (Restless Blades amount 14: 1.4 s per combo point).
- Compare on a boss with the reference's pull: the reference pulls 4 trash packs into The Hoardmonger and Sentinel of
  Winter (`damage_done.targets`), so area abilities and healer casts need that pull to compare.
- Sweeping Strikes 260708's 75% secondary hit has no script (the old 12723/26654 ids are gone).
