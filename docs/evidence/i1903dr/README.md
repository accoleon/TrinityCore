# Arms Warrior and Outlaw Rogue against the +24 reference: spells, resources, rotation rows (item 1903)

Offline run: code, spell data, SimulationCraft and the i1903df archive (runs 2 and 3, 18 parties); no staged fight. The debug lines
quoted below come from the slice's own questing Outlaw (Saedragliax) while it quested.

- `uptime.py` -> `uptime-df.txt`: seconds in combat and in melee reach, power at each cast, casts per in-combat minute.
- `rates_by_targets.py` -> `rates-by-targets-df.txt`: casts per minute at 1-2, 3-6 and 7+ targets.
- `ref_seq.py SPEC FROM TO`: the reference's cast sequence.
- `anger_management.py` -> `anger-management-df.txt`: Colossus Smash's recovery with Anger Management per enemy hit and per cast.
- `boot.check`: migration, script bindings, rotation rows, no refused script.
- `stats.stage`: the two bots alone, to read `bots stats`.

## What the archive says before any change

- The census divides our casts by the wall-clock window; we are in combat 46-47% of it, the reference 220 of 270 s. In combat we are
  in melee reach 92-93% of the time. The cpm figures of 0.3-0.4 are mostly this.
- Most of our combat has fewer than 7 targets (Outlaw 330 of 9714 s at 7+); the reference has 180 of 220 s at 7+. This is the pack size gap.
- Outlaw casts per minute at 7+ targets, reference / ours: Between the Eyes 13.0 / 6.7, Blade Flurry 9.0 / 5.5, Blade Rush
  6.0 / 3.1, Coup de Grace 2.7 / 1.3, Dispatch 10.0 / 13.6, Sinister Strike 10.7 / 10.9.
- Outlaw Energy at cast was 200 / 200 / 250 (p10 / p50 / p90): always at its cap, never short.
- The reference's Blade Flurry count holds each cast twice (13877 and 426586).
- Arms: Mortal Strike's gap is a counting difference. The reference log shows Unhinged's automatic Mortal Strikes (about five per
  Bladestorm) as casts; ours are triggered and not counted as casts.

## Outlaw spells

| spell | retail / SimulationCraft | ours before | change |
|---|---|---|---|
| Fatal Flourish 35551 | off-hand swings, Pistol Shot, Main Gauche: 25% for 8 Energy; a swing's chance x weapon speed / 2.6 | every swing and ability, 100% | `spell_rog_fatal_flourish` + `spell_proc` |
| Alacrity 193539 | "Haste increased by $s1/10 %": 3% at rank 2 | 30% haste | `spell_rog_alacrity` divides by 10 |
| Restless Blades 79096 | counts effective combo points: a free Dispatch's maximum, a supercharged point's +3, Coup de Grace's +5 | the combo points paid | reads the finisher's effective points |
| Ruthlessness 14161 | effective points; above 100% one point is sure and the rest rolls for a second; a free Dispatch counts only its bonus points; one roll per cast | paid points, at most one; Between the Eyes could also roll on its self-hit | same |
| Restless Blades 79096, proc rule | once per finisher | Between the Eyes procced twice (its bonus aura on the rogue, then its shot); any other hit started the 100 ms proc cooldown and could swallow a finisher's | `CheckProc`: finishers only, not Between the Eyes on the rogue |
| Coup de Grace 441776 | with the 4-piece's 1301405 acts at maximum points and spends none; adds Palmed Bullets | free cast spent the held points; no Palmed Bullets | fixed |
| Gravedigger 1265862 / 1265863 | effective points of the finisher | a free Dispatch rolled at 0 points for Palmed Bullets | fixed |
| Killing Spree 51690 | strike period shortened by haste (reference: a pair every 0.33 s inside Adrenaline Rush, 0.24 s with Bloodlust); a supercharged point adds damage only | 0.41 s | period and duration hasted by script |
| Cloud Cover 441429 | Adrenaline Rush: 6 s cloud + 6 s; each attack applies Fazed for 6 s, one more stack for Outlaw | nothing | `spell_rog_smokescreen` on 441640 |
| Between the Eyes, Gravedigger 1265861 | the second stack lands before the hit's damage | after | none: small, left open |

Cloud Cover: 137036's effect 8 (-1) lowers Smokescreen's +2 to +1, so an Outlaw's Fazed stacks to 2. The size of the cloud
(areatrigger 32665) is not in the client data, so the rogue is taken as staying in it, as SimulationCraft does; leaving early is not modelled.

Audit rows that need nothing:

| row | why |
|---|---|
| Surprising Strikes 441273, Nimble Flurry 441367, Hoodwink 1276626, Dragon-Bone Dice 1259481 | modifiers of buffs and debuffs the audit does not list as the player's spells (Flawless Form, Fazed, the Roll the Bones sets); the core applies them |
| Flashing Steel 1276630, Clever Combatant 1276679, Quick Draw 196938, Fan the Hammer 381846, Deft Maneuvers 381878, Thistle Tea 469779 | read by the Unseen Blade, Pistol Shot, Blade Flurry and Thistle Tea scripts |
| Devious Stratagem 394321 | additional combo point cost: `SpellInfo::CalcPowerCost` reads it; Killing Spree spent 7 points |
| Smoke 441247 | Fazed's effect 5 (aura 645, 5% less damage taken from the target) has no core handler. **Not implemented**: a defensive effect, no damage or cast rate |
| So Tricky 441403 | Tricks of the Trade 1224098 for an hour; an action override and a label duration modifier, both core; the bot casts 1224098 on the tank |
| Deadly Precision 381542 | critical strike modifiers by class mask and by label; the core applies both |

## Arms spells

Changed: **Anger Management 152278** ("Every 20 Rage you spend reduces the remaining cooldown on Avatar and Colossus Smash by 1 sec"). It had no
`spell_proc` row, so it procced in the default hit phase, once for every enemy an area ability hit: one Cleave on ten enemies counted its Rage
ten times. In the archive our Colossus Smash comes every 18-24 s (peak at 21 s), the reference's every 29-32 s; Avatar 1.7 against 0.8 a
combat minute. Replaying the archive's casts, Colossus Smash is ready again after 25.1 s (median) with the cut per enemy hit and 28.5 s once per
cast; we recast it after 22.9 s. The new row makes it proc once per cast. This lowers our Avatar and Colossus Smash rates, so it lowers Arms damage;
it also holds for Fury (Recklessness) and Protection (Shield Wall).

The audit's rows need no change:

| row | why |
|---|---|
| Deadly Focus 1270718 | label 5931 is Executioner 445584, a buff: the core applies it |
| Bloodletting 383154 | label 6712 is the Rend bleed 388539; effect 2 is read by `spell_warr_rend_bleed` |
| Massacre 281001 | effect 0 replaces Execute with 281000, whose own target aura state is the 35% one; effect 1 is tooltip text |
| Avatar 107574, Barbaric Training 383082, 137049 effect 13 | the unmatched effects belong to the other specs' abilities |
| Impale 383430 | effect 0 is the talent; effect 1 is an empty dummy |
| Demolish 436358 | Colossus tree, not selected |
| Fearless 1271925 | Berserker Rage only, which this build does not know |
| Battlefield Commander 424742 | shout modifiers; Battle Shout's part is scripted; Rallying Cry's modifiers are generic |
| 462115, 1256919, 462116, 137047, 319158 | zero amount, player-versus-player modifiers, or data dummies without text |

## Resources and cooldowns

- Outlaw Energy: at 100% Fatal Flourish restored 8 Energy on each swing and each hand-cast ability. That kept Energy at its cap. Now
  an off-hand swing (1.8 s weapon) has 17.3%, Pistol Shot and Main Gauche 25%. Energy should bind as it does for the reference.
- Alacrity gave the Outlaw 24.55% x 1.30 haste against the reference's 1.24-1.25 total. **Its removal lowers swing and Energy rates**, so
  measured Outlaw damage may fall in the next party run before the extra cooldown reduction makes up for it.
- Restless Blades: 1.0 s per point, x1.4 at Triple Threat and Jackpot. A supercharged Killing Spree now counts 10 points and a free Dispatch
  7 instead of 0.
- Arms Rage: 6% of casts below 20 Rage; not short. Tactician rolls 30% per Rage-costing cast as SimulationCraft does; the free
  Sudden Death Execute rolls too, as the tooltip says (SimulationCraft leaves it out).
- Arms cooldowns: Colossus Smash and Avatar were too fast (Anger Management, above). Cleave 15.2 a minute against 16.0 at 7+ targets; Bladestorm 2.9 against 2.4.

## Rotation rows

| row | reference / SimulationCraft | ours before | change |
|---|---|---|---|
| Outlaw Pistol Shot | with Fan the Hammer at 4+ missing points, or Opportunity at 6 charges or under 2 s | at 2+ missing points: wastes up to two points | new condition; new gate `aura_charges(id)`, because Opportunity counts charges and `aura_stacks` always read 1 |
| Outlaw Pistol Shot, last row | waits for Sinister Strike's Energy | cast at any points | only without Fan the Hammer |
| Outlaw Killing Spree | 0.3-4.4 s after each Adrenaline Rush | whenever ready, after Between the Eyes | first finisher inside Adrenaline Rush, or with it over 2 min away |
| Outlaw free Dispatch (1301405) | while Between the Eyes recovers | always first | same condition |
| Outlaw Roll the Bones | re-roll one set; two sets only with Loaded Dice | both only with Loaded Dice | SimulationCraft's condition |
| Outlaw Blade Flurry, Roll the Bones | cost 15 and 25 Energy | no Energy test | `affordable` |
| Arms Spell Reflection | on cooldown in combat (2.0 a minute at 7+) | needed an attacker on the warrior (0.6) | on cooldown with a target |
| Arms, other rows | order and rates match at 7+ except Execute 12.5 / 16.0 and Overpower 8.2 / 11.2 | | none: no refusing gate found offline |
| Kick, Pummel | 3.0 / 2.4 and 3.8 / 2.1 at 7+ | | none: assigned by the party's kick controller, not by these rows |

## Checks

| mechanic | check | result |
|---|---|---|
| Alacrity | `bots stats Saedragliax` before and after | amount 30 -> 3; spell haste multiplier 0.6176 -> 0.7795 (other buffs differ between the readings) |
| Fatal Flourish | debug lines | off-hand swing 17.3%, Pistol Shot and Main Gauche 25.0%, no other source |
| Effective combo points | debug lines | Killing Spree at 7 (+3): Restless Blades 10 points, -14000 ms at x1.4; Ruthlessness 200%, +2 |
| Killing Spree haste | debug line | 7 strikes in 2191 ms inside Adrenaline Rush |
| Cloud Cover | debug lines | Fazed at 2 of 2 stacks, 6000 ms |
| `aura_charges` | `dslcheck.py --check-engine`, boot | vocabulary agrees, row loaded; Pistol Shot spent 3 of 6 charges |
| Build and boot | the commit before this table, 2b754631949, rebuilt and booted; `boot.check`; DBErrors.log compared with the base boot | rev ok; 10 of 10 pass; no new line |
| Anger Management | archive replay, `boot.check` | row applied with the cast phase; **no live line** |
| Restless Blades proc rule | code only | the double proc was seen before the fix; **no live line after it** |
| Free Dispatch and Coup de Grace points, Palmed Bullets | code only | **no live line** |

The last three were not seen because the two bots stopped fighting after the last boot: the Outlaw's quest walk stalled at a Translocation Portal and
the Arms bot had no quest goal. The next party run should read them with `Logger.spells.rogue=2` and `Logger.spells.warrior=2`.
