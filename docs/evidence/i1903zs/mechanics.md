# Arms Warrior (Slayer): the 90 spells of the logged build against the core

Sources: the DB2 effects and tooltips (`wowdb2`), `spell_warrior.cpp`, `spell_proc` and `spell_script_names` of the
`bots` branch, SimulationCraft `sc_warrior.cpp`, and the log `VqtQ1w4mBkYLD68A#29`. "All damage" is class mask 0x200, which
is on every damage spell of the build: Rend, Cleave, Slam, Heroic Strike 1269383, Overpower, Dreadnaught 315961, Mortal Strike,
Execute 260798, Bladestorm 50622, Reap the Storm 446005, Slayer's Strike 445579, Colossus Smash, Concussive Slam 1300660, Deep
Wounds 262115 and the Rend bleed 388539.

Verdicts: whole; harmless (nothing of it concerns this build); corrected; missing (its cost beside it).

## The 18 the tool finds without core behavior

| spell | promised | done | verdict |
|---|---|---|---|
| 137047 Warrior | haste on global cooldowns and on the cooldowns of mask 0x40000 and charge category 1385; effect 5 critical damage of mask 0,0x20000 | haste effects by the core; effect 5 and the dummies name no spell of the build | whole |
| 319158 Victory Rush | healing of Victory Rush | the build has Impending Victory instead | harmless |
| 321076, 321077, 321078, 321079 covenant passives | nothing outside Shadowlands abilities | nothing | harmless |
| 1270718 Deadly Focus | Executioner lasts longer | label 5931 is on Executioner 445584, a triggered aura: applies (18 s at the first stack) | whole |
| 137049 Arms Warrior | +15 % all damage, +17 % Execute, +476 % swings, +250 % swing Rage | all apply; effect 10 (Colossal Might) and effect 13 (mask 0x80) name nothing of the build | whole |
| 462115 Arms Warrior | a modifier (operation 2) of label 3959 | no spell of the build has it | harmless |
| 462116 Warrior | aura 320 | not read by the core; no damage, Rage or duration | harmless |
| 1256919 Arms Warrior | player against player amounts | not read by the core; effect 10's label 7157 is not in the build | harmless |
| 107574 Avatar | +20 % all damage and swings | effects 0, 2, 3; the log has the same share of hits under it | whole |
| 281001 Massacre | Execute below 35 % | the override 281000 and its target check | whole |
| 383154 Bloodletting | +5 % critical chance on targets with Rend, Rend from Mortal Strike below 35 %, Deep Wounds +33 % duration | label 6712 is on the bleed 388539 (its effect 1, aura 308); `spell_warr_rend_bleed`; effect 0 | whole |
| 383430 Impale | +10 % critical damage | effect 0 | whole |
| 384110 Wrecking Throw | ignores armor, up to 500 % more against absorbs | the hit lands; the bonus against absorbs is a dummy without a script | missing: bots do not cast it, 0.08 % of the log's damage |
| 424742 Battlefield Commander | Battle Shout +3 % attack power, Rallying Cry +2 % and +3 s | `spell_warr_battle_shout_battlefield_commander`; effects 3 and 4; the rest are other specializations' shouts | whole |
| 1271925 Fearless | Berserker Rage: cooldown, movement | the build has no Berserker Rage | harmless |

## The 72 it finds handled

| spell | promised | done | verdict |
|---|---|---|---|
| 3127 Parry, 123829 Block | avoidance | core | whole |
| 386164 Battle Stance | +3 % critical chance, +3 % critical damage with Stance Mastery | effects 0 and 3 | whole; stood in 72 % of the time against 99 % |
| 386208 Defensive Stance | -10 % damage done | effect 1 | whole; stood in 28 % of the time against 1 % |
| 1280961 Stance Mastery | the stances' further effects | `spell_warr_stance_mastery` | whole |
| 86101 Plate Specialization | +5 % Strength | effect 0 | whole |
| 162698 Stat Negation Aura | no Agility or Intellect from gear, no bonus armor | core | whole |
| 1258398 Mastery: Master of Arms | all damage, periodic damage, swings | effects 0, 1 and 2 | whole |
| 23920 Spell Reflection, 118038 Die by the Sword, 97462 Rallying Cry | defensives | core, `spell_warr_rallying_cry` | whole |
| 103827 Double Time, 202163 Bounding Stride, 6544 Heroic Leap | charge, cooldown, movement speed, 52174's damage | core, `spell_warr_heroic_leap` | whole |
| 382258 Leeching Strikes, 382549 Pain and Gain, 382939 Reinforced Plates, 1271926 Field Dressing | survival | core and a `spell_proc` row | whole |
| 382767 Overwhelming Rage | maximum Rage | effect 0; 130 Rage in telemetry | whole |
| 382896 Two-Handed Weapon Specialization | +3 % all damage and swings | effects 0, 1 and 2 | whole |
| 382946 Wild Strikes | 1 % haste, swing speed after a critical swing | `spell_proc` row; up 0.64 in both | whole |
| 383341 Sharpened Blades | Mortal Strike, Cleave, Execute +5 %, +5 % critical damage | the mask reaches 12294, 845, 260798 | whole |
| 385571 Improved Overpower | second charge, +15 % | reaches Overpower and Dreadnaught | whole |
| 386634 Executioner's Precision | next Mortal Strike +35 % a stack, 2 stacks | the next Mortal Strike, Unhinged's too, spends the whole buff: 1649 of 1660 | whole |
| 391271 Honed Reflexes | cooldowns -10 %; +5 % damage to an interrupted enemy | `spell_proc` row; debuff 1271964 is aura 270, which the core reads for abilities and not for swings | missing for swings: 5 % of the swings for 10 s an interrupt, under 0.01 % |
| 392777 Cruel Strikes | +1 % critical chance, Execute +5 % critical damage | effects 0 and 1 | whole |
| 400803 Strength of Arms | Overpower and Slam +5 %, critical damage +5 %, critical chance +5 % | the mask reaches 7384, 315961, 1464, 1269383, 1300660 | whole |
| 1243660 Resonant Voice | shouts last longer | effect 0 on Battle Shout | whole |
| 1261050 Powerful Momentum | Sweeping Strikes 75 % becomes 95 % | effect 0 on 260708's effect 1 | whole |
| 1261060 Deep Wounds | Execute applies Deep Wounds | `spell_proc` row; 262115 carries the remaining damage over | whole; fewer applications (below) |
| 436358 Demolish | Colossus | `spell_warr_demolish`; not in the build | harmless |
| 444767 Slayer's Dominance | 25 % for a Slayer's Strike and Executioner | `spell_warr_slayers_dominance`; 11.6 a minute in both | whole |
| 386628 Unhinged | a Mortal Strike every 2 strikes, 100 % damage | `spell_warr_bladestorm_strike_unhinged`; 4.6 a Bladestorm of 10 strikes | whole |
| 444769 Imminent Demise | Sudden Death every 3 Slayer's Strikes; up to 3 more strikes; Reap the Storm from Sudden Death | the three parts; 10 strikes at full stacks | whole |
| 444770 Death Drive | heal | `spell_warr_execute_damage` | whole |
| 444771 Show No Mercy | Executioner: +3 % critical chance and damage a stack | `spell_warr_executioner_show_no_mercy` | whole |
| 444772 Overwhelming Blades | Overwhelmed +1 % a stack, 5 stacks | `spell_warr_overwhelming_blades`; mask 0x200 | whole |
| 444774 Opportunist | next Overpower +20 % and +20 % critical damage, 2 stacks | granted by Tactician, spent by Overpower, carried to Dreadnaught; up 0.36 against 0.37 | whole |
| 444775 Reap the Storm | Cleave on enough targets | `spell_warr_cleave_reap_the_storm`, 500 ms apart, reduced beyond 8 targets | whole |
| 444776 Relentless Pursuit | movement speed | cast by Charge | whole |
| 444778 Culling Cyclone | +20 % split over the targets | `spell_warr_culling_cyclone` | whole |
| 444779 Slayer's Malice | Overpower and Execute +15 % | effect 0 for Arms, reaches Dreadnaught | whole |
| 444780 Unrelenting Onslaught | Bladestorm cooldown and Overwhelmed by Sudden Death; Bladestorm +20 % | `spell_warr_sudden_death_spent`; effect 3 | whole |
| 1270717 Violent Euphoria | 15 % haste for 8 s | up 0.26 against 0.22 | whole |
| 279423 Seasoned Soldier | critical swings +10 % Rage | `Unit::AttackerStateUpdate`; summed with War Machine (1.20 where SimulationCraft multiplies to 1.21) | whole |
| 772 Rend | the hit and the bleed | `spell_warr_rend_bleed` | whole |
| 845 Cleave | cone of 8 yd, reduced beyond 5, Rend | reduced beyond 5, `spell_warr_rend_bleed`; a body that reaches into the cone counts | whole; fewer targets and fewer Collateral Damage stacks (below) |
| 7384 Overpower | hit, no avoidance, 2 charges | core | whole |
| 12294 Mortal Strike | hit, healing debuff 115804 | `spell_warr_mortal_strike` | whole; cast half as often (below) |
| 29725 Sudden Death | 1.7 a minute with haste, 3 s apart; free Execute at 40 Rage | `spell_warr_sudden_death`, `spell_warr_execute` | whole |
| 46968 Shockwave, 107570 Storm Bolt, 275339 Rumbling Earth | control | scripts | whole |
| 152278 Anger Management | cooldown by Rage spent | `spell_warr_anger_management_proc` | whole |
| 167105 Colossus Smash | hit, 208086 +30 % for 10 s | `spell_warr_colossus_smash`; the same cast gave the haste of In For The Kill without the talent | corrected |
| 184783 Tactician | 30 % for an Overpower charge | rolled for every Rage ability, free ones too; 5.57 a minute against 6.40 with fewer Rage abilities | whole |
| 202168 Impending Victory | hit, heal | script | whole |
| 202316 Fervor of Battle | a Slam from Cleave on enough targets | `spell_warr_fervor_of_battle`; its critical strikes reach Mortal Wounds | whole |
| 227847 Bladestorm | strikes, reduced beyond 8; Rage a strike for Fury | the strike 50622 gave Arms 5 Rage | corrected |
| 262150 Dreadnaught | wave of 315961, takes what raises Overpower | `spell_warr_dreadnaught` | whole |
| 262231 War Machine | swings +10 % Rage, 5 Rage a kill | `spell_warr_war_machine_rage`, proc of 262232 | whole |
| 316405 Improved Execute | no cooldown, 10 % of the Rage back from a survivor | `spell_warr_execute_refund_rage` | whole |
| 334779 Collateral Damage | next Cleave +25 % a stack, 3 stacks | `spell_warr_sweeping_strikes_hit`, spent by Cleave | whole |
| 383082 Barbaric Training | Slam, Cleave +10 %, +5 % critical damage | reaches 845, 1464, 1269383, 1300660 | whole |
| 383103 Fueled by Violence | heal | `spell_warr_fueled_by_violence` | whole |
| 384124 Armored to the Teeth | Strength 5 % of armor | `spell_warr_armored_to_the_teeth`, before the Strength percentages | whole |
| 389306 Critical Thinking | Execute +5 % critical chance, 10 % of the Rage back | effect 0; `spell_warr_critical_thinking` | whole |
| 392792 Frothing Berserker | 20 % for 10 % of the Rage of Mortal Strike and Cleave | `spell_warr_frothing_berserker` | whole |
| 1261049 Broad Strokes, 1261051 Tactical Edge | Sweeping Strikes stacks, Sudden Death from Colossus Smash | `spell_warr_colossus_smash` | whole |
| 1261062 Mortal Wounds | Deep Wounds from critical Mortal Strikes and Slams | `spell_warr_mortal_wounds`; triggered strikes reach it (attribute CAN_PROC_FROM_PROCS) | whole |
| 1269307 Master of Warfare | Heroic Might, +3 % a stack on Colossus Smash, 5 stacks | label 2443 is on 208086; up 0.68 against 0.67 | whole |

Beside the 90: the class set (1296643 +10 % Mortal Strike and Execute, Concussive Slam; 1296644 +15 % Overpower, Winding Up), the
apex talents 1269306 and 1269314 (Master of Warfare 1269394: 3 % armor and 2.5 % a stack, each stack with its own 30 s) are whole.

The self aura of Colossus Smash 208086 in the log's buff table is effect 2 of the debuff, a dummy with the caster as target. It is a harmful aura, and
`member_aura` stores beneficial auras only, so our table cannot show it.

## What the hits show

`hits.txt` holds the plain hits outside Defensive Stance. The state of ours at each hit, from the set's database (14 keys):

| measured | ours |
|---|---|
| Bladestorm hits on a target with Colossus Smash 208086 up | 0.505 |
| Mortal Strike, Execute, Cleave, Overpower | 0.43, 0.28, 0.25, 0.17 |
| Cleaves that spend Collateral Damage | 172 of 261 a key; the log's Cleave hits stand under it 577 of 617 times |
| Mortal Strikes of its own, Unhinged's | 100 and 250 a key |

## Rage a minute

Swings 23.7 a minute at 3.6 s x 1.75 x 3.5 x 1.10 (critical 1.20). The log's costs and swings are the counts of `census.txt` and
of its melee hits; both sides use the same formula, so the row is a model, no reading of the log's Rage.

| | log | ours before |
|---|---|---|
| swings | 553 | 596 |
| Bladestorm strikes | 0 | 99 |
| Charge, kills | 26 | 35 |
| Execute, paid (casts less Sudden Death, 40 each) | 204 | 204 |
| Mortal Strike, paid (30) | about 180 | 88 |
| Cleave (20) | 119 | 134 |
| Slam and Heroic Strike (20) | 54 | 63 |
| given back (Improved Execute, Critical Thinking, Frothing Berserker) | about 47 | about 45 |

Ours stands at 104 to 116 of 130 Rage when it casts Execute, Mortal Strike and Cleave, and at 100 or more in 7 of 10 casts.
With the Bladestorm Rage gone a Bladestorm begun below 60 Rage ends 62 higher instead of 90 (`corrections.txt`).
No source is missing, and none costs a Mortal Strike or an Execute.
