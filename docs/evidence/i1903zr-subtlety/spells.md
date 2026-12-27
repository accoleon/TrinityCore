# Subtlety Rogue: the 97 spells of the build

Sources: client data 12.1.7.71586 (effects, masks, labels), SimulationCraft `sc_rogue.cpp`, log `VqtQ1w4mBkYLD68A#29` (amount and unmitigated amount per hit), our code and set `i1903yx` run 3.
"no part": the effect concerns another specialization or no spell of this one. Copies and echoes stand in `copies.md`.
Verdict: **ok** whole; **ok (log)** whole, and a ratio in the log shows it; **corrected** in this branch; **open** see `README.md`.

## Class, specialization, races' covenants

| spell | promised | done | verdict |
|---|---|---|---|
| 137034 Rogue | dummy, no text | nothing to do | ok |
| 321076 Kyrian, 321077 Night Fae, 321078 Necrolord, 321079 Venthyr | dummies of the Shadowlands covenants | nothing to do | ok |
| 452536 Hand of Fate | Fatebound's key talent, given to every Rogue of the tree list | no part: Fatebound is not chosen | ok |
| 457052 Deathstalker's Mark | Deathstalker's key talent | no part: Deathstalker is not chosen | ok |
| 137035 Subtlety Rogue | e0/e1 +19% direct and periodic (mask 0,400000); e2/e3 +19% for pets and guardians; e4 +218% auto attack; e14 +107% Unseen Blade; e17 cooldown; e5 poisons' periodic; e6, e7, e10 to e13 Deathstalker's labels 3936, 6113, 6279, 6280, 6419; e15/e16 label 3303 Flawless Form -2 and +2; e18/e19 label 3301 Fazed 0 | core modifiers; e4 in the auto attack; Secret Technique's clones are the Rogue's own spell and take no e3: clone to own strike 1.57 in the log = 1.188 x 1.15 x 1.15 | ok (log) |
| 462103 Rogue | -33% of label 640's proc rate (old Azerite powers) | no part | ok |
| 462105 Subtlety Rogue | labels 3959, 599 (old trinkets) | no part | ok |
| 1256946 Subtlety Rogue | damage in PvP | not read by the core; no part in a dungeon | ok |
| 76808 Mastery: Executioner | finishers' direct (120000,1009,10000000) and periodic damage by the mastery | core modifier; reaches 196819, 328082, 1269205, 462241 to 462248 (mask 20000), 280720, 282449, 1269560 (0,1), 319175, 319190, 1269565 (0,1000). Not on Unseen Blade, Goremaw's Bite, Lashe Macabre. Echo, Shadow Blades, Lingering Shadow and Nimble Flurry have it from their source and take it no second time | ok (log) |
| 51667 Cut to the Chase | Eviscerate gives 3 s of Slice and Dice per point | `TriggerCutToTheChase`, Coup de Grace too | ok |
| 196912 Shadow Techniques | auto attacks store points and give 5 energy | `spell_rog_shadow_techniques`, 196911 | ok |
| 1279401 Shuriken Storm | +100% while Stealthed | `spell_rog_subtlety_generator` and the clone: Stealth, Vanish, Shadow Dance | ok (log) |
| 157442 Critical Strikes | +5% critical chance | core; also the bleed of Goremaw's Bite now | corrected |
| 162697 Stat Negation Aura | removes strength and intellect | core | ok |
| 394935 Shadowstep | +1 charge | core | ok |
| 86092 Leather Specialization | +5% agility in leather | core | ok |
| 82245 Parry, 1860 Safe Fall, 2836 Detect Traps | as named | core | ok |

## Trickster

| spell | promised | done | verdict |
|---|---|---|---|
| 441146 Unseen Blade | Backstab and Shadowstrike also strike with 441144 and Faze; once per 20 s | `spell_rog_unseen_blade_trigger`, 459485 | ok |
| 441247 Smoke | 5% less damage from Fazed targets (e0: Fazed e5, aura 645) | the amount reaches Fazed, **the core does not read aura 645** (`NYI`) | open: survival, not damage |
| 441263 Devious Distractions | Secret Technique Fazes who it strikes | `spell_rog_subtlety_strike` | ok |
| 441273 Surprising Strikes | point builders +50% critical damage on Fazed targets (Fazed e3, aura 501) | core: critical to plain hit of Shuriken Storm 2.35 and 3.2 in the log, 2.35 and 3.05 to 3.3 ours | ok (log) |
| 441274 Disorienting Strikes | Secret Technique -10% cooldown (e0, e2), the next 2 Unseen Blades pass the cooldown | core modifiers; `HandleFinisherTalents` | ok |
| 441321 Flawless Form | Unseen Blade and Secret Technique: +4% finishers a stack, 5 stacks | 441326, mask holds the finishers and Coup de Grace | ok |
| 441346 Thousand Cuts | Slice and Dice +10% attack speed; auto attacks may ready Unseen Blade | core modifier; `spell_rog_thousand_cuts` | ok |
| 441367 Nimble Flurry | auto attacks, Unseen Blade, Coup de Grace strike 7 more for 50% | `SpreadNimbleFlurry` | ok (log) |
| 441403 So Tricky | Tricks of the Trade lasts 1 hour (e1), another button (e2) | core, 1224098 | ok |
| 441423 Coup de Grace | after 4 Unseen Blades: +5 points, 5 stacks of Flawless Form; e0 = 40 without a text | `spell_rog_coup_de_grace`: 12 points, stacks before the first hit. Strike to Eviscerate per point: 1 in the log in the same state, ours the same. The stacks are given only on a Fazed target (SimulationCraft too; the text names no condition) | ok (log) |
| 441429 Cloud Cover | Shadow Blades: attacks from the smoke Faze, up to 2 stacks more | 441640 `spell_rog_smokescreen` | ok |
| 1276626 Hoodwink | Fazed +3% (e0: spells, e1: auto attacks) | core: label 3301 is Fazed 441224 | ok (log) |
| 1276630 Flashing Steel | Unseen Blade cooldown shorter (459485), 2% twice | core modifier; `TriggerUnseenBlade` | ok |
| 1276679 Clever Combatant | Shuriken Storm +10% critical chance and strikes with Unseen Blade | core modifier (e0 is Outlaw's); trigger script | ok |

## Talents

| spell | promised | done | verdict |
|---|---|---|---|
| 193531 Deeper Stratagem, 394320 Secret Stratagem | each +1 maximum point (e1), finishers may spend it (e0, aura 63), +5% finishers (e3, e4), +2 stored points (e5: 196911) | core; aura 63 is read in `SpellInfo::CalcPowerCost`; finishers spend 7 | ok (log) |
| 378807 Shadowrunner | faster in Stealth and Shadow Dance | core (stealth forms, 185422 e4, 115192) | ok |
| 381542 Deadly Precision | builders +5% critical chance | core mask; label 3052 is Assassination's 429951 | ok |
| 382238 Lethality | +1% critical chance a rank; builders' critical damage +10% a rank | core; labels 3052, 6950 are Assassination's. The bleed's critical chance takes e0 now | corrected; ok (log) |
| 382506 Replicating Shadows | clones +15% (mask 0,0,0,4000000), +5% chance (label 6070: 1268932) | core: clone to own hit 0.784 in 799 logged pairs = 0.5 x 1.188 x 1.15 x 1.15 | ok (log) |
| 382512 Improved Find Weakness | ignores 20% more armor (label 874: 1264521) | core: Eviscerate's Shadow part to its Physical part 0.433 in the log, 0.434 ours | ok (log) |
| 382517 Deeper Daggers | Shadow +8%; label 7171: poisons through Dark Brew | core; on a Physical hit's Shadow repeat by `ShadowRepeatFactor` | ok (log) |
| 382504 Dark Brew (its partner in the factor) | Shadow +10%, poisons deal Shadow | core; `ShadowRepeatFactor` | ok (log) |
| 382524 Lingering Shadow | after Shadow Dance 50% falling to 0: Backstab, Shuriken Storm | `LingeringEffectiveness`; **the clone of Backstab was missing**: 45 of 45 logged ones have it | corrected |
| 469642 Death Perception | finishers +5% a rank with Find Weakness, Shadow Dance, Shadow Blades | core: modifiers of 1264521 e1, 185313 e1, 121471 e4 | ok |
| 1281468 Umbral Edge | clones +15%; Cheap Shot and Kidney Shot make a clone | core; generator and finisher scripts | ok (log) |
| 1279444 Improved Secret Technique | +15%, also pets' and guardians' | core: mask 0,1 holds all three strikes, the pet effects do not apply | ok (log) |
| 1267216 Deep Cuts | finishers +6% | core | ok |
| 1267210 Quick Fingers | agility | core | ok |
| 245687 Dark Shadow | Shadow Dance: all abilities +5% a rank, Shadowstrike and Shuriken Storm 5% a rank more | core: modifiers of 185313 e4, e3; Unseen Blade in and out of Shadow Dance 1.23 in the log, 1.22 ours | ok (log) |
| 108209 Shadow Focus | +10% in Stealth and Shadow Dance | 112942 | ok (log) |
| 381620 Improved Ambush | Shadowstrike +8% | core | ok |
| 91023 Find Weakness | Stealth attacks: 30% less armor | 1264521. **Its e2, +10% on builders, was on without Perforated Veins 382518** | corrected |
| 319949 Improved Backstab, 319951 Improved Shuriken Storm | +15% critical chance; critical hits give Find Weakness for 10 s | core; generator script | ok |
| 382511 Shadowed Finishers | with Find Weakness 30% more as Shadow | 328082, 319190, 462244 to 462248 | ok (log) |
| 1265952 Potent Powder | Black Powder +mastery's share from 7 points | `BlackPowderFactor` | ok |
| 58423 Relentless Strikes | energy per point | `HandleFinisher` | ok |
| 382245 Cold Blooded Killer | a builder's critical hit: next finisher +10% critical chance | 1264297 | ok |
| 382508 Planned Execution | Shadow Dance: +10% critical damage | 185313 e8: 2.12 to 2.23 in the log and ours | ok (log) |
| 382528 Danse Macabre | in Shadow Dance each different attack strikes with 1264397; 393969 +6% | `spell_rog_danse_macabre`; 5.4 strikes a Dance in the log, 4.8 ours (fewer different attacks) | ok (log) |
| 385722 Silent Storm | next Shuriken Storm critical after Stealth, Vanish, Dance | 385727 | ok |
| 196976 Master of Shadows, 382514 Fade to Nothing | energy; speed and 5% less damage | 196980, 386237 | ok |
| 343160 Premeditation | next builder fills the points | 343173 | ok |
| 394930 Double Dance, 394931 Thrill Seeking, 423647 Graceful Guile | one charge more | core | ok |
| 185314 Deepening Shadows | Shadow Dance longer by 150% of the haste | 1271702. **Gone after the first death**: Shadow Dance 6.0 s instead of 7.6 s and more, 123 of 1050 Dances | corrected |
| 193539 Alacrity | haste | `spell_rog_alacrity` | ok |
| 381988 Swift Slasher | Slice and Dice: attack speed by haste | `spell_rog_swift_slasher` | ok |
| 426594 Shadowcraft | in Shadow Dance 25% more often, one point more | `StoresComboPoint`, `StoreComboPoint` | ok |
| 470347 Supercharger, 470668 Forced Induction | Shadow Dance charges a point: +2, +1 | `ConsumeSupercharge`: 15 points for the first Coup de Grace of a Dance | ok (log) |
| 121471 Shadow Blades | 20% again as Shadow; double points; longer Goremaw's Bite and other effects | 279043. **The strike added a tenth of the attack power, about 430, to each share.** `spell_gen_trigger_exclude_caster_aura_spell` is upstream's row for a client in which the spell named an excluded aura; it names none now, so there is nothing to apply | corrected |
| 426591 Goremaw's Bite | 426592, bleed 426593, echo 20% | bleed's critical chance was a fitted 11.5%, the echo took the damage before armor and went out with the wrong strikes | corrected |
| 1268939 Ancient Arts | with 5 stored points left the next finisher fills up; below it 1268932 (clones, 15% a point). The +5% Shadow of 1268936 is in no ratio of the log nor of ours | generator and finisher scripts; Shuriken Storm's clones by number of targets as in the log | ok (log) |
| 428486 Exhilarating Execution | heals 5% of finishers, shield | `spell_rog_exhilarating_execution` | ok |
| 5277 Evasion, 79008 Elusiveness, 31224 Cloak of Shadows, 231719 Deadened Nerves, 1267220 Danger Sense | defences | core; `spell_rog_danger_sense` | ok |
| 2094 Blind, 200733 Airborne Irritant, 231691 Improved Sprint, 423683 Featherfoot, 378427 Nimble Fingers, 378813 Fleet Footed, 378996 Recuperator | as named | core; Blind's scripts | ok |
| 378436 Master Poisoner, 381543 Virulent Poisons, 381637 Atrophic Poison, 280716 Leeching Poison | poisons | core; Leeching Poison's script | ok |
| 5938 Shiv | a strike, dispels enrage, a point, the poison concentrated | scripts | ok |
| 57934 Tricks of the Trade | threat | script | ok |
