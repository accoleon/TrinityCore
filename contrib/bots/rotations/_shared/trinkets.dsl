# A carried damage potion (Light's Potential, Potion of Recklessness: a 30 s stat buff on the potion category's 300 s
# cooldown, which the encounter's end resets) is drunk at the start of a boss fight, beside the opening major cooldowns and
# the raid's Bloodlust, and again when the cooldown is over in a longer fight. In a running keystone the guide's lust route
# pull (`lust route N`) is a potion pull too: the bot drinks with the party's Bloodlust-class haste up (the +24 reference
# party drinks on route pull 1 with its Bloodlust). In a chained gather with a guide stand every member drinks at the stand
# (`stand_ms`), not while the pull is drawn and brought back (`pull_gather` with no stand yet): the +24 reference party
# (Rq8vjW6TXLaMwYPA#1) drinks 1.7 to 5 s into its first stand, the tank Light's Potential at 2.3 s, the healer later.
# `use_item damage_potion` waits while the bot casts and falls through while the potion cools down or its aura is up; a bot
# that carries none skips the rule.
when in_combat and carries(damage_potion) > 0 and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) -> use_item damage_potion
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
# against a creature with ten times its health (`boss_fight` counts such trash outside a raid). A damage dealer or a tank in a
# chained gather with a guide stand keeps its trinket for the stand too (`pull_gather` with no `stand_ms` yet): the
# reference tank uses Voracious Heart of Ula'tek 1.2 s before its first stand, the Feral 5 s into it. A raid keeps its
# trinkets for the boss. `use_trinket` falls through when nothing is ready or an enemy-targeted effect's victim is out of
# its range or sight.
when in_combat and ((role != healer and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4))))) or (role == healer and ((boss_fight and not keystone_running) or (is_in_instance and group_members <= 5 and ((stand_ms > 0 and pack_stacked(8, 70)) or (stand_ms == 0 and not keystone_running and pull_gather == 0 and count(party_members, alive and hp_pct <= 80) >= 2 and count(party_members, alive and projected_hp_pct < 70) >= 1)))))) -> use_trinket
