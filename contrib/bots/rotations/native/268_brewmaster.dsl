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

# 3. Interrupt: Spear Hand Strike 116705; Leg Sweep 119381 on a pack. The +24 reference Brewmaster (Rq8vjW6TXLaMwYPA#1) casts
#    no Leg Sweep in its pulls (its kickers stop the Earthwhisper Tenders' Earth Bolts). While the tank draws a chained
#    gather (`pull_gather` 1) it keeps ahead of the pack with its paced Roll and Tiger's Lust instead of stunning it.
include _kits/kick_pvp.dsl 116705 5
# The controller's dispel order (BotDispelPlan) names Detox 218164 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 218164
# In a chained gather's stand (`stand_ms` > 0) Leg Sweep waits for the pack to stack on the tank: 10 or more enemies inside its
# 6 yd, a 3 s stun of most of the stand's attackers (ours fired it at the stand's first second, with half the pack still
# walking in). This is a deviation from the reference, which casts no Leg Sweep at its first stand (3 in 1646 s), kept only
# while it measurably lowers the damage the tank takes. While the pack's casters outnumber the party's interrupts
# (`interrupts_short`) Leg Sweep is left to the controller's stop orders, which cast it on two open casts or more.
when in_combat and stand_ms > 0 and knows(119381) and enemies_within(6) >= 10 and not interrupts_short and ready(119381) -> cast 119381
when in_combat and pull_gather != 1 and stand_ms <= 0 and knows(119381) and attackers >= 3 and not interrupts_short and ready(119381) -> cast 119381

# Item 1033: the wall on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold wall below.
# While the tank draws a chained gather (`pull_gather` 1) the wall waits for the stand unless the tank is at 35% health:
# the reference Brewmaster (Rq8vjW6TXLaMwYPA#1) spends no mitigation cooldown before its first stand.
# A gather's walk and its walk back (`pull_gather` 1 and 2 before `stand_ms`) spend no wall above 35% health; in the stand the wall
# waits out its first 20 s, or 6 s at half health with no Celestial Infusion shield up (the opening shield comes first):
# the reference Brewmaster opens its first stand on Invoke Niuzao, Purifying Brew and Celestial Infusion and casts Fortifying
# Brew 29 s in (a potion 2 s before it), when the pack's damage peaks; ours spent it at the stand's first second and the tank
# died 30-50 s in with it on cooldown.
# Outside a chained gather it waits for 40% health (the cast gives 20% of maximum health at once, worth most when little is left), unless one ability alone is the deadly hit: a pack's swings are projected
# deadly at full health on every pull, while Purifying Brew, Celestial Infusion and the tank's own heals carry the opening, and
# a wall spent there is on cooldown when the pack is at its worst.
# A heavy tank hit that Celestial Infusion stands over, or is ready for, gets no wall: the wall is for the one the shield is not back for.
when in_combat and knows(115203) and self_deadly and (self_hp_pct <= 35 or (pull_gather == 0 and stand_ms <= 0 and (self_hp_pct <= 40 or (any(party_members, is_self and deadly_by_ability) and (tank_hit_ms(90) < 0 or (tank_hit_ms(90) <= 2500 and not has_aura(1241059) and not ready(1241059)))))) or stand_ms >= 20000 or (stand_ms >= 6000 and self_hp_pct <= 50 and not has_aura(1241059))) and not has_aura(120954) and ready(115203) -> cast 115203
# In the draw and on the walk back a pack that takes half the tank's health within seconds kills it before the 35% rows run: at 60% health or less with
# the projection at 25% or less and no Celestial Infusion shield standing, the wall is cast.
when in_combat and knows(115203) and pull_gather >= 1 and stand_ms <= 0 and self_hp_pct <= 60 and projected_hp_pct <= 25 and not has_aura(1241059) and not has_aura(120954) and ready(115203) -> cast 115203
when in_combat and knows(322507) and self_deadly and not has_aura(322507) and ready(322507) -> cast 322507
# 4. Defensives: Fortifying Brew 115203; Celestial Infusion 1241059 / Celestial Brew 322507. Expel Harm
#    322101 sits below Keg Smash (section 9).
when in_combat and knows(115203) and self_hp_pct <= 35 and ready(115203) -> cast 115203
# The gather's stand (`pull_gather` 2 once `stand_ms` runs): the pack closes on the tank, Fortifying Brew is planned for it once
# the stand has run 20 s, or from 6 s at half health with no Celestial Infusion shield up; never on the walk back.
when in_combat and knows(115203) and pull_gather == 2 and stand_ms > 0 and melee_attackers_within(8) >= 5 and (stand_ms >= 20000 or (stand_ms >= 6000 and self_hp_pct <= 50 and not has_aura(1241059))) and not has_aura(120954) and ready(115203) -> cast 115203
# The stand of a chained gather with a guide stand (`stand_ms` from the stand's start): the cooldowns the gather held, in the
# reference Brewmaster's order at its first stand (Rq8vjW6TXLaMwYPA#1, +24): Invoke Niuzao, the Black Ox 132578 as the
# pack reaches the stand, Purifying Brew 119582 on the Stagger the walk built, Celestial Infusion 1241059 a second later.
when in_combat and knows(132578) and stand_ms > 0 and victim and attackers >= 3 and ready(132578) -> cast 132578
when in_combat and knows(119582) and stand_ms > 0 and stand_ms <= 3000 and (has_aura(124273) or has_aura(124274) or has_aura(124275)) and ready(119582) -> cast 119582
when in_combat and knows(1241059) and stand_ms > 0 and stand_ms <= 6000 and not has_aura(1241059) and not has_aura(450711) and attackers >= 1 and ready(1241059) -> cast 1241059
# Through the rest of the stand Purifying Brew spends every charge (SimulationCraft's `purifying_brew` row has no condition; the
# reference Brewmaster purifies nine times in the first 28 s, one every 3.2 s, each a Keg Smash or Tiger Palm after the charge
# came back), Celestial Infusion is cast on its cooldown (the reference: 1, 11 and 24 s into the stand) and Black Ox Brew
# refills the brews once both Purifying Brew charges and Celestial Infusion are spent (the reference: 15 s into the stand,
# right after a purify; SimulationCraft's `black_ox_brew,if=cooldown.celestial_brew.charges_fractional<1`), so its reset
# gives the stand another Celestial Infusion.
# No Celestial Infusion is cast while its absorb 1241059 is up: a second cast replaces the shield and drops what the first
# had left (the reference's shield is used up, 650-700 thousand, before each next cast; ours cast twice within 3 s of
# the stand). Black Ox Brew waits for that shield to be spent too, so the charge it grants is cast at once.
when in_combat and knows(119582) and stand_ms > 0 and (has_aura(124273) or has_aura(124274) or has_aura(124275)) and ready(119582) -> cast 119582
when in_combat and knows(1241059) and stand_ms > 0 and victim and target_distance <= 8 and not has_aura(1241059) and not has_aura(450711) and attackers >= 1 and ready(1241059) -> cast 1241059
when in_combat and knows(115399) and stand_ms > 0 and charges(119582) == 0 and not ready(1241059) and not has_aura(1241059) and ready(115399) -> cast 115399
# A boss cast that takes most of the bot's health before Stagger lands within 5 s: Celestial Infusion stands over it, and a
# Purifying Brew charge is left for the Stagger it leaves. The rows below keep a charge of each for it.
when in_combat and knows(1241059) and tank_hit_ms(90) >= 0 and tank_hit_ms(90) <= 5000 and not has_aura(1241059) and attackers >= 1 and ready(1241059) -> cast 1241059
# Master of Harmony (Aspect of Harmony 450508): Celestial Infusion starts the vitality draw 450711 and grants the Potential
# Energy charges Harmonic Surge spends. A cast while a draw runs ends that draw and expels its whole remaining pool at once
# as Purified Spirit 450820 (spell_monk.cpp StartAspectOfHarmonySpender, SimulationCraft's spender_t::trigger), so no
# Celestial Infusion row but the one ahead of a heavy boss cast does so while 450711 is up: the reference Brewmaster casts none of its nine with 450711 up. It draws a
# pool near its cap - 95 percent of maximum health (450508 EFFECT_4; the pool holds at most the monk's maximum health,
# SimulationCraft also asks both charges banked, and the bot has no maximum-charges read) - and as a filler below Keg Smash
# and Breath of Fire a pool of 10 percent or more, so a pull does not open on an empty pool the last draw expelled. Both
# draw rows wait for the victim in melee reach: the draw spends 40 percent of the damage the monk deals in its 10 seconds,
# and a draw started while the tank chases its target expires with the pool almost whole.
# While the tank draws a chained gather (`pull_gather` 1) Celestial Infusion waits for the stand unless the tank is at 35%
# health, or, the walk back included, at 65% with its projection at half health: the brew is back within seconds of the stand.
when in_combat and knows(1241059) and pull_gather >= 1 and stand_ms <= 0 and self_hp_pct <= 65 and projected_hp_pct <= 50 and not has_aura(1241059) and not has_aura(450711) and ready(1241059) -> cast 1241059
when in_combat and victim and target_distance <= 8 and knows(1241059) and has_aura(450508) and not has_aura(450711) and self_aura_amount_hp_pct(450508, 4) >= 95 and attackers >= 1 and pull_gather != 1 and not has_aura(1241059) and (tank_hit_ms(90) <= 5000 or tank_hit_ms(90) >= 25000 or charges(1241059) >= 2 or self_hp_pct <= 40) and ready(1241059) -> cast 1241059
when in_combat and knows(1241059) and not has_aura(1241059) and not has_aura(450711) and attackers >= 1 and self_hp_pct <= 70 and (pull_gather != 1 or self_hp_pct <= 35) and (tank_hit_ms(90) <= 5000 or tank_hit_ms(90) >= 25000 or charges(1241059) >= 2 or self_hp_pct <= 40) and ready(1241059) -> cast 1241059
when in_combat and knows(322507) and attackers >= 1 and self_hp_pct <= 70 and (pull_gather != 1 or self_hp_pct <= 35) and ready(322507) -> cast 322507

# 5. Active mitigation: Purifying Brew 119582 on Heavy Stagger 124273 or Moderate Stagger 124274, and on
#    any Stagger once both charges are banked (a full bank wastes its recharge); Black Ox Brew 115399
#    refills it. While the tank draws a chained gather (`pull_gather` 1) only a Heavy pool is purified: the charges are
#    banked for the stand, where the pack closes on the tank and the reference Brewmaster purifies every 3-4 seconds (it
#    purifies nothing in its first gather's walk).
when in_combat and knows(119582) and (has_aura(124273) or (pull_gather != 1 and (has_aura(124274) or (has_aura(124275) and charges(119582) >= 2)))) and (tank_hit_ms(90) < 0 or tank_hit_ms(90) > 3000 or charges(119582) >= 2 or self_hp_pct <= 40) and ready(119582) -> cast 119582
# Black Ox Brew waits out the gather's walk unless the tank is at 35% health (its 2 min cooldown belongs to the stand).
# With Celestial Infusion known it also waits for that brew's charge and shield to be spent (as the stand row above).
when in_combat and knows(115399) and attackers >= 1 and charges(119582) == 0 and (not knows(1241059) or (not ready(1241059) and not has_aura(1241059))) and (pull_gather != 1 or self_hp_pct <= 35) and ready(115399) -> cast 115399

# 6. Short cooldowns: Invoke Niuzao 132578 on a big pack, not while the tank still draws a chained gather (the pack
#    stands on the tank only once it is brought back).
when in_combat and knows(132578) and attackers >= 4 and pull_gather != 1 and ready(132578) -> cast 132578
# At a boss on cooldown, alone too: Niuzao attacks, stomps on Blackout Kick and takes 40 percent of the Stagger damage.
when in_combat and knows(132578) and boss_fight and victim and target_distance <= 8 and attackers >= 1 and pull_gather != 1 and ready(132578) -> cast 132578

# 6b. The gather kit (`pull_gather` 1): Keg Smash on cooldown at the drawn cluster, the creature within its 15 yd with the
#     most fighting creatures the tank has not hit yet in its 8 yd splash, one alone too (it goes to the first member that
#     heals; the reference Brewmaster's walk Keg Smashes tag 3-5 creatures each), else, with both
#     charges, the most fighting creatures: the last charge is kept for the next pack drawn.
#     Breath of Fire, Spinning Crane Kick and Tiger Palm wait for 3 creatures in front within 8 yd (the pack converging on
#     the walk back): the tank walks ahead of the pack, and a cone aimed ahead tags under one new creature per two casts.
#     Spinning Crane Kick is a 1.5 s channel, and every other row waits for it: it is not begun at 70% health or less.
# Paralysis 115078 with Pressure Points 450432 on an enraged enemy: it removes the enrage (the incapacitate ends at the next
# damage).
include _kits/soothe_enrage_talent.dsl 115078 450432
when in_combat and pull_gather == 1 and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15, 1) >= 1 and ready(121253) -> cast 121253 enemy_cluster(8, 15, 1)
when in_combat and pull_gather == 1 and knows(121253) and power(3) >= 40 and charges(121253) >= 2 and enemy_cluster_count(8, 15) >= 2 and ready(121253) -> cast 121253 enemy_cluster(8, 15)
when in_combat and pull_gather == 1 and knows(322729) and power(3) >= 65 and self_hp_pct > 70 and enemies_in_front(8) >= 3 and ready(322729) -> cast 322729

# 6b2. Outside the gather too, Keg Smash first at the creatures the tank has not hit yet: a pack that ran at the tank turns on the
#     first member that damages it, and the rows below hold Keg Smash back for the Celestial Infusion filler.
when in_combat and pull_gather != 1 and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15, 1) >= 1 and ready(121253) -> cast 121253 enemy_cluster(8, 15, 1)
# 6c. Touch of Death 322109 ahead of the fillers: an enemy with less health than the monk's maximum is in reach for a second or
#     two, and the kill deals up to that maximum (the reference's 1.05M per hit, 0.41 a minute) against a Keg Smash's share of it.
#     The core marks a killable enemy with Touch of Death Notification 1221044: the victim, else one in melee reach. On an enemy
#     it does not kill it deals 35 percent of the monk's maximum health and spends the 180 s cooldown, so below 15 percent
#     health it goes out only on a creature with 20 times the monk's health, a boss.
#     `distance` counts whole yards edge to edge, rounded down: 0 (under 1 yd) is in melee reach for an enemy of any size.
when victim and knows(322109) and target_aura(1221044) and victim_hp < max_hp and ready(322109) -> cast 322109 victim
when victim and knows(322109) and ready(322109) and not target_aura(1221044) and first(nearby_enemies, distance <= 0 and has_aura(1221044)) -> cast 322109 first(nearby_enemies, distance <= 0 and has_aura(1221044))
when victim and knows(322109) and target_aura(1221044) and target_hp_pct <= 15 and victim_max_hp >= max_hp * 20 and ready(322109) -> cast 322109 victim

# 7. Tiger Palm 100780 spends Blackout Combo 228563 first: Keg Smash would otherwise take the empowerment (Blackout Combo
#    empowers the next Tiger Palm or Keg Smash), and the reference Brewmaster casts 46 of its 47 Tiger Palms right after a
#    Blackout Kick. Then Keg Smash 121253 on cooldown (40 Energy, 15 yd): the pack threat, Shuffle and the Brew cooldowns;
#    every Energy spender below keeps 40 Energy for it.
# Harmonic Surge 1271011 spends the Potential Energy 1270990 charges at the Tiger Palm's target and the enemies within 8 yd
# of it: the combo Tiger Palm goes to the creature in melee reach with the most others round it.
when victim and knows(100780) and has_aura(228563) and has_aura(1270990) and power(3) >= 25 and (pull_gather != 1 or enemies_in_front(8) >= 3) and enemy_cluster_count(8, 5) >= 3 and target_enemies_within(8) < 3 and ready(100780) -> cast 100780 enemy_cluster(8, 5)
when victim and knows(100780) and has_aura(228563) and power(3) >= 25 and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(100780) -> cast 100780 victim
# Blackout Kick 205523 when no Blackout Combo is up, ahead of Keg Smash (SimulationCraft:
# `blackout_kick,if=talent.blackout_combo.enabled&!buff.blackout_combo.up`): the reference Brewmaster's stand cycle is Keg
# Smash, Blackout Kick, Breath of Fire, Tiger Palm - one Blackout Kick and one combo Tiger Palm every 4.5 s.
when victim and knows(205523) and not has_aura(228563) and ready(205523) -> cast 205523 victim
# Breath of Fire 115181 ahead of Keg Smash (SimulationCraft's master_of_harmony list: `breath_of_fire` above `keg_smash`):
# Sal'salabim's Strength 383697 resets it on every Keg Smash, and it ignites the next Keg Smash (the 12.1 class set 2pc,
# Fiery Shrapnel 1301619 and the 4pc's Aflame 1301418). The reference Brewmaster's stand cycle is Keg Smash, Blackout
# Kick or Breath of Fire, the other, Tiger Palm: 11.4 Keg Smashes and 10.2 Breaths of Fire per minute. With Keg Smash's
# charges given back by every Empty Barrel (Bring Me Another 1265138), a Keg Smash row above it cast Keg Smash after Keg
# Smash and left Breath of Fire behind.
when in_combat and knows(115181) and enemies_within(8) >= 1 and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(115181) -> cast 115181
# Keg Smash strikes its target and the enemies within 8 yd of it: the creature within its 15 yd with the most others round
# it, else the victim.
# Keg Smash yields its global cooldown to the Celestial Infusion filler (section 9) whenever that row would cast: with
# Keg Smash's charges given back by every Empty Barrel the Keg Smash rows always had a cast ready, the filler row below
# them was never reached: fewer absorb shields and fewer Potential Energy charges.
when victim and knows(121253) and power(3) >= 40 and enemy_cluster_count(8, 15) >= 2 and (not knows(1241059) or not has_aura(450508) or not ready(1241059) or has_aura(1241059) or has_aura(450711) or self_aura_amount_hp_pct(450508, 4) < 10 or pull_gather == 1) and (pull_gather != 1 or charges(121253) >= 2) and ready(121253) -> cast 121253 enemy_cluster(8, 15)
when victim and knows(121253) and power(3) >= 40 and (not knows(1241059) or not has_aura(450508) or not ready(1241059) or has_aura(1241059) or has_aura(450711) or self_aura_amount_hp_pct(450508, 4) < 10 or pull_gather == 1) and (pull_gather != 1 or charges(121253) >= 2) and ready(121253) -> cast 121253 victim

# 8. Blackout Kick 205523 (no Energy); Breath of Fire is in section 7 above Keg Smash, and the Tiger Palm that spends its
#    Blackout Combo is in section 7. In the gather's walk Breath of Fire waits for 3 creatures in its front cone (section 6b).
when victim and knows(205523) and ready(205523) -> cast 205523 victim

# 9. Exploding Keg 325153 on every enemy count: it also readies Keg Smash (guide, SimulationCraft; 98 percent of ranked raid
#    Brewmasters take it). Rushing Jade Wind 116847 whenever it is down. Expel Harm 322101 (15 Energy) above the Keg Smash
#    reserve: ranked Brewmasters press it about every two minutes, at 43 to 76 percent health with four or five Healing
#    Spheres on the ground, which it takes all (224863 counts them); without spheres on a badly hurt monk only. In the
#    gather's walk it waits for 35% health.
when in_combat and knows(325153) and enemies_within(8) >= 1 and pull_gather != 1 and ready(325153) -> cast_at 325153 at victim
when in_combat and knows(116847) and not has_aura(116847) and enemies_within(8) >= 1 and ready(116847) -> cast 116847
when in_combat and knows(322101) and (self_hp_pct <= 50 or (self_hp_pct <= 75 and aura_stacks(224863) >= 4)) and (pull_gather != 1 or self_hp_pct <= 35) and (power(3) >= 55 or not knows(121253)) and ready(322101) -> cast 322101
# Celestial Infusion as the Master of Harmony filler (see section 4): a pool of 10 percent of maximum health or more. The
# reference Brewmaster casts it every 10-40 s (nine casts in 236 s) and each draw spends 100-560 thousand vitality, 7-38
# percent of its maximum health; a 30 percent floor left a 32 s boss pull with one cast at 28 s.
when in_combat and victim and target_distance <= 8 and knows(1241059) and has_aura(450508) and not has_aura(450711) and self_aura_amount_hp_pct(450508, 4) >= 10 and attackers >= 1 and pull_gather != 1 and not has_aura(1241059) and (tank_hit_ms(90) <= 5000 or tank_hit_ms(90) >= 25000 or charges(1241059) >= 2 or self_hp_pct <= 40) and ready(1241059) -> cast 1241059

# 10. Chi Burst 123986 on its cooldown (SimulationCraft's `chi_burst`; the reference Brewmaster casts it every 33 s inside its
#     stands).
when victim and knows(123986) and ready(123986) -> cast 123986 victim

# 11. Filler with spare Energy (25 above the Keg Smash reserve). Before Keg Smash is bought Spinning Crane Kick 322729 is
#     the pack filler at 3+. With Keg Smash the filler is Tiger Palm 100780 at any pack size: it spends the Potential Energy
#     charges on Harmonic Surge 1271011 at its target and the enemies round it, the Master of Harmony's largest damage
#     source; the reference Brewmaster casts no Spinning Crane Kick at 7 or more targets (0.24 per minute over its run)
#     where ours cast 6.7 per minute in place of Tiger Palm. The filler Tiger Palm spends the Energy above the Keg Smash
#     reserve (SimulationCraft: `tiger_palm,if=energy>50-energy.regen*2`; each Tiger Palm takes 1 s off the brews): the
#     reference casts 46 of its 47 Tiger Palms on a Blackout Combo (section 8) and lands 91 percent of them with the
#     Counterstrike charge 383800.
when in_combat and knows(322729) and not knows(121253) and power(3) >= 25 and enemies_within(8) >= 3 and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(322729) -> cast 322729
when victim and knows(100780) and ((knows(121253) and power(3) >= 65) or (not knows(121253) and power(3) >= 25)) and (pull_gather != 1 or enemies_in_front(8) >= 3) and ready(100780) -> cast 100780 victim

# 15. Swing.
when in_combat -> start_attack victim else current_target
