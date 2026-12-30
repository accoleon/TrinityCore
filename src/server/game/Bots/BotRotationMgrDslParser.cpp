/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// BotRotationMgr: the vocabulary and the parser of the rotation DSL.

#include "BotRotationMgr.h"
#include "BotConsumables.h"
#include "BotRotationMgrInternal.h"
#include "Group.h"
#include "Map.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Util.h"
#include <algorithm>
#include <map>
#include <sstream>

using namespace BotRotationDetail;

// ---------------------------------------------------------------------------------------------
// The rotation DSL - the parser, the gate table and the evaluator.
//
// The rotation of a `bot_rotation_strategies` row is text (grammar:
// `contrib/bots/rotation-dsl/dslcheck.py`, the reference parser; gate vocabulary:
// `contrib/bots/rotation-dsl/dsl_vocab.py`'s `GATES`). Everything below is read once per rotation at
// load and evaluated per rotation tick: no per-strategy C++ class, no re-parsing, and the engine
// facts the gates read are the ones the row-based rotations read (`TargetSource` is implemented by
// `BotRotationMgr` with the same helpers the per-tick loop uses).
//
// A rotation is all-or-nothing: every rule line must parse and every gate/symbol name must have an
// engine predicate here, or the loader refuses the rotation and names the line (see `Load`). A gate
// *absent* from this table is therefore engine surface to add - never a silently false rule.
// ---------------------------------------------------------------------------------------------
namespace BotRotationDsl
{

    // `Arity` is the minimum number of arguments the gate's *body* reads (`0` = none, which is the
    // column's default, so only the rows whose body reads arguments carry the fourth initializer).
    // It is what stops a short call from being a rule that reads silently false: every body below
    // answers `node.Args.empty() ? 0`, so `has_aura()` - the same shape as the typo'd gate the
    // parser already refuses - would load as a condition that can never be true. The parser
    // refuses a call with fewer arguments than this column declares, and the rotation is refused
    // all-or-nothing exactly like an unknown gate.
    struct GateInfo { char const* Name; GateId Id; bool ElementField; uint8 Arity = 0; };

    // The gate vocabulary. `aplmap.py`'s `GATES` table declares 51 of these names; the rest are
    // the field-derived names the mapper emits (`victim_hp`/`victim_max_hp` off `victim_info`,
    // `lowest_hp_on_map_hp`/`_max_hp`/`_hp_pct`/`_guid`/`_online` off its own call, `kick_target`,
    // `dead_member_priority`, `dispel_candidate`) and the quantifier element fields.
    constexpr GateInfo GATES[] =
    {
        { "in_combat",               G_InCombat,             false },
        { "is_alive",                G_IsAlive,              false },
        { "self_hp_pct",             G_SelfHpPct,            false },
        { "self_mana_pct",           G_SelfManaPct,          false },
        { "mana_budget_pct",         G_ManaBudgetPct,        false },
        { "eating",                  G_Eating,               false },
        { "drinking",                G_Drinking,             false },
        { "is_moving",               G_IsMoving,             false },
        { "hazard_escaping",         G_HazardEscaping,       false },
        // Yards from the bot to the end of the move it is walking (0 when it stands still): a long walk is worth a speed spell.
        { "walk_remaining",          G_WalkRemaining,        false },
        // The bot answers an encounter soak (`BotAI::UpdateEncounterSoak`): the soak's hit lands on it.
        { "soaking",                 G_Soaking,              false },
        // The bot stands in a pending impact (`BotHazard::ImpactDueInMs`): a boss hit is about to land on its spot.
        { "in_pending_impact",       G_InPendingImpact,      false },
        // The damage the bot took over the last 5 s, percent of its maximum health (`BotHealPredict::Read`).
        { "damage_taken_pct",        G_DamageTakenPct,       false },
        { "has_pet",                 G_HasPet,               false },
        { "self_dispellable",        G_SelfDispellable,      false, 1 },
        { "map_id",                  G_MapId,                false },
        { "aoe_preference",          G_AoePreference,        false },
        { "role",                    G_ElemRole,             true  },
        { "can_cast_while_moving",   G_CanCastWhileMoving,   false },
        { "last_cast_spell_id",      G_LastCastSpellId,      false },
        { "self_guid",               G_SelfGuid,             false },
        { "self_pos_x",              G_SelfPosX,             false },
        { "self_pos_y",              G_SelfPosY,             false },
        { "self_pos_z",              G_SelfPosZ,             false },
        { "power",                   G_Power,                false },
        { "power_pct",               G_PowerPct,             false },
        { "max_power",               G_MaxPower,             false },
        { "knows",                   G_Knows,                false, 1 },
        { "ready",                   G_Ready,                false, 1 },
        { "affordable",              G_Affordable,           false, 1 },
        { "has_aura",                G_HasAura,              false, 1 },
        { "has_my_aura",             G_HasMyAura,            false, 1 },
        { "aura_stacks",             G_AuraStacks,           false, 1 },
        { "aura_charges",            G_AuraCharges,          false, 1 },
        { "effect_value",            G_EffectValue,          false, 2 },
        { "find_aura",               G_FindAura,             false, 1 },
        { "has_mechanic",            G_HasMechanic,          false, 1 },
        { "buffs_on_self",           G_BuffsOnSelf,          false },
        { "enemies_within",          G_EnemiesWithin,        false },
        { "attackers",               G_Attackers,            false },
        { "fightable_attackers",     G_FightableAttackers,   false },
        { "alive_nearby_enemies",    G_AliveNearbyEnemies,   false },
        { "enemy_without_my_aura",   G_EnemyWithoutMyAura,   false, 1 },
        { "boss_missing_my_aura",    G_BossMissingMyAura,    false, 2 },
        { "victim",                  G_Victim,               false },
        { "victim_info",             G_VictimInfo,           false },
        { "victim_hp",               G_VictimHp,             false },
        { "victim_max_hp",           G_VictimMaxHp,          false },
        { "victim_walking_add",      G_VictimWalkingAdd,     false },
        // Yards from the bot to its victim, edge to edge (0 with no victim): a `self` step's own target is the bot.
        { "victim_distance",         G_VictimDistance,       false },
        // The victim lives within Args[0] yards and no creature nobody has pulled notices summons called here (`BotWayOrders::SummonsFit`).
        { "summons_fit",             G_SummonsFit,           false, 1 },
        // Yards from the bot's own live summon of the given creature entry to its victim; -1 with no such summon or no victim.
        { "own_summon_distance",     G_OwnSummonDistance,    false, 1 },
        // Hostile in-combat units within the second argument's yards of the bot's own live summon of the given creature entry; -1 with no such summon.
        { "own_summon_enemies",      G_OwnSummonEnemies,     false, 2 },
        // Alive group members within the second argument's yards of the bot's own live summon of the given creature entry (the
        // most over its summons); -1 with no such summon.
        { "own_summon_allies",       G_OwnSummonAllies,      false, 2 },
        // The bot's own live summons of the given creature entry within 100 yd.
        { "own_summon_count",        G_OwnSummonCount,       false, 1 },
        // The victim carries a movement slow from anyone: a second slow on it changes nothing (the strongest one holds).
        { "victim_slowed",           G_VictimSlowed,         false },
        // The victim's stun diminishing level (0 none): a stun on a diminished victim lasts half as long or less.
        { "victim_stun_dr",          G_VictimStunDr,         false },
        // The unit the encounter tactic step casts at (`BotRotationMgr::RunEncounterTactics`); none outside that step.
        { "tactic_target",           G_TacticTarget,         false },
        { "target_dispellable",      G_TargetDispellable,    false, 1 },
        { "interruptible_caster",    G_InterruptibleCaster,  false },
        { "kick_target",             G_KickTarget,           false, 1 },
        { "assigned_external",       G_AssignedExternal,     false },
        { "assigned_external_spell", G_AssignedExternalSpell, false },
        { "assigned_external_target", G_AssignedExternalTarget, false },
        // The instance controller's dispel order this bot holds, accepted and not fired: 1 / its spell / the bearer.
        { "assigned_dispel",         G_AssignedDispel,       false },
        { "assigned_dispel_spell",   G_AssignedDispelSpell,  false },
        { "assigned_dispel_target",  G_AssignedDispelTarget, false },
        // What that aura's ticks still take from its bearer until it ends, % of the bearer's maximum health (0 without an order)
        { "assigned_dispel_loss_pct", G_AssignedDispelLossPct, false },
        // The enemy the spell `Args[0]` takes the enrage off now (`BotRotationMgr::EnrageTarget`)
        { "enrage_target",           G_EnrageTarget,         false, 1 },
        // Milliseconds until the enrages of the enemies on the bot add N percent of one creature's damage together, 0 while they do, -1 when
        // no death to come brings it (`BotRotationMgr::EnrageSurgeMs`)
        { "enrage_surge_ms",         G_EnrageSurgeMs,        false, 1 },
        // Another living member of the party on the bot's map, within 40 yd, knows the spell.
        { "party_knows",             G_PartyKnows,           false, 1 },
        // The instance controller's group cooldown order this bot holds, accepted and not fired: its spell.
        { "assigned_group_cooldown_spell", G_AssignedGroupCooldownSpell, false },
        { "untaunted_enemy",         G_UntauntedEnemy,       false },
        // The tank's threat view - the victim is hitting another party member (and carries no taunt
        // of the bot's); how many enemies within the radius are hitting another party member.
        { "target_loose",            G_TargetLoose,          false },
        { "loose_enemies",           G_LooseEnemies,         false, 1 },
        { "group_tank",              G_GroupTank,            false },
        { "group_members",           G_GroupMembers,         false },
        { "group_lowest_hp_pct",     G_GroupLowestHpPct,     false },
        { "lowest_hp_on_map",        G_LowestHpOnMap,        false },
        { "lowest_hp_on_map_online", G_LowestHpOnMapOnline,  false },
        { "lowest_hp_on_map_hp",     G_LowestHpOnMapHp,      false },
        { "lowest_hp_on_map_max_hp", G_LowestHpOnMapMaxHp,   false },
        { "lowest_hp_on_map_hp_pct", G_LowestHpOnMapHpPct,   false },
        { "lowest_hp_on_map_guid",   G_LowestHpOnMapGuid,    false },
        { "dead_member",             G_DeadMember,           false },
        { "dead_member_priority",    G_DeadMemberPriority,   false },
        { "dispel_candidate",        G_DispelCandidate,      false, 1 },
        { "dispel_disease_poison_magic", G_DispelDiseasePoisonMagic, false },
        { "lowest_mana_caster",      G_LowestManaCaster,     false },
        { "in_battleground",         G_InBattleground,       false },
        { "in_arena",                G_InArena,              false },
        { "under_player_attack",     G_UnderPlayerAttack,    false },
        { "self_level",              G_SelfLevel,            false },
        { "self_power",              G_SelfPower,            false },
        { "own_aura_up",             G_OwnAuraUp,            false, 1 },
        { "self_aura_remaining",     G_SelfAuraRemaining,    false, 1 },  // emitter column `self_aura_remaining_max_ms`
        { "self_aura_amount_hp_pct", G_SelfAuraAmountHpPct,  false, 2 },
        { "weapon_imbued",           G_WeaponImbued,         false, 1 },
        { "poison_class_up",         G_PoisonClassUp,        false, 1 },
        { "heal_not_needed",         G_HealNotNeeded,        false, 1 },
        { "dot_still_running",       G_DotStillRunning,      false, 1 },
        { "target_aura",             G_TargetAura,           false, 1 },
        { "target_aura_remaining",   G_TargetAuraRemaining,  false, 1 },
        { "target_aura_stacks",      G_TargetAuraStacks,     false, 1 },  // emitter column `target_aura_stacks`
        { "target_hp_pct",           G_TargetHpPct,          false },
        // The step target's health `Bot.Heal.PredictMs` ahead (`ProjectedHealthPct`).
        { "target_projected_hp_pct", G_TargetProjectedHpPct, false },
        // The enemy damage landing on the step target within N ms (cast bars and SmartAI
        // predicted casts), % of its max health; `lead_absorb|lead_external|lead_heal` read the
        // `Bot.Heal.LeadMs.*` key of that heal action type.
        { "target_incoming_pct",     G_TargetIncomingPct,    false, 1 },
        { "target_distance",         G_TargetDistance,       false },  // emitter column `min_range`
        { "target_enemies_within",   G_TargetEnemiesWithin,  false },
        // Voidspark's demanded gate surface (mapper emits; engine answers) ---------
        { "cd_remaining",            G_CdRemaining,          false, 1 },
        { "ready_ms",                G_ReadyMs,              false, 1 },
        { "find_pet_aura",           G_FindPetAura,          false, 1 },
        { "group_has_mechanic",      G_GroupHasMechanic,     false, 1 },
        { "group_tank_guid",         G_GroupTankGuid,        false },
        { "group_tank_hp",           G_GroupTankHp,          false },
        { "group_tank_max_hp",       G_GroupTankMaxHp,       false },
        { "interruptible_caster_guid", G_InterruptibleCasterGuid, false },
        { "is_casting",              G_ElemIsCasting,        true  },
        { "is_in_instance",          G_IsInInstance,         false },
        { "lowest_hp_on_map_role",   G_LowestHpOnMapRole,    false },
        { "lowest_mana_caster_hp",   G_LowestManaCasterHp,   false },
        { "melee_attackers_within",  G_MeleeAttackersWithin, false, 1 },
        { "movement",                G_Movement,             false },
        { "movement_is_mounted",     G_MovementIsMounted,    false },
        { "resting",                 G_Resting,              false },
        // The bot's own row's `ready` condition holds (`BotRotationMgr::IsReadyForCombat`).
        { "ready_for_combat",        G_ReadyForCombat,       false },
        { "first_gather",            G_FirstGather,          false },
        // The bot pulls a chained gather of its run: 1 while it draws and brings the pack, 2 while it stands for the pack
        // to close on it (`BotPullChainOrders::PullGatherPhase`), 0 otherwise.
        { "pull_gather",             G_PullGather,           false },
        // Milliseconds since the stand of the run's chained gather with a guide stand began, while that chain gathers or
        // fights (at least 1), 0 otherwise (`BotPullChainOrders::PullStandMs`).
        { "stand_ms",                G_StandMs,              false },
        // Milliseconds until the tank that brings a drawn gather back is at its `Party` stand, -1 while it still draws, at the
        // stand and outside a gather (`BotPullApproachOrders::StandInMs`).
        { "stand_in_ms",             G_StandInMs,            false },
        // Milliseconds until the pack the run's puller draws stands, its waits on the way included, -1 once it closes at the stand and outside a
        // gather (`BotPullApproachOrders::GatherInMs`).
        { "gather_in_ms",            G_GatherInMs,           false },
        // The pack of the run's chained gather stands stacked on its puller: at least the second argument's percent of the
        // creatures fighting the party within the first argument's yards of it or of the bot's own target at the stand and in
        // the first seconds of a boss pulled with a carried pack, false while the gather is drawn, true outside a chained
        // gather and once the stand ended (`BotPullApproachOrders::PackStacked`).
        { "pack_stacked",            G_PackStacked,          false, 2 },
        // `off_pack(yd)`: the pack the tank fights stands away from the bot and its target (`BotPullApproachOrders::OffPack`).
        { "off_pack",                G_OffPack,              false, 1 },
        // The party's enemies cast about as fast as its interrupts come back (`BotRotationMgr::InterruptsShort`).
        { "interrupts_short",        G_InterruptsShort,      false },
        { "carries",                 G_Carries,              false, 1 },
        { "movement_is_flying",      G_MovementIsFlying,     false },
        { "pet_can_bloodlust",       G_PetCanBloodlust,      false },
        // This bot is its group's raid haste caster: of the members on its map that can cast a raid haste spell,
        // the first by class (mage, shaman, evoker, hunter pet) then lowest guid; false for every member while one
        // of them carries an exhaustion aura, so one cast serves the whole group.
        { "lust_caster",             G_LustCaster,           false },
        // The bot's party has planned its raid haste for a fight the damage potion would not be back for (`BotLustOrders`).
        { "potion_waits_for_lust",   G_PotionWaitsForLust,   false },
        // The bot's party keeps a ready major cooldown (90 s; `burst_waits`: the cooldown of the spell in the argument) for a stand:
        // the pack does not stand yet, or a later fight is worth the wait (`BotLustOrders::BurstWaits`).
        { "burst_waits_for_stand",   G_BurstWaitsForStand,   false },
        { "burst_waits",             G_BurstWaits,           false, 1 },
        // `burst_in_ms(spell)`: the ms until the bot's next press of the spell in its party's burst plan, 0 while its window is there, -1 when
        // none is known (`BotBurstOrders::PressInMs`).
        { "burst_in_ms",             G_BurstInMs,            false, 1 },
        // `boss_near(spell)`: an encounter boss's first blow, or the stand of the raid haste, comes before the spell would be back, and the use is worth keeping for it
        // (`BotBurstOrders::BossNear`).
        { "boss_near",               G_BossNear,             false, 1 },
        // `target_lives(spell)`: the target is worth the long cooldown that works on it alone (`TakesLongCooldown`).
        { "target_lives",            G_TargetLives,          false, 1 },
        // The bot fights a boss: its instance's encounter is in progress, or its victim is a boss creature or
        // (outside a raid) has ten times the bot's maximum health.
        { "boss_fight",              G_BossFight,            false },
        { "keystone_running",        G_KeystoneRunning,      false },
        { "keystone_start_ms",       G_KeystoneStartMs,      false },
        // The bot's instance has an encounter boss's fight in progress (`InstanceScript::IsEncounterInProgress`).
        { "encounter_in_progress",   G_EncounterInProgress,  false },
        // The spell (a raid haste spell or a major cooldown) is held for the next boss of the bot's instance: out of a
        // boss fight, a raid haste spell while a boss is left, any other spell while the next boss's pull is nearer
        // (`BOT_RESERVE_YD_PER_S`) than the spell's cooldown; an instance with no guided run holds it out of every boss
        // fight. False outside an instance.
        { "boss_reserve",            G_BossReserve,          false, 1 },
        // The bot's run is in a boss pull's pre-pull phase and the spell, started now, lands at the moment the
        // countdown times the openers to (its cast ends then; its missile's flight comes on top).
        { "prepull_opener",          G_PrePullOpener,        false, 1 },
        // The boss of the bot's run's pre-pull phase (none outside it).
        { "prepull_target",          G_PrePullTarget,        false },
        { "pet_guid",                G_PetGuid,              false },
        { "pet_hp_pct",              G_PetHpPct,             false },
        { "pet_has_spell",           G_PetHasSpell,          false, 1 },
        { "pet_is_summon_of",        G_PetIsSummonOf,        false, 1 },
        { "pet_aura_remaining",      G_PetAuraRemaining,     false, 1 },
        // The bot owns an area trigger its cast of that spell created (Efflorescence 145205): a ground
        // effect with no aura on the caster and no cooldown is recast only once its area is gone.
        { "areatrigger_active",      G_AreaTriggerActive,    false, 1 },
        { "charges",                 G_Charges,              false, 1 },
        // The bot's own casts of the named spell ids that are launched and have not hit yet (a missile
        // with travel time: its Spell sits in SPELL_STATE_LAUNCHED on the caster's event queue until
        // the last target is processed).
        { "in_flight",               G_InFlight,             false, 1 },
        { "victim_info_x",           G_VictimInfoX,          false },
        { "victim_info_y",           G_VictimInfoY,          false },
        { "victim_info_z",           G_VictimInfoZ,          false },
        { "kick_target_guid",        G_KickTargetGuid,       false },
        { "hamstring_target_hp",     G_HamstringTargetHp,    false },
        { "lowest_mana_caster_guid", G_LowestManaCasterGuid, false },
        { "lowest_mana_caster_mana", G_LowestManaCasterMana, false },
        { "lowest_mana_caster_max_mana", G_LowestManaCasterMaxMana, false },
        { "lowest_friend_guid",      G_LowestFriendGuid,     false },
        { "lowest_friend_valid",     G_LowestFriendValid,    false },
        { "lowest_friend_hp_pct",    G_LowestFriendHpPct,    false },
        // the value-helper pointer selectors (mapper spec §1.2); as expressions they are their own
        // truthiness, as targets they go through the generic `at <pointer-gate>` path.
        { "cc_target",               G_CcTarget,             false },
        { "dispel_target",           G_DispelTarget,         false },
        { "dispel_curse",            G_DispelCurse,          false },
        { "dispel_curse_poison",     G_DispelCursePoison,    false },
        { "dispel_disease_poison",   G_DispelDiseasePoison,  false },
        { "dispel_magic_curse",      G_DispelMagicCurse,     false },
        { "dispel_magic_disease_poison", G_DispelMagicDiseasePoison, false },
        { "dispel_magic_poison",     G_DispelMagicPoison,    false },
        { "hammer_of_justice_target", G_HammerOfJusticeTarget, false },
        { "hamstring_target",        G_HamstringTarget,      false },
        { "lowest_friend",           G_LowestFriend,         false },
        { "prescience_target",       G_PrescienceTarget,     false },
        { "top_damage_ally",         G_TopDamageAlly,        false, 1 },
        // The group member within the second argument's yards of the bot whose first-argument-yard circle holds the most alive
        // group members (`FindAllyCluster`), and that member count.
        { "ally_cluster",            G_AllyCluster,          false, 2 },
        { "ally_cluster_count",      G_AllyClusterCount,     false, 2 },
        // The spot within the second argument's yards of the bot whose first argument's yard circle holds the party's lowest
        // member and the most others (`FindAllyLink`): as a `cast_at` target the spell lands on the spot itself, and that count.
        { "ally_link",               G_AllyLink,             false, 2 },
        { "ally_link_count",         G_AllyLinkCount,        false, 2 },
        // The fighting enemy within the second argument's yards and line of sight of the bot whose first-argument-yard circle
        // holds the most fighting enemies (`FindEnemyCluster`: a targeted area spell's aim at a drawn pack), and that count
        // (the centre included); a third argument of 1 counts only the enemies the bot has no threat on yet (a tag's aim).
        { "enemy_cluster",           G_EnemyCluster,         false, 2 },
        { "enemy_cluster_count",     G_EnemyClusterCount,    false, 2 },
        // The fighting enemy with the most health left within the argument's yards, in sight and in front of the bot (`FindHealthiestEnemy`: a
        // spell that pays out after some seconds).
        { "healthiest_enemy",        G_HealthiestEnemy,      false, 1 },
        // The creature a tank strikes at range because its own strikes have not won it: it fights the party between the first and the
        // second argument's yards from the bot (`FindUnstruckEnemy`).
        { "unstruck_enemy",          G_UnstruckEnemy,        false, 2 },
        // The creature within the argument's yards that strikes the whole party for as long as it lives (`FindBurningEnemy`).
        { "burning_enemy",           G_BurningEnemy,         false, 1 },
        // Whether the bot strikes such a creature on instead of healing itself for the argument's percent (`BotAI::StrikesBurnerOn`), and
        // whether area damage reaches the bot's victim (`BotAI::AreaReaches`).
        { "burner_first",            G_BurnerFirst,          false, 1 },
        { "victim_takes_area",       G_VictimTakesArea,      false },
        // The most fighting enemies one of the bot's shapes strikes at its facing now (`BotPackFacing::Struck`): a cone of the
        // first argument's yards and the second argument's degrees (90 when absent), and its recent cone and line abilities
        // (`BotAI::PackShapes`).
        { "enemies_in_front",        G_EnemiesInFront,       false, 1 },
        // element fields ---------------------------------------------------------
        { "mana",                    G_ElemMana,             true  },
        { "is_self",                 G_ElemIsSelf,           true  },
        // The member's specialization fights from range.
        { "is_ranged",               G_ElemIsRanged,         true  },
        { "is_harmful",              G_ElemIsHarmful,        true  },
        { "dispel_type",             G_ElemDispelType,       true  },
        { "dispellable",             G_ElemDispellable,      true, 1 },
        // A `party_members` element carries a harmful aura of dispel type N, dispellable now, that deals periodic damage.
        { "dispellable_dot",         G_ElemDispellableDot,   true, 1 },
        // `physical_aura_lowest_pct`: the lowest health % the enemies' physical periodic damage on a `party_members` element (bleeds) leaves
        // it, the healing it receives counted (`AuraLossOf`); 100 without any.
        { "physical_aura_lowest_pct", G_ElemPhysicalAuraLowestPct, true },
        { "hp",                      G_ElemHp,               true  },
        { "max_hp",                  G_ElemMaxHp,            true  },
        { "hp_pct",                  G_ElemHpPct,            true  },
        { "guid",                    G_ElemGuid,             true  },
        { "alive",                   G_ElemAlive,            true  },
        { "spell_id",                G_ElemSpellId,          true  },
        { "stacks",                  G_ElemStacks,           true  },
        { "remaining_ms",            G_ElemRemainingMs,      true  },
        // The target blocks' facts - `caught` is the bot's, the rest an element's.
        { "caught",                  G_Caught,               false },
        { "reach",                   G_Reach,                false },
        // Grab_and_go's leaving phase holds (`BotTargetMgr::UpdateGrab`); both evaluators answer it.
        { "leaving",                 G_Leaving,              false },
        // The questing pack retreat is under way (`BotQuestMgr::IsRetreating`): the `_shared/leaving_<class>.dsl`
        // kits run on it as on `leaving`.
        { "retreating",              G_Retreating,           false },
        // The approach lane planner holds the bot outside an avoid creature's reach (target blocks only).
        { "approach_hold",           G_ApproachHold,         false },
        { "distance",                G_ElemDistance,         true  },
        // A party member stands still in a pending impact it has to have walked out of by now (`BotHazard::ImpactDueInMs`).
        { "impact_stuck",            G_ElemImpactStuck,      true  },
        // An enemy root holds the bot (`BotHazard::EnemyRootLeftMs`); an enemy root holds the bot, or a `party_members` element, in
        // an area strike it has to be freed from now to leave in time (`BotHazard::HeldInStrike`).
        { "self_rooted",             G_SelfRooted,           false },
        { "held_in_strike",          G_HeldInStrike,         true  },
        { "pack",                    G_ElemPack,             true  },
        { "is_objective",            G_ElemIsObjective,      true  },
        // A `party_members` element's predicted incoming damage within N ms, % of its max
        // health (the `target_incoming_pct` value of that member); `lead_*` symbols as there.
        { "incoming_pct",            G_ElemIncomingPct,      true, 1 },
        // A `party_members` element's projected health (`target_projected_hp_pct` of that member) and its projected health
        // loss within N ms (the loss term of the same projection, every source on the health scale).
        { "projected_hp_pct",        G_ElemProjectedHpPct,   true  },
        { "projected_loss_pct",      G_ElemProjectedLossPct, true, 1 },
        // The survival projection's consumers. `self_deadly`: the bot's own projection is deadly (after
        // the claimed externals); `deadly`: a party member's; `deadly_by_ability`: the driver is a boss
        // ability or a hit that alone takes the member below the floor, never melee attrition; `external_claimed`: a party
        // external or defensive already claims the member's predicted hit; `group_cooldown_claimed`: a group cooldown stands
        // for this window (or a party healer still has the first call); `deadly_count`: the members projected deadly;
        // `group_cooldown_members`: `Bot.Timeline.GroupCooldownMembers`. Each reads false/0 with its key at 0.
        { "self_deadly",             G_SelfDeadly,           false },
        { "target_external_claimed", G_TargetExternalClaimed, false },
        { "group_cooldown_claimed",  G_GroupCooldownClaimed, false },
        // `defensive_held`: the rule's own defensive is kept for the party's next raid damage window, which comes before
        // the defensive's cooldown would end, while the bot is not projected to die before it (`DefensiveHeldForWindow`).
        { "defensive_held",          G_DefensiveHeld,        false },
        // `stance_due(ID)`: a blow ahead of the bot in a party of five would leave it near death without its stance ID (`BotDefensiveOrders::WearsStance`).
        { "stance_due",              G_StanceDue,            false, 1 },
        // `aura_loss_pct(N)`: what the enemy periodic damage on the bot of dispel type N (0: any) takes, % of its maximum health,
        // until each aura ends or the dispel plan expects it gone; `aura_lowest_pct`: the lowest health % all of it leaves the
        // bot, the healing it receives counted (`AuraLossOf`).
        { "aura_loss_pct",           G_AuraLossPct,          false, 1 },
        { "aura_lowest_pct",         G_AuraLowestPct,        false },
        // `physical_loss_pct(ms)`: the physical damage due on the bot within N ms (swings, attackers walking in, bleeds), % of its maximum
        // health before absorbs; `marked_physical_pct(ms)`: `marked_hit_pct` over the physical hits only.
        { "physical_loss_pct",       G_PhysicalLossPct,      false, 1 },
        // `magic_loss_pct(ms)`: the damage that is not physical due on the bot within N ms (casts, ticks), % of its maximum health before absorbs.
        { "magic_loss_pct",          G_MagicLossPct,         false, 1 },
        { "marked_physical_pct",     G_MarkedPhysicalPct,    false, 1 },
        // `hostile_channel_ms`: how long the longest harmful aura an enemy channels on the bot still runs, 0 with none.
        { "hostile_channel_ms",      G_HostileChannelMs,     false },
        { "deadly_count",            G_DeadlyCount,          false },
        // The sum over the party's members of each one's projected health loss within N ms (% of that member's maximum
        // health; `ProjectedHealthPct`'s loss: casts, swings in reach and of the attackers walking in, the periodic damage
        // on the member, on the health scale); `pack_arrivals(ms)`: the attackers on a member, out of their reach, that
        // arrive within N ms. `lead_*` symbols as in `target_incoming_pct`.
        { "party_incoming_pct",      G_PartyIncomingPct,     false, 1 },
        { "party_taken_pct",         G_PartyTakenPct,        false, 1 },
        { "party_lost_pct",          G_PartyLostPct,         false },
        { "pack_arrivals",           G_PackArrivals,         false, 1 },
        // Milliseconds until a hit of N percent of their maximum health or more on two members other than the tank, -1 with none; (N, M): of an
        // ability one of whose hits takes M percent or more at once, not one that comes to N in small ticks.
        { "party_hit_ms",            G_PartyHitMs,           false, 1 },
        { "group_cooldown_members",  G_GroupCooldownMembers, false },
        { "raid_cooldown_window",    G_RaidCooldownWindow,   false },
        // Milliseconds until the engaged boss's next raid damage window lands, -1 with none pending or in the pull's opening
        // (`BotRotationMgr::RaidDamageMs`).
        { "raid_damage_ms",          G_RaidDamageMs,         false },
        // The bot's trinket that shields every member is planned for a later raid damage window (`BotRotationMgr::TrinketHeld`).
        { "trinket_held",            G_TrinketHeld,          false },
        // Milliseconds until the next boss cast at the bot as its victim lands with N percent of its maximum health or more, before its
        // own absorbs, Stagger and reductions; -1 with none known (`BotRotationMgr::TankHitMs`).
        { "tank_hit_ms",             G_TankHitMs,            false, 1 },
        // The same of the hits that are not physical.
        { "magic_tank_hit_ms",       G_MagicTankHitMs,       false, 1 },
        // `touch_shell_ms(spell)`: milliseconds until the bot steps on a circle whose aura its immunity `spell` keeps off it, or until its
        // boss makes the next ones; -1 with none known (`BotRotationMgr::TouchShellMs`).
        { "touch_shell_ms",          G_TouchShellMs,         false, 1 },
        // `reflectable(ms)`: a spell of the dungeon guide's `reflect` lines ends within N ms and is, or more likely than not will be, aimed
        // at the bot (`BotRotationMgr::Reflectable`).
        { "reflectable",             G_Reflectable,          false, 1 },
        // `marked_hit_pct(ms)`: the hardest hit already aimed at the bot (a mark it carries) that lands within that many
        // milliseconds, in percent of its maximum health, after the reductions that stand and before absorbs. `random_hit_ms`: the
        // milliseconds to the next hit that is or can be aimed at the bot among several picked at random, -1 with none declared.
        { "marked_hit_pct",          G_MarkedHitPct,         false, 1 },
        { "random_hit_ms",           G_RandomHitMs,          false },
        { "deadly",                  G_ElemDeadly,           true  },
        { "deadly_by_ability",       G_ElemDeadlyByAbility,  true  },
        { "external_claimed",        G_ElemExternalClaimed,  true  }
    };

    // The enum constants a bare name may be: the family's globals plus the inner-enum values its
    // own vocabulary compares against. `unknown` is the family's "no such thing" rank (the second
    // argument of `lowest_hp_on_map(map_id, unknown, ...)`); `tank`/`healer`/`damage` are the
    // three values `role` answers with (their numbers are the family's own role order, spelled
    // here once: 1 tank, 2 healer, 3 damage).
    struct SymbolInfo { char const* Name; int64 Value; };
    constexpr SymbolInfo SYMBOLS[] =
    {
        { "true", 1 }, { "false", 0 }, { "unknown", 0 }, { "none", 0 }, { "self", 0 },
        { "tank", 1 }, { "healer", 2 }, { "damage", 3 }, { "dps", 3 },
        { "POWER_MANA", 0 }, { "POWER_RAGE", 1 }, { "POWER_FOCUS", 2 }, { "POWER_ENERGY", 3 },
        { "POWER_COMBO_POINTS", 4 }, { "POWER_RUNES", 5 }, { "POWER_RUNIC_POWER", 6 },
        { "POWER_SOUL_SHARDS", 7 }, { "POWER_LUNAR_POWER", 8 }, { "POWER_HOLY_POWER", 9 },
        { "POWER_ALTERNATE", 10 }, { "POWER_MAELSTROM", 11 }, { "POWER_CHI", 12 },
        { "POWER_INSANITY", 13 }, { "POWER_ARCANE_CHARGES", 16 }, { "POWER_FURY", 17 },
        { "POWER_PAIN", 18 }, { "POWER_ESSENCE", 19 },
        // `target_incoming_pct(<lead>)` - the lead time of a heal action type, read from
        // `Bot.Heal.LeadMs.Absorb|External|Heal` when the gate is evaluated.
        { "lead_absorb", -1 }, { "lead_external", -2 }, { "lead_heal", -3 }
    };

    // The aggregate sets (`any(<set>, <expr>)`): the family's loop shapes.
    struct SetInfo { char const* Name; Set Id; };
    constexpr SetInfo SETS[] =
    {
        { "attackers",              Set::Attackers },
        { "fightable_attackers",    Set::FightableAttackers },
        { "alive_nearby_enemies",   Set::AliveNearbyEnemies },
        { "nearby_enemies",         Set::AliveNearbyEnemies },
        { "own_auras",              Set::OwnAuras },
        { "party_members",          Set::PartyMembers },
        // The target blocks' candidate sets.
        { "in_the_way",             Set::InTheWay },
        { "objectives",             Set::Objectives },
        { "party_fights",           Set::PartyFights },
        // The ranged stand-and-pull set.
        { "in_range",               Set::InRange }
    };

    // The grammar's action targets (`dslcheck.py`'s `TARGETS`).
    struct TargetInfo { char const* Name; TargetKind Kind; };
    constexpr TargetInfo TARGET_TABLE[] =
    {
        { "victim",          TargetKind::Victim },
        { "current_target",  TargetKind::CurrentTarget },
        { "untaunted",       TargetKind::Untaunted },
        { "interruptible",   TargetKind::Interruptible },
        { "kick",            TargetKind::Kick },
        { "lowest_ally",     TargetKind::LowestAlly },
        { "lowest_mana_ally", TargetKind::LowestManaAlly },
        { "group_tank",      TargetKind::GroupTank },
        { "attacker",        TargetKind::Attacker },
        { "nearby_enemy",    TargetKind::NearbyEnemy },
        { "self",            TargetKind::Self },
        { "focus",           TargetKind::Focus },
        { "party_member",    TargetKind::PartyMember },
        // The pointer gates are resolvable `at <pointer-gate>` action targets too. They
        // carry no `TargetKind` of their own - `ParseTarget` stores the gate expression on the
        // action and the play path resolves it through `ResolveUnitGate`.
        { "victim_info",             TargetKind::PointerGate },
        { "untaunted_enemy",         TargetKind::PointerGate },
        { "interruptible_caster",    TargetKind::PointerGate },
        { "kick_target",             TargetKind::PointerGate },
        { "assigned_external_target", TargetKind::PointerGate },
        { "assigned_dispel_target",  TargetKind::PointerGate },
        { "enrage_target",           TargetKind::PointerGate },
        { "lowest_hp_on_map",        TargetKind::PointerGate },
        { "dead_member",             TargetKind::PointerGate },
        { "dead_member_priority",    TargetKind::PointerGate },
        { "dispel_candidate",        TargetKind::PointerGate },
        { "dispel_disease_poison_magic", TargetKind::PointerGate },
        { "lowest_mana_caster",      TargetKind::PointerGate },
        { "enemy_without_my_aura",   TargetKind::PointerGate },
        { "boss_missing_my_aura",    TargetKind::PointerGate },
        { "cc_target",               TargetKind::PointerGate },
        { "dispel_target",           TargetKind::PointerGate },
        { "dispel_curse",            TargetKind::PointerGate },
        { "dispel_curse_poison",     TargetKind::PointerGate },
        { "dispel_disease_poison",   TargetKind::PointerGate },
        { "dispel_magic_curse",      TargetKind::PointerGate },
        { "dispel_magic_disease_poison", TargetKind::PointerGate },
        { "dispel_magic_poison",     TargetKind::PointerGate },
        { "hammer_of_justice_target", TargetKind::PointerGate },
        { "hamstring_target",        TargetKind::PointerGate },
        { "tactic_target",           TargetKind::PointerGate },
        { "prepull_target",          TargetKind::PointerGate },
        { "lowest_friend",           TargetKind::PointerGate },
        { "prescience_target",       TargetKind::PointerGate },
        { "top_damage_ally",         TargetKind::PointerGate },
        { "ally_cluster",            TargetKind::PointerGate },
        { "ally_link",               TargetKind::PointerGate },
        { "enemy_cluster",           TargetKind::PointerGate },
        { "healthiest_enemy",        TargetKind::PointerGate },
        { "unstruck_enemy",          TargetKind::PointerGate },
        { "burning_enemy",           TargetKind::PointerGate }
    };

    Unit* Context::UnitFor(TargetKind kind) const
    {
        // The `party_member` selection depends on the rule's own band and spell, so it is asked fresh per
        // rule (it is the same group scan the row-based walker makes per tick).
        if (kind == TargetKind::PartyMember)
            return Source.UnitFor(Bot, Victim, kind, HealBandPct, StepSpell);

        size_t const idx = size_t(kind);
        if (idx >= CACHE_SLOTS)
            return Source.UnitFor(Bot, Victim, kind);

        if (!_asked[idx])
        {
            _asked[idx] = true;
            _units[idx] = Source.UnitFor(Bot, Victim, kind);
        }

        return _units[idx];
    }

    void Program::CollectSpellIds(std::vector<uint32>& out) const
    {
        for (Rule const& rule : _rules)
            if (rule.Action.Kind != ActionKind::StartAttack && rule.Action.SpellId)
                out.push_back(rule.Action.SpellId);
    }

    // -----------------------------------------------------------------------------------------
    // The parser: `dslcheck.py`'s productions, token for token.
    // -----------------------------------------------------------------------------------------
    namespace
    {
        struct ParseError { std::string What; };

        struct Token
        {
            enum class Kind : uint8 { Name, Num, Arrow, Question, Colon, Op, Punct, End };
            Kind Type = Kind::End;
            std::string Text;
            int64 Number = 0;
        };

        bool IsNameStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
        bool IsNameChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
        bool IsDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }

        class Parser
        {
        public:
            explicit Parser(Program& out, ParseMode mode) : _out(out), _mode(mode) { }

            /// Parse one rule line into \a _out. Throws ParseError.
            void ParseLine(std::string_view line, uint32 lineNumber)
            {
                Tokenize(line);
                _index = 0;

                Expect("when");
                Expr const* const guard = ParseExpr();
                Expect("->");
                Action action = ParseAction();
                if (!AtEnd())
                    throw ParseError{ Trinity::StringFormat("trailing token '{}' after the action", Current().Text) };

                Rule rule;
                rule.Guard = guard;
                rule.Action = std::move(action);
                rule.Line = lineNumber;
                _out.AddRule(std::move(rule));
            }

        private:
            Token const& Current() const { return _tokens[std::min(_index, _tokens.size() - 1)]; }
            bool AtEnd() const { return _index >= _tokens.size() || Current().Type == Token::Kind::End; }

            void Expect(char const* text)
            {
                if (AtEnd() || Current().Text != text)
                    throw ParseError{ Trinity::StringFormat("expected '{}', got '{}'", text,
                        AtEnd() ? "<end of rule>" : Current().Text) };
                ++_index;
            }

            void Tokenize(std::string_view line)
            {
                _tokens.clear();
                size_t i = 0;
                while (i < line.size())
                {
                    char const c = line[i];
                    if (std::isspace(static_cast<unsigned char>(c)))
                    {
                        ++i;
                        continue;
                    }

                    if (c == '-')
                    {
                        if (i + 1 < line.size() && line[i + 1] == '>')
                        {
                            _tokens.push_back({ Token::Kind::Arrow, "->", 0 });
                            i += 2;
                            continue;
                        }
                        _tokens.push_back({ Token::Kind::Op, "-", 0 });
                        ++i;
                        continue;
                    }
                    if (c == '?') { _tokens.push_back({ Token::Kind::Question, "?", 0 }); ++i; continue; }
                    if (c == ':') { _tokens.push_back({ Token::Kind::Colon, ":", 0 }); ++i; continue; }
                    if (c == '(' || c == ')' || c == ',')
                    {
                        _tokens.push_back({ Token::Kind::Punct, std::string(1, c), 0 });
                        ++i;
                        continue;
                    }
                    if (c == '<' || c == '>' || c == '=' || c == '!')
                    {
                        std::string op(1, c);
                        if (i + 1 < line.size() && line[i + 1] == '=')
                        {
                            op.push_back('=');
                            i += 2;
                        }
                        else
                        {
                            if (c == '=')
                                throw ParseError{ "unexpected '=' (the comparison operators are ==, !=, <, <=, >, >=)" };
                            ++i;
                        }
                        _tokens.push_back({ Token::Kind::Op, op, 0 });
                        continue;
                    }
                    if (c == '+' || c == '*') { _tokens.push_back({ Token::Kind::Op, std::string(1, c), 0 }); ++i; continue; }
                    if (c == '/') { _tokens.push_back({ Token::Kind::Op, "/", 0 }); ++i; continue; }
                    if (IsDigit(c))
                    {
                        size_t const begin = i;
                        while (i < line.size() && IsDigit(line[i]))
                            ++i;
                        int64 const value = std::strtoll(std::string(line.substr(begin, i - begin)).c_str(), nullptr, 10);
                        _tokens.push_back({ Token::Kind::Num, std::string(line.substr(begin, i - begin)), value });
                        continue;
                    }
                    if (IsNameStart(c))
                    {
                        size_t const begin = i;
                        while (i < line.size() && IsNameChar(line[i]))
                            ++i;
                        _tokens.push_back({ Token::Kind::Name, std::string(line.substr(begin, i - begin)), 0 });
                        continue;
                    }

                    throw ParseError{ Trinity::StringFormat("no token at offset {}: '{}'", i, line.substr(i, 24)) };
                }

                _tokens.push_back({ Token::Kind::End, "", 0 });
            }

            // expr := ternary
            Expr const* ParseExpr()
            {
                Expr const* node = ParseOr();
                if (!AtEnd() && Current().Type == Token::Kind::Question)
                {
                    ++_index;
                    Expr const* const yes = ParseExpr();
                    if (AtEnd() || Current().Type != Token::Kind::Colon)
                        throw ParseError{ Trinity::StringFormat("expected ':', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                    Expr const* const no = ParseExpr();
                    Expr expr;
                    expr.Type = Expr::Kind::Ternary;
                    expr.Args = { node, yes, no };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseOr()
            {
                Expr const* node = ParseAnd();
                while (!AtEnd() && Current().Text == "or")
                {
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::Or;
                    expr.Args = { node, ParseAnd() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseAnd()
            {
                Expr const* node = ParseNot();
                while (!AtEnd() && Current().Text == "and")
                {
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::And;
                    expr.Args = { node, ParseNot() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseNot()
            {
                if (!AtEnd() && Current().Text == "not")
                {
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::Not;
                    expr.Args = { ParseNot() };
                    return _out.Alloc(std::move(expr));
                }

                return ParseComparison();
            }

            Expr const* ParseComparison()
            {
                Expr const* node = ParseSum();
                while (!AtEnd() && Current().Type == Token::Kind::Op)
                {
                    uint32 op = 0;
                    if (!ComparisonOp(Current().Text, op))
                        break;
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::Cmp;
                    expr.Op = op;
                    expr.Args = { node, ParseSum() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseSum()
            {
                Expr const* node = ParseProduct();
                while (!AtEnd() && Current().Type == Token::Kind::Op
                    && (Current().Text == "+" || Current().Text == "-"))
                {
                    bool const add = Current().Text == "+";
                    ++_index;
                    Expr expr;
                    expr.Type = add ? Expr::Kind::Add : Expr::Kind::Sub;
                    expr.Args = { node, ParseProduct() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseProduct()
            {
                Expr const* node = ParseAtom();
                while (!AtEnd() && Current().Type == Token::Kind::Op
                    && (Current().Text == "*" || Current().Text == "/"))
                {
                    bool const mul = Current().Text == "*";
                    ++_index;
                    Expr expr;
                    expr.Type = mul ? Expr::Kind::Mul : Expr::Kind::Div;
                    expr.Args = { node, ParseAtom() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseAtom()
            {
                if (AtEnd())
                    throw ParseError{ "unexpected end of rule in an expression" };

                if (Current().Type == Token::Kind::Punct && Current().Text == "(")
                {
                    ++_index;
                    Expr const* const inner = ParseExpr();
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                    return inner;
                }

                if (Current().Type == Token::Kind::Num)
                {
                    Expr expr;
                    expr.Type = Expr::Kind::Number;
                    expr.Number = Current().Number;
                    ++_index;
                    return _out.Alloc(std::move(expr));
                }

                if (Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("unexpected '{}' in an expression", Current().Text) };

                std::string const name = Current().Text;
                ++_index;

                bool const called = !AtEnd() && Current().Type == Token::Kind::Punct && Current().Text == "(";

                // any(<set>, <expr>) / count(<set>, <expr>) / first(<set>, <expr>), and the
                // rankings nearest / lowest_hp / edge(<set>, <expr>)
                if (called && IsQuantifier(name))
                {
                    ++_index;   // '('
                    if (AtEnd() || Current().Type != Token::Kind::Name)
                        throw ParseError{ Trinity::StringFormat("'{}'() needs a set name, got '{}'", name,
                            AtEnd() ? "<end of rule>" : Current().Text) };

                    uint32 set = 0;
                    if (!SetNamed(Current().Text, set))
                        throw ParseError{ Trinity::StringFormat("unknown set '{}'", Current().Text) };
                    ++_index;

                    if (AtEnd() || Current().Text != ",")
                        throw ParseError{ Trinity::StringFormat("'{}'() needs ',' after its set, got '{}'", name,
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    Expr const* const element = ParseExpr();
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    Expr setExpr;
                    setExpr.Type = Expr::Kind::Number;
                    setExpr.Number = set;

                    Expr expr;
                    expr.Type = name == "any" ? Expr::Kind::Any
                        : name == "count" ? Expr::Kind::Count
                        : name == "nearest" ? Expr::Kind::Nearest
                        : name == "lowest_hp" ? Expr::Kind::LowestHp
                        : name == "edge" ? Expr::Kind::Edge
                        : Expr::Kind::First;
                    expr.Args = { _out.Alloc(std::move(setExpr)), element };
                    return _out.Alloc(std::move(expr));
                }

                // A name that is no gate at all: an enum constant (`unknown`, `tank`) when it is
                // bare, engine surface to add when it is called - refused by name, never read as
                // false (`dslcheck.py` is permissive about names, this evaluator is not).
                GateInfo const* const gateInfo = GateNamed(name);
                if (!gateInfo)
                {
                    if (called)
                        throw ParseError{ Trinity::StringFormat("unknown gate '{}' (engine surface to add)", name) };

                    // A **derived** spell before a constant symbol: `ready(taunt)` is how a rotation
                    // asks whether the bot's own class taunt is up, and a rotation that names one is
                    // recorded as referencing it (the id is resolved per bot at runtime).
                    if (DerivedSpellInfo const* const derived = DerivedNamed(name))
                    {
                        _out.NoteDerived(derived->Id);

                        Expr node;
                        node.Type = Expr::Kind::Derived;
                        node.Derived = derived->Id;
                        return _out.Alloc(std::move(node));
                    }

                    Expr symbol;
                    symbol.Type = Expr::Kind::Symbol;
                    symbol.Number = LookupSymbol(name);
                    return _out.Alloc(std::move(symbol));
                }

                // `carries(<category>)` takes a use_item category **name**
                // (drink|food|heal_potion|mana_potion|healthstone|flask), resolved here to its number;
                // an unknown name refuses the rotation like an unknown set.
                if (called && gateInfo->Id == G_Carries)
                {
                    ++_index;   // '('
                    BotConsumables::Category category;
                    if (AtEnd() || Current().Type != Token::Kind::Name
                        || !BotConsumables::ParseCategory(Current().Text, category))
                        throw ParseError{ Trinity::StringFormat("'carries'() needs a category (drink|food|heal_potion|mana_potion|healthstone|flask), got '{}'",
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    Expr arg;
                    arg.Type = Expr::Kind::Number;
                    arg.Number = uint32(category);

                    Expr expr;
                    expr.Type = Expr::Kind::Gate;
                    expr.Gate = uint32(G_Carries);
                    expr.Args = { _out.Alloc(std::move(arg)) };
                    return _out.Alloc(std::move(expr));
                }

                Expr expr;
                expr.Type = Expr::Kind::Gate;
                expr.Gate = uint32(gateInfo->Id);
                if (called)
                {
                    ++_index;   // '('
                    if (!AtEnd() && Current().Text != ")")
                    {
                        expr.Args.push_back(ParseExpr());
                        while (!AtEnd() && Current().Text == ",")
                        {
                            ++_index;
                            expr.Args.push_back(ParseExpr());
                        }
                    }
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                }

                // Every gate body answers `node.Args.empty() ? 0` (or reads `Args[0]` behind
                // that test), so a gate with fewer arguments than the body reads, a bare name included, is a rule
                // that is silently always false - the typo'd-gate failure class again. The
                // table's fourth column is the body's own minimum: the body sets it, never the
                // call sites (a declared arity that is too high would refuse a rotation the
                // engine plays today). `Load` stamps the line onto this and refuses the
                // rotation all-or-nothing, exactly like the unknown gate above.
                if (expr.Args.size() < gateInfo->Arity)
                    throw ParseError{ Trinity::StringFormat("gate '{}' needs {} argument(s), got {}",
                        name, uint32(gateInfo->Arity), uint32(expr.Args.size())) };

                return _out.Alloc(std::move(expr));
            }

            Action ParseAction()
            {
                if (AtEnd() || Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("expected an action, got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };

                std::string const verb = Current().Text;
                ++_index;

                Action action;
                // The two id-less, target-less verbs (the mapper's `DoNothing` and
                // `DoCancelHealForSwap`), handled before the spell-id block below.
                if (verb == "noop")         { action.Kind = ActionKind::Noop; return action; }

                // A target block engages, rests or holds (`noop`) and does nothing else; a
                // rotation never engages or rests (the target layer owns the victim).
                if (verb == "engage" || verb == "rest")
                {
                    if (_mode != ParseMode::Targeting)
                        throw ParseError{ Trinity::StringFormat("'{}' is a target-block verb, not a rotation action", verb) };
                    if (verb == "engage")
                    {
                        action.Kind = ActionKind::Engage;
                        action.Target = ParseTarget(&action.TargetExpr);
                        return action;
                    }
                    action.Kind = ActionKind::Rest;
                    // `rest ready` holds until the bot's `ready_for_combat` condition is true.
                    if (!AtEnd() && Current().Type == Token::Kind::Name && Current().Text == "ready")
                    {
                        action.RestReady = true;
                        ++_index;
                        return action;
                    }
                    // `rest mana <pct>` holds on the bot's mana (the name token before the number).
                    if (!AtEnd() && Current().Type == Token::Kind::Name && Current().Text == "mana")
                    {
                        action.RestMana = true;
                        ++_index;
                    }
                    if (AtEnd() || Current().Type != Token::Kind::Num || Current().Number < 1 || Current().Number > 100)
                        throw ParseError{ Trinity::StringFormat("'rest' needs 'ready' or a health percentage 1..100, got '{}'",
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    action.RestPct = uint8(Current().Number);
                    ++_index;
                    return action;
                }
                if (_mode == ParseMode::Targeting)
                    throw ParseError{ Trinity::StringFormat("a target block only engages, rests or holds (noop), got '{}'", verb) };
                if (verb == "cancel_cast")  { action.Kind = ActionKind::CancelCast; return action; }
                // `cancel_channel` - id-less and target-less, like `cancel_cast`.
                if (verb == "cancel_channel") { action.Kind = ActionKind::CancelChannel; return action; }

                // `use_trinket` - id-less and target-less: the first ready on-use trinket effect, at the victim when it
                // takes an enemy target.
                if (verb == "use_trinket") { action.Kind = ActionKind::UseTrinket; return action; }

                // `use_item <category> [spell]` - the strongest usable bag item of the category, on the bot; with a
                // number, the item whose on-use spell it is when one is carried.
                if (verb == "use_item")
                {
                    if (AtEnd() || Current().Type != Token::Kind::Name)
                        throw ParseError{ "use_item needs a category (drink, food, heal_potion, mana_potion, healthstone, flask or damage_potion)" };
                    BotConsumables::Category category;
                    if (!BotConsumables::ParseCategory(Current().Text, category))
                        throw ParseError{ Trinity::StringFormat("unknown use_item category '{}' (expected drink, food, heal_potion, mana_potion, healthstone, flask or damage_potion)", Current().Text) };
                    ++_index;
                    action.Kind = ActionKind::UseItem;
                    action.ItemCategory = uint8(category);
                    if (!AtEnd() && Current().Type == Token::Kind::Num)
                    {
                        action.ItemSpell = uint32(Current().Number);
                        ++_index;
                    }
                    return action;
                }

                if (verb == "start_attack")
                {
                    action.Kind = ActionKind::StartAttack;
                    action.Chain.push_back(ParseTarget(nullptr));
                    while (!AtEnd() && Current().Text == "else")
                    {
                        ++_index;
                        action.Chain.push_back(ParseTarget(nullptr));
                    }
                    return action;
                }

                if (verb == "cast")         action.Kind = ActionKind::Cast;
                else if (verb == "pet_cast") action.Kind = ActionKind::PetCast;
                else if (verb == "cast_at")  action.Kind = ActionKind::CastAt;
                else
                    throw ParseError{ Trinity::StringFormat("unknown action '{}' (expected cast, pet_cast, cast_at, start_attack, use_item, use_trinket, noop, cancel_cast or cancel_channel)", verb) };

                // The id is a number or a **derived** spell's name (`cast taunt untaunted`): the
                // latter is stored as the kind, because its id depends on the bot and cannot be a
                // literal in a rotation row that every class plays. The rotation records the reference
                // so a consumer can ask whether it names one.
                if (!AtEnd() && Current().Type == Token::Kind::Name)
                    if (DerivedSpellInfo const* const derived = DerivedNamed(Current().Text))
                    {
                        action.Derived = derived->Id;
                        _out.NoteDerived(derived->Id);
                        ++_index;
                    }

                if (action.Derived == DerivedSpell::None)
                {
                    if (AtEnd() || Current().Type != Token::Kind::Num)
                        throw ParseError{ Trinity::StringFormat("'{}' needs a spell id, got '{}'", verb,
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    action.SpellId = uint32(Current().Number);
                    ++_index;
                }

                if (action.Kind == ActionKind::CastAt)
                {
                    Expect("at");
                    action.Target = ParseTarget(&action.TargetExpr);
                }
                else if (!AtEnd() && !(Current().Type == Token::Kind::Name && (Current().Text == "empower" || Current().Text == "pool")))
                    action.Target = ParseTarget(&action.TargetExpr);

                ParseEmpower(action);
                ParsePool(action);
                return action;
            }

            /// The optional last tail `pool` (on `cast` only, after any `empower N`).
            void ParsePool(Action& action)
            {
                if (AtEnd() || Current().Type != Token::Kind::Name || Current().Text != "pool")
                    return;
                if (action.Kind != ActionKind::Cast)
                    throw ParseError{ "'pool' is only valid on cast" };
                ++_index;
                action.Pool = true;
            }

            /// The optional trailing `empower N` (release rank of an empower spell).
            void ParseEmpower(Action& action)
            {
                if (AtEnd() || Current().Type != Token::Kind::Name || Current().Text != "empower")
                    return;
                if (action.Kind == ActionKind::PetCast)
                    throw ParseError{ "'empower' is only valid on cast and cast_at" };
                ++_index;
                if (AtEnd() || Current().Type != Token::Kind::Num)
                    throw ParseError{ "'empower' needs a rank number" };
                uint32 const rank = uint32(Current().Number);
                ++_index;
                if (!action.SpellId)
                    throw ParseError{ "'empower' needs a literal spell id" };
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
                if (!info)
                    throw ParseError{ Trinity::StringFormat("'empower' on unknown spell {}", action.SpellId) };
                if (!info->IsEmpowerSpell())
                    throw ParseError{ Trinity::StringFormat("'empower {}' on spell {}, which is not an empower spell", rank, action.SpellId) };
                size_t const stages = info->EmpowerStageThresholds.size();
                if (rank < 1 || rank > stages)
                    throw ParseError{ Trinity::StringFormat("'empower {}' out of range for spell {} (1..{})", rank, action.SpellId, stages) };
                action.EmpowerRank = uint8(rank);
            }

            /// A target position. A named `TARGET_TABLE` row returns its `TargetKind`; a
            /// `PointerGate` row (or a `first(...)`/`any(...)`/`count(...)` quantifier) is stored
            /// as a gate expression in \a gateExpr (when the caller carries one) and returns
            /// `TargetKind::None` - the play path resolves it through `ResolveUnitGate`.
            TargetKind ParseTarget(Expr const** gateExpr)
            {
                if (AtEnd() || Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("expected a target, got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };

                std::string const name = Current().Text;
                for (TargetInfo const& info : TARGET_TABLE)
                {
                    if (name != info.Name)
                        continue;

                    if (info.Kind == TargetKind::PointerGate)
                    {
                        if (!gateExpr)
                            throw ParseError{ Trinity::StringFormat("target '{}' is not allowed in an attack chain", name) };
                        *gateExpr = ParseExpr();
                        return TargetKind::None;
                    }

                    ++_index;
                    return info.Kind;
                }

                if (gateExpr && IsQuantifier(name))
                {
                    *gateExpr = ParseExpr();
                    return TargetKind::None;
                }

                throw ParseError{ Trinity::StringFormat("unknown target '{}'", name) };
            }

            static bool IsQuantifier(std::string const& name)
            {
                return name == "any" || name == "count" || name == "first"
                    || name == "nearest" || name == "lowest_hp" || name == "edge";
            }

            static bool ComparisonOp(std::string const& text, uint32& op)
            {
                if (text == "<")  { op = OpLt; return true; }
                if (text == "<=") { op = OpLe; return true; }
                if (text == ">")  { op = OpGt; return true; }
                if (text == ">=") { op = OpGe; return true; }
                if (text == "==") { op = OpEq; return true; }
                if (text == "!=") { op = OpNe; return true; }
                return false;
            }

            static GateInfo const* GateNamed(std::string const& name)
            {
                for (GateInfo const& info : GATES)
                    if (name == info.Name)
                        return &info;
                return nullptr;
            }

            static DerivedSpellInfo const* DerivedNamed(std::string const& name)
            {
                for (DerivedSpellInfo const& info : DERIVED_SPELLS)
                    if (name == info.Name)
                        return &info;
                return nullptr;
            }

            static SymbolInfo const* SymbolNamed(std::string const& name)
            {
                for (SymbolInfo const& info : SYMBOLS)
                    if (name == info.Name)
                        return &info;
                return nullptr;
            }

            static int64 LookupSymbol(std::string const& name)
            {
                if (SymbolInfo const* const info = SymbolNamed(name))
                    return info->Value;

                throw ParseError{ Trinity::StringFormat("unknown symbol '{}'", name) };
            }

            static bool SetNamed(std::string const& name, uint32& set)
            {
                for (SetInfo const& info : SETS)
                {
                    if (name == info.Name)
                    {
                        set = uint32(info.Id);
                        return true;
                    }
                }
                return false;
            }

            std::vector<Token> _tokens;
            size_t _index = 0;
            Program& _out;
            ParseMode _mode;
        };
    }

    bool Parse(std::string_view text, Program& out, std::string& error, ParseMode mode)
    {
        Program program;
        Parser parser(program, mode);

        uint32 lineNumber = 0;
        std::string textCopy(text);
        std::string line;
        std::istringstream stream(textCopy);
        while (std::getline(stream, line))
        {
            ++lineNumber;

            std::string::size_type const begin = line.find_first_not_of(" \t\r\n");
            if (begin == std::string::npos)
                continue;
            std::string::size_type const end = line.find_last_not_of(" \t\r\n");
            std::string const trimmed = line.substr(begin, end - begin + 1);
            if (trimmed[0] == '#')
                continue;

            // Every rule's line number is stamped into the tree, so a refused rotation, a run-time
            // skip and the SQL row all name the same line.
            try
            {
                parser.ParseLine(trimmed, lineNumber);
            }
            catch (ParseError const& parseError)
            {
                error = Trinity::StringFormat("line {}: {}", lineNumber, parseError.What);
                return false;
            }
        }

        // A rotation is all-or-nothing: every *rule* line must parse (a comment-only document is a
        // policy-only row, not an error - see the loader).
        for (uint32 index = 0; index < program._rules.size(); ++index)
        {
            Rule const& rule = program._rules[index];
            if (BotRotationDetail::RuleIsInterruptAction(rule))
                program._interruptRules.push_back(index);
            if (rule.Guard)
                Program::NoteGates(program._guardRules, *rule.Guard, index);
            if (rule.Action.TargetExpr)
                Program::NoteGates(program._targetRules, *rule.Action.TargetExpr, index);
        }
        program.NumberSharedGuards();
        out = std::move(program);
        return true;
    }

    void Program::NumberSharedGuards()
    {
        struct Seen { uint32 Number = 0; Expr* First = nullptr; };
        std::map<std::string, Seen> trees;
        uint32 numbers = 0;
        auto const visit = [&](auto const& self, Expr const* node) -> std::string
        {
            std::string key = Trinity::StringFormat("({} {} {} {} {}", uint32(node->Type), node->Number, node->Op, node->Gate, uint32(node->Derived));
            for (Expr const* const arg : node->Args)
                key += arg ? self(self, arg) : std::string("-");
            key += ')';
            if (node->Type == Expr::Kind::Number || node->Type == Expr::Kind::Symbol)
                return key;
            // The pool holds the nodes of this program, which nothing else reads yet.
            Expr* const own = const_cast<Expr*>(node);
            auto const [itr, fresh] = trees.try_emplace(key);
            if (fresh)
                itr->second.First = own;
            else if (itr->second.First != own)
            {
                if (!itr->second.Number)
                    itr->second.First->Shared = itr->second.Number = ++numbers;
                own->Shared = itr->second.Number;
            }
            return key;
        };
        for (Rule const& rule : _rules)
            if (rule.Guard)
                visit(visit, rule.Guard);
    }
}
