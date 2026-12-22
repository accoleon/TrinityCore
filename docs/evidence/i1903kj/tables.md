
## Restoration-Shaman: 51 spells, 13 mechanic sentences

Spells: by script 36, from data 8, missing 6, wrong 1

| spell | verdict | where | note |
|---|---|---|---|
| Riptide 61295 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_riptide_torrent` spell_shaman.cpp:7552; `spell_sha_riptide_unleash_life` spell_shaman.cpp:7574 |  |
| Undercurrent 382194 | works by script | spell_shaman.cpp:346 | read in `spell_sha_mastery_deep_healing` |
| Deluge 200076 | works by script | spell_shaman.cpp:73 | earlier audit: proven (changed by i1903dp) |
| Flow of the Tides 382039 | missing, added | spell_shaman.cpp:364 | the consumed Riptide; the extra bounce worked from data |
| Tidewaters 462424 | works by script | spell_shaman.cpp:355 | earlier audit: proven |
| Mastery: Deep Healing 77226 | works by script | `spell_sha_mastery_deep_healing` spell_shaman.cpp:7330 | earlier audit: proven |
| Unleash Life 73685 | partly missing, added | `spell_sha_ancestors_heal` spell_shaman.cpp:5428 | its heal and buff worked; the Ancestor it calls did not exist for Restoration |
| Healing Rain 73920 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_healing_rain` spell_shaman.cpp:1956 |  |
| Surging Totem 444995 | works by script | `spell_sha_surging_totem` spell_shaman.cpp:2194; `spell_sha_surging_totem_tremor` spell_shaman.cpp:6482; `spell_sha_surging_totem_whirling_elements` spell_shaman.cpp:6405 |  |
| Downpour 462486 | missing, added | `spell_sha_downpour_talent` spell_shaman.cpp:7048 | grant, button 462603, heal 207778 |
| Nature's Swiftness 378081 | works by script | `spell_sha_mystic_knowledge` spell_shaman.cpp:5469; `spell_sha_swiftness_stormstream` spell_shaman.cpp:7152 |  |
| Ancestral Swiftness 443454 | works by script | `spell_sha_ancestral_swiftness_ancestor` spell_shaman.cpp:5404; `spell_sha_mystic_knowledge` spell_shaman.cpp:5469; `spell_sha_swiftness_stormstream` spell_shaman.cpp:7152 | 8 s Ancestor in the log |
| Healing Stream Totem 5394 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_restoration_totem_summon` spell_shaman.cpp:7232 |  |
| Stormstream Totem 1267068 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_restoration_totem_summon` spell_shaman.cpp:7232; `spell_sha_stormstream_totem` spell_shaman.cpp:7178 |  |
| Healing Wave 77472 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_coalescing_water` spell_shaman.cpp:7490; `spell_sha_deluge` spell_shaman.cpp:1059 |  |
| Chain Heal 1064 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_chain_heal_flow_of_the_tides` spell_shaman.cpp:6995; `spell_sha_chain_heal_totemic_rebound` spell_shaman.cpp:7601 |  |
| Resurgence 16196 | wrong, corrected | `spell_sha_resurgence` spell_shaman.cpp:7356 | refunded 1 / 0.6 / 0.25 %; now 0.8 / 0.48 / 0.2 %; earlier audit: proven (changed by i1903dp) |
| Current Control 1253093 | works from data |  | aura 108 |
| Ascendance 114052 | works by script | `spell_sha_ascendance_restoration` spell_shaman.cpp:661 |  |
| Tidal Waves 51564 | works by script | `spell_sha_tidal_waves` spell_shaman.cpp:4298 |  |
| Lively Totems 445034 | works by script | `spell_sha_lively_totems_restoration` spell_shaman.cpp:5981 | earlier audit: proven |
| Water Shield 52127 | works by script | `spell_sha_instinctive_imbuements` spell_shaman.cpp:1348 |  |
| Earth Shield 974 | works by script | `spell_sha_earth_shield_aura` spell_shaman.cpp:1275; `spell_sha_earth_shield_elemental_orbit` spell_shaman.cpp:1307 |  |
| Earthliving Weapon 382021 | works by script | `spell_sha_earthliving_weapon` spell_shaman.cpp:6867 | earlier audit: proven |
| Instinctive Imbuements 1270350 | works by script | spell_shaman.cpp:85 | earlier audit: proven |
| Therazane's Resilience 1217622 | works from data |  | earlier audit: proven (changed by i1903dp) |
| Skyfury 462854 | works by script | `spell_sha_skyfury` spell_shaman.cpp:6000 |  |
| Spirit Link Totem 98008 | works by script | `spell_sha_restoration_totem_summon` spell_shaman.cpp:7232 |  |
| Spouting Spirits 462383 | works by script | spell_shaman.cpp:323 | earlier audit: proven (changed by i1903dp) |
| Healing Tide Totem 108280 | works by script | `spell_sha_ancestors_heal` spell_shaman.cpp:5428; `spell_sha_healing_tide_totem` spell_shaman.cpp:2369; `spell_sha_restoration_totem_summon` spell_shaman.cpp:7232 | earlier audit: proven (changed by i1903dp) |
| First Ascendant 462440 | works from data |  | earlier audit: proven |
| Preeminence 462443 | works from data |  | a proc of Deeply Rooted Elements lasts 6.0 s in the log with the talent, as ours |
| Splitstream 445035 | works by script | spell_shaman.cpp:234 | earlier audit: proven (changed by i1903dp) |
| Primal Catalyst 1260874 | works by script | spell_shaman.cpp:243 | earlier audit: proven |
| Spiritwalker's Grace 79206 | works from data |  | earlier audit: proven (changed by i1903dp) |
| Primal Tide Core 382045 | works by script | `spell_sha_primal_tide_core` spell_shaman.cpp:7395 | earlier audit: proven (changed by i1903dp) |
| Quickstream 1253099 | works from data |  | earlier audit: proven (changed by i1903dp) |
| Living Stream 382482 | works by script | spell_shaman.cpp:352 | earlier audit: proven |
| Stormstream Totem 1267093 | works from data |  | 30 % in the client data (the guide says 40 %) |
| Call of the Ancestors 443450 | works by script | spell_shaman.cpp:5067 | earlier audit: cannot act |
| Ancestral Awakening 382309 | works by script | `spell_sha_ancestral_awakening` spell_shaman.cpp:2087 | earlier audit: proven (changed by i1903dp) |
| Healing Surge 447415 | missing, added |  | Riptide, Unleash Life |
| Healing Wave 1223391 | missing, added |  | Healing Wave |
| Chain Heal 447433 | missing, added | spell_shaman.cpp:5072 | Chain Heal, Healing Rain, Healing Stream, Stormstream, Healing Tide |
| Flame Shock 470411 | works from data |  |  |
| Lava Burst 447419 | works by script | `spell_sha_ancestor_lava_burst` spell_shaman.cpp:5743 | Flame Shock, Lightning Bolt, Lava Burst |
| Lightning Bolt 188196 | works by script | `spell_sha_call_of_the_ancestors_trigger` spell_shaman.cpp:5265; `spell_sha_inferno_arc` spell_shaman.cpp:2881; `spell_sha_lightning_bolt` spell_shaman.cpp:3047 |  |
| Lava Burst 51505 | works by script | `spell_sha_call_of_the_ancestors_trigger` spell_shaman.cpp:5265; `spell_sha_lava_burst` spell_shaman.cpp:2746 |  |
| Chain Lightning 188443 | works by script | `spell_sha_call_of_the_ancestors_trigger` spell_shaman.cpp:5265; `spell_sha_chain_lightning_crash_lightning` spell_shaman.cpp:758; `spell_sha_chain_lightning_energize` spell_shaman.cpp:793 |  |
| Chain Lightning 447425 | works by script | spell_shaman.cpp:5070 | Chain Lightning |
| Deeply Rooted Elements 378270 | works by script | `spell_sha_deeply_rooted_elements` spell_shaman.cpp:1081 | earlier audit: proven (changed by i1903dp) |

| mechanic, in our words | verdict | where |
|---|---|---|
| Earth Shield, Deluge, mastery and crit raise each Chain Heal jump on its own | works by script | `spell_sha_deluge` spell_shaman.cpp:1059 |
| Unleash Life and Flow of the Tides are fixed as the jumps begin, for the whole Chain Heal | missing for Flow of the Tides, added | `spell_sha_chain_heal_flow_of_the_tides` spell_shaman.cpp:6995 |
| each jump heals 30 % less; Ascendance adds three jumps at 10 % less | works from data |  |
| Chain Heal picks the most injured | works by core; a jump can land on a pet, an Ancestor or a guardian (open) |  |
| Ascendance: Healing Wave always crits and also heals a nearby ally for half, as a cast of its own | works by script | `spell_sha_healing_wave` spell_shaman.cpp:711 |
| Lively Totems: free Chain Heal with Healing Stream, Healing Tide and Spirit Link Totem | works by script | `spell_sha_restoration_totem_summon` spell_shaman.cpp:7232 |
| Deeply Rooted Elements rolls on every applied Riptide, Primal Tide Core's too | works by script | `spell_sha_deeply_rooted_elements` spell_shaman.cpp:1081 |
| Preeminence helps a proc | its haste does; the longer duration does not, in the log either |  |
| Swiftness grants a Stormstream Totem, and its cooldown starts when the buff is spent | works by script | `spell_sha_swiftness_stormstream` spell_shaman.cpp:7152 |
| Stormstream Totem spends no Healing Stream charge | works by script | `spell_sha_stormstream_totem` spell_shaman.cpp:7178 |
| Ancestral Swiftness calls an Ancestor only with Nature's Swiftness known | works by script | `spell_sha_ancestral_swiftness_ancestor` spell_shaman.cpp:5404 |
| an Ancestor copies the shaman's heals and damage spells | heals missing, added | `spell_sha_ancestors_heal` spell_shaman.cpp:5428 |
| a Healing Rain or Surging Totem gives a Downpour | missing, added | `spell_sha_downpour_talent` spell_shaman.cpp:7048 |

## Arms-Warrior: 28 spells, 7 mechanic sentences

Spells: by script 23, from data 3, missing 1, wrong 1

| spell | verdict | where | note |
|---|---|---|---|
| Charge 100 | works by script | `spell_gen_trigger_exclude_target_aura_spell` spell_generic.cpp:3451; `spell_warr_charge` spell_warrior.cpp:485 |  |
| Heroic Leap 6544 | works by script | `spell_warr_heroic_leap` spell_warrior.cpp:1299 |  |
| Mortal Strike 12294 | works by script | `spell_warr_mortal_strike` spell_warrior.cpp:1819; `spell_warr_rend_bleed` spell_warrior.cpp:3176; `spell_warr_sweeping_strikes_hit` spell_warrior.cpp:4169 |  |
| Execute 163201 | works by script | `spell_warr_execute` spell_warrior.cpp:899 |  |
| Cleave 845 | works by script | `spell_warr_cleave_reap_the_storm` spell_warrior.cpp:3999; `spell_warr_colossal_might_cleave` spell_warrior.cpp:4509; `spell_warr_fervor_of_battle` spell_warrior.cpp:3922 |  |
| Avatar 107574 | works by script | spell_warrior.cpp:43 | earlier audit: proven (changed by i1903dr) |
| Colossus Smash 167105 | works by script | `spell_warr_colossus_smash` spell_warrior.cpp:623 |  |
| Sudden Death 280776 | works by script |  | the Fury id; Arms uses 29725 / 52437, `spell_warr_sudden_death_spent` |
| Imminent Demise 444769 | works by script | spell_warrior.cpp:3231 |  |
| Bladestorm 227847 | works by script | `spell_warr_bladestorm_imminent_demise` spell_warrior.cpp:3632; `spell_warr_bladestorm_unhinged` spell_warrior.cpp:3671; `spell_warr_bladestorm_violent_euphoria` spell_warrior.cpp:3781 |  |
| Heroic Strike 1269383 | works by script | `spell_warr_arms_12_1_class_set_2pc_slam` spell_warrior.cpp:2897; `spell_warr_fervor_of_battle_slam` spell_warrior.cpp:4040; `spell_warr_heroic_might` spell_warrior.cpp:3843 |  |
| Overpower 7384 | works by script | `spell_warr_dreadnaught` spell_warrior.cpp:4057; `spell_warr_overpowering_finish` spell_warrior.cpp:1125; `spell_warr_sweeping_strikes_hit` spell_warrior.cpp:4169 |  |
| Slam 1464 | works by script | `spell_warr_arms_12_1_class_set_2pc_slam` spell_warrior.cpp:2897; `spell_warr_fervor_of_battle_slam` spell_warrior.cpp:4040; `spell_warr_improved_whirlwind_cleave` spell_warrior.cpp:1480 |  |
| Executioner's Precision 386634 | works from data |  |  |
| Colossal Might 429634 | wrong, corrected | spell_warrior.cpp:4354 | any melee ability granted a stack; now Mortal Strike, Shield Slam, Cleave and Revenge on three targets |
| Rend 772 | works by script | `spell_warr_rend_bleed` spell_warrior.cpp:3176; `spell_warr_sweeping_strikes_hit` spell_warrior.cpp:4169 |  |
| Ravager 228920 | works from data | spell_warrior.cpp:97 | summon and 156287; not staged |
| Demolish 436358 | missing, added | `spell_warr_demolish` spell_warrior.cpp:4369 | the channel had no strike; earlier audit: cannot act (changed by i1903dr) |
| Deep Wounds 1261060 | works from data |  |  |
| Sweeping Strikes 260708 | works by script | `spell_warr_sweeping_strikes_cast` spell_warrior.cpp:4129 |  |
| Collateral Damage 334779 | works by script | spell_warrior.cpp:138 |  |
| Sudden Death 280721 | works by script |  | the Fury id; Arms uses 29725 / 52437 |
| Storm Bolt 107570 | works by script | `spell_warr_storm_bolt` spell_warrior.cpp:2203; `spell_warr_storm_bolts` spell_warrior.cpp:2226 | earlier audit: proven |
| Crushing Combo 1261056 | works by script | `spell_warr_crushing_combo_proc` |  |
| Battle Shout 6673 | works by script | `spell_warr_battle_shout_battlefield_commander` spell_warrior.cpp:4297 |  |
| Anger Management 152278 | works by script | `spell_warr_anger_management_proc` spell_warrior.cpp:181 | earlier audit: proven (changed by i1903dr) |
| Violent Euphoria 1270717 | works by script | spell_warrior.cpp:3783 |  |
| Unhinged 386628 | works by script | spell_warrior.cpp:3689 | earlier audit: proven |

| mechanic, in our words | verdict | where |
|---|---|---|
| Colossal Might holds ten stacks with Dominance of the Colossus | works from data (429636 effect 0) |  |
| Mortal Strike no longer shortens Demolish | works: nothing in the tree does |  |
| Demolish profits from the stacks held | missing (no strike), added | `spell_warr_demolish` spell_warrior.cpp:4369 |
| Sweeping Strikes cleaves single target abilities | works by script | `spell_warr_sweeping_strikes_hit` spell_warrior.cpp:4169 |
| Cleave applies and refreshes Rend | works by script | `spell_warr_rend_bleed` spell_warrior.cpp:3176 |
| Anger Management shortens Colossus Smash | works by script (earlier audit) |  |
| Bladestorm triggers Unhinged and Violent Euphoria | works by script | `spell_warr_bladestorm_unhinged` spell_warrior.cpp:3671 |

## Feral-Druid: 30 spells, 6 mechanic sentences

Spells: by script 25, from data 3, missing 1, wrong 1

| spell | verdict | where | note |
|---|---|---|---|
| Tiger's Fury 5217 | works by script | `spell_dru_tigers_fury_killing_strikes` spell_druid.cpp:2101; `spell_dru_tigers_fury_stalking_predator` spell_druid.cpp:2342 |  |
| Rip 1079 | works by script | `spell_dru_rip` spell_druid.cpp:5251; `spell_dru_rip_and_tear` spell_druid.cpp:2441; `spell_dru_soul_of_the_forest_cat` spell_druid.cpp:1510 | earlier audit: proven (changed by i1903ds) |
| Rake 1822 | works by script | `spell_dru_berserk_combo_generator` spell_druid.cpp:1556; `spell_dru_double_clawed_rake` spell_druid.cpp:2504; `spell_dru_fluid_form` spell_druid.cpp:5076 | earlier audit: proven (changed by i1903ds) |
| Moonfire 155625 | works by script | `spell_dru_berserk_combo_generator` spell_druid.cpp:1556 |  |
| Ferocious Bite 22568 | works by script | `spell_dru_ferocious_bite` spell_druid.cpp:2727; `spell_dru_ferocious_bite_secondary` spell_druid.cpp:1751; `spell_dru_ferocious_bite_talents` spell_druid.cpp:2243 |  |
| Apex Predator's Craving 391881 | works by script | `spell_dru_apex_predators_craving` spell_druid.cpp:7635 | earlier audit: proven (changed by i1903ds) |
| Berserk 106951 | works by script | `spell_dru_feral_12_1_2pc_cooldown` spell_druid.cpp:7519 |  |
| Convoke the Spirits 391528 | works by script | `spell_dru_convoke_the_spirits` spell_druid.cpp:637 |  |
| Feral Frenzy 274837 | works by script | `spell_dru_feral_frenzy` spell_druid.cpp:2841 | earlier audit: proven |
| Chomp 1244258 | wrong, reported |  | 1244393 has no end: the 2 s after energy rises above 30 % never run out; 0 of 9 logged Ferals take it |
| Shred 5221 | works by script | `spell_dru_berserk_combo_generator` spell_druid.cpp:1556; `spell_dru_fluid_form` spell_druid.cpp:5076; `spell_dru_shred_pouncing_strikes` spell_druid.cpp:7422 |  |
| Blood Spattered 1244532 | works by script | spell_druid.cpp:2138 | earlier audit: proven |
| Primal Wrath 285381 | works by script | `spell_dru_primal_wrath` spell_druid.cpp:1415; `spell_dru_soul_of_the_forest_cat` spell_druid.cpp:1510 | earlier audit: proven (changed by i1903ds) |
| Frantic Frenzy 1243807 | works by script | `spell_dru_frantic_frenzy` spell_druid.cpp:2607 |  |
| Swipe 213764 | works from data |  |  |
| Claw Rampage 441835 | works by script | `spell_dru_claw_rampage` spell_druid.cpp:1695 | earlier audit: proven |
| Clearcasting 135700 | works from data |  |  |
| Mark of the Wild 1126 | works by script | `spell_dru_mark_of_the_wild_gift` spell_druid.cpp:2552 |  |
| Cat Form 768 | works by script | `spell_dru_cat_form` spell_druid.cpp:509 |  |
| Prowl 5215 | works by script | `spell_dru_prowl` spell_druid.cpp:5067 |  |
| Pouncing Strikes 390772 | works by script | spell_druid.cpp:7424 | earlier audit: proven |
| Incarnation: Avatar of Ashamane 102543 | works by script | `spell_dru_feral_12_1_2pc_cooldown` spell_druid.cpp:7519 |  |
| Coiled to Spring 449537 | missing, added | spell_druid.cpp:60 | 449538 was never granted |
| Ravage 441583 | works by script | `spell_dru_ravage` spell_druid.cpp:1363 |  |
| Convoke the Spirits 323764 | works from data |  |  |
| Wrath 5176 | works by script | spell_druid.cpp:648 |  |
| Moonfire 8921 | works by script | `spell_dru_moonfire` spell_druid.cpp:4718; `spell_dru_twin_moonfire` spell_druid.cpp:6075 |  |
| Lunar Inspiration 155580 | works by script | `spell_dru_lunar_inspiration` spell_druid.cpp:4512 |  |
| Rejuvenation 774 | works by script | `spell_dru_abundance` spell_druid.cpp:245; `spell_dru_cultivation` spell_druid.cpp:606; `spell_dru_germination` spell_druid.cpp:3330 |  |
| Regrowth 8936 | works by script | spell_druid.cpp:192 |  |

| mechanic, in our words | verdict | where |
|---|---|---|
| Berserk: a combo point every 1.5 s, one more per generator, a buffer past five | works by script | `spell_dru_berserk_combo_generator` spell_druid.cpp:1556 |
| Coiled to Spring needs a point past the buffer too | missing, added | `spell_dru_overflowing_power_store` spell_druid.cpp:1487 |
| Rake, Rip and Moonfire keep the strength they were cast with | works by script | `spell_dru_tigers_fury_bleed_snapshot` spell_druid.cpp:2003 |
| Moonfire in Cat Form with Lunar Inspiration | works by script | `spell_dru_lunar_inspiration` spell_druid.cpp:4512 |
| Apex Predator's Craving gives a free, full Ferocious Bite | works by script | `spell_dru_apex_predators_craving` spell_druid.cpp:7635 |
| Chomp is usable below 30 % energy and 2 s after | wrong, reported |  |

## Outlaw-Rogue: 18 spells, 6 mechanic sentences

Spells: by script 15, from data 3

| spell | verdict | where | note |
|---|---|---|---|
| Blade Rush 271877 | works by script | `spell_rog_blade_rush` spell_rogue.cpp:2590 |  |
| Adrenaline Rush 13750 | works by script | `spell_rog_adrenaline_rush` spell_rogue.cpp:2731 |  |
| Between the Eyes 315341 | works by script | `spell_rog_finisher_combo_point_damage` spell_rogue.cpp:1741 |  |
| Opportunity 195627 | works by script | `spell_rog_opportunity_buff` spell_rogue.cpp:2015 |  |
| Ace Up Your Sleeve 381828 | works by script | spell_rogue.cpp:1746 | earlier audit: proven |
| Roll the Bones 315508 | works by script | `spell_rog_roll_the_bones` spell_rogue.cpp:1142 | the old id; the button is 1214909, `spell_rog_roll_the_bones_sets` |
| Loaded Dice 256170 | works from data |  | earlier audit: proven |
| Keep It Rolling 381989 | works from data |  |  |
| Preparation 1277933 | works by script | `spell_rog_preparation` spell_rogue.cpp:2799 |  |
| Killing Spree 51690 | works by script | `spell_rog_killing_spree` spell_rogue.cpp:2513 | earlier audit: proven (changed by i1903dr) |
| Dispatch 2098 | works by script | `spell_rog_finisher_combo_point_damage` spell_rogue.cpp:1741 |  |
| Pistol Shot 185763 | works by script | `spell_rog_pistol_shot_opportunity` spell_rogue.cpp:2032; `spell_rog_unseen_blade_trigger` spell_rogue.cpp:2206 |  |
| Opportunity 279876 | works by script | spell_rogue.cpp:1937 |  |
| Sinister Strike 193315 | works by script | `spell_rog_sinister_strike_opportunity` spell_rogue.cpp:1950; `spell_rog_unseen_blade_trigger` spell_rogue.cpp:2206 |  |
| Blade Flurry 13877 | works by script | `spell_rog_blade_flurry` spell_rogue.cpp:295; `spell_rog_blade_flurry_cast` spell_rogue.cpp:2657 |  |
| Slice and Dice 5171 | works from data |  |  |
| Alacrity 193539 | works by script | `spell_rog_alacrity` spell_rogue.cpp:2360 | earlier audit: proven (changed by i1903dr) |
| Restless Blades 79096 | works by script | `spell_rog_restless_blades` spell_rogue.cpp:1091 | earlier audit: proven (changed by i1903dr) |

| mechanic, in our words | verdict | where |
|---|---|---|
| Adrenaline Rush: energy regeneration and a shorter global cooldown | works from data and script | `spell_rog_adrenaline_rush` spell_rogue.cpp:2731 |
| Restless Blades shortens cooldowns by combo points spent | works by script (earlier audit) |  |
| Opportunity stacks to six and raises Pistol Shot | works by script | `spell_rog_opportunity_buff` spell_rogue.cpp:2015 |
| Ace Up Your Sleeve returns combo points after Between the Eyes | works by script (earlier audit) |  |
| Roll the Bones in stages, each adding one bonus | works by script (button 1214909; 315508 is the old id) | `spell_rog_roll_the_bones_sets` spell_rogue.cpp:1879 |
| Preparation resets five cooldowns | works by script | `spell_rog_preparation` spell_rogue.cpp:2799 |
