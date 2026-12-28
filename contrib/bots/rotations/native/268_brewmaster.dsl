strategy native
spec 268
comment tank template (_templates/tank.dsl): Midnight 12.1.5 guides + SimulationCraft midnight APL
hold_tank_swing 0
out_of_melee_rotation 1

# Hand-maintained: this file is the source (there is no importer). It follows `_templates/tank.dsl`'s
# section order. Energy (power 3) is not scaled.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/prekey_potion.dsl
include _shared/trinkets.dsl
include _shared/leaving_monk.dsl
# Tiger's Lust ends a root: the tank's own first, then the healer's, then another member's.
when held_in_strike and knows(116841) and ready(116841) -> cast 116841 self
when knows(116841) and ready(116841) and in_combat -> cast 116841 first(party_members, role == healer and distance <= 20 and held_in_strike)
when knows(116841) and ready(116841) and in_combat -> cast 116841 first(party_members, distance <= 20 and held_in_strike)

# 1b. A Spinning Crane Kick 322729 in progress is cut at 35% health when a brew that saves the tank is ready: the rows below wait
#     for the channel.
when in_combat and has_aura(322729) and self_hp_pct <= 35 and ((knows(115203) and ready(115203)) or (knows(1241059) and ready(1241059) and not has_aura(1241059))) -> cancel_channel

# 2. Taunts: own target, off target (Provoke 115546 is the class taunt).
include _kits/taunt_loose.dsl
include _kits/taunt_peel.dsl

# 3. Interrupt: Spear Hand Strike 116705; Leg Sweep 119381 on a pack.
include _kits/kick_pvp.dsl 116705 5
# The controller's dispel order (BotDispelPlan) names Detox 218164 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 218164
# In an instance Leg Sweep is the controller's alone (its stop orders on open casts): a stun of the whole pack ends for all of it at
# once, and the pack's swings then land together, more than Stagger and Celestial Infusion hold.
when in_combat and not is_in_instance and knows(119381) and attackers >= 3 and not interrupts_short and ready(119381) -> cast 119381

# The wall on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold wall below.
# While the tank draws a chained gather (`pull_gather` 1) the wall waits for the stand unless the tank is at 35% health.
# A gather's walk and its walk back (`pull_gather` 1 and 2 before `stand_ms`) spend no wall above 35% health; in the stand the wall
# waits for 40% health: the pack's damage peaks late in it, and Purifying Brew, Celestial Infusion and Black Ox Brew answer the health lost before.
# Outside a chained gather it waits for 40% health (the cast gives 20% of maximum health at once, worth most when little is left), unless one ability alone is the deadly hit: a pack's swings are projected
# deadly at full health on every pull, while Purifying Brew, Celestial Infusion and the tank's own heals carry the opening, and
# a wall spent there is on cooldown when the pack is at its worst.
# A heavy tank hit that Celestial Infusion stands over, or is ready for, gets no wall: the wall is for the one the shield is not back for.
when in_combat and knows(115203) and self_deadly and (self_hp_pct <= 35 or (pull_gather == 0 and stand_ms <= 0 and (self_hp_pct <= 40 or (any(party_members, is_self and deadly_by_ability) and (tank_hit_ms(90) < 0 or (tank_hit_ms(90) <= 2500 and not has_aura(1241059) and not ready(1241059)))))) or (stand_ms > 0 and self_hp_pct <= 40)) and not has_aura(120954) and ready(115203) -> cast 115203
# In the draw and on the walk back a pack that takes half the tank's health within seconds kills it before the 35% rows run: at 60% health or less with
# the projection at 25% or less and no Celestial Infusion shield standing, the wall is cast.
when in_combat and knows(115203) and pull_gather >= 1 and stand_ms <= 0 and self_hp_pct <= 60 and projected_hp_pct <= 25 and not has_aura(1241059) and not has_aura(120954) and ready(115203) -> cast 115203
when in_combat and knows(322507) and self_deadly and not has_aura(322507) and ready(322507) -> cast 322507
# 4. Defensives: Fortifying Brew 115203; Celestial Infusion 1241059 / Celestial Brew 322507; Expel Harm 322101 at half
#    health. Above that it sits below Keg Smash (section 8).
when in_combat and knows(115203) and self_hp_pct <= 35 and ready(115203) -> cast 115203
# Expel Harm on a badly hurt monk comes before every attack: it takes the Healing Spheres on the ground too.
when in_combat and knows(322101) and self_hp_pct <= 50 and (pull_gather != 1 or self_hp_pct <= 35) and power(3) >= 15 and ready(322101) -> cast 322101
# The gather's stand (`pull_gather` 2 once `stand_ms` runs): the pack closes on the tank, Fortifying Brew is for it at 40% health; never on the
# walk back.
when in_combat and knows(115203) and pull_gather == 2 and stand_ms > 0 and melee_attackers_within(8) >= 5 and self_hp_pct <= 40 and not has_aura(120954) and ready(115203) -> cast 115203
# A pack's overlapping damage: with both Purifying Brew charges spent and a Stagger pool of 140 percent of maximum health or more, three creatures or
# more on the tank get the wall from 90% health down. The pool still takes the tank's health for ten seconds, and the wall cuts what comes on top of it.
when in_combat and knows(115203) and pull_gather != 1 and melee_attackers_within(8) >= 3 and charges(119582) == 0 and self_aura_amount_hp_pct(124273, 1) >= 140 and self_hp_pct <= 90 and not has_aura(120954) and ready(115203) -> cast 115203
# Invoke Niuzao, the Black Ox 132578 on a pack that stands on the tank and at a boss, as the party's burst plan has it: the guide route's `burst` lines, else
# the fight worth most within its cooldown (`burst_waits`), and never spent just ahead of a boss (`boss_near`). He takes 40 percent of the Stagger
# damage: a tank at half health calls him for that at any time but the draw. At a boss he goes out alone too.
when in_combat and knows(132578) and victim and target_distance <= 8 and pull_gather != 1 and attackers >= 1 and ((attackers >= 3 and not burst_waits(132578) and not boss_near(132578)) or boss_fight or (attackers >= 3 and self_hp_pct <= 50)) and ready(132578) -> cast 132578
# Purifying Brew 119582 clears half the Stagger pool, heals a fifth of what it clears (Gai Plin's Imperial Brew 383700) and can leave an Empty Barrel
# (Bring Me Another 1265129). Its charges come back every few seconds with Keg Smash, Tiger Palm and avoided attacks, so a full bank is a charge lost: with both
# charges it goes at any Heavy Stagger 124273 or Moderate Stagger 124274, and at Light Stagger 124275 when no heavy boss cast comes within 10 s. The last charge goes at
# a pool of the maximum health from 85% health down or right after a spike (Elevated Stagger 1260619: High Tolerance 196737 then gives
# 4 s of the recharge back), at 180 percent at any health, and at 35% health.
# While the tank draws a chained gather (`pull_gather` 1) a Heavy pool is purified only when it endangers the tank, 170% of its health or a tank
# at 35%: the brew tosses a keg (Special Delivery 196733) that slows by half what it hits, and those creatures come late to the stand.
# Ahead of a heavy boss cast (`tank_hit_ms`) the last charge is left for the Stagger that cast makes.
when in_combat and knows(119582) and pull_gather != 1 and charges(119582) >= 2 and (has_aura(124273) or has_aura(124274) or (has_aura(124275) and (tank_hit_ms(90) < 0 or tank_hit_ms(90) > 10000))) and ready(119582) -> cast 119582
when in_combat and knows(119582) and pull_gather != 1 and has_aura(124273) and (self_aura_amount_hp_pct(124273, 1) >= 180 or (self_aura_amount_hp_pct(124273, 1) >= 100 and (self_hp_pct <= 85 or has_aura(1260619))) or self_hp_pct <= 35) and (tank_hit_ms(90) < 0 or tank_hit_ms(90) > 3000 or self_hp_pct <= 40) and ready(119582) -> cast 119582
when in_combat and knows(119582) and pull_gather == 1 and has_aura(124273) and (self_aura_amount_hp_pct(124273, 1) >= 170 or self_hp_pct <= 35) and ready(119582) -> cast 119582
# Celestial Infusion is cast from 80% health down, and at any health with three creatures or more on the tank: they spend the whole shield, and none is
# worth more later. Black Ox Brew refills the brews from 80% health down once both Purifying Brew charges and
# Celestial Infusion are spent, so its reset gives the stand another of each when the tank needs them.
# No Celestial Infusion is cast while its absorb 1241059 is up: a second cast replaces the shield and drops what the first
# had left. Black Ox Brew waits for that shield to be spent too, so the charge it grants is cast at once.
when in_combat and knows(1241059) and stand_ms > 0 and (self_hp_pct <= 80 or melee_attackers_within(8) >= 3) and victim and target_distance <= 8 and not has_aura(1241059) and not has_aura(450711) and attackers >= 1 and ready(1241059) -> cast 1241059
# A pack outside a stand spends the shield as well: from 90% health down with three creatures or more on the tank.
when in_combat and knows(1241059) and stand_ms <= 0 and pull_gather != 1 and melee_attackers_within(8) >= 3 and self_hp_pct <= 90 and not has_aura(1241059) and not has_aura(450711) and ready(1241059) -> cast 1241059
when in_combat and knows(115399) and stand_ms > 0 and self_hp_pct <= 80 and charges(119582) == 0 and not ready(1241059) and not has_aura(1241059) and ready(115399) -> cast 115399
# A boss cast that takes most of the bot's health before Stagger lands within 5 s: Celestial Infusion stands over it, and a
# Purifying Brew charge is left for the Stagger it leaves. The rows below keep a charge of each for it.
when in_combat and knows(1241059) and tank_hit_ms(90) >= 0 and tank_hit_ms(90) <= 5000 and not has_aura(1241059) and attackers >= 1 and ready(1241059) -> cast 1241059
# Master of Harmony (Aspect of Harmony 450508): Celestial Infusion starts the vitality draw 450711 and grants the Potential
# Energy charges Harmonic Surge spends. A cast while a draw runs ends that draw and expels its whole remaining pool at once
# as Purified Spirit 450820 (spell_monk.cpp StartAspectOfHarmonySpender, SimulationCraft's spender_t::trigger), so no
# Celestial Infusion row but the one ahead of a heavy boss cast does so while 450711 is up. It draws a
# pool near its cap - 95 percent of maximum health (450508 EFFECT_4; the pool holds at most the monk's maximum health,
# SimulationCraft also asks both charges banked, and the bot has no maximum-charges read) - and as a filler above Keg Smash
# (section 7) a pool of 10 percent or more once both charges are banked. Both
# draw rows wait for 80% health in a gather's stand, and for the victim in melee reach: the draw spends 40 percent of the damage the monk deals in its 10 seconds,
# and a draw started while the tank chases its target expires with the pool almost whole.
# While the tank draws a chained gather (`pull_gather` 1) Celestial Infusion waits for the stand unless the tank is at 35%
# health, or, the walk back included, at 65% with its projection at half health: the brew is back within seconds of the stand.
when in_combat and knows(1241059) and pull_gather >= 1 and stand_ms <= 0 and self_hp_pct <= 65 and projected_hp_pct <= 50 and not has_aura(1241059) and not has_aura(450711) and ready(1241059) -> cast 1241059
when in_combat and victim and target_distance <= 8 and knows(1241059) and has_aura(450508) and not has_aura(450711) and self_aura_amount_hp_pct(450508, 4) >= 95 and (stand_ms <= 0 or self_hp_pct <= 80) and attackers >= 1 and pull_gather != 1 and not has_aura(1241059) and (tank_hit_ms(90) <= 5000 or tank_hit_ms(90) >= 25000 or charges(1241059) >= 2 or self_hp_pct <= 40) and ready(1241059) -> cast 1241059
when in_combat and knows(1241059) and not has_aura(1241059) and not has_aura(450711) and attackers >= 1 and self_hp_pct <= 70 and (pull_gather != 1 or self_hp_pct <= 35) and (tank_hit_ms(90) <= 5000 or tank_hit_ms(90) >= 25000 or charges(1241059) >= 2 or self_hp_pct <= 40) and ready(1241059) -> cast 1241059
when in_combat and knows(322507) and attackers >= 1 and self_hp_pct <= 70 and (pull_gather != 1 or self_hp_pct <= 35) and ready(322507) -> cast 322507

# 5. Black Ox Brew 115399 outside a stand refills the spent brews.
# Black Ox Brew waits out the gather's walk unless the tank is at 35% health (its 2 min cooldown belongs to the stand).
# With Celestial Infusion known it also waits for that brew's charge and shield to be spent (as the stand row above).
when in_combat and knows(115399) and attackers >= 1 and charges(119582) == 0 and (not knows(1241059) or (not ready(1241059) and not has_aura(1241059))) and (pull_gather != 1 or self_hp_pct <= 35) and (stand_ms <= 0 or self_hp_pct <= 60) and ready(115399) -> cast 115399

# 6b. The gather kit (`pull_gather` 1): Keg Smash on cooldown at the drawn cluster, the creature within its 15 yd with the
#     most fighting creatures the tank has not hit yet in its 8 yd splash, one alone too (it goes to the first member that
#     heals), else the most fighting
#     creatures. No charge is kept for the next pack: each comes back within 5 s, and one kept back is a Keg Smash lost.
#     Breath of Fire goes out at one creature in front: its damage cut and the reset by Keg Smash are worth the cast on the walk.
#     Spinning Crane Kick and Tiger Palm wait for 3 creatures in front within 8 yd (the pack converging on
#     the walk back): the tank walks ahead of the pack, and a cone aimed ahead tags under one new creature per two casts.
#     Spinning Crane Kick is a 1.5 s channel, and every other row waits for it: it is not begun at 70% health or less, and not once
#     Keg Smash is known: its Energy goes to Tiger Palm, which gives back the brews' cooldowns.
# Paralysis 115078 with Pressure Points 450432 on an enraged enemy: it removes the enrage (the incapacitate ends at the next
# damage).
include _kits/soothe_enrage_talent.dsl 115078 450432
when in_combat and pull_gather == 1 and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15, 1) >= 1 and ready(121253) -> cast 121253 enemy_cluster(8, 15, 1)
when in_combat and pull_gather == 1 and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15) >= 2 and ready(121253) -> cast 121253 enemy_cluster(8, 15)
when in_combat and pull_gather == 1 and knows(322729) and not knows(121253) and power(3) >= 65 and self_hp_pct > 70 and enemies_in_front(8) >= 3 and ready(322729) -> cast 322729

# 6b2. Outside the gather too, Keg Smash first at the creatures the tank has not hit yet: a pack that ran at the tank turns on the
#     first member that damages it, and the rows below cast other things before Keg Smash.
when in_combat and pull_gather != 1 and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15, 1) >= 1 and ready(121253) -> cast 121253 enemy_cluster(8, 15, 1)
# 6c. Touch of Death 322109 ahead of the fillers: an enemy with less health than the monk's maximum is in reach for a second or
#     two, and the kill deals up to that maximum, more than a Keg Smash's share of it.
#     The core marks a killable enemy with Touch of Death Notification 1221044: the victim, else one in melee reach. On an enemy
#     it does not kill it deals 35 percent of the monk's maximum health and spends the 180 s cooldown, so below 15 percent
#     health it goes out only in a boss fight, on a creature with 20 times the monk's health; in a pack it is kept for the kill.
#     `distance` counts whole yards edge to edge, rounded down: 0 (under 1 yd) is in melee reach for an enemy of any size.
when victim and knows(322109) and target_aura(1221044) and victim_hp < max_hp and ready(322109) -> cast 322109 victim
when victim and knows(322109) and ready(322109) and not target_aura(1221044) and first(nearby_enemies, distance <= 0 and has_aura(1221044)) -> cast 322109 first(nearby_enemies, distance <= 0 and has_aura(1221044))
when victim and boss_fight and knows(322109) and target_aura(1221044) and target_hp_pct <= 15 and victim_max_hp >= max_hp * 20 and ready(322109) -> cast 322109 victim

# 7. Blackout Kick 205523 first (no Energy, 4 s): it makes Blackout Combo 228563, Shuffle and a stack of Elusive Brawler 195630. The Tiger Palm that
#    spends the combo follows, then Keg Smash and the Breath of Fire that Keg Smash resets, and Blackout Kick is ready again: four global cooldowns a round,
#    on one creature and on a pack. In the gather's walk Keg Smash and Breath of Fire, which reach the whole pack, go before it.
when victim and knows(205523) and (pull_gather != 1 or (not ready(121253) and not ready(115181))) and ready(205523) -> cast 205523 victim
# Tiger Palm 100780 spends Blackout Combo before Keg Smash does: Keg Smash would otherwise take the empowerment (Blackout Combo
#    empowers the next Tiger Palm or Keg Smash). Then Keg Smash 121253 on cooldown (40 Energy, 15 yd): the pack threat, Shuffle
#    and the Brew cooldowns; every Energy spender below keeps 40 Energy for it.
# Harmonic Surge 1271011 spends the Potential Energy 1270990 charges at the Tiger Palm's target and the enemies within 8 yd
# of it: the combo Tiger Palm goes to the creature in melee reach with the most others round it.
when victim and knows(100780) and has_aura(228563) and has_aura(1270990) and power(3) >= 25 and (pull_gather != 1 or enemies_in_front(8) >= 3) and enemy_cluster_count(8, 5) >= 3 and target_enemies_within(8) < 3 and ready(100780) -> cast 100780 enemy_cluster(8, 5)
when victim and knows(100780) and has_aura(228563) and power(3) >= 25 and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(100780) -> cast 100780 victim
# One creature alone: an Empty Barrel 1265307 (Bring Me Another) goes out before Breath of Fire, as its Keg Smash resets Breath of Fire.
when victim and knows(121253) and has_aura(1265307) and enemies_within(8) <= 1 and pull_gather != 1 and power(3) >= 40 and ready(121253) -> cast 121253 victim
# Breath of Fire 115181 ahead of Keg Smash: Sal'salabim's Strength 383697 resets it on every Keg Smash, and it ignites the next Keg Smash (the 12.1 class
# set 2pc, Fiery Shrapnel 1301619 and the 4pc's Aflame 1301418).
when in_combat and knows(115181) and enemies_within(8) >= 1 and (pull_gather != 1 or enemies_in_front(8) >= 1) and ready(115181) -> cast 115181
# Chi Burst 123986 on its cooldown (SimulationCraft's `chi_burst`), above Keg Smash. In the gather's walk its cast time waits for the stand.
when victim and knows(123986) and pull_gather != 1 and ready(123986) -> cast 123986 victim
# Celestial Infusion as the Master of Harmony filler (see section 4): a pool of 10 percent of maximum health or more, with both charges
# banked (Endless Draught 450892 gives the second): the last charge is kept for the damage to come.
when in_combat and victim and target_distance <= 8 and knows(1241059) and has_aura(450508) and not has_aura(450711) and self_aura_amount_hp_pct(450508, 4) >= 10 and (charges(1241059) >= 2 or not has_aura(450892)) and (stand_ms <= 0 or self_hp_pct <= 80) and attackers >= 1 and pull_gather != 1 and not has_aura(1241059) and (tank_hit_ms(90) <= 5000 or tank_hit_ms(90) >= 25000 or charges(1241059) >= 2 or self_hp_pct <= 40) and ready(1241059) -> cast 1241059
# It stands above the Keg Smash rows, which always have a cast ready while every Empty Barrel gives a charge back. Keg Smash asks nothing of it: where a
# cooldown plan holds the brew back the walk goes on to Keg Smash.
# Keg Smash strikes its target and the enemies within 8 yd of it: the creature within its 15 yd with the most others round
# it, else the victim.
when victim and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15) >= 2 and ready(121253) -> cast 121253 enemy_cluster(8, 15)
when victim and knows(121253) and power(3) >= 40 and ready(121253) -> cast 121253 victim

# 8. Exploding Keg 325153 on every enemy count: it also readies Keg Smash (guide, SimulationCraft). Rushing Jade Wind 116847
#    whenever it is down. Expel Harm 322101 (15 Energy) above the Keg Smash reserve: with four or five Healing Spheres on the
#    ground, which it takes all (224863 counts them); without spheres on a badly hurt monk only. In the gather's walk it waits
#    for 35% health.
when in_combat and knows(325153) and enemies_within(8) >= 1 and pull_gather != 1 and ready(325153) -> cast_at 325153 at victim
when in_combat and knows(116847) and not has_aura(116847) and enemies_within(8) >= 1 and ready(116847) -> cast 116847
when in_combat and knows(322101) and (self_hp_pct <= 50 or (self_hp_pct <= 75 and aura_stacks(224863) >= 4)) and (pull_gather != 1 or self_hp_pct <= 35) and (power(3) >= 55 or not knows(121253)) and ready(322101) -> cast 322101

# 9. Filler with spare Energy (25 above the Keg Smash reserve). Before Keg Smash is bought Spinning Crane Kick 322729 is
#     the pack filler at 3+. With Keg Smash the filler is Tiger Palm 100780 at any pack size: it spends the Potential Energy
#     charges on Harmonic Surge 1271011 at its target and the enemies round it, the Master of Harmony's largest damage
#     source. The filler Tiger Palm spends the Energy above the Keg Smash reserve (SimulationCraft:
#     `tiger_palm,if=energy>50-energy.regen*2`; each Tiger Palm takes 1 s off the brews).
when in_combat and knows(322729) and not knows(121253) and power(3) >= 25 and enemies_within(8) >= 3 and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(322729) -> cast 322729
when victim and knows(100780) and ((knows(121253) and power(3) >= 65) or (not knows(121253) and power(3) >= 25)) and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(100780) -> cast 100780 victim

# 10. Swing.
when in_combat -> start_attack victim else current_target
