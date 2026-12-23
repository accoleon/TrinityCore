# A carried damage potion (Light's Potential, Potion of Recklessness: a 30 s stat buff on the potion category's 300 s
# cooldown, which the encounter's end resets) is drunk at the start of a boss fight, beside the opening major cooldowns and
# the raid's Bloodlust, and again when the cooldown is over in a longer fight. In a running keystone the guide's lust route
# pull (`lust route N`) is a potion pull too: the bot drinks with the party's Bloodlust-class haste up (the +24 reference
# party drinks on route pull 1 with its Bloodlust). In a chained gather with a guide stand every member drinks at the stand
# (`stand_ms`), not while the pull is drawn and brought back (`pull_gather` with no stand yet): the +24 reference party
# (Rq8vjW6TXLaMwYPA#1) drinks 1.7 to 5 s into its first stand, the tank Light's Potential at 2.3 s, the healer later.
# The potion is kept while the party has planned its Bloodlust for a fight the potion would not be back for
# (`potion_waits_for_lust`), and for a boss or a larger gather close ahead that is worth more than the creatures standing now.
# In a running keystone a healer's potion answers health being lost (`party_lost_pct`: 120 percent of a member's health in 5 s), out of
# an encounter boss's fight: the +19 to +25 reference healers drink it 19 to 34 s after a gather's first damage, at 126 to 211 percent
# in five of six.
# `use_item damage_potion` waits while the bot casts and falls through while the potion cools down or a damage potion's
# buff is up; a bot that carries none skips the rule.
when in_combat and carries(damage_potion) > 0 and not potion_waits_for_lust and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) and (role != healer or not keystone_running or encounter_in_progress or party_lost_pct >= 120) -> use_item damage_potion
#
# On-use trinkets: the first ready on-use effect of the bot's equipped trinkets, used on cooldown in a boss
# fight (`boss_fight`: the instance's encounter in progress, a boss victim, or outside a raid a victim with ten times the
# bot's health), and in a party of five or fewer inside an instance also against a pack: four or more enemies within
# 10 yards of the bot's victim (a ranged bot stands away from the pack, so the count is the victim's, not the bot's); a
# healer instead once the party's damage lands: at a guide stand once the pack stands stacked on the tank
# (`pack_stacked(8, 70)`: 70 percent of the creatures fighting the party within 8 yd of it; `pull_gather` is already 0 at
# the tank's stop; in a running keystone `pull_gather` drops to 0 between the packs of a chained gather, so the healer keeps
# the trinket for the stands there), elsewhere with no chained gather drawing or closing on the tank (`pull_gather` 0), two members at 80
# percent or less and one projected under 70 percent (the heal projection, bleeds included) - the Soulcoiler Ritual
# Vessel's party barriers, which the +24 reference Restoration (Rq8vjW6TXLaMwYPA#1) uses 5.2 s into its first stand,
# not while its tank gathers, and 0.45 times a minute. In a running keystone the healer's trinket waits for the stand even
# against a creature with ten times its health (`boss_fight` counts such trash outside a raid); against an encounter boss it
# goes out 2.5 to 8 s before a raid damage window lands (`raid_damage_ms`: not the one in the pull's opening), as 6 of 10 +24
# reference healers cast the Vessel at The Hoardmonger 42 to 47 s in, ahead of the second Ravenous Bellow: its five barriers
# go on 1.6 to 3.6 s after the use and last 20 s. The party's cooldown plan names the windows (`trinket_held`): the ones where the most
# members have no defensive of their own, as those healers leave the first, the fourth and the seventh to the members. A damage dealer or a tank in a
# chained gather with a guide stand keeps its trinket for the stand too (`pull_gather` with no `stand_ms` yet): the
# reference tank uses Voracious Heart of Ula'tek 1.2 s before its first stand, the Feral 5 s into it. A raid keeps its
# trinkets for the boss. On a trash fight's last creatures the trinket waits for the next stand (`burst_waits_for_stand`), as the
# major cooldowns it goes with do. `use_trinket` falls through when nothing is ready or an enemy-targeted effect's victim is out of
# its range or sight.
# The healer also uses it ahead of a party-wide hit in a party of five or fewer: two members other than the tank projected to
# lose 35 percent within 5 s (Feast of Misery's ticks from its predicted cast on; one Rotten Supplies hit takes 20 to 30). The
# vessel hands out one barrier at a time and each lasts 20 s, so it goes out before the first tick: the +24 reference
# (Rq8vjW6TXLaMwYPA#1) uses it 2.9 and 3.7 s before the first tick of two of its four Feasts.
# In a running keystone neither that clause nor the guide stand's spends the healer's trinket while an encounter boss's fight
# is in progress (`encounter_in_progress`): there the raid damage window alone decides, so the trinket is not spent on the
# pull's other damage ahead of the window.
when in_combat and ((role != healer and not burst_waits_for_stand and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4))))) or (role == healer and ((boss_fight and (not keystone_running or (raid_damage_ms >= 2500 and raid_damage_ms <= 8000 and not trinket_held))) or (is_in_instance and group_members <= 5 and not (keystone_running and encounter_in_progress) and (count(party_members, alive and role != tank and projected_loss_pct(5000) >= 35) >= 2 or (stand_ms > 0 and pack_stacked(8, 70)) or (stand_ms == 0 and not keystone_running and pull_gather == 0 and count(party_members, alive and hp_pct <= 80) >= 2 and count(party_members, alive and projected_hp_pct < 70) >= 1)))))) -> use_trinket
