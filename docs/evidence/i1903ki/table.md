# Every spell and mechanic sentence of the guide, and where our server does it

Written by `make_table.py`; the guide's sentences are paraphrased. "AP" is attack power times Versatility. `i1903jk` rows were proven there and not measured again.

client data: works from the client data; script: a script did it already; corrected: was wrong; added: was missing.

| script | added | client data | corrected | open | not a Monk mechanic |
|---|---|---|---|---|---|
| 41 | 26 | 17 | 8 | 1 | 1 |

| spell | the guide says | verdict | where | source and measurement |
|---|---|---|---|---|
| Stagger 115069 | a hit splits into an instant and a delayed part; the delayed part ticks every 0.5 s over 10 s | script | `spell_monk.cpp:1097` spell_monk_stagger | i1903jk; pool over last tick 18 to 20 here |
| Stagger 115069 | share = B/(B+K), B = 113 % agility x modifiers; magic 58 % | script | `StaggerRules.h` Share | tests/game/StaggerRules.cpp against a +24 log |
| Light, Moderate, Heavy Stagger 124275, 124274, 124273 | from 30 % and 60 % of maximum health | script | `spell_monk.cpp:816` GetStaggerSpellId | read |
| Bob and Weave 280515 | the pool drains over 15 s | added | `spell_monk.cpp:839` AddNewStagger | pool over last tick 29 to 32, 18 to 20 without; no other code assumes 10 s (bots read the tick) |
| Shuffle 215479, 322120 | x3.43 Stagger rating | client data | spell modifier | i1903jk |
| Shuffle 215479, 322120 | Keg Smash 5 s, Blackout Kick 3 s, added up to 15 s | corrected | `spell_monk.cpp:1932` GrantShuffle | shuffle-ref.txt: 197 of 199 logged ends; the old rule predicted 2323 |
| Shuffle 215479, 322120 | Spinning Crane Kick up to 4 s a cast | added | `spell_monk.cpp:2574` spell_monk_spinning_crane_kick_shuffle | shuffle-crane.txt: 6 of 6 telling ends |
| Shuffle 215479, 322120 | one Blackout Kick grants once with Shadowboxing Treads | corrected | `spell_monk.cpp:2529` spell_monk_blackout_kick | shuffle-ref.txt |
| High Tolerance 196737 | 1.1 and 1.2 rating; haste by Stagger level | client data | spell modifier | i1903jk |
| Zen State 1241136 | 1 + 0.8 x missing health | script | `StaggerRules.h` Share | tests/game/StaggerRules.cpp |
| Fortifying Brew: Determination 322960 | 1.5 rating while Fortifying Brew is up | client data | aura 219 by label | DB2 effect 2; not fought (no logged player takes it) |
| Ox Stance 455068 | a charge a Purifying Brew; a hit above 60 % of current health spends one, x1.4 rating | added | `spell_monk.cpp:1097` spell_monk_stagger, HandleOxStance | awakening-ref.txt: 127 of 127 hits above 60 % spend one; staged 3.98 over 2.84 = 1.40 |
| Training of Niuzao 383714 | mastery by Stagger level | script | `spell_monk.cpp:1314` spell_monk_stagger_debuff_aura | i1903jk |
| Quick Sip 388505 | clears Stagger by Shuffle gained | script | `spell_monk.cpp:1581` TriggerQuickSip | i1903jk |
| Staggering Strikes 387625 | Blackout Kick clears Stagger, up to 200 % more by missing health | added | `spell_monk.cpp:956` spell_monk_staggering_strikes | area-ref.txt: 7.2 AP on one enemy, 20.0 on three; staged 387625 clears |
| Gai Plin's Imperial Brew 383700 | heals for a share of what is purified | script | `spell_monk.cpp:1788` spell_monk_purifying_brew | i1903jk |
| Tranquil Spirit 393357 | 5 % of the pool a sphere and an Expel Harm | added | `spell_monk.cpp:946` TriggerTranquilSpirit | area-ref.txt; staged 814 of 16273 |
| Purifying Brew 119582 | clears 50 % of the pool; two charges, 20 s | script | `spell_monk.cpp:1788` spell_monk_purifying_brew | i1903jk |
| Awakening Spirit 1262628 | a shield that absorbs 50 % of Stagger ticks, size fixed, no stacking | added | `spell_monk.cpp:1001` spell_monk_awakening_spirit_absorb | awakening-ref.txt: it also takes spell hits, never swings (0 of 24); staged 11945 of 23890 |
| Celestial Brew 322507 | absorbs all damage, 8 s | script | `spell_monk.cpp` (Celestial Brew scripts) | i1903jk code read; no ranked player takes it |
| Celestial Infusion 1241059 | absorbs a part, 16 s; also Stagger ticks | script | `spell_monk.cpp` (Celestial Infusion scripts) | i1903jk; staged absorbs on 124255 |
| Endless Draught 450892 | a second charge | client data | aura 411 | i1903jk |
| Fortifying Brew 115203, 388917 | health and damage reduction | script | `spell_monk.cpp:3465` spell_monk_fortifying_brew | i1903jk |
| Ironshell Brew 388814 | 10 % more of both | client data | aura 107 | DB2; the reference build of i1903jk lacks it |
| Expeditious Fortification 388813 | 2 min less cooldown (data: 30 s) | client data | aura 107 | i1903jk; the guide is out of date |
| Black Ox Brew 115399 | refills Energy and Brews | script | `spell_monk.cpp` (Black Ox Brew script) | i1903jk |
| Brews | Keg Smash and Tiger Palm shorten every Brew | script | `spell_monk.cpp:1914` ReduceBrewCooldowns | i1903jk |
| Gift of the Ox 124502 | one sphere for each 100 % of maximum health taken before absorbs and Stagger | script | `spell_monk.cpp:3414` spell_monk_gift_of_the_ox | i1903jk |
| Spirit of the Ox 400629 | spheres from Blackout Kick | script | `spell_monk.cpp:3445` spell_monk_spirit_of_the_ox | i1903jk |
| Healing Sphere 224863 | lies up to 30 s, then is consumed by itself | corrected | `spell_monk.cpp:1704` at_monk_healing_sphere | spheres-ref.txt: 1223 heals of 178173 at 30 s; ours healed at once |
| Healing Sphere 224863 | at most five; one more consumes the oldest | corrected | `spell_monk.cpp:1689` SpawnHealingSpheres | spheres-ref.txt: 5373 cases in the same millisecond |
| Healing Sphere 224863 | walking through one takes it | added | `spell_monk.cpp:1704` at_monk_healing_sphere | spheres-fit.txt: 1.15 yd |
| Healing Sphere 224863 | Spinning Crane Kick draws them | added | `spell_monk.cpp:2574` spell_monk_spinning_crane_kick_shuffle | spheres-crane.txt, spheres-speed.txt; speed 2 yd a second is a weak fit |
| Healing Sphere 224863 | the buff counts them | added | `spell_monk.cpp:1646` ShowHealingSphereCount | stack count, read by the rotation |
| Expel Harm 322101 | consumes every sphere | added | `spell_monk.cpp:3698` spell_monk_expel_harm_brewmaster | expel-ref.txt; staged takes 5 |
| Expel Harm 322101 | deals 10 % of all it healed, overhealing included, to the active target | added | `spell_monk.cpp:3743` spell_monk_expel_harm_damage | expel-ref.txt: 282 casts; staged 0.10 |
| Expel Harm 322101 | 15 Energy, 5 s | client data | data | DB2: 15 s, 322102 takes 10 s off |
| Strength of Spirit 387276 | raises Expel Harm and the spheres it takes by missing health | corrected | `spell_monk.cpp:1753` ApplyStrengthOfSpirit | expel-ref.txt; was Expel Harm only |
| Niuzao's Resolve 1241097 | spheres heal over time, each on its own timer | added | `spell_monk.cpp:1032` spell_monk_niuzaos_resolve | rare-ref.txt: up to 9 stacks on one tick; staged 0.744 AP for one, 1.364 for two |
| Niuzao's Resolve 1241097 | up to 80 % more by missing health at each tick; no Strength of Spirit | added | `spell_monk.cpp:1032` spell_monk_niuzaos_resolve | rare-ref.txt |
| Celestial Fortune 216519 | heals of the monk can heal again | script | `spell_monk.cpp:1622` CastSelfHealWithProcs | i1903jk |
| Vital Flame 1262659 | 50 % of Nature and Fire damage | script | `BrewmasterHealRules.h` VitalFlameHeals | i1903jk |
| Vital Flame 1262659 | not from Fuel on the Fire | corrected | `BrewmasterHealRules.h` VitalFlameHeals | vital-flame-ref.txt: 0 of 118 hits; unit test, not read from a staged fight |
| Mastery: Elusive Brawler 117906 | dodge stacks | script | `spell_monk.cpp:2529` spell_monk_blackout_kick | i1903jk |
| Keg Smash 121253 | full damage to five, more to the primary target | client data | `SpellMgr.cpp` and CalcPrimaryTarget | i1903jk |
| Blackout Kick 100784 (205523) | 4 s, up to three enemies with Shadowboxing Treads 387638 | client data | aura 107 | staged 2.8 to 3.0 enemies |
| Fluidity of Motion 387230 | 1 s less cooldown | client data | auras 107, 453 | DB2; not fought |
| Blackout Combo 196736 | the next Tiger Palm deals more, Keg Smash shortens Brews | script | `spell_monk.cpp:2384` spell_monk_keg_smash | i1903jk |
| Tiger Palm 100780 | spends Blackout Combo and Potential Energy | script | spell modifiers and scripts | i1903jk |
| Face Palm 389942 | Tiger Palm bonus | script | `spell_monk.cpp` (Face Palm scripts) | i1903jk |
| Counterstrike 383785 | the next Tiger Palm or Spinning Crane Kick deals more | script | `spell_monk.cpp:8169` spell_monk_counterstrike | i1903jk |
| Meditative Focus 1271105 | Blackout Combo is stronger | script | `spell_monk.cpp:2384` spell_monk_keg_smash | i1903jk |
| Spinning Crane Kick 322729 | area damage, reduced beyond five | corrected | `SpellMgr.cpp` 107270 | area-ref.txt: 0.55 AP on five, 0.39 on ten, 0.27 on 21; ours had no reduction |
| Breath of Fire 115181 | burns Keg Smash targets, reduces their damage | script | `spell_monk.cpp` (Breath of Fire scripts) | i1903jk |
| Sal'salabim's Strength 383697 | Keg Smash resets Breath of Fire | script | `spell_monk.cpp:2384` spell_monk_keg_smash | i1903jk |
| Dragonfire Brew 383994 | two more breaths | script | `spell_monk.cpp` (Dragonfire Brew script) | i1903jk |
| Charred Passions 386965 | kicks deal half their damage again as Fire | added | `spell_monk.cpp:2311` spell_monk_charred_passions_hit | rare-ref.txt: 0.50 in 634 pairs; staged 0.50 |
| Charred Passions 386965 | kicks refresh Breath of Fire; only Breath of Fire grants it | corrected | `spell_monk.cpp:2296` spell_monk_charred_passions | SimulationCraft; the data proc had no spell condition |
| Scalding Brew 383698 | 20 % more Keg Smash damage to burning targets | added | `spell_monk.cpp:2384` spell_monk_keg_smash | DB2; no logged player, not fought |
| Stormstout's Last Keg 383707 | Keg Smash bonus and charge | script | `spell_monk.cpp:2384` spell_monk_keg_smash | i1903jk |
| Exploding Keg 325153 | area damage, one minute | client data | data | staged 4.23 AP, logged 4.70 |
| Exploding Keg 325153 | enemies miss the monk for 3 s | client data | auras 54, 344 | DB2; misses not counted |
| Exploding Keg 325153 | more Fire damage from everything the monk does | client data | proc of 388867 | staged 0.334 AP, logged 0.371; Flurry Strikes trigger it because they keep proc events |
| Exploding Keg 325153 | resets Keg Smash | added | `spell_monk.cpp:2192` spell_monk_exploding_keg | SimulationCraft, logs |
| Empty the Cellar 1262329 | five more kegs within the window, each shortens the Brews by 3 s | added | `spell_monk.cpp:2223` spell_monk_empty_the_cellar | rare-ref.txt; staged 5 a cast, 1.70 AP after armor = 2.2, logged 2.52 |
| Fuel on the Fire 1262017 | two Keg Smashes release a whirl of flame | added | `spell_monk.cpp:2261` TriggerFuelOnTheFire | area-ref.txt; staged 2.16 AP, logged 2.39; path and pass count are a fit |
| Rushing Jade Wind 116847 | area ticks around the monk | client data | aura 23 | staged 0.129 AP on six after armor, logged 0.147 on one |
| Rushing Jade Wind 116847 | reduced beyond five | added | `SpellMgr.cpp` 148187 | SimulationCraft |
| Special Delivery 196730 | every Brew tosses a keg after 3 s, 50 % snare | script | `spell_monk.cpp:3282` spell_monk_special_delivery | i1903jk |
| Celestial Flames 1263353 | 30 % a Brew; splash on five enemies, larger Rushing Jade Wind | added | `spell_monk.cpp:2354` spell_monk_celestial_flames_splash | staged 5.0 enemies a splash; the Rushing Jade Wind part is data and was not fought together |
| Bring Me Another 1265129, 1265141, 1265138 | Empty Barrels and drinks | script | `spell_monk.cpp:2384` spell_monk_keg_smash | i1903jk |
| Chi Burst 123986 | line of damage and healing | script | `spell_monk.cpp:3777` spell_monk_chi_burst | i1903jk |
| Chi Wave 450391 | every 15 s Keg Smash releases a wave of eight | added | `spell_monk.cpp:2155` spell_monk_chi_wave_ready | chi-wave-ref.txt: eight alternating in 226 of 229 waves; staged 8 waves of eight, 8 to 22 s apart |
| Touch of Death 322109 | kills below the monk's maximum health; empties Stagger | script | `spell_monk.cpp:7576` spell_monk_touch_of_death | i1903jk |
| Improved Touch of Death 322113 | below 15 %, 35 % of maximum health | script | `spell_monk.cpp:7576` spell_monk_touch_of_death | i1903jk |
| Chi Transfer 1272452 | Touch of Death heals | script | `spell_monk.cpp:7576` spell_monk_touch_of_death | i1903jk |
| Invoke Niuzao, the Black Ox 132578 | 25 s; takes a part of Stagger | script | `spell_monk.cpp:1208` spell_monk_stagger_damage_aura | i1903jk |
| Stomp 227291 | Blackout Kick makes Niuzao stomp | script | `spell_monk.cpp:2609` spell_monk_blackout_kick_niuzao_stomp | i1903jk |
| Oxen Fortitude 1242197 | purified Stagger heals Niuzao | script | `spell_monk.cpp:1788` spell_monk_purifying_brew | i1903jk |
| Mighty Stomp 322740, 454523 | recast knocks enemies up | open | override aura 332 in data | no logged player takes it; not fought |
| Flurry Strikes 450615, 451021 | swings give charges, Keg Smash launches them | added | `spell_monk.cpp:2031` spell_monk_flurry_strikes | flurry-ref.txt; staged 0.86 AP before armor, logged 0.83 without raid buffs |
| Shado Over the Battlefield 1262612 | a wave a charge, reduced beyond eight | added | `spell_monk.cpp:1993` LaunchFlurryStrikes | staged 0.461 AP on six, logged 0.49 on six |
| Wisdom of the Wall 1272821 | Breath of Fire under Niuzao launches nine | added | `spell_monk.cpp:2672` spell_monk_breath_of_fire_wisdom_of_the_wall | flurry-ref.txt: 4 strikes, 9 waves; staged 9 charges |
| Stand Ready 1262603 | ten strikes at 70 % on the next attack | added | `spell_monk.cpp:2074` spell_monk_stand_ready | DB2, SimulationCraft |
| Efficient Training 450989 | 20 % on Energy spenders, shorter Niuzao | client data | auras 108, 107 | DB2 |
| Martial Precision 450990 | 12 % armor ignored | client data | aura 280 | DB2; not measured alone |
| One Versus Many 450988 | critical swings give twice the charges | added | `spell_monk.cpp:2031` spell_monk_flurry_strikes | flurry-ref.txt: 1161 of 1332 stacks |
| Balanced Stratagem 450889 | magic and physical casts raise each other | script | `spell_monk.cpp:3178` spell_monk_balanced_stratagem | i1903jk |
| Potential Energy 1270990 | Keg Smash and Celestial Infusion give charges, Tiger Palm spends one | script | `spell_monk.cpp:2384` spell_monk_keg_smash | i1903jk |
| Harmonic Surge 1270958, Overwhelming Force 451024, Manifestation 450875 | Master of Harmony damage | script | `spell_monk.cpp:2494` TriggerOverwhelmingForce | i1903jk |
| Scorched 1301410, Hot Potato 1301477 | set bonuses | script | `spell_monk.cpp` (12.1 tier scripts) | i1903jk |
| Mystic Touch 8647 | 5 % physical damage taken | script | `spell_monk.cpp` (Mystic Touch script) | i1903jk |
| Detox 218164, Pressure Points 450432, Vivify 116670, Provoke 115546 | utility | client data | data | used by the bots |
| Ironfur 192081, Power Word: Fortitude 21562, Bloodlust 2825 | other classes' spells, named for comparison | not a Monk mechanic |  |  |
