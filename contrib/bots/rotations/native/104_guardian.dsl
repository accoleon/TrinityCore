strategy native
spec 104
comment tank template (_templates/tank.dsl): Midnight 12.1.5 guides + SimulationCraft midnight APL
hold_tank_swing 0
out_of_melee_rotation 1

# Hand-maintained: this file is the source (there is no importer). It follows `_templates/tank.dsl`'s
# section order. Rage is stored x10: `power(1) >= 400` is 40 Rage.

include _shared/recovery.dsl
include _shared/racials.dsl
# The shared trinket and potion rows, the trinket kept for Incarnation 102558 unless that is more than a minute away: the logged Guardians
# use Voracious Heart of Ula'tek in the same instant as each Incarnation, never alone.
when in_combat and carries(damage_potion) > 0 and not potion_waits_for_lust and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) and (role != healer or not keystone_running or encounter_in_progress or party_lost_pct >= 120) -> use_item damage_potion
when in_combat and (not knows(102558) or has_aura(102558) or cd_remaining(102558) > 60000) and ((role != healer and not burst_waits_for_stand and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4))))) or (role == healer and ((boss_fight and (not keystone_running or (raid_damage_ms >= 2500 and raid_damage_ms <= 8000 and not trinket_held))) or (is_in_instance and group_members <= 5 and not (keystone_running and encounter_in_progress) and (count(party_members, alive and role != tank and projected_loss_pct(5000) >= 35) >= 2 or (stand_ms > 0 and pack_stacked(8, 70)) or (stand_ms == 0 and not keystone_running and pull_gather == 0 and count(party_members, alive and hp_pct <= 80) >= 2 and count(party_members, alive and projected_hp_pct < 70) >= 1)))))) -> use_trinket
include _shared/leaving_druid.dsl

# 1. Form and buff: Mark of the Wild 1126 out of combat, in any form; Bear Form 5487 in combat and in
#    an instance (Bear Form and Mangle are learned at 8, before the spec).
when not in_combat and knows(1126) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1126)) and ready(1126) -> cast 1126 self
# Heart of the Wild 1261867 in Cat Form 768 is an empowered Feral Frenzy 1261868: one global cooldown in Cat Form, then the bear again.
# It is off the global cooldown, so it follows Cat Form at once; Cat Form ends the Ironfur stacks, so it is for a single enemy, never for a
# pack, and waits for high health, spent Rage, no large hit on the way (a boss's blow at its tank lands later than the bear is back), and Thrash and Mangle recharging. It is never used while a gather is
# on the way (`pull_gather`) or stands (`stand_ms`).
when in_combat and victim and knows(1261867) and has_aura(768) and ready(1261867) and target_distance <= 5 -> cast 1261867 victim
when in_combat and victim and knows(1261867) and knows(5487) and has_aura(5487) and ready(1261867) and target_distance <= 5 and pull_gather == 0 and stand_ms == 0 and attackers <= 1 and enemies_within(10) <= 1 and self_hp_pct >= 85 and not self_deadly and projected_loss_pct(2500) < 25 and (tank_hit_ms(30) < 0 or tank_hit_ms(30) > 4000) and power(1) < 400 and not has_aura(1308176) and not ready(77758) and not ready(33917) and last_cast_spell_id != 5487 and ready(768) -> cast 768
when (in_combat or is_in_instance) and knows(5487) and not has_aura(5487) and ready(5487) -> cast 5487

# 2. Taunts: own target, off target (Growl 6795 is the class taunt).
include _kits/taunt_loose.dsl
include _kits/taunt_peel.dsl

# 3. Interrupt: Skull Bash 106839 (charges in from 13 yd).
include _kits/kick_pvp.dsl 106839 13
# The controller's dispel order (BotDispelPlan) names Remove Corruption 2782 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 2782

# The wall on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold wall below.
# On a gather Barkskin answers it first, and Survival Instincts only once health is lost: the logged Guardians keep that one through
# their gathers. Its second charge is kept for the threshold below.
when in_combat and knows(61336) and self_deadly and ((pull_gather == 0 and stand_ms == 0) or (self_hp_pct <= 50 and charges(61336) >= 2 and not ready(22812))) and not has_aura(22812) and not has_aura(61336) and ready(61336) -> cast 61336
when in_combat and knows(22812) and self_deadly and (pull_gather != 1 or attackers >= 12 or self_hp_pct <= 60) and not has_aura(61336) and not has_aura(22812) and ready(22812) -> cast 22812 self
# 4. Defensives: Survival Instincts 61336 never on top of Barkskin 22812; Barkskin on a pack or when hurt, on the gather walk
#    once twelve enemies follow (the logged Guardians of this season's keys press it as their last packs are drawn, so that it lasts into the stand);
#    Frenzied Regeneration 22842 (10 Rage) once the bear has lost a quarter of its health: a healed raid tank seldom
#    falls to 60 percent, and retail Guardians cast it 1-14 times a Twin Fangs kill.
when in_combat and knows(61336) and self_hp_pct <= 35 and not has_aura(22812) and not has_aura(61336) and ready(61336) -> cast 61336
when in_combat and knows(22812) and ((attackers >= 2 and pull_gather != 1) or attackers >= 12 or self_hp_pct <= 60 or (pull_gather != 1 and self_hp_pct <= 70)) and ready(22812) -> cast 22812 self
# Survival Instincts between two Barkskins on a pack: its second charge covers the stretch in which Barkskin is spent and recharges, while the
# pack's combined damage still shows on the bear's health or its projection. The last charge is the answer of the rows above.
when in_combat and knows(61336) and pull_gather != 1 and attackers >= 5 and charges(61336) >= 2 and not has_aura(22812) and not has_aura(61336) and not ready(22812) and (self_hp_pct <= 65 or projected_loss_pct(4000) >= 40) and ready(61336) -> cast 61336
# Inside Berserk 50334 or Incarnation 102558 it has no recharge time, and each cast takes a global cooldown from Thrash and Mangle, which
# recharge twice as fast there: above 65 percent it only fills a free global cooldown (section 11).
when in_combat and knows(22842) and (self_hp_pct <= 65 or (self_hp_pct <= 75 and not has_aura(102558) and not has_aura(50334))) and affordable(22842) and not has_aura(22842) and ready(22842) -> cast 22842
# With Natural Resilience 1278789 a tick above full health becomes an absorb: at full health it is used before the second charge is wasted.
# Not on the gather walk: both charges are kept for the stand.
when in_combat and knows(22842) and knows(1278789) and attackers >= 1 and pull_gather != 1 and charges(22842) >= 2 and not has_aura(102558) and not has_aura(50334) and affordable(22842) and not has_aura(22842) and ready(22842) -> cast 22842

# 5. Active mitigation: Ironfur 192081 (40 Rage) is the Rage spender while hit: its applications stack, so every
#    40 Rage goes into another one. Maul 6807 leads it only under Dream Conduit 1308176 with no guardian spirit (Answered Calling 1308647) out:
#    that Maul awakens the spirit, so above half health Ironfur leaves the Rage to it.
when victim and knows(6807) and has_aura(1308176) and not has_aura(1308647) and ready(6807) and affordable(6807) -> cast 6807 victim
when in_combat and knows(192081) and (attackers >= 1 or enemies_within(8) >= 1) and (not has_aura(1308176) or has_aura(1308647) or self_hp_pct <= 50) and ready(192081) and affordable(192081) -> cast 192081
# Soothe 2908 on an enraged enemy (Bear Form lifts its form restriction): it removes the enrage (Mother's Wrath 1238053 gives a Territorial Matriarch 50 percent damage
# a stack).
include _kits/soothe_enrage.dsl 2908

# 5b. In the stand, before the short cooldowns: a creature no strike of the bear holds yet turns on the first member that damages it. Moonfire on
#     one that runs in or stands off keeps Thrash for the moment the pack is in its reach.
when in_combat and pull_gather != 1 and knows(77758) and unstruck_enemy(0, 8) and ready(77758) -> cast 77758
when in_combat and pull_gather != 1 and knows(8921) and unstruck_enemy(8, 40) and ready(8921) -> cast 8921 unstruck_enemy(8, 40)

# 6. Short cooldowns: Wild Guardian 1269658, Berserk 50334 / Incarnation 102558, Lunar Beam 204066, none of them on the gather walk.
# While 1269616 is up the Incarnation button is Wild Guardian 1269658 (the core casts the override; it is never learned): used at once.
when in_combat and knows(102558) and has_aura(1269616) and ready(102558) -> cast 102558
# Inside an instance Berserk and Incarnation are held for the next boss while its pull comes within their cooldown (`boss_reserve`) unless the bear is in danger; outside an instance they are used as before.
# Ursoc's Guidance 393414 takes seconds off that cooldown for the Rage spent, so with it both go out on cooldown on three enemies or more and are kept only for a boss about to
# be pulled (`boss_near`). Out of danger they follow a Thrash: they shorten the cooldown it has just begun.
# None of them is spent on the gather walk (`pull_gather` 1) above 40 percent health. At the stand of a gather (`stand_ms`) with five enemies or more Incarnation or Berserk is cast
# whatever comes next, as the logged Guardians cast it within a second of theirs, right after Lunar Beam.
# In a keystone run Incarnation is for the stands and the bosses alone, where the logged Guardians press it: Thrash recharges twice as fast on the whole pack
# there, and a use on the way to a stand is not back for it.
when in_combat and pull_gather != 1 and knows(204066) and enemies_within(8) >= 1 and ready(204066) -> cast 204066
when in_combat and knows(50334) and not knows(102558) and enemies_within(8) >= 1 and ready(50334) and ((self_deadly and pull_gather != 1) or self_hp_pct <= 40 or ((not knows(77758) or not ready(77758)) and pull_gather != 1 and ((stand_ms > 0 and attackers >= 5) or (knows(393414) and attackers >= 3 and not boss_near(50334)) or not boss_reserve(50334)))) -> cast 50334
when in_combat and knows(102558) and enemies_within(8) >= 1 and ready(102558) and ((self_deadly and pull_gather != 1) or self_hp_pct <= 40 or ((not knows(77758) or not ready(77758)) and pull_gather != 1 and ((stand_ms > 0 and attackers >= 5) or (keystone_running and encounter_in_progress) or (not keystone_running and ((knows(393414) and attackers >= 3 and not boss_near(102558)) or not boss_reserve(102558)))))) -> cast 102558

# 6b. The gather walk (`pull_gather` 1): Moonfire on every creature of the pack without the bear's threat, one a global cooldown at up to 40 yd, Thrash
#     as soon as some follow within 8 yd (logged Guardians on their first gather: 4 to 11 Moonfires, 1 to 5 Thrashes, Ironfur with every 40 Rage).
when in_combat and pull_gather == 1 and knows(8921) and enemy_cluster_count(8, 40, 1) >= 1 and ready(8921) -> cast 8921 enemy_cluster(8, 40, 1)
when in_combat and pull_gather == 1 and knows(77758) and enemies_within(8) >= 1 and ready(77758) -> cast 77758

# 7. Ranged opener: Moonfire 8921 (debuff 164812) on a mob out of melee.
when victim and knows(8921) and target_distance > 8 and not target_aura(164812) and ready(8921) -> cast 8921 victim

# 8. AoE threat on a pack: Thrash 77758, Swipe 213764 at 3+ enemies unless Lunar Calling 429523 makes Moonfire the filler.
include _kits/aoe_combat.dsl 77758 8 3
when in_combat and knows(213764) and not knows(429523) and enemies_within(8) >= 3 and not ready(77758) and ready(213764) -> cast 213764

# 9. Upkeep: the Thrash bleed 192090 to 3 stacks and refreshed; Moonfire's debuff 164812.
when victim and knows(77758) and enemies_within(8) >= 1 and (target_aura_stacks(192090) < 3 or target_aura_remaining(192090) <= 3000) and ready(77758) -> cast 77758
when victim and knows(8921) and not target_aura(164812) and ready(8921) -> cast 8921 victim

# 10. Procs: Gore 93622 resets Mangle.
when victim and knows(33917) and has_aura(93622) and ready(33917) -> cast 33917 victim

# 11. Core builders: Mangle 33917 and Thrash on cooldown, before a Moonfire of Galactic Guardian 213708. On three enemies or more Thrash leads
#     (section 8), below that Mangle once the bleed is up (section 9). Then Frenzied Regeneration in Berserk or Incarnation, then that Moonfire.
when victim and knows(33917) and ready(33917) -> cast 33917 victim
include _kits/aoe_combat.dsl 77758 8 1
when in_combat and knows(22842) and knows(1278789) and attackers >= 1 and (has_aura(102558) or has_aura(50334)) and affordable(22842) and not has_aura(22842) and ready(22842) -> cast 22842
when victim and knows(8921) and has_aura(213708) and ready(8921) -> cast 8921 victim

# 12. Spender: Maul 6807 - only on the Rage cap (Ironfur takes the Rage in melee), or above 40 before Ironfur is bought.
when victim and knows(6807) and (power_pct(1) >= 90 or (power(1) >= 400 and not knows(192081))) and ready(6807) -> cast 6807 victim

# 14. Filler: with Lunar Calling 429523 (Elune's Chosen) and no Red Moon 1252871, Moonfire at any number of enemies, on one without the
#     debuff first (the logged +24 player casts 14 a minute and no Swipe); with Lunation 429539 Moonfire below 3 enemies; Swipe otherwise.
when in_combat and knows(8921) and knows(429523) and not knows(1252871) and enemy_without_my_aura(164812) and ready(8921) -> cast 8921 enemy_without_my_aura(164812)
when victim and knows(8921) and knows(429523) and not knows(1252871) and ready(8921) -> cast 8921 victim
when victim and knows(8921) and knows(429539) and not knows(1252871) and enemies_within(8) < 3 and ready(8921) -> cast 8921 victim
include _kits/aoe_combat.dsl 213764 8 1

# 15. Swing.
when in_combat -> start_attack victim else current_target
