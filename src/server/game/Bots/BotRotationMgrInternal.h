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

// The helpers both BotRotationMgr*.cpp parts use: the types, tables and constants are defined here, the functions
// are declared here and defined in one BotRotationMgr*.cpp part. Only BotRotationMgr*.cpp include this header.

#ifndef TRINITYCORE_BOT_ROTATION_MGR_INTERNAL_H
#define TRINITYCORE_BOT_ROTATION_MGR_INTERNAL_H

#include "BotBlowHeal.h"
#include "BotCooldownBoard.h"
#include "BotDungeonRun.h"
#include "BotRotationMgr.h"
#include "BotEventLog.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "BotTurn.h"
#include "Creature.h"
#include "SpellInfo.h"
#include "Unit.h"
#include <array>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace BotDefensivePlan { struct Defensive; struct FightUse; }
namespace BotSoakPlan { struct Cure; }
namespace BotTakenDamage { struct HitKind; }
class AuraEffect;

namespace BotRotationDetail
{

    // Radius around the target used to count nearby enemies for the AoE gates.
    constexpr float AOE_COUNT_RANGE = 10.0f;

    // The heal reach of a bot whose rotation resolves no heal, when `Bot.Heal.Range` is unset; a dispel candidate's
    // reach. A healer's own reach is `BotRotationMgr::HealRange`, from its heals' ranges.
    constexpr float BOT_HEAL_RANGE = 30.0f;
    // How often a healer's heal reach is derived again (talents change which heals it knows and their range).
    constexpr uint32 BOT_HEAL_REACH_REFRESH_MS = 10000;

    // The two radii the grammar's own gate vocabulary names - the
    // family's `lowest_hp_on_map(map_id, unknown, x, y, z, 45)` reach (the target of `Intervene`,
    // and of the Rallying Cry guard) and the head of its `nearby_enemies` set.
    constexpr float BOT_DSL_ALLY_RANGE = 45.0f;
    constexpr float BOT_DSL_ENEMY_RANGE = 30.0f;

    // The interrupt timing/pacing band (the family's
    // `interruptible_caster()`): a cast that ends within this, one turn, is over before
    // the kick comes.
    inline int64 InterruptLeastMs() { return int64(BotTurn::LengthMs()); }
    constexpr uint8 BOT_INTERRUPT_NO_RANK = 0xFF;

    // How long past the enemy cast's own remaining time a
    // claim stays valid. The cast cannot outlive it, and the margin absorbs the tick granularity
    // between the kick being issued and the claim being swept, so a claim never blocks a backup
    // on a cast that is already over.
    constexpr uint32 BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS = 500;

    // How long after an accepted kick the claimed enemy cast is
    // given to stop before the kick is judged to have missed / been dodged / resisted. Past this a
    // still-running cast releases the claim so a backup can interrupt it.
    constexpr uint32 BOT_INTERRUPT_CLAIM_MISS_GRACE_MS = 150;
    int64 InterruptWindowMs(Unit* bot, uint8& rank, bool& scheduled);
    Spell* FindInterruptibleCast(Unit* victim, Unit* bot, int64 maxRemainingMs, int64& remainingMs);
    bool IsCastingInterruptible(Unit* victim, Unit* bot);
    /// Whether \a bot ends its own cast before it kicks \a enemy, which has \a enemyLeftMs left (`BotCastTiming::KickWaits`).
    bool KickWaitsForOwnCast(Player const* bot, Spell const* enemy, int64 enemyLeftMs);
    bool IsDirectHealingSpell(SpellInfo const* spellInfo);
    /// The heal a spell without a heal effect of its own casts at its target through \a healer's talents, or nullptr.
    SpellInfo const* ScriptHealOf(Player const* healer, SpellInfo const* spellInfo);
} // namespace BotRotationDetail

namespace BotRotationDsl
{
    // The comparison operators, in the grammar's precedence shape (`dslcheck.py`: `cmp := add
    // ( ('<='|'>='|'<'|'>'|'=='|'!=') add )?`).
    enum : uint32 { OpLt = 0, OpLe, OpGt, OpGe, OpEq, OpNe };

    // One id per gate name. The names are `aplmap.py`'s `GATES` plus the gates the mapper derives
    // from the family's pointer fields (`victim_hp`, `lowest_hp_on_map_hp`, ...) and the element
    // fields of a quantifier (`hp`, `max_hp`, ...).
    enum GateId : uint32
    {
        G_InCombat = 0, G_IsAlive, G_SelfHpPct, G_IsMoving, G_HazardEscaping, G_WalkRemaining, G_Soaking, G_InPendingImpact,
        G_DamageTakenPct, G_HasPet, G_SelfDispellable, G_MapId,
        G_AoePreference, G_CanCastWhileMoving, G_LastCastSpellId, G_SelfGuid,
        G_SelfPosX, G_SelfPosY, G_SelfPosZ,
        G_Power, G_PowerPct, G_MaxPower, G_Knows, G_Ready, G_Affordable, G_HasAura, G_HasMyAura, G_AuraStacks, G_AuraCharges, G_EffectValue, G_FindAura,
        G_HasMechanic, G_BuffsOnSelf,
        G_EnemiesWithin, G_Attackers, G_FightableAttackers, G_AliveNearbyEnemies,
        G_EnemyWithoutMyAura, G_BossMissingMyAura,
        G_Victim, G_VictimInfo, G_VictimHp, G_VictimMaxHp, G_VictimWalkingAdd, G_VictimDistance, G_SummonsFit, G_OwnSummonDistance, G_OwnSummonEnemies, G_OwnSummonAllies, G_OwnSummonCount, G_VictimSlowed, G_VictimStunDr,
        G_TacticTarget, G_TargetDispellable,
        G_InterruptibleCaster, G_KickTarget, G_UntauntedEnemy, G_TargetLoose, G_LooseEnemies,
        G_GroupTank, G_GroupMembers, G_GroupLowestHpPct, G_LowestHpOnMap, G_LowestHpOnMapOnline,
        G_LowestHpOnMapHp, G_LowestHpOnMapMaxHp, G_LowestHpOnMapHpPct, G_LowestHpOnMapGuid,
        G_DeadMember, G_DeadMemberPriority, G_DispelCandidate, G_LowestManaCaster,
        G_InBattleground, G_InArena, G_UnderPlayerAttack,
        // The gates `native`'s rotations carry: the engine's old
        // *derived* defaults written out explicitly, the level gate, and the target-side readings.
        G_SelfLevel, G_SelfPower, G_OwnAuraUp, G_SelfAuraRemaining, G_SelfAuraAmountHpPct, G_WeaponImbued, G_PoisonClassUp,
        G_HealNotNeeded,
        G_DotStillRunning, G_TargetAura, G_TargetAuraRemaining, G_TargetAuraStacks, G_TargetHpPct,
        G_TargetProjectedHpPct, G_TargetIncomingPct,
        G_TargetDistance, G_TargetEnemiesWithin,
        // Voidspark's demanded value gates and the value-helper pointer selectors.
        G_CdRemaining, G_ReadyMs, G_FindPetAura, G_GroupHasMechanic, G_GroupTankGuid, G_GroupTankHp,
        G_GroupTankMaxHp, G_InterruptibleCasterGuid, G_IsInInstance,
        G_LowestHpOnMapRole, G_LowestManaCasterHp, G_MeleeAttackersWithin, G_Movement,
        G_MovementIsMounted, G_Resting, G_ReadyForCombat, G_FirstGather, G_PullGather, G_StandMs, G_StandInMs, G_GatherInMs, G_InterruptsShort, G_PackStacked, G_OffPack, G_MovementIsFlying, G_PetCanBloodlust, G_LustCaster, G_PotionWaitsForLust, G_BurstWaitsForStand, G_BurstWaits, G_BurstInMs, G_BossNear, G_TargetLives, G_BossFight, G_KeystoneRunning, G_EncounterInProgress, G_BossReserve, G_PrePullOpener, G_PrePullTarget, G_PetGuid, G_PetHpPct,
        G_PetHasSpell, G_PetIsSummonOf, G_PetAuraRemaining, G_Charges, G_InFlight, G_AreaTriggerActive,
        G_VictimInfoX, G_VictimInfoY, G_VictimInfoZ, G_KickTargetGuid, G_HamstringTargetHp,
        G_LowestManaCasterGuid, G_LowestManaCasterMana, G_LowestManaCasterMaxMana,
        G_LowestFriendGuid, G_LowestFriendValid, G_LowestFriendHpPct,
        G_CcTarget, G_DispelTarget, G_DispelCurse, G_DispelCursePoison, G_DispelDiseasePoison,
        G_DispelMagicCurse, G_DispelMagicDiseasePoison, G_DispelMagicPoison,
        G_DispelDiseasePoisonMagic,
        G_HammerOfJusticeTarget, G_HamstringTarget, G_LowestFriend, G_PrescienceTarget, G_TopDamageAlly, G_AllyCluster, G_AllyClusterCount, G_AllyLink, G_AllyLinkCount,
        G_EnemyCluster, G_EnemyClusterCount, G_HealthiestEnemy, G_UnstruckEnemy, G_BurningEnemy, G_BurnerFirst, G_VictimTakesArea, G_EnemiesInFront,
        G_Caught, G_Reach, G_Leaving, G_Retreating, G_ApproachHold,
        // The consumables gates
        G_SelfManaPct, G_ManaBudgetPct, G_Eating, G_Drinking,
        // Carried count of a use_item category (the conjure rules' stock gate)
        G_Carries,
        // element fields: only meaningful inside `any(<set>, ...)` / `count(<set>, ...)`
        G_ElemHp, G_ElemMaxHp, G_ElemHpPct, G_ElemGuid, G_ElemAlive, G_ElemSpellId, G_ElemStacks,
        G_ElemRemainingMs,
        // element fields (the `party_members` and `own_auras` elements)
        G_ElemMana, G_ElemIsSelf, G_ElemIsRanged, G_ElemIsHarmful, G_ElemDispelType,
        G_ElemDispellable, G_ElemDispellableDot, G_ElemPhysicalAuraLowestPct,
        // `role` and `is_casting` are element fields too (`party_members` carries both): the name
        // maps to the element kind and `GateValue` answers the bot's own value with no element,
        // exactly like `max_hp`/`G_ElemMaxHp`. Without this a `role`/`is_casting` inside
        // `any(party_members, ...)` silently read the bot's own fact (the name collision).
        G_ElemRole, G_ElemIsCasting,
        // The target blocks' element facts (the target source answers them)
        G_ElemDistance, G_ElemImpactStuck, G_SelfRooted, G_HeldInStrike, G_ElemPack, G_ElemIsObjective,
        // The element's predicted incoming damage within N ms (`incoming_pct(ms)`)
        G_ElemIncomingPct,
        // The survival projection's consumers
        G_SelfDeadly, G_TargetExternalClaimed, G_GroupCooldownClaimed, G_DeadlyCount,
        // The party's projected health loss and the attackers walking in (`BotRotationMgr::PartyIncomingPct`, `PackArrivals`),
        // and a `party_members` element's projection (`projected_hp_pct`, `projected_loss_pct(ms)`)
        G_PartyHitMs, G_PartyIncomingPct, G_PartyTakenPct, G_PartyLostPct, G_PackArrivals, G_ElemProjectedHpPct, G_ElemProjectedLossPct,
        G_GroupCooldownMembers, G_ElemDeadly, G_ElemDeadlyByAbility, G_ElemExternalClaimed,
        // An encounter's raid damage event the healers' raid cooldowns answer (BotEncounter::RaidCooldownWindow)
        G_RaidCooldownWindow,
        // Milliseconds to the next raid damage window of an engaged boss (BotRotationMgr::RaidDamageMs)
        G_RaidDamageMs, G_KeystoneStartMs,
        // The bot's trinket that shields every member waits for a later raid damage window (BotRotationMgr::TrinketHeld)
        G_TrinketHeld,
        // Milliseconds to the next heavy boss cast at the bot as its victim (BotRotationMgr::TankHitMs)
        G_TankHitMs, G_MagicTankHitMs,
        // Milliseconds to the bot's next touch of a circle its immunity answers (BotRotationMgr::TouchShellMs)
        G_TouchShellMs,
        // Whether a spell the dungeon guide lists as reflectable is about to hit the bot (BotRotationMgr::Reflectable)
        G_Reflectable,
        // The hits a boss script declares on players it picks at random (BotRotationMgr::DeclaredRandomHits)
        G_MarkedHitPct, G_RandomHitMs,
        // The controller's external order the bot holds (accepted, unfired): 1, its spell and the member to protect
        G_AssignedExternal, G_AssignedExternalSpell, G_AssignedExternalTarget,
        // The controller's dispel order the bot holds (accepted, unfired): 1, its spell and the member to dispel
        G_AssignedDispel, G_AssignedDispelSpell, G_AssignedDispelTarget, G_AssignedDispelLossPct,
        // The enemy a spell of the bot's takes the enrage off now, as the party's removals are shared out
        G_EnrageTarget,
        // Milliseconds until the enrages of the enemies on the bot add up (BotRotationMgr::EnrageSurgeMs)
        G_EnrageSurgeMs,
        // Another living member near the bot knows the spell
        G_PartyKnows,
        // The controller's group cooldown order the bot holds (accepted, unfired): its spell
        G_AssignedGroupCooldownSpell,
        // The rule's own defensive is held for the party's next raid damage window (BotRotationMgr::DefensiveHeldForWindow)
        G_DefensiveHeld,
        // The periodic damage already on the bot, counted to its end or its expected dispel (BotRotationMgr::AuraLossOf)
        G_AuraLossPct, G_AuraLowestPct,
        // The physical part of the projected loss, and of a declared hit on the bot
        G_PhysicalLossPct, G_MagicLossPct, G_MarkedPhysicalPct,
        // An enemy's channel on the bot
        G_HostileChannelMs,
        // The number of gates: every gate stands above it
        G_End
    };
    static_assert(G_End <= Expr::GATE_WORDS * 64);

    // The **derived-spell** vocabulary: a name in spell-id / expression position whose value is not
    // a constant but a fact about the bot that parses the rotation (`BotRotationMgr::
    // ResolveDerivedSpellId`). The reference grammar (`contrib/bots/rotation-dsl/dslcheck.py`) reads
    // this table through `--check-engine` and declares the same names, so a derived token cannot
    // exist on one side only. `taunt` is deliberately NOT in `SYMBOLS[]` above: that table is
    // compile-time constants - the same value in every bot's evaluation - while a derived value is
    // resolved per bot, per evaluation.
    struct DerivedSpellInfo { char const* Name; BotRotationDsl::DerivedSpell Id; };
    constexpr DerivedSpellInfo DERIVED_SPELLS[] =
    {
        // The bot's class taunt: discovered from the class-ability data (`SkillLineAbility` +
        // `SPELL_EFFECT_ATTACK_ME`), never written down per class - see `ResolveDerivedSpellId`.
        { "taunt", BotRotationDsl::DerivedSpell::Taunt },
        // Value-helper picks: each resolves per bot to the first of an
        // ordered variant pair the bot knows (see `ResolveDerivedSpellId`'s variant table).
        { "demon_spikes",    BotRotationDsl::DerivedSpell::DemonSpikes },
        { "fiery_brand",     BotRotationDsl::DerivedSpell::FieryBrand },
        { "fel_devastation", BotRotationDsl::DerivedSpell::FelDevastation },
        { "sigil_of_flame",  BotRotationDsl::DerivedSpell::SigilOfFlame },
        { "throw_glaive",    BotRotationDsl::DerivedSpell::ThrowGlaive },
        { "corruption",      BotRotationDsl::DerivedSpell::Corruption },
        { "soulstone",       BotRotationDsl::DerivedSpell::Soulstone },
        { "immolate",        BotRotationDsl::DerivedSpell::Immolate },
        { "shadowstep",      BotRotationDsl::DerivedSpell::Shadowstep },
        { "roll_the_bones",  BotRotationDsl::DerivedSpell::RollTheBones },
        { "shuriken_storm",  BotRotationDsl::DerivedSpell::ShurikenStorm },
        { "bloodlust",       BotRotationDsl::DerivedSpell::Bloodlust },
        { "blade_dance",     BotRotationDsl::DerivedSpell::BladeDance }
    };
    uint32 DoNotDispelAuraOn(Unit const* unit, DispelType type);
    /// The count dispel effect \a effect of \a info removes when \a bot casts it on \a target: its value with the bot's
    /// spell mods, with an improved cure's 0-point effect at its full value while the bot has the talent
    /// (`BotDispelPlan::CureEffectValue`, as the class spell script sets it). Above zero: the effect removes its type.
    double DispelEffectValue(Player* bot, SpellInfo const* info, SpellEffectInfo const& effect, Unit* target);
} // namespace BotRotationDsl

namespace BotRotationDetail
{
    bool ExprReferencesGate(BotRotationDsl::Expr const& expr, uint32 gate);
    /// Whether \a expr reads \a gate outside a `not`: a rule for when the gate holds. One that waits for it to be off (`not self_deadly`) is none.
    bool ExprAsksGate(BotRotationDsl::Expr const& expr, uint32 gate, bool negated = false);
    bool RuleIsInterruptAction(BotRotationDsl::Rule const& rule);
    /// The kind of an external row (a cast at a party member that reads the external board): "assigned" (its target is
    /// `assigned_external_target`), "reserve" (`first(party_members, ... deadly_by_ability ...)`), "threshold" (its
    /// guard reads `target_external_claimed`); null for any other row.
    char const* ExternalRowKind(BotRotationDsl::Rule const& rule);
    /// The rotation program a bot's spec runs (null: not a logged-in bot, or no rotation).
    BotRotationDsl::Program const* RotationProgramOf(Player* player);
    /// Whether \a member dies within seconds for sure, or the auras on it take it so low that its own defensive is due now.
    bool DiesWithout(Player* member);
    /// The defensives \a program casts on the bot from its `self_deadly` rows (a tank's walls, a damage dealer's or a
    /// healer's personal defensive).
    std::vector<uint32> SelfDeadlySpellsOf(BotRotationDsl::Program const& program);
    /// The short mitigation \a program casts on a tank from its `tank_hit_ms` rows: those it has no `self_deadly` row for.
    std::vector<uint32> TankHitSpellsOf(BotRotationDsl::Program const& program);
    /// \a target carries the aura that keeps \a info off it (Forbearance).
    bool TargetBars(SpellInfo const* info, Unit const* target);
    /// Whether a talent of \a bot lets it cast \a info on itself under the aura that keeps others from it (Light's Revocation: Divine Shield under Forbearance).
    bool IgnoresBar(Player const* bot, SpellInfo const* info);
    /// The ready immunity to all damage among \a bot's own answers that \a heal, cast on the bot, would bar: both are kept off by one aura (0: none).
    uint32 ImmunityBarredBy(Player const* bot, BotRotationDsl::Program const& program, SpellInfo const* heal);
    /// How long an aura on \a bot still keeps \a info, a spell it casts on itself, from it; 0: none does.
    uint32 BarredMs(Player const* bot, SpellInfo const* info);
    /// When the longest external standing on \a member ends (an external's aura, whoever cast it; 0: none).
    uint32 ExternalAuraEndMs(Unit const* member, uint32 nowMs, uint32* spell = nullptr);
    /// The schools of the hits an aura of \a info lowers or stops.
    uint32 AnsweredSchools(SpellInfo const* info);
    /// The time a spell takes to come back once spent: its cooldown or charge recovery (a default for a spell whose
    /// recovery is no longer than a global cooldown).
    uint32 SpellRecoveryMs(SpellInfo const* info, Player const* bot);

    /// The cooldown \a bot has on \a info with its talents' and items' cooldown modifiers, 0 for a spell without one.
    uint32 ModifiedCooldownMs(SpellInfo const* info, Player const* bot);

    /// How long the aura of \a info stands when \a caster casts it, its talents' duration modifiers counted; 0 for one without an end.
    uint32 StandsMs(SpellInfo const* info, Player const* caster);

    /// `raid_cooldown_window` opens this long before the window of a cast in progress, so a stance or a shield stands at its hit.
    constexpr uint32 BOT_RAID_WINDOW_LEAD_MS = 1500;

    /// The spell \a player's button \a info casts: the one a talent or an aura puts in its place, else \a info.
    SpellInfo const* CastOf(Player const* player, SpellInfo const* info);
    /// The time until \a player can cast \a info again: its cooldown or, with no charge left, its next charge; 0 when ready. A button that casts
    /// another spell starts that one's cooldown: both have to be ready.
    uint32 ReadyInMs(Player const* player, SpellInfo const* info);

    /// The elemental of a Shaman that taunts, and adds health to its caster with Primordial Bond.
    inline constexpr uint32 EARTH_ELEMENTAL = 198103;

    /// The defensives of \a spells the member knows: when each is ready, how long it lasts and recovers (its charge included)
    /// and until when it stands on the member.
    std::vector<BotDefensivePlan::Defensive> OwnDefensivesOf(Player const* member, std::vector<uint32> const& spells, uint32 nowMs);
    // True when a targeting-interference aura (SPELL_AURA_INTERFERE_ENEMY_TARGETING / _ALL_TARGETING) on \a bot or
    // on \a target refuses \a bot's non-melee casts at \a target (`BotAI::InterferenceRefuses`): a friendly
    // heal or buff selector skips such a member like one out of range or line of sight.
    bool InterferenceRefuses(Player* bot, Unit const* target);
    /// Whether \a member loses the last of its health as fast as over the last seconds (`BotBlowHeal::FallsByLoss`).
    bool FallsNow(Player const* member);
    /// The most health \a info, cast by \a healer on \a target now, gives back to the party: a critical heal on each member it reaches, no more than
    /// that member lacks as it lands (at least a tenth of its health: it is struck while the heal is cast).
    float MostHealed(Player* healer, SpellInfo const* info, Player* target);
    /// Whether \a member dies within seconds of hits certain to strike it, the healing under way counted, or falls (`FallsNow`).
    bool DiesSoon(Player* member);
    /// Whether a member of \a party falls by the damage known to come to it, whatever its healer casts until then: all that runs on the members together,
    /// against one heal after the other (`BotBlowHeal::OutlivesAll`).
    bool FallsPastHealing(ObjectGuid party, Map* map);
    /// The ms until the first heal of \a member's healer can land on it; the largest value without a healer in reach.
    uint32 NextHealMs(Player* member);
    /// \a bot cast its pre-pull opener for the countdown under way: `prepull_opener` is false for it until the next one.
    void NotePrePullOpenerCast(Player* bot);
    struct EnemyCountCheck
    {
        WorldObject const* Center;
        Unit const* Bot;
        float Range;

        bool operator()(Unit* unit) const
        {
            if (!unit || !unit->IsAlive())
                return false;
            if (!Center->IsWithinDist(unit, Range))
                return false;
            // An ambient critter (the Beetles at Ruby Life Pools' landing
            // point) is attackable but is no enemy - counting it kept every
            // `enemies_within(15) == 0` rule (the first-gather table / Soulwell) false at
            // the run's landing for the whole hold. One that is fighting still counts.
            if (Creature const* const creature = unit->ToCreature())
                if (creature->GetCreatureType() == CREATURE_TYPE_CRITTER && !creature->IsInCombat())
                    return false;
            return !Bot->IsFriendlyTo(unit);
        }
    };
} // namespace BotRotationDetail

namespace BotRotationDetail
{
    /// How long a stun, an incapacitate or a fear still holds \a unit: it neither swings nor dodges, parries or blocks. 0 when free.
    uint32 HelplessMs(Unit const* unit);
    /// Whether \a target is worth \a bot's long cooldown \a spell that works on it alone: not a member's prison, nor a creature that dies before the
    /// spell has done its work (`BotCastTiming::LeastLifeMs`) while another enemy beside it lives on. A boss always is.
    bool TakesLongCooldown(Player const* bot, Unit const* target, uint32 spell);
    /// The health of its caster below which the redirect \a info (Blessing of Sacrifice) ends: its dummy effect.
    float RedirectEndPct(Player* caster, SpellInfo const* info);
    /// How long \a enemy cannot swing: a cast bar or a stopping channel, a stun, incapacitate or fear (its aura's time
    /// left); with \a rootToo a root as well (it cannot walk in). 0 when free.
    uint32 MeleeHoldMs(Unit* enemy, bool rootToo);
    bool MeleeSwingDelayMs(Unit* enemy, uint32& delayMs);
    /// \a enemy chases \a victim into its melee reach (its chase movement on \a victim, with no range or a range inside
    /// reach): a creature walking in. A caster holding its range, or one standing still, never arrives.
    bool ChasesIntoMelee(Unit* enemy, Unit* victim);
    BotEvent& FightSpan(BotEvent& ev, Player const* bot);
    void ClosePoolWait(Player* bot, BotRotationState& state, char const* outcome);
    char const* SpellCastResultName(SpellCastResult result);
    bool KickInRange(Unit* bot, SpellInfo const* kick, Unit* caster);
    /// The caster of an aura that keeps \a bot's \a kick from \a caster because only one of the two stands in its area (`Spell::CheckCast`:
    /// SPELL_FAILED_VISION_OBSCURED); empty: none does.
    ObjectGuid CloudBetween(Unit const* bot, SpellInfo const* kick, Unit const* caster);
    /// The interrupt the pet of \a bot knows and can press now or once it is back (a Felhunter's Spell Lock); null without one.
    SpellInfo const* PetKickOf(Player* bot);
    /// Who casts \a kick for \a bot: the bot, or its pet when the pet alone knows it.
    Unit* KickUnit(Player* bot, SpellInfo const* kick);
    /// How far \a caster may stand from \a bot, edge to edge, for its \a kick to reach.
    float KickReachYd(Unit* bot, SpellInfo const* kick, Unit const* caster);
    /// Whether the core would refuse \a info at \a target for its range; \a maxOut and \a distOut: the range and the distance between the centres.
    bool CastOutOfRange(Player* bot, Unit* target, SpellInfo const* info, float& maxOut, float& distOut);
} // namespace BotRotationDetail

namespace BotRotationDsl
{
    void FindHealBand(Expr const& node, uint8& band);

    /// `bot_dispel_skip` - harmful auras whose dispel backfires on the dispeller or the
    /// group. Filled once in `BotRotationMgr::Load`, read-only afterwards (no write on the tick path).
    extern std::unordered_set<uint32> DoNotDispelAuras;
} // namespace BotRotationDsl

namespace BotRotationDetail
{
    bool IsHitDamageEffect(SpellEffectInfo const& effect);
    /// The spell a periodic trigger aura effect casts each tick when that spell deals a hit (Feast of Misery's leech),
    /// else null.
    SpellInfo const* PeriodicTriggerHit(SpellEffectInfo const& effect);
    /// The spell each tick of \a effect strikes its bearer with: a periodic trigger's hit, or the one a periodic dummy's script
    /// casts (`BotHealPredict::DummyTickSpell`); null for an effect whose ticks are its own damage or none.
    SpellInfo const* PeriodicTickHit(AuraEffect const* effect);
    /// Whether \a effect lands damage on the units its targets select: a hit, a periodic damage or leech aura, or a
    /// periodic trigger of a hit.
    bool CarriesDamage(SpellEffectInfo const& effect);
    bool IsAreaTarget(SpellImplicitTargetInfo const& target);
    /// \a damage of \a caster's \a info (its \a effect) as it lands on \a member before absorbs and before the member's passing
    /// damage taken auras (`BotTakenRule`): its innate damage taken modifiers, Versatility, area avoidance and armor, as the core
    /// applies them to a hit or a periodic tick.
    float DamageTakenBy(Unit* member, Unit* caster, SpellInfo const* info, SpellEffectInfo const& effect, float damage, DamageEffectType type);
    /// The \a share a script's own protection will leave of \a info's hit on \a member \a inMs from now
    /// (`UpcomingCast::DamageShare`); 1 when the protection stands then as a mechanic's damage taken aura, which
    /// `BotTakenDamage::CurveOf` counts.
    float ScriptShareLeft(Unit const* member, SpellInfo const* info, float share, uint32 inMs);
    /// One hit of \a caster's \a info on \a member before absorbs and before the member's passing damage taken auras; the
    /// caller multiplies it by the share they leave when the hit is taken.
    float UnreducedHitDamage(Unit* caster, SpellInfo const* info, Unit* member, Spell* spell, bool& learned, bool skipLearned = false,
        uint32 damageSplit = 1);
    /// The same as the member will take it \a inMs from now: a cast's hit takes the reductions as the cast ends (its launch),
    /// whatever its missile's flight.
    float EstimateHitDamage(Unit* caster, SpellInfo const* info, Unit* member, Spell* spell, bool& learned, uint32 inMs,
        bool skipLearned = false, uint32 damageSplit = 1);
    /// One melee swing of \a enemy on \a member from its weapon damage, before absorbs and the member's passing damage taken auras.
    float UnreducedSwingDamage(Unit* enemy, Unit* member);
    /// The damage of \a span's window on \a member, with the reductions that stand over its hits.
    float SpanDamageOn(Unit* member, BotCooldownBoard::UpcomingSpan const& span, uint32 nowMs);

    /// What the absorbs on \a member still take off hits of \a schoolMask.
    float StandingAbsorb(Unit const* member, uint32 schoolMask);

    /// \a member's whole-fight plan of \a defensives over its party's raid damage windows (\a raid) and throw windows whose whole
    /// damage would take \a member's whole health (`BotDefensivePlan::PlanFight`). \a weighed: a window that spares the member as it stands now
    /// (`SparedBy`) leaves its defensive to a later one; a plan for the party asks for the members' plan at full health.
    std::vector<BotDefensivePlan::FightUse> FightPlanOf(Player* member, std::vector<BotCooldownBoard::ThrowWindow> const& windows,
        std::vector<BotCooldownBoard::UpcomingSpan> const& raid,
        std::vector<BotDefensivePlan::Defensive> const& defensives, uint32 nowMs, bool weighed = true);
    /// Whether \a span leaves \a member of a party of five well above death without a defensive: at its health now, less what ticks on it, after the
    /// strike and, healed, after the window's last hit. One past the timeline's horizon only when its hits are spread and full health bears them.
    bool SparedBy(Player* member, BotCooldownBoard::UpcomingSpan const& span, uint32 nowMs);
    /// The share of the damage the aura of the defensive \a spell takes away.
    float DefensiveShare(uint32 spell);
    /// Whether a defensive or group cooldown protects from magic alone: every damage aura of its protection leaves physical damage as it is.
    bool ProtectsFromMagicOnly(uint32 spell);
    /// Whether the aura of \a info answers a spell aimed at its bearer: false for one that only avoids area damage or melee swings.
    bool AnswersSpellHits(SpellInfo const* info);
    /// The share of a member's hits that takes its health (applied / (applied + absorbed)), per school kind: a physical hit's (melee,
    /// bleeds) and another's (the casts, magic ticks), each over \a window, else the member's longer history, else both kinds
    /// together (a member that took too little yet).
    std::pair<float, float> HealthSharesOf(BotHealPredict::Window const& window, float maxHealth);
    /// One tick of \a caster's periodic damage aura \a info on \a member as one stack would deal it now, before absorbs; 0 with no such
    /// effect. \a periodMs: from tick to tick.
    float AuraTickDamage(Unit* caster, SpellInfo const* info, Unit* member, uint32& periodMs);
    /// The kind of the hits a learned cast of \a casterEntry's \a spellId deals: the spell that dealt the most, else \a spellId's own.
    BotTakenDamage::HitKind LearnedCastKind(uint32 casterEntry, uint32 spellId, Difficulty difficulty);

    /// How a predicted cast picks its target, whichever script predicts it (a SmartAI
    /// target type or a boss script's cast call): the one input of the victim classifier below.
    /// PT_CAST_BAR: the cast in progress (its own unit target). PT_AREA: no single target (an area
    /// effect or a caster-centred spell).
    enum PredictTarget : int32 { PT_CAST_BAR = -1, PT_VICTIM = 0, PT_RANDOM, PT_RANDOM_NOT_TOP, PT_AREA };
    /// The milliseconds \a member needs to walk out of the cone \a info's damage strikes in; 0 when it is no cone, when some of
    /// its damage is not the cone's, or when the member cannot walk.
    uint32 ConeLeaveMs(Unit* caster, SpellInfo const* info, Unit const* member, int32 smartTarget, ObjectGuid unitTarget);
    /// The same for a circle around \a caster itself, 0 when any of its damage lands otherwise.
    uint32 CasterCircleLeaveMs(Unit* caster, SpellInfo const* info, Unit const* member);
    /// The same for a cast still to come whose circle lies on the ground at \a caster's victim, 0 for the victim itself and when any of its damage
    /// lands otherwise.
    uint32 VictimCircleLeaveMs(Unit* caster, SpellInfo const* info, Unit const* member);
    /// The same for an announced impact of the spell (`BotHazard::NotePendingImpact`) that is not meant to strike \a member.
    uint32 ImpactLeaveMs(Unit const* caster, SpellInfo const* info, Unit const* member);
    /// Whether the kick plan of \a caster's instance found no kicker for \a cast, which is in progress (`BotKickBoard::UnkickedCasts`).
    bool CastGoesUnkicked(Unit const* caster, Spell const* cast);
    /// Whether that plan has neither an interrupt nor a stop for \a caster's next cast of \a spellId (`BotKickBoard::UnheldCasts`).
    bool ComingCastUnheld(Unit const* caster, uint32 spellId);
    /// The share of such a cast, thrown at a random member (\a smartTarget), that \a member expects with the jumps it makes; \a share without them.
    float ShareWithJumps(Unit const* caster, SpellInfo const* info, Unit const* member, Group const* group, int32 smartTarget, float share);
    float IncomingShare(Unit* caster, SpellInfo const* info, Unit* member, Group const* group,
        ObjectGuid unitTarget, WorldLocation const* dest, int32 smartTarget, float smartMaxDist, uint32& splitOver,
        uint32& damageSplit, uint32 randomTargets = 1);

    /// One cast an engaged enemy's script will start - the event id, its spell, how it
    /// picks its target (a PredictTarget, filled by SmartAI or a boss script alike) and the time to its start.
    struct PredictedCast
    {
        uint32 EventId = 0;
        int32 Target = PT_AREA;
        float MaxDist = 0.0f;       // a random target's range (0: the spell's)
        uint32 Targets = 1;         // PT_RANDOM: how many different members one cast hits
        uint32 BandPct = 0;         // HEALTH_PCT: the event's upper band
        uint32 Chance = 100;        // the event's own chance, %
        SpellInfo const* Info = nullptr;
        uint32 DueMs = 0;           // to the cast's start
        uint32 LandMs = 0;          // the start plus the spell's own cast time
        char const* Source = "";
        float HpPct = 0.0f;         // HEALTH_PCT: the caster's health now
        float DrainPctPerSec = 0.0f;
        ObjectGuid Unit;            // the one unit the hit lands on (Target PT_CAST_BAR), empty when Target picks it
        float DamageShare = 1.0f;   // ScriptedCastTimeline::UpcomingCast::DamageShare
        bool InterruptsPrevious = false;    // SmartAI: SMARTCAST_INTERRUPT_PREVIOUS (the cast does not wait for the one in progress)
    };
    uint32 SpellHitDelayMs(Unit const* caster, SpellInfo const* info, Unit const* member, Position const* dest);
    int32 BossCastTarget(Creature* creature, uint32 spellId, BotHealPredict::BossTarget kind);
    float LearnedCastTotal(Creature* creature, uint32 spellId);
    void AddTimelineCasters(Unit const* unit, Map const* map, std::vector<Unit*>& enemies);
    /// \a stunnedToo: also those of a stunned caster, whose timers run on.
    void CollectPredictedCasts(Unit* enemy, uint32 horizonMs, std::vector<PredictedCast>& out, bool stunnedToo = false);
    int EntryKickDanger(BotTimeline::Entry const& entry, SpellInfo const* info, std::string& reason);
    /// The danger rank of an open cast no timeline entry names, from its spell data: 2 heal, 3 crowd control or a channel that
    /// hurts the party, 4 damage, 5 the rest.
    int OpenCastKickDanger(SpellInfo const* info, bool channel, std::string& reason);
    bool IsCastBarSource(BotTimeline::Entry const& entry);
    /// The heaviest hit within \a withinMs that a boss's script is more likely than not to draw \a member for (`BotCooldownBoard::DrawnWindows`), at its
    /// hardest roll and after the reductions that stand, in percent of the member's maximum health.
    float DrawnAheadPct(Player const* member, uint32 withinMs);

    /// One enemy periodic damage aura effect on a member: a damage, percent damage or leech aura, or one whose tick casts a spell that
    /// deals a hit (`PeriodicTickHit`; its tick is that spell's hit by the aura's caster). \a Amount is one tick on the member
    /// before its passing damage taken auras, \a Taken the share they leave over time (`TickAt`), \a FirstMs the next tick, \a Ticks the ticks within the look-ahead, \a TickSpell the spell whose hit lands.
    /// What the harmful periodic effects on \a member still take off it, in percent of its health.
    float PeriodicLossPct(Player const* member);
    /// Whether a member \a healer reaches misses health while more damage is on its way to it: the healer's heals go before its damage.
    bool HurtUnderDamage(Player* healer);
    /// The ms until an enemy ability whose hit is sure throws \a member back, which breaks a cast that runs then; the largest value: none is on its way.
    uint32 ThrownInMs(Player* member);
    /// The ms until a cast in progress of an enemy strikes two or more members of \a healer's party for a large part of their health; 0 with none.
    /// Zero for anyone but the healer of a party.
    uint32 CastStrikeInMs(Player* healer);
    /// The heal that \a healer casts on \a on in place of its row's direct heal \a info, part of which would be overhealing: of the heals of its rotation
    /// ready now, the one that restores the most of the party's missing health for its time with the least overhealing. Null when none does better;
    /// \a held then tells whether \a info itself is left: it costs mana, more than half of it would be overhealing and \a on is in no danger.
    SpellInfo const* BetterHeal(Player* healer, SpellInfo const* info, Player* on, bool& held);
    /// The global cooldown of \a healer's next heal, haste counted.
    uint32 HealGcdMs(Player const* healer);
    /// Whether a cast of \a info by \a healer waits so that its global cooldown is free as such a strike, \a strikeInMs from now, lands.
    bool WaitsForStrike(Player* healer, SpellInfo const* info, Player const* on, uint32 strikeInMs);
    /// While one that is \a on lives, the rotation walks of this thread pass over the spells aimed at an enemy, stops and dispels apart.
    class HealsFirstScope
    {
    public:
        explicit HealsFirstScope(bool on) : _was(_on) { _on = on; }
        ~HealsFirstScope() { _on = _was; }
        HealsFirstScope(HealsFirstScope const&) = delete;
        HealsFirstScope& operator=(HealsFirstScope const&) = delete;
        static bool Stands() { return _on; }
    private:
        inline static thread_local bool _on = false;
        bool const _was;
    };
    /// The ms until the harmful periodic effects on \a member take the last of its health against \a beats (healing negative), nothing else counted; nothing when it
    /// outlives them.
    std::optional<uint32> PeriodicDeathMs(Player* member, std::vector<BotBlowHeal::Beat> beats = {});
    /// Whether they leave it so little (`BotAftercare::Deadly`) that its party plans its defensives and externals although no fight is on.
    bool BleedsOut(Player const* member);
    /// Whether nothing on \a player keeps it from casting: a stun, a confusion, a fear, a silence.
    bool CanAct(Player const* player);
    /// What is left of the cast or channel \a bot has in progress; 0 with none.
    uint32 CastLeftMs(Player const* bot);

    /// Adds the cures \a member has for others' auras of \a dispelType: one of the whole group counts once for each of its members.
    void CollectCures(Player* member, uint32 dispelType, std::vector<BotSoakPlan::Cure>& out);

    struct HostilePeriodicTick
    {
        AuraEffect const* Effect = nullptr;
        Unit* Caster = nullptr;
        uint32 TickSpell = 0;
        float Amount = 0.0f;
        uint32 FirstMs = 0;
        int32 PeriodMs = 0;
        uint32 Ticks = 0;           // whole ticks
        float LastShare = 0.0f;     // the partial tick at LastMs, as the aura runs out (0: none)
        uint32 LastMs = 0;
        bool Physical = false;
        uint32 Schools = 0;
        bool Learned = false;
        BotTakenCurve Taken;

        uint32 TickMs(uint32 k) const { return FirstMs + k * uint32(std::max(1, PeriodMs)); }
        float TickAt(uint32 k) const { return Amount * Taken.At(TickMs(k)); }
        float LastTick() const { return LastShare > 0.0f ? Amount * LastShare * Taken.At(LastMs) : 0.0f; }
    };
    /// The share of \a auraEffect's partial last tick when its aura runs out within \a lookAheadMs, else 0.
    float LastTickShareWithin(AuraEffect const* auraEffect, uint32 lookAheadMs);
    /// The enemy periodic damage auras on \a member with a tick within \a lookAheadMs.
    void CollectHostilePeriodicTicks(Unit* member, uint32 lookAheadMs, std::vector<HostilePeriodicTick>& out);
    /// Whether \a member carries \a caster's aura of \a spellId with an effect CollectHostilePeriodicTicks counts: the ticks
    /// of a channel in progress that are already on the member as its aura.
    bool CarriesHostilePeriodicAura(Unit const* member, Unit const* caster, uint32 spellId);

    /// One heal a party healer's cast in progress (or a hot/shield already on a member) lands on one member.
    struct HealHit
    {
        Player* Member = nullptr;
        float Amount = 0.0f;
        uint32 AtMs = 0;
        bool Shield = false;
        uint32 Ticks = 1;
        uint32 HealSpell = 0;           // the spell whose effect heals (a triggered spell differs from the cast)
        uint32 PeriodMs = 0;            // a hot's tick period
    };
    bool SpellHealsOrShields(SpellInfo const* info, uint32 depth = 0);
    void CollectHealEffects(Player* healer, SpellInfo const* info, Unit* explicitTarget, std::vector<Player*> const& members,
        uint32 landMs, uint32 remainingMs, bool channeled, uint32 horizonMs, float chance, uint32 depth, std::vector<HealHit>& out);
    BotTimeline::ListPtr AcquireTimeline(Unit* member);
    /// Keeps the answers of `BotRotationMgr::ProjectedHealthPct` while a bot walks its rules: each heal rule ranks the same party in the
    /// same moment. `Forget` drops them after what changes a unit (a cast, a form left).
    class ProjectionWalk
    {
    public:
        ProjectionWalk();
        ~ProjectionWalk();
        ProjectionWalk(ProjectionWalk const&) = delete;
        ProjectionWalk& operator=(ProjectionWalk const&) = delete;
        static void Forget();

    private:
        bool _outer;
    };
    int64 KickWindowFor(Player* bot, Unit* caster, uint8& rank, bool& scheduled);
    Unit* FindNearbyAttacker(Player* bot, Unit* attacked = nullptr);
    bool IsHealSpell(SpellInfo const* spellInfo);
    std::string ToLower(std::string text);
    void TrimLowerInPlace(std::string& text);
    void NoteConjureCast(Player* bot, uint32 spellId);
    void CheckConjure(Player* bot);

    enum KickFit : int { KICK_NONE = 0, KICK_IN_RANGE = 1, KICK_STEP_IN = 2 };
    KickFit EvaluateKicker(Player* bot, SpellInfo const* kick, Unit* caster, int64 remainingMs, std::string& why, float cost = 0.0f, float castCost = 0.0f);
} // namespace BotRotationDetail

#endif // TRINITYCORE_BOT_ROTATION_MGR_INTERNAL_H
