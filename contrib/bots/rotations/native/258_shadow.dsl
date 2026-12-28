strategy native
spec 258
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat): Mind Blast with the class set's 4pc (1296580), else Tentacle Slam. In a boss
# pull's countdown it is started so its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the
# pull), on the boss (`prepull_target`).
when knows(8092) and ready(8092) and has_aura(1296580) and not is_moving and prepull_opener(8092) -> cast 8092 prepull_target
when knows(1227280) and not has_aura(1296580) and ready(1227280) and prepull_opener(1227280) -> cast 1227280 prepull_target

include _shared/recovery.dsl
include _shared/racials.dsl
# On-use trinkets go with Voidform 194249 on any pack and wait for it, and so does the damage potion; it goes with the party's raid haste alone
# only while Voidform is not back soon. Both are used just before the Voidform cast below; these two rows take what became ready during it.
when is_in_instance and in_combat and carries(damage_potion) > 0 and (has_aura(194249) or (not knows(228260) and boss_fight) or ((not knows(228260) or cd_remaining(228260) > 15000) and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) -> use_item damage_potion
when in_combat and victim and (has_aura(194249) or not knows(228260)) -> use_trinket
include _shared/leaving_priest.dsl

# step 0: 15487 Silence
include _kits/kick.dsl 15487 26
# The controller's dispel order (BotDispelPlan) names Purify Disease 213634 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 213634
# The same order names Mass Dispel 32375 for a Magic application.
include _kits/dispel_assigned.dsl 32375
# Psychic Scream 8122 goes out on the controller's stop orders alone: a feared creature runs into the next pack.
# Angelic Feather 121536 on the bot itself once a walk of 10 yd or more starts (hazard escape, soak, stand walk): its
# 40 percent speed (121557, 5 s) lands at once; a charge is spent whenever one is ready and no speed buff is up.
when knows(121536) and in_combat and charges(121536) >= 1 and is_moving and walk_remaining >= 10 and not has_aura(121557) and not has_aura(65081) -> cast 121536 self
# Fade 586 whenever damage is coming to the bot or landing on it (Translucent Image 373446: 10 percent less damage
# taken for 10 s; an add on it drops its threat).
when knows(586) and ready(586) and in_combat and (in_pending_impact or soaking or raid_cooldown_window or hazard_escaping or self_deadly or attackers >= 1 or damage_taken_pct >= 4) -> cast 586 self
# A hit already aimed at the bot (a mark it carries): Desperate Prayer, then Dispersion for one that would kill through it.
include _kits/defend_marked.dsl 19236 19236 60
when in_combat and group_members < 10 and knows(47585) and ready(47585) and not has_aura(47585) and marked_hit_pct(1500) >= self_hp_pct -> cast 47585 self
include _kits/defend_periodic.dsl 19236
# 19236 Desperate Prayer, then 47585 Dispersion, on the bot's own deadly projection and at a health floor. Dispersion takes six seconds of
# damage with it, so its floor is lower and waits for Desperate Prayer: above half health it answers only what would kill within three seconds.
include _kits/defend_deadly.dsl 19236 10
when knows(47585) and ready(47585) and in_combat and self_deadly and (self_hp_pct <= 50 or projected_loss_pct(3000) >= self_hp_pct) and not ready(19236) and not has_aura(19236) and not defensive_held -> cast 47585 self
include _kits/defend_hp.dsl 19236 10 45
when knows(47585) and ready(47585) and in_combat and self_hp_pct <= 25 and not ready(19236) and not defensive_held -> cast 47585 self
# Power Word: Shield 17 on the hurt priest, or ahead of a hit aimed at it; on the move it costs no damage cast.
when knows(17) and ready(17) and in_combat and group_members < 10 and not has_aura(17) and (self_deadly or self_hp_pct <= 50 or marked_hit_pct(3000) >= 40 or (is_moving and self_hp_pct <= 80)) -> cast 17 self
# Flash Heal 2061 at low health, standing still: without a living healer in the party, or once Desperate Prayer is spent.
# In a party also against a bleed that nobody removes and that would leave it a quarter of its health or less: the logged Shadow Priest answers a Razor
# Dive with Desperate Prayer, and with two Flash Heals from the second tick on while that one recovers.
when knows(2061) and ready(2061) and in_combat and group_members < 10 and not is_moving and self_hp_pct <= 75 and aura_loss_pct(0) >= 20 and aura_lowest_pct <= 25 and not has_aura(47585) and not burner_first(12) -> cast 2061 self
when knows(2061) and ready(2061) and in_combat and not is_moving and ((self_hp_pct <= 50 and count(party_members, alive and role == healer) == 0) or (self_hp_pct <= 35 and not ready(19236))) and not burner_first(12) -> cast 2061 self
# Vampiric Embrace 15286 (off the global cooldown) goes with Voidform, whose damage it heals the party by, or answers a party that loses health.
when knows(15286) and ready(15286) and in_combat and victim and (has_aura(194249) or not knows(228260) or (party_lost_pct >= 120 and cd_remaining(228260) > 30000)) -> cast 15286 self
# step 3: 21562 Power Word: Fortitude
when knows(21562) and self_level >= 6 and ready(21562) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(21562)) and not weapon_imbued(21562) and not poison_class_up(21562) and not heal_not_needed(21562) and not dot_still_running(21562) -> cast 21562
# step 4: 232698 Shadowform
include _kits/buff.dsl 232698 10
# The priority of the Wowhead Archon guide, the same for one target and for a pack, with SimulationCraft's midnight priest_shadow list for
# the lines the guide leaves to cooldowns (Voidform, Void Volley). Insanity is power(13), raw, 100 per point. Auras: Voidform 194249,
# Void Volley's charges 1242171 (Voidform) and 1279437 (Crushing Void), Mind Flay: Insanity 391401, Mind Devourer 373204.
# Mind Flay 15407, the filler, gives way as soon as anything above it is ready, once the global cooldown its start took is over; its last
# half second runs out. Mind Flay: Insanity runs to its end.
when in_combat and victim and target_aura_remaining(15407) >= 500 and target_aura_remaining(15407) <= 2200 and (ready(8092) or has_aura(391401) or (knows(228260) and ready(228260) and (has_aura(1242171) or has_aura(1279437))) or (affordable(335467) and (target_aura_remaining(335467) <= 3000 or power(13) >= 6500 or has_aura(373204) or has_aura(194249)))) -> cancel_channel
# 1. Vampiric Touch 34914 on the target and the pack. Tentacle Slam applies it to six enemies in its 8 yd and takes the enemy with the most
# others round it; it goes to the target in an encounter and while the tank still draws the pack. A hard cast takes the target the Slam left.
when knows(1227280) and ready(1227280) and in_combat and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 3 and (enemy_without_my_aura(34914, 40, 35) or target_aura_remaining(34914) <= 6000) -> cast 1227280 enemy_cluster(8, 37)
when knows(1227280) and ready(1227280) and victim and in_combat and (target_aura_remaining(34914) <= 4000 or (target_enemies_within(8) >= 2 and enemy_without_my_aura(34914, 40, 35))) -> cast 1227280 victim
when knows(34914) and ready(34914) and victim and in_combat and target_aura_remaining(34914) <= 4000 and target_hp_pct >= 10 -> cast 34914 victim
# 2. The burst, as soon as Vampiric Touch is on the target and ahead of the casts that spread it: Power Infusion on the priest itself, the trinket and
# the potion, all off the global cooldown, then Voidform. All are kept while the tank still draws the pack (`pack_stacked`), for a boss whose
# fight is about to begin (`boss_near`), and out of a pack's last creatures when the next gather stands before they would be back (`burst_waits`).
# A Power Infusion that a planned burst gave the priest brings Voidform with it.
when knows(10060) and ready(10060) and in_combat and victim and not own_aura_up(10060) and (has_aura(194249) or (not boss_near(10060) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(10060)) and (not knows(228260) or (ready(228260) and not has_aura(1242171) and not has_aura(1279437) and target_aura_remaining(34914) > 0)))) -> cast 10060 self
when knows(228260) and ready(228260) and in_combat and victim and not has_aura(194249) and not has_aura(1242171) and not has_aura(1279437) and not boss_near(228260) and pack_stacked(8, 60) and (encounter_in_progress or own_aura_up(10060) or not burst_waits(228260)) and target_aura_remaining(34914) > 0 -> use_trinket
when is_in_instance and carries(damage_potion) > 0 and knows(228260) and ready(228260) and in_combat and victim and not has_aura(194249) and not has_aura(1242171) and not has_aura(1279437) and not boss_near(228260) and pack_stacked(8, 60) and (encounter_in_progress or own_aura_up(10060) or not burst_waits(228260)) and target_aura_remaining(34914) > 0 -> use_item damage_potion
when knows(228260) and ready(228260) and in_combat and victim and not has_aura(194249) and not has_aura(1242171) and not has_aura(1279437) and not boss_near(228260) and pack_stacked(8, 60) and (encounter_in_progress or own_aura_up(10060) or not burst_waits(228260)) and target_aura_remaining(34914) > 0 -> cast 228260 victim
# Vampiric Touch on an enemy of the pack at half health or more.
when knows(34914) and ready(34914) and victim and in_combat and pull_gather != 1 and target_enemies_within(10) >= 2 and enemy_without_my_aura(34914, 40, 50) -> cast 34914 enemy_without_my_aura(34914, 40, 50)
# 3. Halo 120644 on cooldown, whatever the party fights: each of its rings readies a Mind Flay: Insanity. Its ring starts no pack: the engine
# holds it while a creature nobody fights stands in reach. Power Surge sends two more rings, 5 and 10 s later, from wherever the priest is by then:
# it waits while the tank draws the pack and, on a pack's last creatures, for the next gather.
when knows(120644) and ready(120644) and in_combat and victim and target_distance <= 30 and pull_gather != 1 and (encounter_in_progress or not burst_waits(120644)) -> cast 120644
# Voidform's button is Void Volley while a charge of it is up.
when knows(228260) and ready(228260) and in_combat and victim and (has_aura(1242171) or has_aura(1279437)) -> cast 228260 victim
# 4. Shadow Word: Madness when it is not on the target or about to fall off, when Insanity is about to cap, or free from Mind Devourer.
when knows(335467) and ready(335467) and affordable(335467) and in_combat and victim and (target_aura_remaining(335467) <= 3000 or power(13) >= 6500 or has_aura(373204)) -> cast 335467 victim
# 5. Mind Blast.
when knows(8092) and ready(8092) and in_combat and victim -> cast 8092 victim
# 6. Mind Flay: Insanity (Mind Flay's button while 391401 is up) when Shadow Word: Madness is on the target.
when knows(15407) and ready(15407) and in_combat and victim and has_aura(391401) and target_aura_remaining(335467) > 0 -> cast 15407 victim
# 7. Shadow Word: Madness during Voidform.
when knows(335467) and ready(335467) and affordable(335467) and in_combat and victim and has_aura(194249) -> cast 335467 victim
# 8. Tentacle Slam once nothing is left to afflict; a charge is kept while the tank draws more creatures.
when knows(1227280) and ready(1227280) and in_combat and victim and pull_gather != 1 -> cast 1227280 victim
# 9. Shadow Word: Death on a target below 20 percent, where its damage is raised; a target it does not kill strikes back for 5 percent of the
# priest's health.
when knows(32379) and self_level >= 14 and ready(32379) and victim and in_combat and target_hp_pct <= 20 and self_hp_pct > 15 -> cast 32379 victim
# Shadow Word: Pain where Vampiric Touch does not bring it (no Misery 238558).
when knows(589) and ready(589) and in_combat and victim and not knows(238558) and target_aura_remaining(589) <= 4000 -> cast 589 victim
when knows(263165) and self_level >= 10 and ready(263165) and in_combat and victim -> cast 263165 victim
# 10. Mind Flay, the filler (Mind Flay: Insanity while its buff is up).
when knows(15407) and self_level >= 10 and ready(15407) and in_combat and victim -> cast 15407 victim
# 11. On the move the cast-time spells above are skipped and the walk goes on to the instants: Tentacle Slam, Shadow Word: Death, Shadow Word: Pain.
when is_moving and knows(1227280) and ready(1227280) and in_combat and victim -> cast 1227280 victim
when is_moving and knows(32379) and ready(32379) and in_combat and victim and self_hp_pct > 60 and not self_deadly -> cast 32379 victim
when is_moving and knows(589) and ready(589) and in_combat and victim -> cast 589 victim
