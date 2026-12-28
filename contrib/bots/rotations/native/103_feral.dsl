strategy native
spec 103
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/leaving_druid.dsl
# Entering the form again ends a root: at once, the form costs a global cooldown only.
when in_combat and self_rooted and knows(768) and own_aura_up(768) and ready(768) -> cast 768
when in_combat and self_rooted and knows(5487) and has_aura(5487) and ready(5487) -> cast 5487 self

# step 0: 106839 Skull Bash
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
include _kits/taunt_peel.dsl
include _kits/kick.dsl 106839 26
# The controller's dispel order (BotDispelPlan) names Remove Corruption 2782 when the party's healer cannot take the application. It
# leaves the global cooldown before a hit on the whole party (`party_hit_ms(60)`) to the Bear Form row below.
when assigned_dispel_spell == 2782 and ready(2782) and not (group_members < 10 and ready(5487) and not has_aura(22812) and not has_aura(61336) and party_hit_ms(60) >= 1 and party_hit_ms(60) <= 2600) -> cast 2782 assigned_dispel_target
# The hits the Bear Form rows below answer get Barkskin 22812 first, and Survival Instincts 61336 where the hit would take most of the
# druid's health or leave next to nothing: neither costs a global cooldown nor Cat Form, where Bear Form costs its own and the way back. The
# form answers what comes while both recover or are kept for another hit (`defensive_held`, the guard plan).
when in_combat and knows(22812) and ready(22812) and group_members < 10 and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and (projected_loss_pct(1400) >= 80 or (projected_loss_pct(1400) >= 20 and self_hp_pct - projected_loss_pct(1400) <= 35 and projected_hp_pct <= 35 and (party_hit_ms(60) < 0 or party_hit_ms(60) > 3000)) or (encounter_in_progress and self_hp_pct <= 65 and projected_loss_pct(2500) >= 20 and projected_hp_pct <= 10 and (party_hit_ms(60) < 0 or party_hit_ms(60) > 3000))) and not defensive_held -> cast 22812 self
when in_combat and knows(61336) and ready(61336) and group_members < 10 and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and (projected_loss_pct(1400) >= 80 or (projected_loss_pct(1400) >= 20 and projected_hp_pct <= 10 and (party_hit_ms(60) < 0 or party_hit_ms(60) > 3000)) or (encounter_in_progress and self_hp_pct <= 65 and projected_loss_pct(2500) >= 20 and projected_hp_pct <= 10 and (party_hit_ms(60) < 0 or party_hit_ms(60) > 3000))) and not defensive_held -> cast 61336
# Bear Form 5487 (a quarter more maximum and current health) just before a hit that would take most of the druid's health with no
# defensive standing (Nalorakk's Echoing Maul mark, an Overwhelming Onslaught): the Cat Form row brings it back on the next global
# cooldown, after the hit. The reference Feral (Rq8vjW6TXLaMwYPA#1, +24) shifts 0.9 to 1.4 s before the hit at 6 of its 7 marks.
when in_combat and knows(5487) and ready(5487) and group_members < 10 and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and projected_loss_pct(1400) >= 80 -> cast 5487 self
# A mark on the druid itself is known to land: it takes Bear Form two seconds ahead, more than one global cooldown, so a Shred pressed
# before does not run past the hit.
when in_combat and knows(5487) and ready(5487) and group_members < 10 and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and marked_hit_pct(2000) >= 60 -> cast 5487 self
# The same, with Frenzied Regeneration 22842 ready to follow it, on a hit that would leave the druid at 35 percent or less of its health
# (Spoiled Supplies' throws), ahead of the defensives, which are kept for the hits on the whole party (`party_hit_ms(60)`).
when in_combat and knows(5487) and ready(5487) and knows(22842) and ready(22842) and group_members < 10 and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and projected_loss_pct(1400) >= 20 and self_hp_pct - projected_loss_pct(1400) <= 35 and projected_hp_pct <= 35 and (party_hit_ms(60) < 0 or party_hit_ms(60) > 3000) -> cast 5487 self
# Without Frenzied Regeneration, spent on the hit before, the form alone answers a next throw that would kill: the quarter more health
# it gives is what a druid at half its health after the first throw lacks for the second, two seconds later.
when in_combat and knows(5487) and ready(5487) and group_members < 10 and encounter_in_progress and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and self_hp_pct <= 65 and projected_loss_pct(2500) >= 20 and projected_hp_pct <= 10 and (party_hit_ms(60) < 0 or party_hit_ms(60) > 3000) -> cast 5487 self
# Frenzied Regeneration in Bear Form at 40 percent health or less: it has one charge in 36 s, and one spent after a hit on the whole party
# is not back for the throws that follow it (The Hoardmonger: 21 s). It keeps healing in Cat Form, which the Fluid Form Rake or the Cat Form row takes on the global
# cooldown after it. Periodic damage that would leave a quarter of the health or less takes it at once: the +24 reference Feral
# (Rq8vjW6TXLaMwYPA#1) casts it as The Hoardmonger's fourth, fifth and sixth bellows land, in Bear Form, with no other defensive.
# While Barkskin or Survival Instincts stands, a next hit on the whole party within 25 s (`raid_damage_ms`) keeps it for that hit,
# above a fifth of the druid's health: the reference answers the throws before those bellows with Barkskin or with nothing.
when (in_combat or (aura_loss_pct(0) > 0 and aura_lowest_pct <= 25)) and knows(22842) and ready(22842) and group_members < 10 and has_aura(5487) and (self_hp_pct <= 40 or aura_lowest_pct <= 25) and (raid_damage_ms < 0 or raid_damage_ms > 25000 or self_hp_pct <= 20 or not (has_aura(22812) or has_aura(61336))) and affordable(22842) -> cast 22842 self
# In Cat Form too with Empowered Shapeshifting 441689 (40 Energy), on a druid at half health whose next hit the Bear Form rows above and
# below do not answer: it has one charge in 36 s, which those rows need. The reference Ferals cast it 1 to 11 times a boss, mostly outside Bear Form.
# Under Barkskin or Survival Instincts no Bear Form follows, so it does not wait for a hit on its way there.
# Periodic damage that would leave a quarter of the health or less takes it at once here too, and it is kept for the whole party's hit as above.
when (in_combat or (aura_loss_pct(0) > 0 and aura_lowest_pct <= 25)) and knows(441689) and knows(22842) and ready(22842) and group_members < 10 and has_aura(768) and not has_aura(22842) and (self_hp_pct <= 50 or aura_lowest_pct <= 25) and (projected_loss_pct(1400) < 20 or aura_lowest_pct <= 25 or has_aura(22812) or has_aura(61336)) and (party_hit_ms(60) < 0 or party_hit_ms(60) > 1400) and (raid_damage_ms < 0 or raid_damage_ms > 25000 or self_hp_pct <= 20 or not (has_aura(22812) or has_aura(61336))) and affordable(22842) -> cast 22842 self
# Soothe 2908 on an enraged enemy (Cat Form lifts its form restriction): Mother's Wrath 1238053 gives a Territorial Matriarch
# 50 percent damage a stack. The party's plan gives it to the Feral when no Rogue's Shiv 5938 or Brewmaster's Paralysis is free for the enemy.
include _kits/soothe_enrage.dsl 2908
# step 1: 22812 Barkskin
# Barkskin at the start of periodic damage that nobody will dispel and that would leave a quarter of the health or less at its end, but
# not while Frenzied Regeneration runs: it heals about 60 percent, which `aura_lowest_pct` does not count.
when knows(22812) and ready(22812) and (in_combat or aura_loss_pct(0) > 0) and group_members < 10 and not has_aura(22812) and not has_aura(61336) and not has_aura(22842) and aura_lowest_pct <= 25 and not defensive_held -> cast 22812 self
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 22812 10
include _kits/defend_hp.dsl 22812 10 35
# Survival Instincts 61336 on the bot's own deadly projection too (the +24 reference Feral, Rq8vjW6TXLaMwYPA#1, casts it at
# The Hoardmonger's second bellow, 49.9 s, when its Barkskin is still recovering from the first).
include _kits/defend_deadly.dsl 61336 10
# Survival Instincts 61336 on a hurt druid (the +24 reference Feral, Rq8vjW6TXLaMwYPA#1: 25 s into its first stand).
when in_combat and knows(61336) and ready(61336) and self_hp_pct <= 50 and not has_aura(61336) and not defensive_held -> cast 61336
# On a party-wide hit on its way that lands on the druid (projected to lose 20 percent within 3 s while two or more members
# other than the tank are projected to lose 20 percent within 4 s: Feast of Misery's ticks), in a party: Barkskin; Survival
# Instincts when the druid is projected to lose half its health within 4 s or stands at 60 percent or less. The reference
# Feral (Rq8vjW6TXLaMwYPA#1, +24) casts Barkskin at two of the four Feast of Misery casts (37.6 s, 134.4 s).
when in_combat and knows(22812) and ready(22812) and group_members < 10 and not has_aura(22812) and not has_aura(61336) and projected_loss_pct(3000) >= 20 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and not defensive_held -> cast 22812 self
when in_combat and knows(61336) and ready(61336) and group_members < 10 and not has_aura(61336) and not has_aura(22812) and (projected_loss_pct(4000) >= 50 or self_hp_pct <= 60) and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and not defensive_held -> cast 61336
# Bear Form 5487 just before a hit on the whole party that takes 60 percent or more of a member's health (`party_hit_ms(60)`: The
# Hoardmonger's Ravenous Bellow and Hearty Bellow) with none of the defensives above standing. The reference Feral
# (Rq8vjW6TXLaMwYPA#1, +24) stands in Bear Form at four of its six bellows, with Barkskin or Survival Instincts at the other two.
when in_combat and knows(5487) and ready(5487) and group_members < 10 and not has_aura(5487) and not has_aura(22812) and not has_aura(61336) and party_hit_ms(60) >= 1 and party_hit_ms(60) <= 1400 -> cast 5487 self
# Bear Form stays until that hit has landed: the next cast is chosen up to 400 ms before it goes out, so a Rake chosen while the hit is
# still half a second away would leave the form just before it. Frenzied Regeneration stands above.
when in_combat and group_members < 10 and has_aura(5487) and party_hit_ms(60) >= 1 and party_hit_ms(60) <= 1400 -> noop
# step 2: 1126 Mark of the Wild
when knows(1126) and self_level >= 9 and ready(1126) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1126)) and not weapon_imbued(1126) and not poison_class_up(1126) and not heal_not_needed(1126) and not dot_still_running(1126) -> cast 1126
# Heart of the Wild 1261867 outside a form: Wild Growth at 750 percent on five allies, on no global cooldown, every 2 minutes. The +24
# reference Feral (Rq8vjW6TXLaMwYPA#1) leaves Cat Form for it ten times in 27 minutes, and the Rake or Shred that follows brings
# it back (Fluid Form 449193). Here it waits for two hurt members; the form is left by the cast.
when knows(1261867) and ready(1261867) and in_combat and group_members >= 2 and group_members < 10 and not has_aura(102547) and not has_aura(5215) and count(party_members, alive and hp_pct <= 75 and distance <= 30) >= 2 -> cast 1261867 self
# Skull Bash 106839 back to the boss after a hit in Bear Form that knocked the druid away: its charge reaches 13 yd, it is on no global
# cooldown and Fluid Form brings Cat Form with it, where the Cat Form row costs a global cooldown and the walk back two to three
# seconds. The +24 reference Feral (Rq8vjW6TXLaMwYPA#1) does so 0.5 to 0.6 s after each of the four bellows it takes in Bear Form.
# Frenzied Regeneration goes first where it can be cast at once, else its Cat Form row follows. While the party's next raid damage is
# near, single hits (throws) come first and Bear Form stays on. With too few interrupts for the party's enemies Skull Bash stays an
# interrupt.
when knows(449193) and knows(106839) and ready(106839) and in_combat and victim and boss_fight and group_members < 10 and has_aura(5487) and target_distance > 5 and target_distance <= 13 and not interrupts_short and (raid_damage_ms < 0 or raid_damage_ms > 25000) and not (ready(22842) and (self_hp_pct <= 40 or aura_lowest_pct <= 25)) and projected_loss_pct(900) < 30 -> cast 106839 victim
# Fluid Form: Rake is cast from any form and shifts into Cat Form, which saves Cat Form's own global cooldown. Neither it nor Cat Form
# leaves Bear Form in the last second before the hit it was taken for. One that leaves the druid more than 35 percent of its health is no reason to stay:
# the ticks of a long area (Sentinel of Winter's cast at the whole party) would hold it there, with nothing to press, until the last one.
when knows(449193) and knows(1822) and ready(1822) and in_combat and victim and target_distance <= 5 and not own_aura_up(768) and affordable(1822) and not (has_aura(5487) and ((projected_loss_pct(900) >= 20 and self_hp_pct - projected_loss_pct(900) <= 35) or marked_hit_pct(2500) >= 1)) -> cast 1822 victim
# step 3: 768 Cat Form
when knows(768) and self_level >= 10 and ready(768) and in_combat and not own_aura_up(768) and not (has_aura(5487) and ((projected_loss_pct(900) >= 20 and self_hp_pct - projected_loss_pct(900) <= 35) or marked_hit_pct(2500) >= 1)) -> cast 768
# After a fight that ended in Bear Form the walk on is in Cat Form too: it runs a third faster, and the next fight opens with a strike.
when knows(768) and self_level >= 10 and ready(768) and not in_combat and has_aura(5487) and is_moving and is_in_instance -> cast 768
# Predatory Swiftness 69369 makes a Regrowth 8936 free, instant and castable in Cat Form: at once on a druid at 45 percent health or less,
# outside Incarnation/Berserk, whose global cooldowns belong to damage. The filler Regrowth stands above the builders.
when knows(8936) and ready(8936) and in_combat and has_aura(69369) and self_hp_pct <= 45 and not has_aura(102543) and not has_aura(106951) and not has_aura(5215) -> cast 8936 self
# step 4: 5217 Tiger's Fury (on cooldown; Killing Strikes makes the first one after entering combat give Ravage)
# Tiger's Fury and Incarnation wait for the chained gather's pack to stack (`pack_stacked(8, 60)`: 60 percent of the creatures
# fighting the party within 8 yd of the tank or of the target; both outlast the last arrivals), and in a small fight with a
# far larger stand seconds away (`burst_waits_for_stand`) for that stand: the reference
# Feral casts both 5.0 s into its first stand, into 17 creatures (Rq8vjW6TXLaMwYPA#1, +24).
# It waits for Incarnation/Berserk when that comes off cooldown within 10 s, so the two go out together (SimulationCraft:
# `tigers_fury,if=cooldown.bs_inc.remains<=1|cooldown.bs_inc.remains>10`).
# None of them, nor the potion and the trinket, goes out on the walk to the target: their seconds would run out on the way.
when knows(5217) and self_level >= 10 and ready(5217) and in_combat and victim and target_distance <= 10 and not (burst_waits_for_stand and (cd_remaining(102543) <= 1000 or (not knows(102543) and cd_remaining(106951) <= 1000))) and pack_stacked(8, 60) and not own_aura_up(5217) and (cd_remaining(102543) <= 1000 or cd_remaining(102543) > 10000) and (cd_remaining(106951) <= 1000 or cd_remaining(106951) > 10000) -> cast 5217
# step 5: 102543 Incarnation: Avatar of Ashamane (the talent that replaces Berserk), else 106951 Berserk, inside Tiger's Fury
# (SimulationCraft: `berserk,if=buff.tigers_fury.up`)
when knows(102543) and self_level >= 10 and ready(102543) and in_combat and victim and target_distance <= 10 and not burst_waits_for_stand and pack_stacked(8, 60) and (has_aura(5217) or not knows(5217)) and not own_aura_up(102543) -> cast 102543
when knows(106951) and not knows(102543) and self_level >= 10 and ready(106951) and in_combat and victim and target_distance <= 10 and not burst_waits_for_stand and pack_stacked(8, 60) and (has_aura(5217) or not knows(5217)) and not own_aura_up(106951) -> cast 106951
# The damage potion on the rule of `_shared/trinkets.dsl`, inside Incarnation/Berserk or the party's Bloodlust: every potion of the reference
# Feral goes out within ten seconds of an Incarnation.
when in_combat and victim and target_distance <= 10 and carries(damage_potion) > 0 and not potion_waits_for_lust and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) and (has_aura(102543) or has_aura(106951) or (not knows(102543) and not knows(106951)) or has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)) -> use_item damage_potion
# On-use trinkets on the damage dealer's rule of `_shared/trinkets.dsl`, inside Incarnation/Berserk; one that comes ready with more
# than 30 s left on that cooldown is used at once, and does not lose a use to the wait.
when in_combat and victim and target_distance <= 10 and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4)))) and (has_aura(102543) or has_aura(106951) or (cd_remaining(102543) > 30000) or (not knows(102543) and cd_remaining(106951) > 30000) or (not knows(102543) and not knows(106951))) -> use_trinket
# step 6: 1244258 Chomp
include _kits/buff.dsl 1244258 10
# Incarnation 252071 turns Prowl 5215 into 102547 (aura 332) and allows it once in combat: the Prowl spends 252071
# (spell_dru_incarnation_prowl). The reference casts it once per Incarnation and opens a Rake from stealth (Pouncing
# Strikes 390772; SimulationCraft `rake,if=buff.prowl.up|buff.shadowmeld.up`).
# Both rows stand ahead of Frantic Frenzy, and the Prowl waits until Rake can follow at once: any other ability or a melee swing
# ends the stealth, and the Rake then lands without its bonus.
when knows(5215) and in_combat and victim and has_aura(252071) and not has_aura(102547) and not has_aura(5215) and target_distance <= 5 and knows(1822) and ready(1822) and affordable(1822) -> cast 5215
# A night elf's Shadowmeld 58984 gives the same Rake every 2 minutes: 60 percent more damage on the strike and on the whole bleed, on two enemies
# with Double-Clawed Rake. The logged +24 night elf Feral uses it eleven times in 29 minutes, Rake 0.25 to 0.7 s after each, most onto a Rake with
# about a third of its time left, on bosses and in packs of up to 20. It waits, as Prowl does, until Rake can follow at once on a
# target that lives to take it, and gives way to Incarnation's Prowl.
when knows(58984) and in_combat and victim and ready(58984) and not has_aura(252071) and not has_aura(102547) and not has_aura(5215) and not is_moving and pull_gather != 1 and target_distance <= 5 and knows(1822) and ready(1822) and affordable(1822) and power(4) <= 4 and target_aura_remaining(155722) <= 7000 and target_hp_pct >= 50 -> cast 58984 self
when knows(1822) and in_combat and victim and (has_aura(102547) or has_aura(5215) or has_aura(58984)) and ready(1822) -> cast 1822 victim
# step 7: 274837 Feral Frenzy (5 combo points over its channel: cast at 2 or fewer, at 4 or fewer inside Incarnation/Berserk, as
# SimulationCraft's Feral list does).
# With the Frantic Frenzy talent the core casts this row as Frantic Frenzy 1243807 (a spell override), so it is held as the
# Frantic Frenzy row below is: for the stacked pack and a target in melee reach.
when knows(274837) and self_level >= 10 and ready(274837) and in_combat and victim and pack_stacked(8, 70) and target_distance <= 5 and (power(4) <= 2 or (power(4) <= 4 and (has_aura(102543) or has_aura(106951))) or (knows(1243807) and own_aura_up(5217) and target_enemies_within(8) >= 2)) and (target_enemies_within(8) < 3 or not knows(5217) or own_aura_up(5217) or cd_remaining(5217) > 10000) -> cast 274837 victim
# step 8: 1243807 Frantic Frenzy
# Frantic Frenzy waits for the chained gather's pack to stack (`pack_stacked(8, 70)`):
# its five strikes each claw every enemy within 8 yd of the struck one, so it goes on the collapsed pack at the stand (the
# +24 reference Feral, Rq8vjW6TXLaMwYPA#1: 219 hits a cast at its first stand), and only with its target in melee reach:
# the core takes the cast with no unit in range (its targets are a cone in front of the druid, else the cast target) and
# the strikes then miss a target 20-60 yd away (every i1903bw/i1903by stand cast: 0 hits).
# SimulationCraft's cooldown list casts it inside Tiger's Fury on two or more enemies, else at 2 combo points or fewer (its
# strikes award 5): the reference casts it 1.4 s after Tiger's Fury at its first stand, into 14 creatures.
# On three or more enemies it waits up to 10 s for Tiger's Fury, so that its strikes and bleeds land inside it.
when knows(1243807) and self_level >= 10 and ready(1243807) and in_combat and victim and pack_stacked(8, 70) and target_distance <= 5 and (power(4) <= 2 or (power(4) <= 4 and (has_aura(102543) or has_aura(106951))) or (own_aura_up(5217) and target_enemies_within(8) >= 2)) and (target_enemies_within(8) < 3 or not knows(5217) or own_aura_up(5217) or cd_remaining(5217) > 10000) -> cast 1243807 victim
# step 9: 391528 Convoke the Spirits inside Tiger's Fury and Incarnation/Berserk, right after a finisher (2 combo points or fewer: it gives its
# own) or in Tiger's Fury's last seconds; without them only with Ashamane's Guidance 391548 and the cooldown more than 45 s away
# (SimulationCraft `convoke_the_spirits`). It strikes the pack that stands round the druid.
when knows(391528) and self_level >= 48 and ready(391528) and in_combat and victim and target_distance <= 5 and pack_stacked(8, 60) and not burst_waits_for_stand and has_aura(5217) and (has_aura(102543) or has_aura(106951) or (not knows(102543) and not knows(106951)) or (knows(391548) and (cd_remaining(102543) > 45000 or (not knows(102543) and cd_remaining(106951) > 45000)))) and (power(4) <= 2 or self_aura_remaining(5217) <= 5000) -> cast 391528 victim
# The finishers wait for 5 combo points (power 4), as SimulationCraft's Feral list spends them; Ferocious Bite also goes
# under Apex Predator's Craving 391882 (a free bite at full damage). Ravage 441585 turns the Ferocious Bite cast into
# Ravage 441591. Two enemies in cleave range of the target (the twins of The Twin Fangs) make Primal Wrath the Rip: it
# puts Rip on every enemy within 10 yd. SimulationCraft's aoe_finisher recasts it when the target's Rip has under 6.5 s
# left outside Incarnation (the pandemic window inside it); not on `boss_missing_my_aura`, which at +24 takes every trash
# creature within 40 yd (20 times the druid's health) and recast Primal Wrath every 1-3 s on creatures out of its reach, and the +24 reference Feral (Rq8vjW6TXLaMwYPA#1)
# casts it every 8 s with bites between; three or more enemies within 8 yd without the druid's Rip also recast it when they
# outnumber the ripped ones there (one newcomer, or a few arriving at a ripped pack, does not spend the combo points). One target refreshes Rip inside its pandemic window (30% of 19.2 s at 5 combo points with Circle of
# Life and Death: 5.7 s), so the combo points go to Ferocious Bite in between.
# step 10: 22568 Ferocious Bite (Apex Predator's Craving)
when knows(22568) and self_level >= 7 and ready(22568) and in_combat and victim and has_aura(391882) -> cast 22568 victim
# step 11: 285381 Primal Wrath, held for the chained gather's pack to stack (`pack_stacked(8, 60)`) or three enemies round the druid (the stored guide: whenever Rip is missing; the reference: +5 s into 17
# creatures at its first stand, +7 s at route pull 10, none in the gather). It goes out when three or more, or half or more,
# of the enemies within its 10 yd (`nearby_enemies`) have no Rip of the druid's or one with 4.5 s or less left (the 5-point Primal Wrath Rip lasts
# 9.6 s with Circle of Life and Death; its pandemic carry is 2.9 s, and the extra margin keeps Rip, its Tear and the Apex
# Predator's Craving procs its ticks roll on every enemy); the other finishers go to Ferocious Bite, whose Rampant Ferocity
# strikes every enemy within 8 yd of the bite's target. SimulationCraft's aoe_finisher: `primal_wrath,target_if=min:remains` in the
# pandemic window, else `ferocious_bite` with Rampant Ferocity; the +24 reference (Rq8vjW6TXLaMwYPA#1) at 7+ targets casts
# Primal Wrath 7.5 times a minute and Ferocious Bite or Ravage 20 times, every 8-11 s between Primal Wraths. It strikes round the druid:
# with fewer than two enemies there (the pack still on its way, the druid out of its reach) it would spend the combo points on nobody.
when knows(285381) and self_level >= 10 and ready(285381) and victim and in_combat and (pack_stacked(8, 60) or count(nearby_enemies, hp_pct > 0) >= 3) and power(4) >= 5 and target_enemies_within(8) >= 2 and count(nearby_enemies, hp_pct > 0) >= 2 and (not keystone_running or target_enemies_within(8) >= 3 or count(nearby_enemies, not has_my_aura(1079, 4500)) >= 2) and (count(nearby_enemies, not has_my_aura(1079, 4500)) >= 3 or count(nearby_enemies, not has_my_aura(1079, 4500)) * 2 >= count(nearby_enemies, hp_pct > 0)) -> cast 285381 victim
# Two enemies in a keystone are what a pack left over, not twins that die together: Primal Wrath only while both are without Rip, else Rip
# on the target and bites, and Shred before Swipe (it deals a third more there, all of it on the target). The reference Ferals of the
# stored keystones cast Shred 33, Swipe 16 and Primal Wrath 5 of 100 abilities at two enemies.
# step 12: 1079 Rip (one target). A bleed keeps the Tiger's Fury it was applied under for its whole duration, so the refresh goes out inside
# Tiger's Fury, or outside it only when Rip would run out before the next one (SimulationCraft `rip`), or a ready Tiger's Fury is being held (its row stands above).
when knows(1079) and self_level >= 21 and ready(1079) and in_combat and victim and power(4) >= 5 and (target_enemies_within(8) < 2 or (keystone_running and target_enemies_within(8) == 2)) and target_aura_remaining(1079) <= 5700 and (not knows(5217) or own_aura_up(5217) or target_aura_remaining(1079) < cd_remaining(5217) or (ready(5217) and target_aura_remaining(1079) <= 1000)) -> cast 1079 victim
# step 13: 22568 Ferocious Bite at 50 Energy or more: its 25 Energy cost and the 25 extra Energy it consumes for up to 100%
# more damage (the reference Feral bites at a median of 106 Energy). Incarnation 102543 takes a quarter off both, so 38 Energy
# pays the full bite in it. The builders below need 4 combo points or fewer, so at 5 the druid pools Energy for the bite.
when knows(22568) and self_level >= 7 and ready(22568) and in_combat and victim and power(4) >= 5 and (power(3) >= 50 or (power(3) >= 38 and has_aura(102543))) -> cast 22568 victim
# No finisher went at 5 combo points and 60 Energy: every area finisher (Primal Wrath, Ravage, Ferocious Bite's Rampant Ferocity) is refused
# while it would reach a creature nobody has pulled. Rip on the target, else Shred, instead of a wait that lasts until the druid or
# that creature has moved.
when knows(1079) and self_level >= 21 and ready(1079) and in_combat and victim and target_distance <= 5 and power(4) >= 5 and power(3) >= 60 and target_aura_remaining(1079) <= 5700 -> cast 1079 victim
when knows(5221) and self_level >= 7 and ready(5221) and in_combat and victim and target_distance <= 5 and power(4) >= 5 and power(3) >= 60 -> cast 5221 victim
# The builders run below 5 combo points: Rake kept on the target and on every boss (its bleed 155722 refreshed at
# 4.5 s left), Swipe on two or more enemies in cleave range of the target (the retail Feral on The Twin Fangs builds
# with Swipe, 17 casts a minute, and Shreds 1.5 a minute), else Shred.
# In a pack a Rake counts for its bleed: on enemies with less than about a third of their health left (they die in some 12 s) one
# press deals less than a Swipe into seven or more, and with less than a fifth less than a Swipe into three to six. Inside
# Incarnation/Berserk every Swipe can turn the next Ferocious Bite into Ravage (Claw Rampage 441835), so it goes before Rake there
# (SimulationCraft's aoe_builder: `swipe_cat,if=hero_tree.druid_of_the_claw&buff.bs_inc.up` ahead of its Rake lines).
# On one target Sudden Ambush 1244483 (the next Shred or Rake strikes as from stealth) goes to Shred for a Druid of the Claw (SimulationCraft
# `shred,if=buff.sudden_ambush.up&hero_tree.druid_of_the_claw`).
when knows(5221) and knows(441835) and ready(5221) and in_combat and victim and target_distance <= 5 and power(4) <= 4 and has_aura(1244483) and target_enemies_within(8) < 2 -> cast 5221 victim
# In a pack Clearcasting 135700 goes to Swipe ahead of Rake, and Rake goes on up to five enemies (the stored guide's list for a Druid of the Claw).
when knows(213764) and self_level >= 10 and ready(213764) and victim and in_combat and power(4) <= 4 and has_aura(135700) and target_enemies_within(8) >= 3 and enemies_within(8) >= 3 -> cast 213764 victim
# step 14: 1822 Rake (target). Below three enemies it follows Rip's rule for Tiger's Fury, and goes out in its last two seconds in any case.
when knows(1822) and self_level >= 10 and ready(1822) and in_combat and victim and power(4) <= 4 and target_aura_remaining(155722) <= 4500 and (target_enemies_within(8) >= 3 or not knows(5217) or own_aura_up(5217) or target_aura_remaining(155722) <= 2000 or target_aura_remaining(155722) < cd_remaining(5217)) and (target_enemies_within(8) < 3 or (count(nearby_enemies, has_my_aura(155722, 4500)) < 5 and target_hp_pct >= 20 and (target_enemies_within(8) < 7 or target_hp_pct >= 35) and not (knows(441835) and (has_aura(102543) or has_aura(106951))))) -> cast 1822 victim
# step 15: 1822 Rake (another boss), not in a pack: at +24 `boss_missing_my_aura` takes any trash creature within 40 yd
when knows(1822) and self_level >= 10 and ready(1822) and in_combat and power(4) <= 4 and target_enemies_within(8) < 3 and boss_missing_my_aura(155722, 4500) -> cast 1822 boss_missing_my_aura(155722, 4500)
# Double-Clawed Rake 391700 in a pack (SimulationCraft aoe_builder `rake,target_if=refreshable` before Swipe, the +24
# reference Feral's Rake bleed on 20 enemies in 125 s): Rake the nearest enemy within 5 yd without the druid's Rake before Swipe,
# under the conditions above.
when knows(1822) and knows(391700) and self_level >= 10 and ready(1822) and in_combat and victim and power(4) <= 4 and target_enemies_within(8) >= 7 and not (knows(441835) and (has_aura(102543) or has_aura(106951))) and count(nearby_enemies, has_my_aura(155722, 4500)) < 5 and enemy_without_my_aura(155722, 5, 35) -> cast 1822 enemy_without_my_aura(155722, 5, 35)
when knows(1822) and knows(391700) and self_level >= 10 and ready(1822) and in_combat and victim and power(4) <= 4 and target_enemies_within(8) >= 2 and target_enemies_within(8) < 7 and (target_enemies_within(8) < 3 or not (knows(441835) and (has_aura(102543) or has_aura(106951)))) and count(nearby_enemies, has_my_aura(155722, 4500)) < 5 and enemy_without_my_aura(155722, 5, 20) -> cast 1822 enemy_without_my_aura(155722, 5, 20)
# Predatory Swiftness's free Regrowth fills a global cooldown the druid has no Energy for (no builder can be paid, or the finisher is still
# more than a second away) on the lowest hurt member: the reference Feral casts it at a median of 40 percent Energy.
when knows(8936) and ready(8936) and in_combat and has_aura(69369) and group_members < 10 and not has_aura(391882) and not has_aura(5215) and not has_aura(102547) and ((power(4) <= 4 and not affordable(5221)) or (power(4) >= 5 and power(3) < 30)) -> cast 8936 lowest_hp(party_members, alive and hp_pct <= 85 and distance <= 40)
# step 16: 1249752 Waiting for Energy
include _kits/buff.dsl 1249752 10
# step 17: 213764 Swipe (every enemy within 8 yd of the druid, so two of them there and not only round the target)
when knows(213764) and self_level >= 10 and ready(213764) and victim and in_combat and power(4) <= 4 and target_enemies_within(8) >= 2 and enemies_within(8) >= 2 and (not keystone_running or target_enemies_within(8) >= 3) -> cast 213764 victim
# step 18: 5221 Shred
when knows(5221) and self_level >= 5 and ready(5221) and in_combat and victim and power(4) <= 4 -> cast 5221 victim
