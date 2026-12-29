strategy native
spec 65
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0
posture melee
# Lightsmith (Holy Bulwark 432459) keeps its melee spot in a boss encounter: its raid rows spend Holy Power on Shield of the
# Righteous and Judgment at the boss, as the raid finder Lightsmith reference player does (melee swings, Shield of the Righteous hits).
boss_melee_from 432459

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_paladin.dsl

# 1. Devotion Aura 465 stays up in and out of combat: the paladin aura is a permanent self-buff that a
#    death or a cancelled aura removes, and nothing else in this rotation recasts it.
when knows(465) and ready(465) and not has_aura(465) -> cast 465 self

# Blessing of Freedom ends a root: the tank's first, then the paladin's own, then another member's. With Unbound Freedom
# 305394 the paladin is freed by the blessing it casts on another member, so a second held member comes before the paladin alone.
when knows(1044) and ready(1044) and in_combat -> cast 1044 first(party_members, role == tank and distance <= 40 and held_in_strike)
when knows(1044) and ready(1044) and in_combat and held_in_strike and knows(305394) -> cast 1044 first(party_members, distance <= 40 and held_in_strike and not is_self)
when held_in_strike and knows(1044) and ready(1044) -> cast 1044 self
when knows(1044) and ready(1044) and in_combat -> cast 1044 first(party_members, distance <= 40 and held_in_strike)
include _shared/lightsmith_rite.dsl

# step 0: 96231 Rebuke
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
include _kits/taunt_peel.dsl
include _kits/kick.dsl 96231 27
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 498 498 60
include _kits/defend_periodic.dsl 498
# step 1: 498 Divine Protection
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 498 26
include _kits/defend_hp.dsl 498 26 35
# Divine Shield on the paladin's own deadly projection once Divine Protection is spent, unless Forbearance 25771 forbids it.
when knows(642) and ready(642) and in_combat and group_members >= 3 and (self_deadly or self_hp_pct <= 20) and not ready(498) and (self_deadly or not has_aura(498)) and not has_aura(25771) and not defensive_held -> cast 642 self
# Blessing of Protection 1022 ends a bleed's damage: on a member other than the tank (the immune are not attacked) that is hurt and that
# its bleeds would kill through the healing it gets. The paladin's own answer is Divine Shield above.
when knows(1022) and ready(1022) and in_combat and group_members < 10 and any(party_members, alive and role != tank and not is_self and distance <= 40 and hp_pct <= 65 and physical_aura_lowest_pct <= 0) -> cast 1022 first(party_members, alive and role != tank and not is_self and distance <= 40 and hp_pct <= 65 and physical_aura_lowest_pct <= 0)
# Item 1033: Blessing of Sacrifice on the first member a specific timeline ability (a boss ability, or a hit that alone crosses the floor) makes deadly and no claim covers; melee attrition never earns one. The low-HP row below stays as the emergency.
# the instance controller's external order: the member it names, with the spell it names
include _kits/external_assigned.dsl 6940
# ... which also spends Blessing of Protection 1022 or Spellwarding 204018 on a member a hit of its school would kill (never the tank), and Lay on Hands 633
# on one already low that the hit would kill.
include _kits/external_assigned.dsl 1022
include _kits/external_assigned.dsl 204018
include _kits/external_assigned.dsl 633
when knows(6940) and ready(6940) -> cast 6940 first(party_members, deadly and deadly_by_ability and not external_claimed and not is_self)
# Item 1033: Aura Mastery when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 31821
# In a party (under 10 members) no stand puts three members under the deadly floor: Aura Mastery when the party's projected
# health loss within 6 s sums to 220 percent of a member's health (`party_incoming_pct`, the health-scale projection), one per
# window: a damage reduction cooldown, at Restoration Shaman's Spirit Link Totem threshold.
include _kits/group_cd_party.dsl 31821 220
# The instance controller's sequence plan: the raid cooldown its order names, issued shortly before the planned
# raid damage window (assigned_group_cooldown_spell); group_cooldown_claimed lets the order's holder through.
include _kits/group_cd_assigned.dsl 31821
# A raid cooldown on the raid's damage taken: an encounter's raid damage event (raid_cooldown_window, the boss
# timeline's window after the event), or five or more members at 70 percent or less in a raid of ten or more
# (a boss's raid-wide damage over time, as raid healers press theirs once its stacks have built up), one per window (party claim).
include _kits/group_cd_raid.dsl 31821 70 5
# The controller's dispel order (BotDispelPlan): the application and the dispeller are the board's; the rows below are the walk of a bot with no order.
include _kits/dispel_assigned.dsl 4987
# The healer's dispel (Cleanse) on a party member carrying a debuff it removes; an encounter's carried aura waits
# for its drop spot (BotEncounter::DispelHeld).
when knows(4987) and ready(4987) and in_combat and dispel_magic_disease_poison -> cast 4987 dispel_magic_disease_poison
# step 1b: 6940 Blessing of Sacrifice
# Item 766: on the tank (the blessing cannot be cast on the paladin itself), when the tank's health
# 2.5 s ahead is at or below 30 percent and the paladin is above 80 percent.
when knows(6940) and ready(6940) and in_combat and self_hp_pct > 80 and group_tank and target_projected_hp_pct <= 30 and not target_external_claimed -> cast 6940 group_tank
# step 2: 633 Lay on Hands goes on the member that dies without it (`BotBlowHeal::FullHealOn`, before every row and over a cast). The rows below are for
# a fight that projection does not see: at 20 percent health with its loss ahead deadly, the tank before the others. Forbearance 25771 forbids it.
when knows(633) and self_level >= 14 and ready(633) and in_combat -> cast 633 first(party_members, alive and role == tank and distance <= 40 and hp_pct <= 20 and deadly and not has_aura(25771))
when knows(633) and self_level >= 14 and ready(633) and in_combat -> cast 633 first(party_members, alive and distance <= 40 and hp_pct <= 20 and deadly and not has_aura(25771))
# step 5: 31884 Avenging Wrath / 216331 Avenging Crusader, on cooldown in combat (retail Holy casts Avenging Wrath
# 0.52 times per minute, on its cooldown). Item 1118: no Tyr's Deliverance 200652 row (no talent tree carries it).
# A Lightsmith in a party casts it once the pack the tank draws stands (`pack_stacked`) and an enemy is in reach: most of what Avenging Wrath adds to its damage comes from the Shields of the Righteous
# (Blessing of the Forge) cast in its 18 seconds. It is kept for a boss whose fight is about to begin, unless a member is low.
when knows(31884) and ready(31884) and in_combat and not has_aura(31884) and (not boss_near(31884) or group_lowest_hp_pct <= 40) and (group_members < 3 or group_members >= 10 or not knows(432459) or encounter_in_progress or (enemies_within(8) >= 1 and pack_stacked(8, 60)) or group_lowest_hp_pct <= 40) -> cast 31884 self
when knows(216331) and self_level >= 10 and ready(216331) and in_combat and not has_aura(216331) -> cast 216331 self
# Item 1073: the Midnight dungeon priority of the Method and Maxroll Holy Paladin guides. The paladin
# stands in melee the whole pull (`posture melee`). Heal rows come first while a member's projected
# health is below 95%; the damage rows that compete with a heal for Holy Power or a Holy Shock charge
# wait until the party is topped off (group_lowest_hp_pct >= 85). Every row is gated by knows(), so the
# Zygor build of either hero tree (Herald of the Sun: Eternal Flame; Lightsmith: Word of Glory) and a
# leveling paladin play the rows they have.
# Item 1033: pre-Holy Shock: the first member with enemy damage worth 15 percent of its health landing within Bot.Heal.LeadMs (item 995, from Discipline's Power Word: Shield row).
# In a party (under 10 members) the member's projected loss on the health scale (`projected_loss_pct`: casts, the melee on it and of the pack walking in, bleeds, its Stagger and absorbs), the cast-only `incoming_pct` in a raid.
# The member misses health now: a heal at full health restores nothing, however soon the hit comes.
# A Lightsmith in a dungeon party has no such row: a tank in a gathered pack always has a loss coming, and the logged player answers it with Flash of Light
# and Word of Glory (18.6 and 18.0 casts a minute with the lowest member below 50 percent, Holy Shock 2.1).
when knows(20473) and ready(20473) and group_members < 10 and not knows(432459) -> cast 20473 first(party_members, hp_pct <= 90 and projected_loss_pct(lead_heal) >= 15)
when knows(20473) and ready(20473) and group_members >= 10 -> cast 20473 first(party_members, incoming_pct(lead_heal) >= 15)
# Raid (10+ members) Holy Power spending, from the Method and Icy Veins Holy Paladin guides: the single-target spender
# (Eternal Flame under Herald of the Sun) is the default, Light of Dawn only when many allies are hurt (Lightsmith: 4+ below
# 80 percent inside its 40 yd radius), Shield of the Righteous when nobody needs healing. Lightsmith "trades some healing for more
# damage" (Icy Veins): in a raid finder raid its Holy Power goes to Shield of the Righteous unless a member is below 60
# percent (Word of Glory) or Light of Dawn's band holds; it needs the victim in melee range (`boss_melee_from 432459`
# keeps the Lightsmith in melee during a boss encounter, `BotAI::IsMeleeHealer`), else the Word of Glory rows spend. Retail raid finder Holy Paladins cast Shield of the Righteous a
# median 6.7 times per minute, Eternal Flame 3.8 and Light of Dawn 2.5 (Warcraft Logs, ten ranked Nek'zali kills).
# Herald of the Sun in a raid (Holy Bulwark 432459 unknown): Light of Dawn heals up to 5 injured allies within 40 yd of
# the paladin (DB2 85222 effect 0 radius 40); the spender's overheal is accepted, as the reference players' is.
# Herald of the Sun raid rows split on the build. A Light of Dawn build (Breaking Dawn 387879 or Unending Light 1271221)
# spends every Holy Power on Light of Dawn, as the Qd8PDF6ZC7MtLWXG#22 player does (20 Light of Dawn, 1 Eternal Flame in
# 192 s): at 3 when 3 allies inside its 40 yd are below 95 percent, at 5 whatever their health (no Holy Power wasted).
when group_members >= 10 and not knows(432459) and (knows(387879) or knows(1271221)) and knows(85222) and ready(85222) and power(9) >= 3 and count(party_members, hp_pct < 95 and distance <= 40) >= 3 -> cast 85222
when group_members >= 10 and not knows(432459) and (knows(387879) or knows(1271221)) and knows(85222) and ready(85222) and power(9) >= 5 -> cast 85222
# An Eternal Flame build (neither talent; YrXcwT3CxzbGtPQg#1 Paladin-Holy 2: 10 Eternal Flame, 3 Light of Dawn in 156 s)
# spends at 5 Holy Power on Eternal Flame, sooner only for a member below 60 percent, and Light of Dawn when 4 allies
# inside 40 yd are below 80 percent (the reference casts it after Beacon of Virtue).
when group_members >= 10 and not knows(432459) and not knows(387879) and not knows(1271221) and knows(156322) and ready(156322) and power(9) >= 3 and target_projected_hp_pct < 60 -> cast 156322 party_member
when group_members >= 10 and not knows(432459) and not knows(387879) and not knows(1271221) and knows(85222) and ready(85222) and power(9) >= 3 and count(party_members, hp_pct < 80 and distance <= 40) >= 4 -> cast 85222
when group_members >= 10 and not knows(432459) and not knows(387879) and not knows(1271221) and knows(156322) and ready(156322) and power(9) >= 5 -> cast 156322 party_member
# Herald of the Sun in a raid: Divine Toll on cooldown while any member is hurt (its five Holy Shocks heal the most injured
# allies in 30 yd first; the reference players cast it every 30-36 s from the pull), and Holy Shock on the most urgent
# injured member whenever a charge is ready, as the reference players do (overheal included).
when group_members >= 10 and not knows(432459) and knows(375576) and ready(375576) and in_combat and target_projected_hp_pct < 99 -> cast 375576 party_member
when group_members >= 10 and not knows(432459) and knows(20473) and ready(20473) and in_combat and target_projected_hp_pct < 99 -> cast 20473 party_member
when group_members >= 10 and knows(432459) and knows(85222) and ready(85222) and power(9) >= 5 and count(party_members, hp_pct < 80 and distance <= 40) >= 4 -> cast 85222
# Lightsmith in a raid: Judgment on cooldown ahead of Shield of the Righteous and the offensive Holy Shock (the raid finder
# Lightsmith reference casts Judgment 7.7 times per minute; its Greater Judgment shield is a fifth of its healing).
when group_members >= 10 and knows(432459) and knows(275773) and ready(275773) and victim and in_combat -> cast 275773 victim
when group_members >= 10 and knows(432459) and knows(415091) and ready(415091) and victim and in_combat and victim_distance <= 5 and power(9) >= 5 and group_lowest_hp_pct >= 60 -> cast 415091 victim
# Lightsmith in a dungeon party, the guide's order: spend at 5 Holy Power, Holy Armaments, Infusion of Light, spend, Holy Light, Holy Shock, Judgment, Flash of
# Light; with nobody hurt Shield of the Righteous, Holy Armaments, Judgment, Shield of the Righteous, Holy Shock on the enemy. No generator is cast over the cap.
# Word of Glory for a member below 70 percent (the logged player casts it with the lowest member at 42 to 71 percent, quartiles, Shield of the Righteous at 72 to 98).
# The casts at the enemy below wait for `group_lowest_hp_pct` 60 now and for no member projected below 50: a tank that defers its damage reads healthy while
# its pool takes it down, and the heals begun once its health has dropped come late.
# At 3 or 4 Holy Power the empowered Flash of Light goes before it, as the logged paladins cast the two after a Holy Light: it heals as much and brings the
# Holy Power that lets Word of Glory follow at 5.
# While Avenging Wrath stands, Blessing of the Forge 433011 repeats every Shield of the Righteous as Forge's Reckoning, which makes it worth nearly three of the
# others: Word of Glory is for a member that is low now. In three logged Lightsmith keys the spender in Avenging Wrath is Word of Glory in 33 of 44 casts with the
# lowest member below 60 percent, 14 of 31 at 60 to 70, 37 of 218 above.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(85673) and ready(85673) and (power(9) >= 3 or has_aura(223819)) and not (has_aura(31884) and knows(433011)) and target_projected_hp_pct < 70 and (power(9) >= 5 or has_aura(223819) or not has_aura(54149) or target_projected_hp_pct < 35) -> cast 85673 party_member
when group_members >= 3 and group_members < 10 and knows(432459) and knows(85673) and ready(85673) and (power(9) >= 3 or has_aura(223819)) and has_aura(31884) and knows(433011) and (group_lowest_hp_pct < 60 or target_projected_hp_pct < 50) -> cast 85673 party_member
# Beside a tank that defers its damage (Stagger 115069) and holds a pack of five or more, every member's next loss is large and the paladin keeps healing at any health:
# the logged one spends its Holy Power on Word of Glory more often than on Shield of the Righteous there, and attacks with fewer enemies as the paladins of tanks that mitigate do.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(85673) and ready(85673) and (power(9) >= 3 or has_aura(223819)) and (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5) and target_projected_hp_pct < 90 and (power(9) >= 5 or has_aura(223819) or not has_aura(54149)) -> cast 85673 party_member
# Holy Armaments (2 shared charges; Valiance shortens them with each Infusion of Light spent) give 3 Holy Power: with 2 or less, at any health. The talent teaches
# Holy Bulwark 432459; after one the override 432478 turns the button into Sacred Weapon 432472 and back, and the engine casts what the button casts now. The
# paladin bears each one whatever its target (Solidarity), so an armament that still stands on it gives Infusion of Light either way. Cast on itself it is never
# out of reach, and the second bearer is the tank for Holy Bulwark (three times a damage dealer's absorb) and a damage dealer for Sacred Weapon.
# Holy Bulwark is kept for a boss's throws at random members (`random_hit_ms`): begun up to 10 s before the first one, its absorb has grown by then and stands
# through the last. The logged player's stands on him at the throws. While Divine Protection 498 is ready for the
# next throw, Holy Bulwark waits for the one after: either alone keeps the paladin alive at full health, and Divine Protection is not back for both of two
# throws 25 s apart. Sacred Weapon is cast as it comes.
when group_members >= 3 and group_members < 10 and knows(432459) and ready(432459) and victim and in_combat and not has_aura(432478) and random_hit_ms >= 0 and random_hit_ms <= 5000 and not ready(498) -> cast 432459 self
when group_members >= 3 and group_members < 10 and knows(432459) and ready(432459) and victim and in_combat and power(9) <= 2 and (has_aura(432478) or random_hit_ms < 0 or (random_hit_ms <= 10000 and not ready(498))) -> cast 432459 self
# Hammer of Wrath 1241413 is the Judgment button while Avenging Wrath runs (Hammer of Wrath 1241288): ahead of the heals that are no emergency. The logged player casts it at
# every health above 50 percent alike, 40 of 46 with Infusion of Light (2 Holy Power).
# At a creature that burns the party before the creature the paladin fights (here and in the two rows like it below).
when group_members >= 3 and group_members < 10 and knows(432459) and knows(1241288) and has_aura(31884) and knows(275773) and ready(275773) and in_combat and burning_enemy(30) and power(9) <= 3 and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and (group_lowest_hp_pct >= 80 or not (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5)) -> cast 275773 burning_enemy(30)
when group_members >= 3 and group_members < 10 and knows(432459) and knows(1241288) and has_aura(31884) and knows(275773) and ready(275773) and victim and in_combat and power(9) <= 3 and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and (group_lowest_hp_pct >= 80 or not (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5)) -> cast 275773 victim
# Hand of Divinity 414273 (two casts with each Avenging Wrath) makes Holy Light instant and cheaper: spent on a hurt member before it runs out, after the Infusion
# of Light that the last one granted.
when group_members < 10 and knows(82326) and ready(82326) and in_combat and has_aura(414273) and target_projected_hp_pct < 90 and (not knows(432459) or not has_aura(54149) or target_projected_hp_pct < 60) -> cast 82326 party_member
# Holy Light begun ahead of a known strike: nobody is hurt, Infusion of Light is away, and a cast takes 30 percent or more of a member's health before the
# heal's 1.3 s bar ends, so it lands on the health just lost and its Infusion of Light follows at once, as the logged
# players begin it.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(82326) and ready(82326) and in_combat and self_mana_pct >= 50 and not has_aura(54149) and group_lowest_hp_pct >= 90 -> cast 82326 first(party_members, alive and distance <= 40 and incoming_pct(1200) >= 30)
# Infusion of Light 54149 empowers the next Flash of Light or Judgment, whichever comes first. The logged player spends it on Flash of Light (lowest member
# at 61, 75 and 88 percent, quartiles; 197 casts beside 179 Judgments), so Judgment waits while a member is hurt, and below
# 60 percent it gives its global cooldown to the heals (3.0 a minute at 50-75, 2.2 at 35-50, 7 to 9 above). At 5 Holy Power the spender comes first.
# With every member above 80 percent Judgment takes it instead: Divine Revelations 387808 then returns mana and the Flash of Light would mostly overheal.
# While every member stands above 80 percent and none is projected below 60, a ready Judgment goes before Flash of Light: its Holy Power is the next Word of Glory.
# The heal choice takes a member with one of the paladin's beacons for it while nobody else is in danger (Moment of Compassion 387786: half as much again).
when group_members >= 3 and group_members < 10 and knows(432459) and knows(19750) and ready(19750) and has_aura(54149) and in_combat and power(9) < 5 and target_projected_hp_pct < 80 and (group_lowest_hp_pct < 80 or target_projected_hp_pct < 60 or not victim or not ready(275773) or power(9) >= 4) -> cast 19750 party_member
# Beside a tank that defers its damage the empowered Flash of Light goes on any member that has room for it.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(19750) and ready(19750) and has_aura(54149) and in_combat and power(9) < 5 and (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5) and target_projected_hp_pct < 98 -> cast 19750 party_member
# Shield of the Righteous at five Holy Power or free goes before the generators, at three behind them (the guide's damage priority).
# Divine Purpose 223819 makes the next spender free, whatever the Holy Power (163 of the 502 logged spenders cost nothing).
when group_members >= 3 and group_members < 10 and knows(432459) and knows(415091) and ready(415091) and victim and in_combat and victim_distance <= 5 and (power(9) >= 5 or has_aura(223819)) and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and ((power(9) >= 5 and group_lowest_hp_pct >= 90 and not any(party_members, alive and projected_hp_pct < 80)) or not (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5)) -> cast 415091 victim
# Judgment gives 1 Holy Power, 2 with Infusion of Light, which it takes when no member wants the Flash of Light above. In a row at the enemy the `target_` gates read
# the enemy's health, so the party's is asked with `group_lowest_hp_pct`.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(275773) and ready(275773) and in_combat and burning_enemy(30) and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and (power(9) <= 3 or (power(9) == 4 and not has_aura(54149))) and (not has_aura(54149) or group_lowest_hp_pct >= 80) and (group_lowest_hp_pct >= 80 or not (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5)) -> cast 275773 burning_enemy(30)
when group_members >= 3 and group_members < 10 and knows(432459) and knows(275773) and ready(275773) and victim and in_combat and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and (power(9) <= 3 or (power(9) == 4 and not has_aura(54149))) and (not has_aura(54149) or group_lowest_hp_pct >= 80) and (group_lowest_hp_pct >= 80 or not (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5)) -> cast 275773 victim
# A hurt member gets Holy Light before any Holy Shock while Infusion of Light is away: with the set's four pieces it grants Infusion, whose two charges
# (Inflorescence of the Sunwell 392907) are the next two Flash of Light, and the three together give the Holy Power for a Word of Glory. The logged player's
# 97 Holy Light and 197 Flash of Light run in that order and none of its Flash of Light is a plain one.
# Holy Light takes more than nine times the mana of Holy Shock on an enemy, so with no member below 60 percent, now or projected, a ready Holy Shock goes first
# (the guide: Holy Light once no Infusion of Light, Holy Power or Holy Shock is left, and fewer of them when mana runs down).
when group_members >= 3 and group_members < 10 and knows(432459) and knows(82326) and ready(82326) and in_combat and self_mana_pct >= 30 and power(9) < 3 and not has_aura(54149) and target_projected_hp_pct < 90 and (target_projected_hp_pct < 70 or self_mana_pct >= 85) and (not victim or not ready(20473) or group_lowest_hp_pct < 60 or any(party_members, alive and projected_hp_pct < 60)) -> cast 82326 party_member
# A member that misses little of its health and is about to lose more is filled up with a plain Flash of Light: it restores three quarters of a Holy Light for a
# twelfth of the mana and gives its Holy Power for the Word of Glory. Holy Light above is for the member that is low, or for mana near full.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(19750) and ready(19750) and in_combat and not is_moving and power(9) < 5 and any(party_members, alive and distance <= 40 and hp_pct <= 90 and projected_loss_pct(5000) >= 10) and target_projected_hp_pct < 90 and (group_lowest_hp_pct < 80 or target_projected_hp_pct < 60 or not victim or not ready(275773) or power(9) >= 4) -> cast 19750 party_member
# Behind a tank that draws its gather there is no creature to strike: Holy Shock goes on the tank for its Holy Power, as the logged player casts it on the way.
when group_members >= 3 and group_members < 10 and knows(432459) and knows(20473) and ready(20473) and not victim and pull_gather == 1 and in_combat and group_tank and group_lowest_hp_pct >= 60 and power(9) < 5 -> cast 20473 group_tank
when group_members >= 3 and group_members < 10 and knows(432459) and knows(20473) and ready(20473) and in_combat and burning_enemy(40) and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and power(9) < 5 -> cast 20473 burning_enemy(40)
when group_members >= 3 and group_members < 10 and knows(432459) and knows(20473) and ready(20473) and victim and in_combat and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and power(9) < 5 -> cast 20473 victim
when group_members >= 3 and group_members < 10 and knows(432459) and knows(415091) and ready(415091) and victim and in_combat and victim_distance <= 5 and (power(9) >= 3 or has_aura(223819)) and group_lowest_hp_pct >= 60 and not any(party_members, alive and projected_hp_pct < 50) and ((power(9) >= 5 and group_lowest_hp_pct >= 90 and not any(party_members, alive and projected_hp_pct < 80)) or not (any(party_members, role == tank and has_aura(115069)) and enemies_within(15) >= 5)) -> cast 415091 victim
# Light of Dawn (not under Lightsmith, whose Holy Power goes to Word of Glory in a party): 5 Holy Power, 3+ hurt members inside its 15 yd radius around the paladin (a party; the raid row is above).
when group_members < 10 and not knows(432459) and knows(85222) and not has_aura(387178) and ready(85222) and power(9) >= 5 and count(party_members, hp_pct < 95 and distance <= 15) >= 3 -> cast 85222
# Eternal Flame (Herald of the Sun) / Word of Glory at 5 Holy Power on the hurt member.
when group_members < 10 and knows(156322) and ready(156322) and power(9) >= 5 and target_projected_hp_pct < 95 -> cast 156322 party_member
when knows(85673) and ready(85673) and power(9) >= 5 and target_projected_hp_pct < 95 -> cast 85673 party_member
# Divine Toll (Herald of the Sun; under Lightsmith, Holy Armaments takes the Divine Toll button, item 1117): heal-only minor cooldown, on a party member when 3+ members are hurt (item 1118: no Holy Prism 114165
# row, the 12.1.5 Holy build has no Holy Prism).
when not knows(432459) and knows(375576) and ready(375576) and in_combat and count(party_members, hp_pct < 90) >= 3 and target_projected_hp_pct < 90 -> cast 375576 party_member
when knows(304971) and ready(304971) and in_combat and count(party_members, hp_pct < 90) >= 3 and target_projected_hp_pct < 90 -> cast 304971 party_member
# Flash of Light on an Infusion of Light proc (54149). The Light of Dawn build in a raid casts no Flash of Light (the
# Qd8PDF6ZC7MtLWXG#22 player carries Infusion of Light through its heals and casts none): its proc goes to Judgment.
when knows(19750) and ready(19750) and has_aura(54149) and target_projected_hp_pct < 95 and not (group_members >= 10 and (knows(387879) or knows(1271221))) -> cast 19750 party_member
# Holy Shock on the hurt member (below 90 percent).
when knows(20473) and ready(20473) and target_projected_hp_pct < 90 -> cast 20473 party_member
# Flash of Light: the emergency heal.
when knows(19750) and ready(19750) and target_projected_hp_pct < 50 -> cast 19750 party_member
# Between the pulls of a dungeon nothing else restores the party while it waits: Flash of Light brings each member up before the next one.
when is_in_instance and not in_combat and group_members < 10 and knows(19750) and ready(19750) and self_mana_pct >= 50 and target_projected_hp_pct < 85 -> cast 19750 party_member
# The Holy Power spenders at 3+ (raid: the band above; Lightsmith's Word of Glory only below 60 percent, else Shield of the Righteous).
when group_members >= 10 and knows(85222) and ready(85222) and power(9) >= 3 and count(party_members, hp_pct < 80 and distance <= 40) >= 4 -> cast 85222
when group_members < 10 and not knows(432459) and knows(85222) and not has_aura(387178) and ready(85222) and power(9) >= 3 and count(party_members, hp_pct < 90 and distance <= 15) >= 3 -> cast 85222
when group_members < 10 and knows(156322) and ready(156322) and power(9) >= 3 and target_projected_hp_pct < 85 -> cast 156322 party_member
when group_members >= 10 and knows(432459) and knows(85673) and ready(85673) and power(9) >= 3 and target_projected_hp_pct < 60 -> cast 85673 party_member
when group_members >= 10 and knows(432459) and knows(415091) and ready(415091) and victim and in_combat and victim_distance <= 5 and power(9) >= 3 -> cast 415091 victim
when knows(85673) and ready(85673) and power(9) >= 3 and target_projected_hp_pct < 85 -> cast 85673 party_member
# Holy Light (7 percent mana, 32.5 spell power, 2 s) is the situational big heal: a member projected below 75 percent
# with 30 percent mana while Holy Shock is on cooldown and no Infusion of Light is up (a plain Flash of Light would not lift
# the member fast enough), and any member projected below 60 percent with 40 percent mana. Flash of Light (0.6 percent mana)
# tops a member up from below 90 percent projected in a party; a raid's reference Holy Paladins cast Flash of Light 0.0-2.3 times
# per minute (the Infusion of Light row above). Item 1129.
when group_members < 10 and knows(82326) and ready(82326) and in_combat and self_mana_pct >= 30 and target_projected_hp_pct < 75 and not ready(20473) and not has_aura(54149) -> cast 82326 party_member
when (group_members < 10 or knows(387879) or knows(1271221)) and knows(82326) and ready(82326) and in_combat and self_mana_pct >= 40 and target_projected_hp_pct < 60 -> cast 82326 party_member
when group_members < 10 and knows(19750) and ready(19750) and in_combat and target_projected_hp_pct < 90 -> cast 19750 party_member
# step 10: 53563 Beacon of Light. In a party the two beacons stand on two damage dealers, the ranged ones first: a tank that mitigates its damage stands at full
# health, where a copy is lost. A tank that defers its damage is the member with the most health missing: it carries Beacon of Light, which copies every heal of the
# others to it and makes its own Flash of Light half as strong again (Moment of Compassion 387786). Beacon of Light goes back to its bearer once that one can carry it again.
when knows(53563) and not knows(200025) and self_level >= 16 and ready(53563) and group_members < 10 and not any(party_members, role == tank and has_aura(53563)) -> cast 53563 first(party_members, role == tank and has_aura(115069) and alive and distance <= 40)
when knows(53563) and not knows(200025) and self_level >= 16 and ready(53563) and group_members < 10 and not any(party_members, role == tank and has_aura(115069)) and not any(party_members, role == damage and is_ranged and has_aura(53563)) -> cast 53563 first(party_members, role == damage and is_ranged and not is_self and alive and distance <= 40 and not has_aura(156910))
when knows(53563) and not knows(200025) and self_level >= 16 and ready(53563) and group_members < 10 and not any(party_members, role == tank and has_aura(115069)) and not any(party_members, role == damage and has_aura(53563)) -> cast 53563 first(party_members, role == damage and not is_self and alive and distance <= 40 and not has_aura(156910))
# In a raid, or without a damage dealer, on a tank, recast only while no tank carries it: one beacon moves between two tanks,
# so "a tank lacks it" recast it every global cooldown in a two-tank raid.
when knows(53563) and not knows(200025) and self_level >= 16 and ready(53563) and (group_members >= 10 or not any(party_members, role == damage)) and any(party_members, role == tank) and not any(party_members, role == tank and has_aura(53563)) -> cast 53563 first(party_members, role == tank)
# Beacon of Faith 156910: the second beacon, on another damage dealer, a ranged one first (a melee one restores its own health and loses more of the copies); in a raid, or with fewer than two of them, on a member that carries neither.
when knows(156910) and ready(156910) and group_members >= 3 and group_members < 10 and any(party_members, has_aura(53563)) and not any(party_members, role == damage and is_ranged and has_aura(156910)) -> cast 156910 first(party_members, role == damage and is_ranged and not is_self and alive and distance <= 40 and not has_aura(53563))
when knows(156910) and ready(156910) and group_members >= 3 and group_members < 10 and any(party_members, has_aura(53563)) and not any(party_members, role == damage and has_aura(156910)) -> cast 156910 first(party_members, role == damage and not is_self and alive and distance <= 40 and not has_aura(53563))
when knows(156910) and ready(156910) and group_members >= 3 and (group_members >= 10 or count(party_members, role == damage) < 2) and any(party_members, has_aura(53563)) and not any(party_members, has_aura(156910)) -> cast 156910 first(party_members, not has_aura(53563) and distance <= 40)
# Beacon of Virtue 200025 (the talent replaces Beacon of Light): a short beacon on an injured ally and the injured allies
# around it, cast when 3 members inside 40 yd are below 80 percent (the raid finder references cast it 0.8 times per minute,
# a Light of Dawn after it).
when knows(200025) and ready(200025) and in_combat and count(party_members, hp_pct < 80 and distance <= 40) >= 3 -> cast 200025 first(party_members, hp_pct < 80 and distance <= 40)
# Holy Armaments (Lightsmith) in a raid or alone (a dungeon party's row is above), whenever ready in combat (2 shared charges, 60 s), above the damage rows. The
# talent teaches Holy Bulwark 432459; after a Holy Bulwark the Holy Armament Override 432478 turns the button into Sacred
# Weapon 432472 until a Sacred Weapon turns it back, so the rows cast 432459 and the engine casts what the button casts
# now (ready() reads the same override). Holy Bulwark on the tank; Sacred Weapon on a damage member, else the paladin.
when (group_members < 3 or group_members >= 10) and knows(432459) and ready(432459) and in_combat and not has_aura(432478) and group_tank -> cast 432459 group_tank
when (group_members < 3 or group_members >= 10) and knows(432459) and ready(432459) and in_combat and has_aura(432478) and any(party_members, role == damage) -> cast 432459 first(party_members, role == damage)
when (group_members < 3 or group_members >= 10) and knows(432459) and ready(432459) and in_combat and has_aura(432478) -> cast 432459 self
# Damage while no member is below 85 percent: Shield of the Righteous (it returns mana: item 1129) at 5 Holy Power (415091 is Holy's override of 53600).
when knows(415091) and ready(415091) and victim and in_combat and victim_distance <= 5 and power(9) >= 5 and group_lowest_hp_pct >= 85 -> cast 415091 victim
when not knows(415091) and knows(53600) and ready(53600) and victim and in_combat and victim_distance <= 5 and power(9) >= 5 and group_lowest_hp_pct >= 85 -> cast 53600 victim
# Holy Shock offensively.
when knows(20473) and ready(20473) and victim and in_combat and group_lowest_hp_pct >= 85 -> cast 20473 victim
# Judgment on cooldown (Righteous Judgment 414113 drops Consecration at the target). With the Hammer of Wrath talent
# 1241288, Avenging Wrath puts the override 1241410 on the paladin and the Judgment button casts Hammer of Wrath 1241413
# (Judgment's charge category 1663, no health requirement); this row casts what the button casts now. Holy has no
# Hammer of Wrath outside Avenging Wrath (24275 is Retribution's and is never known).
when knows(275773) and ready(275773) and victim and in_combat -> cast 275773 victim
# The Light of Dawn build in a raid, with Holy Shock, the spenders and Judgment waiting: Holy Light (2 s, Divine Favor
# 1270916 shortens it) on a member below 90 percent while mana is above 40 percent, as the Qd8PDF6ZC7MtLWXG#22 player
# spends its mana (6 Holy Light casts, no Flash of Light, mana from 87 to 46 percent over the pull).
when group_members >= 10 and not knows(432459) and (knows(387879) or knows(1271221)) and knows(82326) and ready(82326) and in_combat and self_mana_pct >= 40 and not ready(20473) and target_projected_hp_pct < 90 -> cast 82326 party_member
# Shield of the Righteous at 3+.
when knows(415091) and ready(415091) and victim and in_combat and victim_distance <= 5 and power(9) >= 3 and group_lowest_hp_pct >= 85 -> cast 415091 victim
when not knows(415091) and knows(53600) and ready(53600) and victim and in_combat and victim_distance <= 5 and power(9) >= 3 and group_lowest_hp_pct >= 85 -> cast 53600 victim
# Consecration by hand only before Righteous Judgment is known.
when knows(26573) and not knows(414113) and ready(26573) and in_combat and enemies_within(8) >= 1 and not own_aura_up(26573) -> cast 26573
# The filler for the topped-off window with the set's four pieces (1296657): Holy Light on the tank gives 1 Holy Power as Flash of Light does and
# two charges of Infusion of Light, each a Holy Power more from the next Judgment. Only with the mana near full, as the logged paladins cast it with nobody hurt. Before the
# Flash of Light filler, which gives the Holy Power alone.
when group_members < 10 and knows(82326) and ready(82326) and in_combat and group_tank and has_aura(1296657) and not has_aura(54149) and self_mana_pct >= 95 and power(9) < 5 -> cast 82326 group_tank
# Item 1170: the filler for the topped-off window (no member in a heal band, Holy Shock and Judgment recharging, Holy Power
# below 3). Flash of Light (0.6 percent mana) on the tank grants 1 Holy Power through Tower of Radiance 231642 (energize
# 88852 on every Flash of Light and Holy Light cast), which feeds the Shield of the Righteous row (mana back: item 1129).
when group_members < 10 and knows(19750) and ready(19750) and in_combat and group_tank and power(9) < 5 -> cast 19750 group_tank
