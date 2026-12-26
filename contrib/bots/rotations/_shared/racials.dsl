# The racial abilities, spliced into every spec row after `_shared/recovery.dsl`. All of them are off the global cooldown, so each goes
# beside the row's own next cast. Thresholds come from the +24 Den of Nalorakk logs.
#
# Dwarf: Stoneform 20594 (Poison, Disease, Curse, Magic and Bleed effects off the dwarf, 10 percent less physical damage for 8 s, 120 s
# cooldown). As a cure it is the controller's order (`BotDispelPlan`): given when no healer's cure is left for a grave aura on the dwarf, or
# when the aura is a bleed, which no healer's cure takes.
when assigned_dispel_spell == 20594 and ready(20594) -> cast 20594 assigned_dispel_target
# Outside an instance no controller plans: against periodic damage that takes a fifth of the health at half health or less.
when not is_in_instance and in_combat and knows(20594) and ready(20594) and self_hp_pct <= 50 and aura_loss_pct(0) >= 20 -> cast 20594 self
# As a physical defensive only with nothing grave left to cure: a hurt tank under heavy swings, or a member an enemy has already aimed a
# large physical hit at.
when in_combat and is_in_instance and knows(20594) and ready(20594) and assigned_dispel_spell == 0 and aura_loss_pct(0) < 20 and role == tank and self_hp_pct <= 70 and physical_loss_pct(3000) >= 40 -> cast 20594 self
when in_combat and is_in_instance and knows(20594) and ready(20594) and assigned_dispel_spell == 0 and aura_loss_pct(0) < 20 and marked_physical_pct(1500) >= 40 -> cast 20594 self
#
# Night Elf: Shadowmeld 58984 (120 s cooldown) ends an enemy's channel on the night elf and its casts at it, and takes its threat away until
# it breaks. The Arms Warriors of three runs press it 0.4 to 1.6 s into Feast of Misery, whose four or five ticks then strike everyone but
# them. Never a tank: the pack would turn to the party. Never a Feral (Tiger's Fury 5217): its own row keeps the cooldown for a Rake from stealth.
when in_combat and knows(58984) and not knows(5217) and ready(58984) and role != tank and group_members >= 2 and hostile_channel_ms >= 2000 -> cast 58984 self
# A damage dealer or healer a creature has turned to, in a party with a living tank, about to lose a quarter of its health to swings: the
# creature goes back to the tank (a Havoc Demon Hunter struck by a Thornclaw Gatherer). A step breaks the meld and gives the threat back.
when in_combat and is_in_instance and knows(58984) and not knows(5217) and ready(58984) and not is_moving and role != tank and group_members >= 2 and group_members < 10 and attackers >= 1 and physical_loss_pct(2000) >= 25 and any(party_members, alive and role == tank) -> cast 58984 self
#
# Orc: Blood Fury (33697 Attack Power and Intellect, 20572 Attack Power, 33702 Intellect; 15 s, 120 s cooldown); Troll: Berserking 26297 (10
# percent Haste for 12 s, 180 s cooldown). In a party at a guide stand, in an encounter boss's fight and against a pack of five or more, not
# while the tank draws; in a raid in the boss's fight. A warrior's waits for Avatar 107574: the logged Arms Warriors press both in the same instant,
# at every second Avatar, and never Blood Fury alone.
when knows(33697) and ready(33697) and in_combat and pull_gather != 1 and (encounter_in_progress or (group_members < 10 and (stand_ms > 0 or (victim and target_enemies_within(10) >= 5)))) -> cast 33697 self
when knows(20572) and ready(20572) and in_combat and (not knows(107574) or has_aura(107574)) and pull_gather != 1 and (encounter_in_progress or (group_members < 10 and (stand_ms > 0 or (victim and target_enemies_within(10) >= 5)))) -> cast 20572 self
when knows(33702) and ready(33702) and in_combat and pull_gather != 1 and (encounter_in_progress or (group_members < 10 and (stand_ms > 0 or (victim and target_enemies_within(10) >= 5)))) -> cast 33702 self
when knows(26297) and ready(26297) and in_combat and pull_gather != 1 and (encounter_in_progress or (group_members < 10 and (stand_ms > 0 or (victim and target_enemies_within(10) >= 5)))) -> cast 26297 self
#
# Draenei: Gift of the Naaru, a fifth of the caster's maximum health over 5 s, on the member with the least health at half health or less.
# One spell per class: Warrior, Paladin, Hunter, Priest, Death Knight, Shaman, Mage, Monk, Rogue, Warlock.
when in_combat and knows(28880) and ready(28880) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 28880 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(28880) and ready(28880) and group_members < 2 and self_hp_pct <= 50 -> cast 28880 self
when in_combat and knows(59542) and ready(59542) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 59542 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(59542) and ready(59542) and group_members < 2 and self_hp_pct <= 50 -> cast 59542 self
when in_combat and knows(59543) and ready(59543) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 59543 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(59543) and ready(59543) and group_members < 2 and self_hp_pct <= 50 -> cast 59543 self
when in_combat and knows(59544) and ready(59544) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 59544 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(59544) and ready(59544) and group_members < 2 and self_hp_pct <= 50 -> cast 59544 self
when in_combat and knows(59545) and ready(59545) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 59545 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(59545) and ready(59545) and group_members < 2 and self_hp_pct <= 50 -> cast 59545 self
when in_combat and knows(59547) and ready(59547) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 59547 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(59547) and ready(59547) and group_members < 2 and self_hp_pct <= 50 -> cast 59547 self
when in_combat and knows(59548) and ready(59548) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 59548 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(59548) and ready(59548) and group_members < 2 and self_hp_pct <= 50 -> cast 59548 self
when in_combat and knows(121093) and ready(121093) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 121093 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(121093) and ready(121093) and group_members < 2 and self_hp_pct <= 50 -> cast 121093 self
when in_combat and knows(370626) and ready(370626) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 370626 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(370626) and ready(370626) and group_members < 2 and self_hp_pct <= 50 -> cast 370626 self
when in_combat and knows(416250) and ready(416250) and any(party_members, alive and distance <= 40 and hp_pct <= 50) -> cast 416250 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 50)
when in_combat and knows(416250) and ready(416250) and group_members < 2 and self_hp_pct <= 50 -> cast 416250 self
