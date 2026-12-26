strategy native
spec 250
comment tank template (_templates/tank.dsl): Midnight 12.1.5 guides + SimulationCraft midnight APL
hold_tank_swing 0
out_of_melee_rotation 1

# Hand-maintained: this file is the source (there is no importer). It follows `_templates/tank.dsl`'s
# section order. Runic Power is stored x10: `power(6) >= 450` is 45 Runic Power; `power(5)` is the
# ready-rune count. Every rule that casts a spell with a cost carries `affordable(<id>)`: the bot can
# pay the cost now, with its own modifiers (Crimson Scourge's free Death and Decay, Improved Death
# Strike, Ossuary's 10 Runic Power less at five charges of Bone Shield). Costs (SpellPower): Marrowrend 195182 / Reaper's Mark 439843 2 runes; Heart Strike 206930 /
# Death and Decay 43265 / Death's Caress 195292 / Rune Strike 316239 1 rune; Death Strike 49998 45 and
# Death Coil 47541 30 Runic Power; Blood Boil 50842 and Consumption 1263824 free.

include _shared/recovery.dsl
include _shared/racials.dsl
# The shared trinket and potion rows for a tank, both kept for Dancing Rune Weapon 49028 unless that is more than 25 s away.
when in_combat and (not knows(49028) or has_aura(81256) or cd_remaining(49028) > 25000) and (pull_gather == 0 or stand_ms > 0) and carries(damage_potion) > 0 and not potion_waits_for_lust and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) -> use_item damage_potion
when in_combat and (not knows(49028) or has_aura(81256) or cd_remaining(49028) > 25000) and not burst_waits_for_stand and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4)))) -> use_trinket
include _shared/leaving_death_knight.dsl

# Item 1033: Anti-Magic Zone when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 51052
# ... and when the instance controller orders it for a burst of magic throws at the party.
include _kits/group_cd_assigned.dsl 51052
# 2. Taunts: own target, off target (Dark Command 56222 is the class taunt), Death Grip 49576 while the
#    taunt is down, Gorefiend's Grasp 108199 on three loose enemies.
include _kits/taunt_loose.dsl
include _kits/taunt_peel.dsl
when in_combat and role == tank and knows(49576) and untaunted_enemy(30) and not ready(taunt) and ready(49576) -> cast 49576 untaunted
when in_combat and role == tank and knows(108199) and loose_enemies(15) >= 3 and ready(108199) -> cast 108199
# While the drawn pack closes on the stand (pull_gather 2) it brings in the creatures that stand outside the strikes' reach.
when in_combat and role == tank and knows(108199) and pull_gather == 2 and enemies_within(15) - enemies_within(8) >= 4 and ready(108199) -> cast 108199

# Wraith Walk ends a root (212654, immunity to the root mechanic).
include _kits/break_root.dsl 212552

# 3. Interrupt: Mind Freeze 47528.
include _kits/kick_pvp.dsl 47528 15

# Item 1033: the wall on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold wall below.
# A boss cast that takes half the tank's health or more (`tank_hit_ms`): Vampiric Blood is kept for it from 25 s before and cast within 6 s of
# it, Icebound Fortitude answers the one Vampiric Blood is not back for, and a Death Strike puts Blood Shield up just before it.
when in_combat and knows(55233) and tank_hit_ms(50) >= 0 and tank_hit_ms(50) <= 6000 and not has_aura(55233) and not has_aura(48792) and ready(55233) -> cast 55233
when in_combat and knows(48792) and tank_hit_ms(50) >= 0 and tank_hit_ms(50) <= 2500 and not has_aura(55233) and not has_aura(48792) and not ready(55233) and ready(48792) -> cast 48792
when victim and knows(49998) and tank_hit_ms(50) >= 0 and tank_hit_ms(50) <= 3000 and ready(49998) and affordable(49998) -> cast 49998 victim
when in_combat and knows(48792) and self_deadly and (tank_hit_ms(50) < 0 or self_hp_pct <= 40) and not has_aura(55233) and not has_aura(48792) and ready(48792) -> cast 48792
# Above half health Vampiric Blood is kept for an enrage about to come (`enrage_surge_ms(200)`); Dancing Rune Weapon answers the projection until then.
when in_combat and knows(55233) and self_deadly and (tank_hit_ms(50) < 0 or tank_hit_ms(50) >= 25000 or self_hp_pct <= 40) and not has_aura(48792) and not has_aura(55233) and ready(55233) and (self_hp_pct <= 50 or enrage_surge_ms(200) <= 0 or enrage_surge_ms(200) >= 25000) -> cast 55233
# 4. Defensives: Icebound Fortitude 48792 never on top of Vampiric Blood 55233; Vampiric Blood whenever
#    it is ready and enemies stand at the tank (Red Thirst returns it after some 30 sec; SimulationCraft and the logged +24 player, 1.7 casts a
#    minute), on the gather walk only when hurt or in the last 1.5 s before the stand (`stand_in_ms`); Death Strike 49998 as the heal. While deaths to come within 25 s bring the enemies on it
#    enrages worth two more creatures (`enrage_surge_ms(200)`), Vampiric Blood is kept for the stacks unless health is at 40 percent.
when in_combat and knows(48792) and self_hp_pct <= 35 and not has_aura(55233) and ready(48792) -> cast 48792
when in_combat and knows(55233) and (tank_hit_ms(50) < 0 or tank_hit_ms(50) >= 25000 or self_hp_pct <= 40) and ((attackers >= 1 and pull_gather != 1) or (attackers >= 4 and stand_in_ms >= 0 and stand_in_ms <= 1500) or self_hp_pct <= 60) and not has_aura(55233) and not has_aura(48792) and ready(55233) and (self_hp_pct <= 40 or enrage_surge_ms(200) <= 0 or enrage_surge_ms(200) >= 25000) -> cast 55233
# Anti-Magic Shell 48707 (it returns Runic Power for what it absorbs) nearly on cooldown while the pack is on the tank, Death Pact 48743
# at half health: the logged +24 player casts them 18 and 7 times in 30 minutes, at 60-100 and 32-65 percent health.
# A boss cast that is not physical and takes half the tank's health or more (`magic_tank_hit_ms`) gets Anti-Magic Shell instead: kept for it, cast just before it.
# On a boss whose circles leave a magic aura on whoever steps in (`touch_shell_ms`: the time to the next such step, else to the boss's next
# circles) it is kept for them and cast at the first step: no aura is applied while it stands. They come first: the tank steps into every one of
# them and walks out of the front of such a boss's magic hit, which the shell's absorb is too small for besides.
when in_combat and knows(48707) and touch_shell_ms(48707) >= 0 and touch_shell_ms(48707) <= 400 and not has_aura(48707) and ready(48707) -> cast 48707
when in_combat and knows(48707) and magic_tank_hit_ms(50) >= 0 and magic_tank_hit_ms(50) <= 3000 and (touch_shell_ms(48707) < 0 or touch_shell_ms(48707) >= 40000) and not has_aura(48707) and ready(48707) -> cast 48707
when in_combat and knows(48707) and attackers >= 1 and pull_gather != 1 and self_hp_pct <= 90 and magic_tank_hit_ms(50) < 0 and (touch_shell_ms(48707) < 0 or touch_shell_ms(48707) >= 40000) and not has_aura(48707) and ready(48707) -> cast 48707
# Lichborne heals by leech: below 90 percent health, with Dancing Rune Weapon or at 40 percent. Dancing Rune Weapon goes for its damage as the pack stands.
when in_combat and knows(49039) and attackers >= 1 and pull_gather != 1 and self_hp_pct <= 90 and (has_aura(81256) or self_hp_pct <= 40 or not knows(49028)) and not has_aura(49039) and ready(49039) -> cast 49039
when in_combat and knows(48743) and self_hp_pct <= 50 and not has_aura(48743) and ready(48743) -> cast 48743
# Death Strike heals a share of the last 5 s of damage: it is kept for health to restore, or for Runic Power at 75 and more (both guides; the
# logged +24 player heals 214k with each).
when victim and knows(49998) and self_hp_pct <= 75 and ready(49998) and affordable(49998) -> cast 49998 victim
# With the victim out of reach (the walk to the next creatures, a victim running in) Death Strike goes to the creatures that follow.
when in_combat and victim_distance > 5 and knows(49998) and self_hp_pct <= 75 and enemy_cluster_count(5, 7) >= 1 and ready(49998) and affordable(49998) -> cast 49998 enemy_cluster(5, 7)

# The opening of a stand comes before the short cooldowns, for the threat on every creature before the damage dealers' burst: Blood Boil on
# a creature in its reach that no strike holds yet, Death and Decay under a pack (its ticks strike the creatures that run in later: in the
# logged Blood keys it lands the first strike on a third of the creatures, Blood Boil on another third), Death's Caress on a creature that
# stands off, one that shoots or casts first.
when in_combat and pull_gather != 1 and knows(50842) and unstruck_enemy(0, 8) and ready(50842) -> cast 50842
when in_combat and pull_gather != 1 and knows(43265) and enemies_within(8) >= 4 and not has_aura(188290) and ready(43265) and affordable(43265) -> cast 43265
when in_combat and pull_gather != 1 and knows(195292) and unstruck_enemy(8, 30) and ready(195292) and affordable(195292) -> cast 195292 unstruck_enemy(8, 30)

# The gather walk (pull_gather 1) opens on every pack before Runes go to Bone Shield: Death and Decay on three or more creatures without a
# strike (the logged Blood players cast it on the run at 7 to 12 yards a second, three to nine creatures first struck by it), Death's Caress
# on one at range, Blood Boil in the pack. Dancing Rune Weapon waits for the stand, as the logged players hold it.
when in_combat and pull_gather == 1 and knows(43265) and enemy_cluster_count(8, 30, 1) >= 3 and ready(43265) and affordable(43265) -> cast_at 43265 at enemy_cluster(8, 30, 1)
when in_combat and pull_gather == 1 and knows(50842) and enemy_cluster_count(10, 10, 1) >= 1 and ready(50842) -> cast 50842
when in_combat and pull_gather == 1 and knows(195292) and enemy_cluster_count(8, 30, 1) >= 1 and ready(195292) and affordable(195292) -> cast 195292 enemy_cluster(8, 30, 1)

# 5. Short cooldowns: Dancing Rune Weapon 49028, Raise Dead 46585, Reaper's Mark 439843, Consumption 1263824
#    (not while the Dancing Rune Weapon buff 81256 is up: rank III is cast after it ends).
# Dancing Rune Weapon opens Gift of the San'layn (every Heart Strike a Vampiric Strike): inside an instance it is held for
# the next boss while its pull comes within the cooldown (`boss_reserve`), so a boss pull opens with it, and on the last creatures of a
# fight for the next stand (`burst_waits`), unless the bot is in danger. A creature about to run into the reach of a ready Blood Boil without a
# strike goes first: a global cooldown spent as it arrives leaves it to the first heal or area strike of another member.
when in_combat and knows(49028) and enemies_within(8) >= 1 and (self_deadly or self_hp_pct <= 40 or not ready(50842) or not unstruck_enemy(0, 16)) and (pull_gather != 1 or self_hp_pct <= 40) and ((not boss_reserve(49028) and not burst_waits(49028)) or self_deadly or self_hp_pct <= 40) and ready(49028) -> cast 49028
# Blood Boil opens the window: each rune weapon puts its own Blood Plague on the creatures it strikes.
when in_combat and pull_gather != 1 and knows(50842) and self_aura_remaining(434153) >= 8500 and enemies_within(10) >= 1 and ready(50842) -> cast 50842
# The ghoul stands beside the tank while it draws a gather (`BotPullApproachOrders::PetStays`): it is raised at the stand.
when in_combat and pull_gather != 1 and knows(46585) and enemies_within(8) >= 1 and ready(46585) -> cast 46585
when victim and knows(439843) and ready(439843) and affordable(439843) -> cast 439843 victim
when victim and knows(1263824) and enemies_within(8) >= 1 and not has_aura(81256) and ready(1263824) -> cast 1263824 victim

# 5b. Gift of the San'layn 434153 (the cast Dancing Rune Weapon): Heart Strike is Vampiric Strike, Essence of the
#     Blood Queen 433925 is three times as strong. Keep Essence from dropping, Death Strike below 36 Runic Power
#     deficit, a free Death and Decay on Crimson Scourge 81141 while its Visceral Strength 461130 is not up, Vampiric Strike to 7 Essence stacks, Death Strike,
#     an empowered Blood Boil (Boiling Point 1265968), then Vampiric Strike (SimulationCraft midnight san_gift list).
#     It leads the Bone Shield upkeep: inside the window Death's Caress only refreshes Bone Shield below 2 charges.
when victim and has_aura(434153) and knows(195292) and (aura_stacks(195181) < 2 or self_aura_remaining(195181) <= 1500) and ready(195292) and affordable(195292) -> cast 195292 victim
when victim and has_aura(434153) and knows(206930) and has_aura(433925) and self_aura_remaining(433925) < 1500 and ready(206930) and affordable(206930) -> cast 206930 victim
when victim and has_aura(434153) and knows(49998) and max_power(6) - power(6) < 360 and ready(49998) and affordable(49998) -> cast 49998 victim
when in_combat and has_aura(434153) and knows(43265) and has_aura(81141) and not has_aura(461130) and enemies_within(8) >= 1 and ready(43265) and affordable(43265) -> cast 43265
when victim and has_aura(434153) and knows(206930) and aura_stacks(433925) < 7 and ready(206930) and affordable(206930) -> cast 206930 victim
when victim and has_aura(434153) and knows(49998) and (self_hp_pct <= 90 or power(6) >= 750) and ready(49998) and affordable(49998) -> cast 49998 victim
when victim and has_aura(434153) and knows(50842) and has_aura(1265968) and not has_aura(1265982) and enemies_within(10) >= 1 and ready(50842) -> cast 50842 victim
when victim and has_aura(434153) and knows(206930) and ready(206930) and affordable(206930) -> cast 206930 victim

# 6. Active mitigation: Bone Shield 195181 at 6+ charges (Ossuary needs 5) through Death's Caress 195292 (1 Rune, 2 charges, in melee as well),
#    Marrowrend 195182 (2 Runes, 3 charges) while Death's Caress is cooling down (SimulationCraft midnight San'layn list). Death Strike before
#    Runic Power caps. In melee Marrowrend comes first below 7 charges: the logged +24 player is
#    below 7 at 3 of its 106 casts of the two, and Death's Caress is left for creatures out of reach.
when victim and target_distance <= 5 and knows(195182) and aura_stacks(195181) < 7 and not has_aura(434153) and ready(195182) and affordable(195182) -> cast 195182 victim
when victim and knows(195292) and (aura_stacks(195181) < 6 or self_aura_remaining(195181) <= 1500) and ready(195292) and affordable(195292) -> cast 195292 victim
when victim and knows(195182) and aura_stacks(195181) < 6 and not ready(195292) and ready(195182) and affordable(195182) -> cast 195182 victim
when victim and knows(49998) and max_power(6) - power(6) <= 200 and ready(49998) and affordable(49998) -> cast 49998 victim

# Marrowrend at 10 stacks of Blood Debt 1310372 (12.1 class set): Relentless Rider's Strength 1300369, Bloody Demise 1310571 and three more charges of
# Bone Shield (SimulationCraft midnight San'layn list; the logged +24 player casts 38 of its 64 Marrowrends at 10 stacks).
when victim and knows(195182) and aura_stacks(1310372) >= 10 and ready(195182) and affordable(195182) -> cast 195182 victim

# With the victim out of reach the strikes go to the creatures that follow: the logged +24 player lands 29 Death, Heart and Vampiric Strikes and
# Marrowrends a minute while moving faster than 4 yards a second.
when in_combat and victim_distance > 5 and knows(49998) and max_power(6) - power(6) < 400 and enemy_cluster_count(5, 7) >= 1 and ready(49998) and affordable(49998) -> cast 49998 enemy_cluster(5, 7)
when in_combat and victim_distance > 5 and knows(206930) and ((power(5) >= 2 and pull_gather != 1) or power(5) >= 4 or has_aura(433899)) and enemy_cluster_count(5, 7) >= 1 and ready(206930) and affordable(206930) -> cast 206930 enemy_cluster(5, 7)
# On creatures it has struck already the last charge of Blood Boil waits for the next pack, unless several follow: a pack that runs in while
# both charges come back strikes the healer first.
when in_combat and pull_gather == 1 and knows(50842) and (enemies_within(10) >= 3 or (enemies_within(10) >= 1 and charges(50842) >= 2)) and ready(50842) -> cast 50842

# 7. Ranged opener: Death's Caress 195292, Death Coil 47541 (30 Runic Power) before it is learned.
when victim and knows(195292) and target_distance > 8 and ready(195292) and affordable(195292) -> cast 195292 victim
when victim and knows(47541) and not knows(195292) and target_distance > 8 and power(6) >= 300 and ready(47541) and affordable(47541) -> cast 47541 victim

# 8. AoE threat on a pack: Blood Boil 50842 above Heart Strike while one of 3+ enemies attacks another member. With the pack on the tank it
#    comes after the Rune and Runic Power abilities (SimulationCraft; the logged player: 6 Blood Boils and 22 Heart or Vampiric Strikes a minute).
when in_combat and knows(50842) and enemies_within(10) >= 3 and loose_enemies(10) >= 1 and ready(50842) -> cast 50842

# 9. Upkeep: Death and Decay 43265 (buff 188290) under the tank, free on Crimson Scourge 81141; Blood
#    Plague 55078 through Blood Boil, and Blood Boil before its 2 charges cap when no more than two Runes are ready (a Rune left
#    ready stops the next from coming back); an empowered Blood Boil (Boiling Point 1265968), unless an echo 1265982 still waits, which
#    spends the buff itself; a Vampiric Strike proc 433899 (Heart Strike becomes Vampiric Strike).
when in_combat and pull_gather != 1 and knows(43265) and enemies_within(8) >= 1 and (not has_aura(188290) or has_aura(81141)) and ready(43265) and affordable(43265) -> cast 43265
when victim and knows(50842) and enemies_within(10) >= 1 and (not target_aura(55078) or (charges(50842) >= 2 and power(5) <= 2) or (has_aura(1265968) and not has_aura(1265982))) and ready(50842) -> cast 50842 victim
when victim and knows(206930) and has_aura(433899) and ready(206930) and affordable(206930) -> cast 206930 victim

# 10. Spender before the builder: Death Strike below 40 Runic Power deficit, or while Essence of the Blood Queen
#     has under 8 sec left (each Death Strike has a chance at a Vampiric Strike, which renews it).
when victim and knows(49998) and (max_power(6) - power(6) < 400 or (has_aura(433925) and self_aura_remaining(433925) < 8000)) and ready(49998) and affordable(49998) -> cast 49998 victim

# 11. Core builder: Heart Strike 206930 at 2+ ready Runes (on the gather walk at 4+, when fewer than three come back: the rest are for
#     the next pack's Death and Decay and Death's Caress and for the stand), Rune Strike 316239 before it is bought.
when victim and knows(206930) and power(5) >= 2 and (pull_gather != 1 or power(5) >= 4) and ready(206930) and affordable(206930) -> cast 206930 victim
when victim and knows(316239) and not knows(206930) and ready(316239) and affordable(316239) -> cast 316239 victim

# 14. Filler: Blood Boil (on the gather walk as above), Heart Strike's last Rune, Death Strike when hurt or at 75 Runic Power (on the gather walk only when hurt).
when in_combat and pull_gather != 1 and knows(50842) and enemies_within(10) >= 1 and ready(50842) -> cast 50842
when victim and pull_gather != 1 and knows(206930) and ready(206930) and affordable(206930) -> cast 206930 victim
when victim and (self_hp_pct <= 90 or (pull_gather != 1 and power(6) >= 750)) and knows(49998) and ready(49998) and affordable(49998) -> cast 49998 victim

# 15. Swing.
when in_combat -> start_attack victim else current_target
