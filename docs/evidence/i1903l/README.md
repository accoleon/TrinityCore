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
- `Spell.cpp` (encounter report): a triggered cast of an active spellbook spell counts as a cast (Unhinged's Mortal
  Strike), as the combat log's SPELL_CAST_SUCCESS Warcraft Logs counts; a spell's repeat of itself (Fan the Hammer's
  extra Pistol Shots, `m_originalCastId` entry == spell id) does not. The second half was added after the measured run
  (the run counted Fan the Hammer shots: Pistol Shot 36/min); it is built, not measured.
- No root-repo telemetry change is needed: the count is made in the encounter report the telemetry reads.

## 4. Boot-time Validate() failures of the roster classes (read, not changed)

- `spell_gen_trigger_exclude_caster_aura_spell` on Tiger Palm 100780 / Blackout Kick 205523 (and 17 other spells): the
  current spell data has ExcludeCasterAuraSpell 0, so there is nothing to apply; no gameplay effect.
- `spell_warr_sweeping_strikes` on 18765/35429: both ids and the extra attacks 12723/26654 are gone from the client
  data. The current Sweeping Strikes 260708 has no script: its ChainTargets spell modifier (EFFECT_0) works natively,
  its 75% secondary-target damage (EFFECT_1 dummy) is not implemented. Irrelevant on a single boss.
- `spell_warr_improved_whirlwind_cleave` 394062/394063 (Fury), `spell_dru_eclipse_aura` 48517/48518 (Balance): not
  roster specs.

## 5. Casts per minute, before (i1903d pulls 1-2) / after (this run, encounters 1-2), The Hoardmonger, top-5

See `cpm-hoardmonger-after.txt` and `../i1903i/before-cpm.txt`.

## 6. Damage per cast (the gap that remains)

`percast_compare.py` (`percast-before.txt` i1903d, `percast-after.txt` this run). Single-target abilities whose damage per
cast is far under the reference's: Feral Rip 0.15, Ferocious Bite 0.22, Rake 0.42; Brewmaster Tiger Palm 0.39, Blackout
Kick 0.45; Arms Overpower 0.28, Mortal Strike 0.69, Execute 0.65; Outlaw Dispatch 0.39, Between the Eyes 0.43;
Restoration Lightning Bolt 0.79. Missing damage sources: Unseen Predator 1263660 (Feral, 44k/s in the reference, talent
1263657, no script), Overwhelming Force 452333 (Brewmaster, 23k/s, talent 451024, no script).
