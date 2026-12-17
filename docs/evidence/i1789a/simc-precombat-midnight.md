## Answer

All 12 files exist on `midnight`, so the `thewarwithin` fallback was not needed. The lines below were returned by a web-fetch subagent. WebFetch passes pages through a model, so treat the text as unconfirmed against the raw files. Bash was denied here, so I could not curl them to diff.

Base URL for every file: `https://raw.githubusercontent.com/simulationcraft/simc/midnight/ActionPriorityLists/default/<file>`

**Cooldowns at pull:** only `druid_balance` and `deathknight_blood` call cooldowns in their first two entries. The other ten open with setup, interrupts, auto-attack or variables, and their cooldown calls come later in the list.

### mage_frost.simc
| precombat lines |
|---|
| `actions.precombat=arcane_intellect` |
| `actions.precombat+=/snapshot_stats` |
| `actions.precombat+=/summon_water_elemental` |
| `actions.precombat+=/blizzard,if=talent.frostfire_bolt&active_enemies>=(8-3*talent.freezing_winds-2*talent.freezing_rain)\|!talent.frostfire_bolt&active_enemies>=(7-2*talent.freezing_winds-2*talent.freezing_rain)` |
| `actions.precombat+=/glacial_spike` |
| `actions.precombat+=/frostbolt` |

The first two `actions` entries are:
- `actions=call_action_list,name=cds`
- `actions+=/run_action_list,name=frostfire,if=talent.frostfire_bolt`

The first entry calls the `cds` list.

### mage_fire.simc
| precombat lines |
|---|
| `actions.precombat=arcane_intellect` |
| `actions.precombat+=/variable,name=cast_remains_time,value=0.2` |
| `actions.precombat+=/variable,name=flamestriking,op=reset,default=1` |
| `actions.precombat+=/variable,name=combustion_delay,value=(18*talent.firestarter)-(10*(expected_combat_length<60)+10*(expected_combat_length<30))-10*(((expected_combat_length%%60)>=25)&((expected_combat_length%%60)<=40))` |
| `actions.precombat+=/variable,name=steroid_trinket_equipped,op=set,value=equipped.freightrunners_flask\|equipped.emberwing_feather\|equipped.vaelgors_final_stare\|equipped.galactic_gladiators_badge_of_ferocity\|equipped.nevermelting_ice_crystal\|equipped.ever_collapsing_void_fissure\|equipped.signet_of_the_priory\|equipped.sealed_chaos_urn\|equipped.stormbound_emblem_of_dazar\|equipped.hex_lords_dooming_idol\|equipped.vile_vial_of_volatile_venom\|equipped.venomous_gladiators_badge_of_ferocity` |
| `actions.precombat+=/variable,name=nonsteroid_trinket_equipped,op=set,value=equipped.wraps_of_cosmic_madness\|equipped.astalors_anguish_agitator\|equipped.font_of_venomous_rage\|equipped.vexhuls_everflowing_gland\|equipped.spiritrending_poison\|equipped.ophidian_bone_whistle` |
| `actions.precombat+=/snapshot_stats` |
| `actions.precombat+=/mirror_image` |
| `actions.precombat+=/use_item,name=stormbound_emblem_of_dazar,if=!equipped.vile_vial_of_volatile_venom\|active_enemies<3` |
| `actions.precombat+=/pyroblast` |

The first two `actions` entries are:
- `actions=call_action_list,name=cds`
- `actions+=/variable,name=flamestriking_active,op=set,value=variable.flamestriking&(time>variable.combustion_delay|talent.firestarter&buff.pyroclasm.up&buff.hot_streak.react=0)`

The first entry calls the `cds` list.

### mage_arcane.simc
| precombat lines |
|---|
| `actions.precombat=arcane_intellect` |
| `actions.precombat+=/variable,name=aoe_count,op=set,value=2+(3*talent.spellfire_spheres)` |
| `actions.precombat+=/variable,name=20ssteroid_trinket_equipped,op=set,value=equipped.signet_of_the_priory\|equipped.incorporeal_essencegorger\|equipped.sealed_chaos_urn\|equipped.hex_lords_dooming_idol` |
| `actions.precombat+=/variable,name=15ssteroid_trinket_equipped,op=set,value=equipped.lily_of_the_eternal_weave\|equipped.sunblood_amethyst\|equipped.astral_gladiators_badge_of_ferocity\|equipped.arazs_ritual_forge\|equipped.freightrunners_flask\|equipped.emberwing_feather\|equipped.vaelgors_final_stare\|equipped.galactic_gladiators_badge_of_ferocity\|equipped.vile_vial_of_volatile_venom\|equipped.venomous_gladiators_badge_of_ferocity` |
| `actions.precombat+=/variable,name=12ssteroid_trinket_equipped,op=set,value=equipped.nevermelting_ice_crystal\|equipped.ever_collapsing_void_fissure` |
| `actions.precombat+=/variable,name=steroid_trinket_equipped,op=set,value=equipped.lily_of_the_eternal_weave\|equipped.sunblood_amethyst\|equipped.astral_gladiators_badge_of_ferocity\|equipped.arazs_ritual_forge\|equipped.freightrunners_flask\|equipped.emberwing_feather\|equipped.vaelgors_final_stare\|equipped.galactic_gladiators_badge_of_ferocity\|equipped.nevermelting_ice_crystal\|equipped.ever_collapsing_void_fissure\|equipped.signet_of_the_priory\|equipped.incorporeal_essencegorger\|equipped.sealed_chaos_urn\|equipped.venomous_gladiators_badge_of_ferocity\|equipped.vile_vial_of_volatile_venom\|equipped.stormbound_emblem_of_dazar\|equipped.hex_lords_dooming_idol` |
| `actions.precombat+=/variable,name=nonsteroid_trinket_equipped,op=set,value=equipped.mereldars_toll\|equipped.perfidious_projector\|equipped.chaotic_nethergate\|equipped.wraps_of_cosmic_madness\|equipped.astalors_anguish_agitator\|equipped.sethraliss_defiled_relic\|equipped.vexhuls_everflowing_gland\|equipped.font_of_venomous_rage\|equipped.ophidian_bone_whistle\|equipped.spiritrending_poison` |
| `actions.precombat+=/variable,name=hex_double_on_use,op=set,value=(equipped.lily_of_the_eternal_weave\|equipped.sunblood_amethyst\|equipped.astral_gladiators_badge_of_ferocity\|equipped.arazs_ritual_forge\|equipped.freightrunners_flask\|equipped.emberwing_feather\|equipped.vaelgors_final_stare\|equipped.galactic_gladiators_badge_of_ferocity\|equipped.nevermelting_ice_crystal\|equipped.ever_collapsing_void_fissure\|equipped.signet_of_the_priory\|equipped.incorporeal_essencegorger\|equipped.sealed_chaos_urn\|equipped.venomous_gladiators_badge_of_ferocity\|equipped.vile_vial_of_volatile_venom\|equipped.stormbound_emblem_of_dazar)&equipped.hex_lords_dooming_idol` |
| `actions.precombat+=/snapshot_stats` |
| `actions.precombat+=/mirror_image` |
| `actions.precombat+=/potion,if=talent.spellfire_spheres` |
| `actions.precombat+=/arcane_surge,if=talent.spellfire_spheres` |
| `actions.precombat+=/arcane_blast` |

The first two `actions` entries are:
- `actions=counterspell`
- `actions+=/invoke_external_buff,name=power_infusion,if=(buff.arcane_surge.up&debuff.touch_of_the_magi.up)|(fight_remains<16)`

### druid_balance.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/variable,name=Starfall_talents,value=(spell_targets<3&(talent.starweaver&!talent.aetherial_kindling&!talent.meteorites&(talent.stellar_amplification&talent.power_of_goldrinn\|talent.stellar_amplification&talent.power_of_goldrinn&talent.meteor_storm\|talent.power_of_goldrinn&!talent.meteor_storm))\|(talent.rattle_the_stars&!talent.meteorites&((talent.stellar_amplification\|talent.power_of_goldrinn)&!talent.aetherial_kindling)))` |
| `actions.precombat+=/variable,name=no_cd_talent,value=!talent.celestial_alignment&!talent.incarnation_chosen_of_elune\|druid.no_cds` |
| `actions.precombat+=/variable,name=ca_opener,op=set,value=1` |
| `actions.precombat+=/variable,name=opener,op=set,value=1` |
| `actions.precombat+=/variable,name=on_use_trinket,op=add,value=trinket.1.has_use_buff` |
| `actions.precombat+=/variable,name=on_use_trinket,op=add,value=(trinket.2.has_use_buff)*2` |
| `actions.precombat+=/moonkin_form` |
| `actions.precombat+=/wrath` |
| `actions.precombat+=/wrath` |
| `actions.precombat+=/wrath,if=talent.dream_surge&enemies<=2` |
| `actions.precombat+=/starfire,if=hero_tree.elunes_chosen\|enemies>2` |

The first two `actions` entries are:
- `actions=potion,if=((variable.opener|variable.cds)&((prev_gcd.1.force_of_nature&hero_tree.keeper_of_the_grove|prev_gcd.1.fury_of_elune&hero_tree.elunes_chosen)|!talent.force_of_nature&!talent.fury_of_elune))|fight_remains<=30`
- `actions+=/use_items,if=!trinket.1.is.wraps_of_cosmic_madness&!trinket.2.is.wraps_of_cosmic_madness&!trinket.1.is.font_of_venomous_rage&!trinket.2.is.font_of_venomous_rage&((variable.opener|variable.cds)&((prev_gcd.1.force_of_nature&hero_tree.keeper_of_the_grove|prev_gcd.1.fury_of_elune&hero_tree.elunes_chosen)|!talent.force_of_nature&!talent.fury_of_elune))&(buff.harmony_of_the_grove.up|hero_tree.elunes_chosen)|fight_remains<20`

Both entries are cooldown calls: a potion and `use_items`.

### shaman_elemental.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/flametongue_weapon,if=talent.flametongue_weapon` |
| `actions.precombat+=/lightning_shield` |
| `actions.precombat+=/thunderstrike_ward` |
| `actions.precombat+=/variable,name=trinket_1_buffs,value=(trinket.1.has_use_buff\|trinket.1.is.funhouse_lens)` |
| `actions.precombat+=/variable,name=trinket_2_buffs,value=(trinket.2.has_use_buff\|trinket.2.is.funhouse_lens)` |
| `actions.precombat+=/variable,name=trinket_1_special,value=(trinket.1.is.stormbound_emblem_of_dazar\|trinket.1.is.hex_lords_dooming_idol\|trinket.1.is.font_of_venomous_rage)` |
| `actions.precombat+=/variable,name=trinket_2_special,value=(trinket.2.is.stormbound_emblem_of_dazar\|trinket.2.is.hex_lords_dooming_idol\|trinket.2.is.font_of_venomous_rage)` |
| `actions.precombat+=/stormkeeper` |

The first two `actions` entries are:
- `actions=spiritwalkers_grace,moving=1,if=movement.distance>6`
- `actions+=/wind_shear`

### shaman_enhancement.simc
| precombat lines |
|---|
| `actions.precombat=windfury_weapon` |
| `actions.precombat+=/flametongue_weapon` |
| `actions.precombat+=/lightning_shield` |
| `actions.precombat+=/variable,name=trinket1_is_weird,value=trinket.1.is.algethar_puzzle_box\|trinket.1.is.unyielding_netherprism\|trinket.1.is.font_of_venomous_rage` |
| `actions.precombat+=/variable,name=trinket2_is_weird,value=trinket.2.is.algethar_puzzle_box\|trinket.2.is.unyielding_netherprism\|trinket.2.is.font_of_venomous_rage` |
| `actions.precombat+=/snapshot_stats` |
| `actions.precombat+=/use_item,name=algethar_puzzle_box` |
| `actions.precombat+=/potion,if=!potion.liquid_luster` |
| `actions.precombat+=/potion,pre_pot_time=12,if=potion.liquid_luster` |

The first two `actions` entries are both variables:
- `actions=variable,name=target_nature_mod,value=(1+debuff.chaos_brand.up*debuff.chaos_brand.value)*(1+(debuff.hunters_mark.up*target.health.pct>=80)*debuff.hunters_mark.value)`
- `actions+=/variable,name=expected_lb_funnel,value=action.lightning_bolt.damage*(1+debuff.lightning_rod.up*variable.target_nature_mod*(1+active_dot.flame_shock)*debuff.lightning_rod.value)`

### priest_shadow.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/shadowform,if=!buff.shadowform.up` |
| `actions.precombat+=/variable,name=trinket_1_buffs,value=(trinket.1.has_buff.intellect\|trinket.1.has_buff.mastery\|trinket.1.has_buff.versatility\|trinket.1.has_buff.haste\|trinket.1.has_buff.crit\|trinket.1.is.signet_of_the_priory)&(trinket.1.cooldown.duration>=20)` |
| `actions.precombat+=/variable,name=trinket_2_buffs,value=(trinket.2.has_buff.intellect\|trinket.2.has_buff.mastery\|trinket.2.has_buff.versatility\|trinket.2.has_buff.haste\|trinket.2.has_buff.crit\|trinket.2.is.signet_of_the_priory)&(trinket.2.cooldown.duration>=20)` |
| `actions.precombat+=/variable,name=dr_force_prio,default=0,op=reset` |
| `actions.precombat+=/variable,name=me_force_prio,default=0,op=reset` |
| `actions.precombat+=/variable,name=max_vts,default=12,op=reset` |
| `actions.precombat+=/variable,name=is_vt_possible,default=0,op=reset` |
| `actions.precombat+=/arcane_torrent` |
| `actions.precombat+=/potion,if=potion.liquid_luster` |
| `actions.precombat+=/mind_blast,if=set_bonus.mid2_4pc` |
| `actions.precombat+=/tentacle_slam` |

The first two `actions` entries are:
- `actions=variable,name=holding_tentacle_slam,op=set,value=raid_event.adds.in<15`
- `actions+=/call_action_list,name=aoe,if=active_enemies>2`

### paladin_retribution.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/variable,name=trinket_1_buffs,value=trinket.1.has_buff.strength\|trinket.1.has_buff.mastery\|trinket.1.has_buff.versatility\|trinket.1.has_buff.haste\|trinket.1.has_buff.crit` |
| `actions.precombat+=/variable,name=trinket_2_buffs,value=trinket.2.has_buff.strength\|trinket.2.has_buff.mastery\|trinket.2.has_buff.versatility\|trinket.2.has_buff.haste\|trinket.2.has_buff.crit` |
| `actions.precombat+=/variable,name=trinket_1_sync,op=setif,value=1,value_else=0.5,condition=variable.trinket_1_buffs&(trinket.1.cooldown.duration%%cooldown.avenging_wrath.duration=0\|cooldown.avenging_wrath.duration%%trinket.1.cooldown.duration=0)` |
| `actions.precombat+=/variable,name=trinket_2_sync,op=setif,value=1,value_else=0.5,condition=variable.trinket_2_buffs&(trinket.2.cooldown.duration%%cooldown.avenging_wrath.duration=0\|cooldown.avenging_wrath.duration%%trinket.2.cooldown.duration=0)` |
| `actions.precombat+=/variable,name=trinket_priority,op=setif,value=2,value_else=1,condition=!variable.trinket_1_buffs&variable.trinket_2_buffs\|variable.trinket_2_buffs&((trinket.2.cooldown.duration%trinket.2.proc.any_dps.duration)*(1.5+trinket.2.has_buff.strength)*(variable.trinket_2_sync))>((trinket.1.cooldown.duration%trinket.1.proc.any_dps.duration)*(1.5+trinket.1.has_buff.strength)*(variable.trinket_1_sync))` |
| `actions.precombat+=/use_item,name=algethar_puzzle_box,if=(trinket.1.is.algethar_puzzle_box\|trinket.2.is.algethar_puzzle_box)` |
| `actions.precombat+=/variable,name=pre_es_wake,op=reset,default=0` |

The first two `actions` entries are:
- `actions=auto_attack`
- `actions+=/rebuke`

### warrior_fury.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/berserker_stance,toggle=on` |
| `actions.precombat+=/variable,name=trinket_1_exclude,value=trinket.1.is.algethar_puzzle_box` |
| `actions.precombat+=/variable,name=trinket_2_exclude,value=trinket.2.is.algethar_puzzle_box` |
| `actions.precombat+=/variable,name=trinket_1_buffs,value=trinket.1.has_use_buff` |
| `actions.precombat+=/variable,name=trinket_2_buffs,value=trinket.2.has_use_buff` |
| `actions.precombat+=/variable,name=trinket_1_duration,op=setif,value=0,value_else=trinket.1.proc.any_dps.duration,condition=0` |
| `actions.precombat+=/variable,name=trinket_2_duration,op=setif,value=0,value_else=trinket.2.proc.any_dps.duration,condition=0` |
| `actions.precombat+=/variable,name=trinket_1_high_value,op=setif,value=2,value_else=1,condition=trinket.1.is.treacherous_transmitter` |
| `actions.precombat+=/variable,name=trinket_2_high_value,op=setif,value=2,value_else=1,condition=trinket.2.is.treacherous_transmitter` |
| `actions.precombat+=/variable,name=trinket_1_sync,op=setif,value=1,value_else=0.5,condition=variable.trinket_1_buffs&talent.recklessness&trinket.1.cooldown.duration%%cooldown.recklessness.duration=0` |
| `actions.precombat+=/variable,name=trinket_2_sync,op=setif,value=1,value_else=0.5,condition=variable.trinket_2_buffs&talent.recklessness&trinket.2.cooldown.duration%%cooldown.recklessness.duration=0` |
| `actions.precombat+=/variable,name=trinket_priority,op=setif,value=2,value_else=1,condition=!variable.trinket_1_buffs&variable.trinket_2_buffs&(trinket.2.has_cooldown\|!trinket.1.has_cooldown)\|variable.trinket_2_buffs&((trinket.2.cooldown.duration%variable.trinket_2_duration)*(1.5+trinket.2.has_buff.strength)*(variable.trinket_2_sync)*(variable.trinket_2_high_value)*(1+((trinket.2.ilvl-trinket.1.ilvl)%100)))>((trinket.1.cooldown.duration%variable.trinket_1_duration)*(1.5+trinket.1.has_buff.strength)*(variable.trinket_1_sync)*(variable.trinket_1_high_value)*(1+((trinket.1.ilvl-trinket.2.ilvl)%100)))` |
| `actions.precombat+=/variable,name=damage_trinket_priority,op=setif,value=2,value_else=1,condition=!variable.trinket_1_buffs&!variable.trinket_2_buffs&trinket.2.ilvl>=trinket.1.ilvl` |
| `actions.precombat+=/variable,name=trinket_1_manual,value=trinket.1.is.algethar_puzzle_box` |
| `actions.precombat+=/variable,name=trinket_1_manual,value=trinket.2.is.algethar_puzzle_box` |

The first two `actions` entries are:
- `actions=auto_attack`
- `actions+=/charge,if=time<=0.5|movement.distance>5`

### warrior_arms.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/variable,name=trinket_1_exclude,value=trinket.1.is.algethar_puzzle_box` |
| `actions.precombat+=/variable,name=trinket_2_exclude,value=trinket.2.is.algethar_puzzle_box` |
| `actions.precombat+=/variable,name=trinket_1_buffs,value=trinket.1.has_use_buff` |
| `actions.precombat+=/variable,name=trinket_2_buffs,value=trinket.2.has_use_buff` |
| `actions.precombat+=/variable,name=trinket_1_duration,op=setif,value=0,value_else=trinket.1.proc.any_dps.duration,condition=0` |
| `actions.precombat+=/variable,name=trinket_2_duration,op=setif,value=0,value_else=trinket.2.proc.any_dps.duration,condition=0` |
| `actions.precombat+=/variable,name=trinket_1_high_value,op=setif,value=2,value_else=1,condition=trinket.1.is.treacherous_transmitter` |
| `actions.precombat+=/variable,name=trinket_2_high_value,op=setif,value=2,value_else=1,condition=trinket.2.is.treacherous_transmitter` |
| `actions.precombat+=/variable,name=trinket_1_sync,op=setif,value=1,value_else=0.5,condition=variable.trinket_1_buffs&talent.avatar&trinket.1.cooldown.duration%%cooldown.avatar.duration=0` |
| `actions.precombat+=/variable,name=trinket_2_sync,op=setif,value=1,value_else=0.5,condition=variable.trinket_2_buffs&talent.avatar&trinket.2.cooldown.duration%%cooldown.avatar.duration=0` |
| `actions.precombat+=/variable,name=trinket_priority,op=setif,value=2,value_else=1,condition=!variable.trinket_1_buffs&variable.trinket_2_buffs&(trinket.2.has_cooldown\|!trinket.1.has_cooldown)\|variable.trinket_2_buffs&((trinket.2.cooldown.duration%variable.trinket_2_duration)*(1.5+trinket.2.has_buff.strength)*(variable.trinket_2_sync)*(variable.trinket_2_high_value)*(1+((trinket.2.ilvl-trinket.1.ilvl)%100)))>((trinket.1.cooldown.duration%variable.trinket_1_duration)*(1.5+trinket.1.has_buff.strength)*(variable.trinket_1_sync)*(variable.trinket_1_high_value)*(1+((trinket.1.ilvl-trinket.2.ilvl)%100)))` |
| `actions.precombat+=/variable,name=damage_trinket_priority,op=setif,value=2,value_else=1,condition=!variable.trinket_1_buffs&!variable.trinket_2_buffs&trinket.2.ilvl>=trinket.1.ilvl` |
| `actions.precombat+=/battle_stance,toggle=on` |

The first two `actions` entries are:
- `actions=charge,if=time<=0.5|movement.distance>5`
- `actions+=/auto_attack`

### druid_guardian.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/bear_form,if=buff.bear_form.down&!talent.heart_of_the_wild.enabled` |
| `actions.precombat+=/cat_form,if=buff.bear_form.down&talent.heart_of_the_wild.enabled` |
| `actions.precombat+=/variable,name=trinket_sync_slot,value=1,if=trinket.1.has_cooldown&trinket.1.has_stat.any_dps&(!trinket.2.has_stat.any_dps\|trinket.1.cooldown.duration>=trinket.2.cooldown.duration)\|!trinket.2.has_cooldown` |
| `actions.precombat+=/variable,name=trinket_sync_slot,value=2,if=trinket.2.has_cooldown&trinket.2.has_stat.any_dps&(!trinket.1.has_stat.any_dps\|trinket.2.cooldown.duration>trinket.1.cooldown.duration)\|!trinket.1.has_cooldown` |

The first two `actions` entries are:
- `actions=retarget,target_if=max:target.health,line_cd=5,if=fight_style.dungeonroute`
- `actions+=/auto_attack`

### deathknight_blood.simc
| precombat lines |
|---|
| `actions.precombat=snapshot_stats` |
| `actions.precombat+=/deaths_caress` |

The first two `actions` entries are:
- `actions=auto_attack`
- `actions+=/use_items`

The second entry, `use_items`, is a generic cooldown call.

## Findings

- All 12 files were fetched from `.../simc/midnight/ActionPriorityLists/default/` and returned HTTP 200. The report said each came back as full text with no truncation or summary notice. Source: the base URL above.
- Fire, Arcane, Enhancement, Retribution, Fury and Arms hold only variable setup and a few action lines in precombat. Frost, Fire, Arcane, Elemental, Shadow, Enhancement (potion) and Balance (opening casts) name their pull-time actions there.
- The first two `actions` entries use the cooldown list (`cds`) in Frost and Fire. They use a cooldown call in Balance (potion, `use_items`) and Blood (`use_items`). In Arcane the second entry, `invoke_external_buff`, calls `power_infusion`, which is a buff rather than a personal cooldown. The other specs open with interrupts, `auto_attack`, `charge`, variables or `retarget`.
- Two lines in the fetched text look like upstream quirks. I did not confirm either against the raw files.
  - `warrior_fury.simc` sets `variable,name=trinket_1_manual` twice, the second time from `trinket.2.is.algethar_puzzle_box`. It looks like a typo for `trinket_2_manual`.
  - `warrior_fury.simc` and `warrior_arms.simc` set `trinket_1_duration` and `trinket_2_duration` with `condition=0`.
- `%%` appears in the expressions (for example `expected_combat_length%%60`). The fetch reported it as written.
- `|` is escaped as `\|` in the tables above for markdown only. The source uses a bare `|`.

## Open questions

- Is the text byte-exact? WebFetch summarises through a model, so the long variable lines could differ from the raw files. A direct `curl` of the 12 URLs, diffed against this report, would settle it. Bash was denied in this session.
- Is `midnight` the branch that is current today, as opposed to a later branch? I did not check.
- The report did not say whether the `actions=` lines it quoted follow `actions.precombat` in file order. It took the first two `actions=` / `actions+=/` entries as written.
