
## Subtlety: 129 entries

- missing: 1
- no effect here: 5
- script: 1
- script, read: 23
- unproven: 8
- used by another script, read: 16
- works from data: 1
- works from data, probe: 44
- works from data, read: 14
- wrong or missing, corrected: 16

| entry | kind | our script | changed when unlearned | result |
|---|---|---|---|---|
| Shuriken Toss 114014 | active | spell_rogue.cpp:2210, spell_rogue.cpp:3347 | - | used by another script, read |
| Shroud of Concealment 114018 | active | - | - | missing: the party part has no script |
| Secret Technique 280719 | active | spell_rogue.cpp:2221, spell_rogue.cpp:3429 | - | wrong or missing, corrected: unlearned at login as a retired talent, and without a script |
| Black Powder 319175 | active | spell_rogue.cpp:2216, spell_rogue.cpp:3429 | - | wrong or missing, corrected: combo points did not scale it |
| Serrated Bone Spike 328547 | active | - | - | unproven: no script, no change seen by the probe |
| Single-Button Assistant 1229376 | active | - | - | no effect here |
| Rogue 137034 | class-passive | - | - | unproven: no script, no change seen by the probe |
| Kyrian 321076 | class-passive | - | - | no effect here |
| Night Fae 321077 | class-passive | - | - | no effect here |
| Necrolord 321078 | class-passive | - | - | no effect here |
| Venthyr 321079 | class-passive | - | - | no effect here |
| Hand of Fate 452536 | granted | - | - | unproven: no script, no change seen by the probe |
| Deathstalker's Mark 457052 | granted | - | - | unproven: no script, no change seen by the probe |
| Smoke 441247 | hero | - | spell.441224.e2.value | works from data, probe |
| Surprising Strikes 441273 | hero | - | spell.441224.e3.value | works from data, probe |
| Disorienting Strikes 441274 | hero | spell_rogue.cpp:2125, spell_rogue.cpp:2150, spell_rogue.cpp:2812 | spell.280719.charge_ms | wrong or missing, corrected: Subtlety part missing |
| Nimble Flurry 441367 | hero | spell_rogue.cpp:2260, spell_rogue.cpp:2454, spell_rogue.cpp:3647 | spell.441326.e2.value | wrong or missing, corrected: missing |
| So Tricky 441403 | hero | spell_rogue.cpp:1537 | spell.59628.duration_ms | works from data, probe |
| Hoodwink 1276626 | hero | - | spell.441224.e0.value, spell.441224.e1.value, spell.453494.e0.value | works from data, probe |
| Flashing Steel 1276630 | hero | spell_rogue.cpp:2126 | spell.459485.duration_ms | works from data, probe |
| Clever Combatant 1276679 | hero | spell_rogue.cpp:2127, spell_rogue.cpp:2550 | spell.1269340.crit_add, spell.185763.crit_add, spell.197835.crit_add | works from data, probe |
| Subtlety Rogue 137035 | spec-passive | spell_rogue.cpp:2122, spell_rogue.cpp:2206 | melee_done, spell.111240.e1.damage, spell.113780.e0.damage and 128 more | works from data, probe |
| Shadow Techniques 196912 | spec-passive | spell_rogue.cpp:3707 | - | wrong or missing, corrected: stored no combo points |
| Rogue 462103 | spec-passive | - | - | unproven: no script, no change seen by the probe |
| Subtlety Rogue 462105 | spec-passive | - | - | unproven: no script, no change seen by the probe |
| Subtlety Rogue 1256946 | spec-passive | - | - | unproven: no script, no change seen by the probe |
| Shuriken Storm 1279401 | spec-passive | spell_rogue.cpp:2245 | - | used by another script, read |
| Relentless Strikes 58423 | talent | spell_rogue.cpp:2265 | - | wrong or missing, corrected: missing |
| Find Weakness 91023 | talent | spell_rogue.cpp:2241 | - | used by another script, read |
| Deepening Shadows 185314 | talent | - | - | script on its aura 1271702, read |
| Deeper Stratagem 193531 | talent | spell_rogue.cpp:2697 | max_power.4, spell.1247227.e0.damage, spell.1269205.e0.damage and 30 more | works from data, probe |
| Master of Shadows 196976 | talent | spell_rogue.cpp:2269, spell_rogue.cpp:3792 | - | used by another script, read |
| Improved Backstab 319949 | talent | spell_rogue.cpp:2243 | spell.1269209.crit_add, spell.1269214.crit_add, spell.200758.crit_add and 1 more | works from data, probe |
| Improved Shuriken Storm 319951 | talent | spell_rogue.cpp:2244 | spell.1269340.crit_add, spell.197835.crit_add | works from data, probe |
| Deadly Precision 381542 | talent | - | spell.114014.crit_add, spell.1247227.crit_add, spell.1269209.crit_add and 47 more | works from data, probe |
| Lethality 382238 | talent | - | crit_melee, crit_spell, spell.107079.crit_damage and 145 more | works from data, probe |
| Replicating Shadows 382506 | talent | - | spell.1264764.e0.value, spell.1268932.e0.value, spell.1269205.e0.damage and 10 more | works from data, probe |
| Planned Execution 382508 | talent | - | - | works from data on Shadow Dance's effect 8, read; it acts without the talent too |
| Shadowed Finishers 382511 | talent | spell_rogue.cpp:2246, spell_rogue.cpp:2501 | - | wrong or missing, corrected: missing |
| Improved Find Weakness 382512 | talent | - | spell.1264521.e0.value, spell.316220.e0.value | works from data, probe |
| Fade to Nothing 382514 | talent | spell_rogue.cpp:2271, spell_rogue.cpp:3792 | - | used by another script, read |
| Deeper Daggers 382517 | talent | spell_rogue.cpp:2251 | spell.1264397.e0.damage, spell.1269205.e0.damage, spell.1269209.e0.damage and 22 more | works from data, probe |
| Lingering Shadow 382524 | talent | spell_rogue.cpp:2254, spell_rogue.cpp:3867 | - | wrong or missing, corrected: missing |
| Danse Macabre 382528 | talent | spell_rogue.cpp:2263, spell_rogue.cpp:3312 | - | wrong or missing, corrected: missing |
| Silent Storm 385722 | talent | spell_rogue.cpp:2267, spell_rogue.cpp:3792 | - | used by another script, read |
| Secret Stratagem 394320 | talent | - | max_power.4, spell.1247227.e0.damage, spell.1269205.e0.damage and 28 more | works from data, probe |
| Goremaw's Bite 426591 | talent | spell_rogue.cpp:2213, spell_rogue.cpp:3347 | - | wrong or missing, corrected: echo missing |
| Shadowcraft 426594 | talent | spell_rogue.cpp:2240 | - | used by another script, read |
| Exhilarating Execution 428486 | talent | spell_rogue.cpp:3806 | - | wrong or missing, corrected: missing |
| Death Perception 469642 | talent | - | spell.121471.e4.value, spell.1264521.e1.value, spell.185313.e1.value | works from data, probe |
| Potent Powder 1265952 | talent | spell_rogue.cpp:2247 | - | wrong or missing, corrected: missing |
| Ancient Arts 1268939 | talent | spell_rogue.cpp:2236, spell_rogue.cpp:3349 | - | wrong or missing, corrected: missing |
| Umbral Edge 1281468 | talent | spell_rogue.cpp:2238, spell_rogue.cpp:3432 | spell.1269205.e0.damage, spell.1269209.e0.damage, spell.1269214.e0.damage and 7 more | works from data, probe |
| Distract 1725 | active | - | - | works from data, read |
| Sinister Strike 1752 | active | - | - | works from data, read |
| Kick 1766 | active | - | - | works from data, read |
| Pick Lock 1804 | active | - | - | works from data, read |
| Crippling Poison 3408 | active | spell_rogue.cpp:60 | - | works from data, read |
| Crimson Vial 185311 | active | - | - | works from data, read |
| Opening 340004 | active | - | - | works from data, read |
| Opening 340010 | active | - | - | works from data, read |
| Opening 340013 | active | - | - | works from data, read |
| Opening 340014 | active | - | - | works from data, read |
| Safe Fall 1860 | class-passive | - | - | works from data, read |
| Detect Traps 2836 | class-passive | - | - | works from data, read |
| Parry 82245 | class-passive | - | - | works from data, read |
| Leather Specialization 86092 | class-passive | - | attack_power, dodge, spell.111240.e1.damage and 119 more | works from data, probe |
| Critical Strikes 157442 | class-passive | - | crit_melee, crit_spell | works from data, probe |
| Cloak of Shadows 31224 | granted | - | spell.31224.cooldown_ms | works from data, probe |
| Mastery: Executioner 76808 | spec-passive | spell_rogue.cpp:2248 | spell.1269205.e0.damage, spell.1269560.e0.damage, spell.1269565.e0.damage and 18 more | works from data, probe |
| Stat Negation Aura - Agility DPS 162697 | spec-passive | - | stat.0, stat.3 | works from data, probe |
| Shadowstep 394935 | spec-passive | - | spell.36554.charges | works from data, probe |
| Evasion 5277 | talent | - | spell.5277.cooldown_ms | works from data, probe |
| Elusiveness 79008 | talent | - | spell.1966.e1.value, spell.5277.e1.value | works from data, probe |
| Airborne Irritant 200733 | talent | spell_rogue.cpp:42 | spell.2094.cooldown_ms, spell.2094.duration_ms, spell.427773.duration_ms | works from data, probe |
| Improved Sprint 231691 | talent | - | spell.2983.cooldown_ms | works from data, probe |
| Deadened Nerves 231719 | talent | - | hit_taken.melee, taken_mult.0 | works from data, probe |
| Dark Shadow 245687 | talent | - | spell.185313.e3.value, spell.185313.e4.value | works from data, probe |
| Nimble Fingers 378427 | talent | - | spell.185311.cost.3, spell.1966.cost.3 | works from data, probe |
| Master Poisoner 378436 | talent | - | leech, spell.108211.e0.value, spell.115196.e0.value and 9 more | works from data, probe |
| Fleet Footed 378813 | talent | - | run_speed | works from data, probe |
| Recuperator 378996 | talent | spell_rogue.cpp:3231, spell_rogue.cpp:3235 | spell.426605.e0.value | works from data, probe |
| Virulent Poisons 381543 | talent | - | spell.113780.e0.damage, spell.2818.e0.damage, spell.315585.e0.damage and 7 more | works from data, probe |
| Improved Ambush 381620 | talent | - | spell.1269336.e0.damage, spell.185438.e0.damage, spell.194429.e1.value and 4 more | works from data, probe |
| Atrophic Poison 381637 | talent | spell_rogue.cpp:45 | - | works from data, read |
| Double Dance 394930 | talent | - | spell.185313.charges | works from data, probe |
| Thrill Seeking 394931 | talent | - | spell.36554.charges | works from data, probe |
| Graceful Guile 423647 | talent | - | spell.1966.charges | works from data, probe |
| Featherfoot 423683 | talent | - | spell.285585.duration_ms, spell.285585.e0.value, spell.2983.duration_ms and 3 more | works from data, probe |
| Toxic Stiletto 1267182 | talent | - | spell.5938.charge_ms, spell.5938.cost.3, spell.5938.range | works from data, probe |
| Quick Fingers 1267210 | talent | - | attack_power, dodge, spell.111240.e1.damage and 119 more | works from data, probe |
| Deep Cuts 1267216 | talent | - | spell.1269205.e0.damage, spell.1269560.e0.damage, spell.1269565.e0.damage and 26 more | works from data, probe |
| Improved Secret Technique 1279444 | talent | - | spell.1269560.e0.damage, spell.280720.e0.damage, spell.282449.e0.damage | works from data, probe |
| Backstab 53 | active | spell_rogue.cpp:246, spell_rogue.cpp:2207, spell_rogue.cpp:2548 | - | script, read |
| Kidney Shot 408 | active | spell_rogue.cpp:974, spell_rogue.cpp:2212, spell_rogue.cpp:3429 | - | script, read |
| Pick Pocket 921 | active | - | - | script, read |
| Stealth 1784 | active | spell_rogue.cpp:106, spell_rogue.cpp:635, spell_rogue.cpp:924 | - | script, read |
| Cheap Shot 1833 | active | spell_rogue.cpp:974, spell_rogue.cpp:2211, spell_rogue.cpp:3347 | - | script, read |
| Vanish 1856 | active | spell_rogue.cpp:113, spell_rogue.cpp:486, spell_rogue.cpp:1418 | - | script, read |
| Feint 1966 | active | - | - | unproven: no script, no change seen by the probe |
| Sprint 2983 | active | spell_rogue.cpp:103 | - | used by another script, read |
| Ambush 8676 | active | spell_rogue.cpp:813, spell_rogue.cpp:2547 | - | script, read |
| Wound Poison 8679 | active | spell_rogue.cpp:120, spell_rogue.cpp:749 | - | script, read |
| Shadow Dance 185313 | active | spell_rogue.cpp:93, spell_rogue.cpp:1293, spell_rogue.cpp:1326 | - | wrong or missing, corrected: granted no stealth stance |
| Shadowstrike 185438 | active | spell_rogue.cpp:1246, spell_rogue.cpp:2208, spell_rogue.cpp:2549 | - | script, read |
| Eviscerate 196819 | active | spell_rogue.cpp:547, spell_rogue.cpp:2132, spell_rogue.cpp:2214 | - | script, read |
| Shuriken Storm 197835 | active | spell_rogue.cpp:100, spell_rogue.cpp:840, spell_rogue.cpp:1373 | - | script, read |
| Slice and Dice 315496 | active | spell_rogue.cpp:102, spell_rogue.cpp:3230, spell_rogue.cpp:3429 | - | script, read |
| Instant Poison 315584 | active | spell_rogue.cpp:72, spell_rogue.cpp:750 | - | script, read |
| Unseen Blade 441146 | granted | spell_rogue.cpp:2088, spell_rogue.cpp:2112, spell_rogue.cpp:2162 | - | wrong or missing, corrected: Subtlety part missing |
| Devious Distractions 441263 | hero | spell_rogue.cpp:2262, spell_rogue.cpp:2699, spell_rogue.cpp:2811 | - | used by another script, read |
| Flawless Form 441321 | hero | spell_rogue.cpp:2116, spell_rogue.cpp:2150, spell_rogue.cpp:2812 | - | used by another script, read |
| Thousand Cuts 441346 | hero | spell_rogue.cpp:3262, spell_rogue.cpp:3281 | spell.315496.e0.value, spell.5171.e0.value | script, read |
| Coup de Grace 441423 | hero | spell_rogue.cpp:2118 | - | wrong or missing, corrected: Subtlety part missing |
| Cloud Cover 441429 | hero | spell_rogue.cpp:2712, spell_rogue.cpp:3670 | - | used by another script, read |
| Cut to the Chase 51667 | spec-passive | spell_rogue.cpp:61, spell_rogue.cpp:547, spell_rogue.cpp:1723 | - | used by another script, read |
| Blind 2094 | talent | spell_rogue.cpp:205, spell_rogue.cpp:276 | spell.2094.cooldown_ms | script, read |
| Shiv 5938 | talent | spell_rogue.cpp:722, spell_rogue.cpp:3347 | - | script, read |
| Tricks of the Trade 57934 | talent | spell_rogue.cpp:115, spell_rogue.cpp:1537, spell_rogue.cpp:1572 | spell.57934.cooldown_ms | script, read |
| Shadow Focus 108209 | talent | spell_rogue.cpp:94 | - | used by another script, read |
| Shadow Blades 121471 | talent | spell_rogue.cpp:2249, spell_rogue.cpp:2423, spell_rogue.cpp:3669 | - | script, read |
| Alacrity 193539 | talent | spell_rogue.cpp:2717 | haste_regen_mult, power_regen.3, spell.280719.charge_ms and 3 more | script, read |
| Leeching Poison 280716 | talent | spell_rogue.cpp:78 | - | used by another script, read |
| Premeditation 343160 | talent | spell_rogue.cpp:85 | - | used by another script, read |
| Swift Slasher 381988 | talent | spell_rogue.cpp:1492 | - | script, read |
| Cold Blooded Killer 382245 | talent | spell_rogue.cpp:3292 | - | script, read |
| Supercharger 470347 | talent | spell_rogue.cpp:995, spell_rogue.cpp:1025, spell_rogue.cpp:1031 | - | script, read |
| Forced Induction 470668 | talent | spell_rogue.cpp:997, spell_rogue.cpp:1009 | - | used by another script, read |
| Danger Sense 1267220 | talent | spell_rogue.cpp:3200 | - | script, read |

## Elemental: 118 entries

- missing: 2
- no effect here: 5
- script, read: 20
- unproven: 7
- used by another script, read: 9
- works from data: 1
- works from data, probe: 51
- works from data, read: 17
- wrong or missing, corrected: 6

| entry | kind | our script | changed when unlearned | result |
|---|---|---|---|---|
| Far Sight 6196 | active | - | - | unproven: no script, no change seen by the probe |
| Single-Button Assistant 1229376 | active | - | - | no effect here |
| Kyrian 321076 | class-passive | - | - | no effect here |
| Night Fae 321077 | class-passive | - | - | no effect here |
| Necrolord 321078 | class-passive | - | - | no effect here |
| Venthyr 321079 | class-passive | - | - | no effect here |
| Surging Totem 455630 | granted | - | - | unproven: no script, no change seen by the probe |
| Elemental Reverb 443418 | hero | - | spell.285452.e0.damage, spell.285466.e0.damage, spell.51505.charges and 3 more | works from data, probe |
| Spiritwalker's Momentum 443425 | hero | - | - | missing: Spiritwalker's Momentum is not implemented |
| Natural Harmony 443442 | hero | - | spell.30884.e1.value, spell.445698.duration_ms | works from data, probe |
| Primordial Capacity 443448 | hero | - | max_power.0, max_power.11, spell.53390.max_stacks | works from data, probe |
| Ancestral Swiftness 448861 | hero | - | - | works from data: the bot knows and casts 443454 |
| Ancestral Influence 1270446 | hero | - | spell.447244.e1.value | works from data, probe |
| Mystic Knowledge 1270450 | hero | spell_shaman.cpp:184 | - | wrong or missing, corrected: missing |
| Elemental Shaman 137040 | spec-passive | - | power_regen.0, spell.10444.e0.damage, spell.1064.cost.0 and 103 more | works from data, probe |
| Maelstrom 343725 | spec-passive | spell_shaman.cpp:149, spell_shaman.cpp:4861 | spell.188389.e3.value, spell.196840.e3.value, spell.285466.e1.value and 3 more | works from data, probe |
| Shaman 462106 | spec-passive | - | - | unproven: no script, no change seen by the probe |
| Elemental Shaman 462107 | spec-passive | - | - | unproven: no script, no change seen by the probe |
| Elemental Shaman 1231772 | spec-passive | - | - | unproven: no script, no change seen by the probe |
| Hex 51514 | talent | - | spell.51514.cooldown_ms | works from data, probe |
| Elemental Fury 60188 | talent | spell_shaman.cpp:5220, spell_shaman.cpp:5718 | spell.10444.crit_damage, spell.10444.crit_heal, spell.117014.crit_damage and 135 more | works from data, probe |
| Spiritwalker's Grace 79206 | talent | - | spell.79206.cooldown_ms | works from data, probe |
| Capacitor Totem 192058 | talent | - | spell.192058.cooldown_ms | works from data, probe |
| Earth Elemental 198103 | talent | - | spell.198103.cooldown_ms | works from data, probe |
| Planes Traveler 381647 | talent | - | spell.108271.cooldown_ms | works from data, probe |
| Nature's Fury 381655 | talent | - | spell.1064.crit_add, spell.114089.crit_add, spell.114093.crit_add and 49 more | works from data, probe |
| Brimming with Life 381689 | talent | - | max_health, spell.381684.e0.value, stat.2 | works from data, probe |
| Mountains Will Fall 381726 | talent | spell_shaman.cpp:187 | - | wrong or missing, corrected: Overloads of Earthquake and Elemental Blast at the wrong size |
| Totemic Focus 382201 | talent | - | spell.114942.e0.radius, spell.116943.e0.radius, spell.116946.duration_ms and 43 more | works from data, probe |
| Fire and Ice 382886 | talent | - | spell.10444.e0.damage, spell.117014.e0.damage, spell.117588.e0.damage and 18 more | works from data, probe |
| Poison Cleansing Totem 383013 | talent | - | spell.383013.cooldown_ms | works from data, probe |
| Enhanced Imbues 462796 | talent | - | spell.10444.e0.damage, spell.25504.e0.damage, spell.33750.e0.damage and 9 more | works from data, probe |
| Jet Stream 462817 | talent | spell_shaman.cpp:348, spell_shaman.cpp:5201 | spell.192082.e0.value | works from data, probe |
| Lightning Capacitor 462862 | talent | spell_shaman.cpp:186, spell_shaman.cpp:1366 | - | wrong or missing, corrected: missing |
| Earthshatter 468626 | talent | - | spell.118522.e0.value, spell.173183.e0.value, spell.173184.e0.value and 8 more | works from data, probe |
| Instinctive Imbuements 1270350 | talent | spell_shaman.cpp:84, spell_shaman.cpp:1412 | spell.192106.e3.value, spell.52127.e2.value | works from data, probe |
| Primordial Bond 1279819 | talent | - | - | missing: the health while the Earth Elemental stands is not implemented |
| Water Walking 546 | active | - | - | works from data, read |
| Astral Recall 556 | active | - | - | works from data, read |
| Ancestral Spirit 2008 | active | - | - | works from data, read |
| Bloodlust 2825 | active | - | - | works from data, read |
| Heroism 32182 | active | - | - | works from data, read |
| Thunderstorm 51490 | active | - | - | works from data, read |
| Primal Strike 73899 | active | - | - | works from data, read |
| Opening 340004 | active | - | - | works from data, read |
| Opening 340010 | active | - | - | works from data, read |
| Opening 340013 | active | - | - | works from data, read |
| Opening 340014 | active | - | - | works from data, read |
| Flame Shock 470411 | active | - | - | works from data, read |
| Block 123831 | class-passive | - | - | works from data, read |
| Shaman 137038 | class-passive | - | block, power_regen.0 | works from data, probe |
| Lightning Bolt 318044 | class-passive | - | spell.188196.cast_ms, spell.206427.cast_ms | works from data, probe |
| Maelstrom Supremacy 443447 | hero | - | spell.1064.e0.heal, spell.117014.e0.damage, spell.120588.e0.damage and 12 more | works from data, probe |
| Windspeaker 1270447 | hero | - | spell.1064.cast_ms, spell.1064.gcd_ms, spell.126371.cast_ms and 6 more | works from data, probe |
| Mail Specialization 86108 | spec-passive | - | healing_power, spell.1064.e0.heal, spell.114942.e0.heal and 81 more | works from data, probe |
| Stat Negation Aura - Intellect DPS spec-passive 162699 | core | - | attack_power, dodge, spell.10444.e0.damage and 33 more | works from data, probe |
| Maelstrom 187828 | spec-passive | - | - | works from data, read |
| Purge 370 | talent | spell_shaman.cpp:3179 | - | works from data, read |
| Master of the Elements 16166 | talent | spell_shaman.cpp:100 | spell.260734.e0.value, spell.462377.e0.value | works from data, probe |
| Cleanse Spirit 51886 | talent | spell_shaman.cpp:3181 | spell.51886.cooldown_ms | works from data, probe |
| Wind Shear 57994 | talent | spell_shaman.cpp:3183 | spell.57994.cooldown_ms | works from data, probe |
| Spirit Walk 58875 | talent | - | spell.58875.cooldown_ms | works from data, probe |
| Astral Shift 108271 | talent | - | spell.108271.cooldown_ms | works from data, probe |
| Wind Rush Totem 192077 | talent | - | spell.192077.cooldown_ms | works from data, probe |
| Graceful Spirit 192088 | talent | - | spell.79206.cooldown_ms, spell.79206.e1.value | works from data, probe |
| Static Charge 265046 | talent | - | spell.192058.cooldown_ms | works from data, probe |
| Echo of the Elements 333919 | talent | - | spell.51505.charges, spell.61295.charges | works from data, probe |
| Primordial Fury 378193 | talent | - | spell.10444.crit_damage, spell.10444.crit_heal, spell.117014.crit_damage and 137 more | works from data, probe |
| Flames of the Cauldron 378266 | talent | - | spell.188389.e1.period_ms, spell.206444.e1.period_ms, spell.470057.cooldown_ms and 1 more | works from data, probe |
| Elemental Warding 381650 | talent | - | hit_taken.spell, taken_mult.1, taken_mult.2 and 4 more | works from data, probe |
| Swelling Maelstrom 381707 | talent | - | max_power.11, spell.117014.e0.damage, spell.120588.e0.damage and 8 more | works from data, probe |
| Totemic Surge 381867 | talent | - | spell.1267068.charge_ms, spell.192058.cooldown_ms, spell.2484.cooldown_ms and 2 more | works from data, probe |
| Flash of Lightning 381936 | talent | - | spell.188196.crit_add, spell.188443.crit_add, spell.206427.crit_add and 5 more | works from data, probe |
| Echo Chamber 382032 | talent | - | spell.168534.e1.value | works from data, probe |
| Ancestral Wolf Affinity 382197 | talent | - | - | works from data, read |
| First Ascendant 462440 | talent | - | - | works from data, read |
| Storm Frenzy 462695 | talent | - | spell.188160.gcd_ms, spell.188196.cast_ms, spell.188196.gcd_ms and 6 more | works from data, probe |
| Elemental Resonance 1258895 | talent | - | spell.10444.e0.damage, spell.115357.e0.damage, spell.115360.e0.damage and 69 more | works from data, probe |
| Tectonic Collapse 1258899 | talent | - | spell.117014.e0.damage, spell.120588.e0.damage, spell.234581.e0.damage and 7 more | works from data, probe |
| Inferno Arc 1259047 | talent | spell_shaman.cpp:111, spell_shaman.cpp:3033 | spell.188389.e4.value | works from data, probe |
| Crackling Fury 1269215 | talent | - | spell.1259101.e0.damage, spell.470057.cooldown_ms | works from data, probe |
| Amped Up 1269360 | talent | - | haste_regen_mult, spell_haste_mult, swing_mult | works from data, probe |
| Path of the Seer 1269364 | talent | - | healing_power, spell.1064.e0.heal, spell.114942.e0.heal and 81 more | works from data, probe |
| Spiritual Awakening 1270375 | talent | - | mastery, spell.10444.e0.damage, spell.115357.e0.damage and 75 more | works from data, probe |
| Earthbind Totem 2484 | active | - | - | unproven: no script, no change seen by the probe |
| Ghost Wolf 2645 | active | spell_shaman.cpp:121, spell_shaman.cpp:4003 | - | script, read |
| Healing Surge 8004 | active | spell_shaman.cpp:338, spell_shaman.cpp:1063 | - | script, read |
| Lightning Bolt 188196 | active | spell_shaman.cpp:144, spell_shaman.cpp:3027, spell_shaman.cpp:3202 | - | script, read |
| Lightning Shield 192106 | active | spell_shaman.cpp:185, spell_shaman.cpp:1387, spell_shaman.cpp:1411 | - | script, read |
| Skyfury 462854 | active | spell_shaman.cpp:5980 | - | script, read |
| Reincarnation 20608 | class-passive | - | - | unproven: no script, no change seen by the probe |
| Lava Burst 51505 | granted | spell_shaman.cpp:138, spell_shaman.cpp:2896, spell_shaman.cpp:3008 | - | script, read |
| Call of the Ancestors 443450 | granted | spell_shaman.cpp:5215 | - | used by another script, read |
| Tempest 454009 | granted | spell_shaman.cpp:203, spell_shaman.cpp:3328, spell_shaman.cpp:5494 | - | script, read |
| Ancient Fellowship 443423 | hero | spell_shaman.cpp:5221 | - | used by another script, read |
| Routine Communication 443445 | hero | spell_shaman.cpp:5222 | - | used by another script, read |
| Final Calling 443446 | hero | spell_shaman.cpp:5223 | - | used by another script, read |
| Offering from Beyond 443451 | hero | spell_shaman.cpp:5224 | - | used by another script, read |
| Lava Surge 77756 | spec-passive | spell_shaman.cpp:3089 | - | script, read |
| Mastery: Elemental Overload 168534 | spec-passive | spell_shaman.cpp:154, spell_shaman.cpp:3552 | spell.10444.e0.damage, spell.115357.e0.damage, spell.115360.e0.damage and 69 more | script, read |
| Inundate 378776 | spec-passive | spell_shaman.cpp:3170 | - | script, read |
| Nature's Guardian 30884 | talent | spell_shaman.cpp:3871 | - | script, read |
| Ascendance 114050 | talent | spell_shaman.cpp:52, spell_shaman.cpp:5333, spell_shaman.cpp:5363 | - | wrong or missing, corrected: its Lava Bursts did not overload |
| Primal Elementalist 117013 | talent | spell_shaman.cpp:5229 | - | used by another script, read |
| Elemental Blast 117014 | talent | spell_shaman.cpp:95, spell_shaman.cpp:1744, spell_shaman.cpp:3031 | - | script, read |
| Chain Lightning 188443 | talent | spell_shaman.cpp:57, spell_shaman.cpp:762, spell_shaman.cpp:797 | - | script, read |
| Stormkeeper 191634 | talent | spell_shaman.cpp:176, spell_shaman.cpp:5394, spell_shaman.cpp:5423 | - | script, read |
| Fury of the Storms 191717 | talent | spell_shaman.cpp:5227 | - | used by another script, read |
| Frost Shock 196840 | talent | spell_shaman.cpp:117, spell_shaman.cpp:5332, spell_shaman.cpp:5366 | - | script, read |
| Spirit Wolf 260878 | talent | spell_shaman.cpp:168, spell_shaman.cpp:4004 | - | script, read |
| Flametongue Weapon 318038 | talent | spell_shaman.cpp:86, spell_shaman.cpp:1991 | - | script, read |
| Windveil 355630 | talent | spell_shaman.cpp:5123 | - | script, read |
| Nature's Swiftness 378081 | talent | spell_shaman.cpp:342, spell_shaman.cpp:5226, spell_shaman.cpp:7008 | spell.378081.cooldown_ms | script, read |
| Call of Fire 378255 | talent | spell_shaman.cpp:5228 | - | used by another script, read |
| Earthquake 462620 | talent | spell_shaman.cpp:1594, spell_shaman.cpp:1642, spell_shaman.cpp:5333 | - | wrong or missing, corrected: never critically struck, coefficient doubled |
| Voltaic Blaze 470057 | talent | spell_shaman.cpp:215, spell_shaman.cpp:4821, spell_shaman.cpp:4884 | spell.470057.cooldown_ms | script, read |
| Purging Flames 1259471 | talent | spell_shaman.cpp:218, spell_shaman.cpp:4905 | spell.285452.e0.damage, spell.285466.e0.damage | wrong or missing, corrected: its Lava Bursts did not overload |
| Feedback Loop 1270064 | talent | spell_shaman.cpp:179 | - | used by another script, read |
