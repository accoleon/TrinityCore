# A carried damage potion (Light's Potential, Potion of Recklessness: a 30 s stat buff on the potion category's 300 s
# cooldown, which the encounter's end resets) is drunk at the start of a boss fight, beside the opening major cooldowns and
# the raid's Bloodlust, and again when the cooldown is over in a longer fight. In a running keystone the guide's lust route
# pull (`lust route N`) is a potion pull too: the bot drinks with the party's Bloodlust-class haste up (the +24 reference
# party drinks on route pull 1 with its Bloodlust). `use_item damage_potion` waits while the bot casts and falls through
# while the potion cools down or its aura is up; a bot that carries none skips the rule.
when in_combat and carries(damage_potion) > 0 and (boss_fight or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) -> use_item damage_potion
#
# On-use trinkets: the first ready on-use effect of the bot's equipped trinkets, used on cooldown in a boss
# fight (`boss_fight`: the instance's encounter in progress, a boss victim, or outside a raid a victim with ten times the
# bot's health), and in a party of five or fewer inside an instance also against a pack: four or more enemies within
# 10 yards of the bot's victim (a ranged bot or a healer stands away from the pack, so the count is the victim's, not the
# bot's), or for a healer a party member under 80 percent with another projected under 70 percent within 2 s (the
# Soulcoiler Ritual Vessel's party barriers: the +24 reference Restoration uses it 0.45 times a minute). A raid keeps its
# trinkets for the boss. `use_trinket` falls through when nothing is ready or an enemy-targeted effect's victim is out of
# its range or sight.
when in_combat and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4) or (role == healer and count(party_members, hp_pct <= 80) >= 1 and count(party_members, hp_pct - incoming_pct(2000) < 70) >= 1)))) -> use_trinket
