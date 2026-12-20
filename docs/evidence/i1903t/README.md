# i1903t: Outlaw Rogue talent audit and the Trickster hero tree (item 1903)

Base: bots 6e80d8cf45d. Reference: Rq8vjW6TXLaMwYPA#1, the Outlaw player (actor 5), The Hoardmonger window
(`../i1903q/RAW-WINDOWS.md`). The talent string is the stage file's (`../i1903l/den-key2.stage`), decoded by
`talent_decode.py 852 <string>` into `ref-talents.tsv`; `spell_effects.py` dumps each talent's SpellEffect rows
(`talent-effects.txt`). Slice loggers: `Logger.spells.rogue=2`, `Logger.spells.dmgcalc=2`.

## Talent audit (reference build against `spell_rogue.cpp` at 6e80d8cf45d)

"generic" = every effect is a modifier / stat / proc-trigger aura the core applies with no script.
"boot error" = the script's hook does not match the client data (`did not match dbc effect data` at boot): the handler never runs.

| talent | spell | state before | this slice |
|---|---|---|---|
| Unseen Blade | 441146 (dummy) | no script: 0 hits | scripted: Sinister Strike, Ambush, Pistol Shot (Clever Combatant) strike 441144, apply Fazed 441224, 459485 cooldown, proc cooldown 750 ms |
| Flawless Form | 441321 (dummy) -> 441326 | no script: never applied | stack per Unseen Blade, per Killing Spree, +5 from Coup de Grace on a Fazed target |
| Coup de Grace | 441423 (dummy) -> 441786, 462127, 441776, 462140/462239/462240 | no script | Escalating Blade per strike; at 4 stacks 462127 overrides Dispatch with 441776 (the bot's DSL resolves the override); 3 strikes at 0/300/1000 ms, combo points + EFFECT_2 |
| Disorienting Strikes | 441274 (EFFECT_1 dummy) | no script | Killing Spree grants EFFECT_1 Unseen Blade strikes past its cooldown |
| Flashing Steel | 1276630 (EFFECT_1 dummy) | no script | EFFECT_1 % chance to strike twice; EFFECT_0 label modifier generic |
| Clever Combatant | 1276679 | generic modifiers | also enables the Pistol Shot trigger |
| Nimble Flurry | 441367 (EFFECT_1/2 dummy) | no script | not done (Subtlety-only proc in SimulationCraft; Outlaw gets Flawless Form's EFFECT_2 Blade Flurry bonus, label generic) |
| Cloud Cover / Smoke / So Tricky / Devious Distractions / Hoodwink | 441429, 441247, 441403, 441263, 1276626 | dummy / utility | not done (no damage share; Devious Distractions applies Fazed on Main Gauche hits in SimulationCraft: open) |
| Surprising Strikes, Thousand Cuts | 441273, 441346 | generic | - |
| Acrobatic Strikes | 455143 (proc trigger 455144) | no 455144 in any DmgDone modifier list of i1903q (auto attacks are not in the dmgcalc lines) | not verified |
| Cut to the Chase (spec spell) | 51667 | Eviscerate/Envenom only: Dispatch never granted Slice and Dice, the rotation casts none -> Slice and Dice 0% (50% attack speed + Swift Slasher) | Dispatch and Coup de Grace grant 3 s per combo point |
| Blade Flurry | 13877 | boot error (EFFECT_0 hooked as SPELL_AURA_110, the data has a dummy): no cleave | bound to the dummy; copies EFFECT_1 (28)% to up to EFFECT_2 (+Dancing Steel) enemies in melee range |
| Mastery: Main Gauche | 76806 | fires on every damage event | Blade Flurry copies and Main Gauche excluded (otherwise Blade Flurry feeds itself: 5751 copies in minutes on the first build) |
| Killing Spree | 51690 | boot error on EFFECT_1 (hit + area target hooks): 0 Killing Spree damage (57841/57842) in i1903q and this slice | open |
| Blade Rush | 271877 | no 271881 damage line in i1903q or this slice | open |
| Gravedigger (BtE 2 stacks) | 1265861 (dummy) | no script | Between the Eyes hit on the caster adds a second bonus stack at EFFECT_0 % |
| Gravedigger (Palmed Bullets) | 1265863 | scripted | - |
| Ace Up Your Sleeve | 381828 | scripted (finisher script) | - |
| Restless Blades | 79096 | scripted | - |
| Ruthlessness, Swift Slasher, Grand Melee 1259469, Opportunity, Roll the Bones sets, Outlaw 12.1 set | | scripted / generic | Grand Melee 193358 buff: boot error (EFFECT_0 dummy hook) |
| Fan the Hammer | 381846 (dummy) | Pistol Shot Opportunity script handles charges | - |
| Deft Maneuvers | 381878 (EFFECT_1-3 dummy) | no script: Blade Flurry grants no combo points per target (reference casts Blade Flurry 7/min with 426586) | open |
| Improved Adrenaline Rush | 395422 (dummy) | no script: no combo points on Adrenaline Rush | open |
| Supercharger / Forced Induction | 470347, 470668 (dummy) | no script | open |
| Sleight of Hand, Loaded Dice, Keep It Rolling, Preparation, Fast Action, Expert Duelist, Crescendo of Violence, Deep Cuts, Menacing Rush, Devious/Deeper Stratagem | | scripted or generic | - |
| Danger Sense, Thistle Tea, Atrophic Poison, Leeching Poison, Tricks of the Trade, Alacrity | | utility / scripted | - |

Other boot errors in the same file: `spell_rog_sinister_strike` (193315 EFFECT_2), `spell_rog_deepening_shadows`,
`spell_rog_kingsbane` (Subtlety/Assassination).

## Changes

- `spell_rogue.cpp`: `RogueTrickster` namespace + `spell_rog_unseen_blade_trigger`, `spell_rog_coup_de_grace`,
  `spell_rog_coup_de_grace_damage`, `spell_rog_trickster_killing_spree`; Dispatch / Coup de Grace call
  `TriggerCutToTheChase`; Gravedigger 1265861; Blade Flurry 13877 hook and cleave; Main Gauche loop guard.
- `sql/updates/world/master/2026_12_19_09_world_rogue_trickster_scripts.sql`: the script bindings.
- Rotation unchanged: Coup de Grace is cast through the Dispatch rule (override); see Next.

## Results

See `prehit-after.txt` (copies e/f, pre-armor per-hit medians against the reference) and the report.

### Per hit before armor, trash before The Hoardmonger (`prehit-after.txt`, copies e/f, final build)

| ability | before (i1903q) | copies c/d (Main Gauche loop) | e/f |
|---|---|---|---|
| Dispatch | 0.55 | 0.58 | 0.84 (1 hit) |
| Between the Eyes | 0.47 | 0.55 | 0.59 |
| Sinister Strike | 0.61 | 0.60 | 0.65 |
| Pistol Shot | 0.65 | 0.65 | 0.70 |
| Unseen Blade 441144 | 0 hits | 0.66 (26 hits) | 0.67 |
| Coup de Grace 462140-462240 | 0 hits | 0.59 (4 hits) | - |
| Main Gauche | | 0.70 (1550 hits: loop) | 0.94 |

The run did not reach The Hoardmonger: the host's /tmp (tmpfs, 94G) filled to 0 bytes free during the run, so the
stack was taken down. No damage-per-second or swing-rate number on the boss.

## Next

- The Check run on The Hoardmonger: 2 copies of `../i1903l/den-key2.stage` on this branch, then `prehit_compare.py`
  and `telemetry encounter <id> --ref`; Slice and Dice is now up (Cut to the Chase lines, capped at 62.4 s), so the
  swing rate needs its read there.
- Open defects from the audit: Killing Spree 51690 boot error (no 57841/57842 damage), Blade Rush 271881 no damage
  line, Deft Maneuvers 381878 (Blade Flurry combo points; the reference casts Blade Flurry 7/min single target),
  Improved Adrenaline Rush 395422, Supercharger 470347, Grand Melee 193358 hook, Devious Distractions 441263, Acrobatic
  Strikes 455144 uptime unread (auto attacks carry no dmgcalc line).
- The per-hit gap left on Dispatch/Between the Eyes/Sinister Strike (0.6-0.85) after Flawless Form: the Between the
  Eyes bonus stacks, Fazed's taken modifier (not in `post`) and the attack power gap (0.91) are the next reads.
