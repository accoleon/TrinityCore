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
// BotRotationMgr: UpdateBot (the per-tick rotation entry) and the encounter tactic orders it runs.

#include "BotRotationMgr.h"
#include "BotAfterTankOrders.h"
#include "BotBoonOrders.h"
#include "BotEncounterBoard.h"
#include "BotGateOrders.h"
#include "BotConfig.h"
#include "BotHoldOrders.h"
#include "BotPaceOrders.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotEncounter.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotRootOrders.h"
#include "BotTacticPlanner.h"
#include "BotTargetBoard.h"
#include "SpellAuras.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotVendorMgr.h"
#include "CellImpl.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "SpellAuraEffects.h"
#include "Log.h"
#include "MotionMaster.h"
#include "ChaseMovementGenerator.h"
#include "BotHealProjectMath.h"
#include "BotPassageOrders.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "CreatureAIImpl.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Map.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>

// **Core file:line citations**. Every rotation refusal and every
// post-cast verification line carries the `file:line` it was emitted from, so "the bot cast
// nothing and the log says nothing" is diagnosable from `Bots.log` alone, without a rebuild and
// without stepping through the rotation. `__FILE_NAME__` is the compiler's trimmed source name
// (GCC/Clang); the fallback keeps other compilers building.
#ifndef __FILE_NAME__
#define __FILE_NAME__ __FILE__
#endif
#define BOT_ROTATION_STR2(x) #x
#define BOT_ROTATION_STR(x) BOT_ROTATION_STR2(x)
#define BOT_ROTATION_SITE __FILE_NAME__ ":" BOT_ROTATION_STR(__LINE__)

#include "BotRotationMgrInternal.h"
#include "BotRecoveryOrders.h"

using namespace BotRotationDetail;


using namespace BotRotationDetail;

namespace
{
    /// The longest time left of \a unit's auras of \a types; `NEVER_MS` for one without an end.
    uint32 LongestAuraMs(Unit const* unit, std::initializer_list<AuraType> types)
    {
        uint32 longestMs = 0;
        for (AuraType type : types)
            for (AuraEffect const* const auraEffect : unit->GetAuraEffectsByType(type))
            {
                int32 const left = auraEffect->GetBase()->GetDuration();
                longestMs = std::max<uint32>(longestMs, left < 0 ? BotHealProjectMath::NEVER_MS : uint32(left));
            }
        return longestMs;
    }

    /// A rogue on an errand for the party's boon or gate, which holds its rotation, goes on in Stealth: after the use it walks on to the fight and
    /// opens from it. A form the errand's use gave it stays.
    void StealthOnErrand(Player* bot)
    {
        static constexpr uint32 SPELL_ROGUE_STEALTH = 1784;
        if (bot->GetClass() != CLASS_ROGUE || !bot->IsAlive() || bot->IsInCombat() || bot->IsMounted() || bot->HasStealthAura()
            || bot->HasUnitState(UNIT_STATE_CASTING) || bot->GetShapeshiftForm() != FORM_NONE || !bot->HasSpell(SPELL_ROGUE_STEALTH))
            return;
        SpellInfo const* const stealth = sSpellMgr->GetSpellInfo(SPELL_ROGUE_STEALTH, DIFFICULTY_NONE);
        if (stealth && bot->GetSpellHistory()->IsReady(stealth))
            bot->CastSpell(bot, SPELL_ROGUE_STEALTH);
    }
}

namespace BotRotationDetail
{
uint32 HelplessMs(Unit const* unit)
{
    return unit->HasUnitState(UNIT_STATE_CONTROLLED)
        ? LongestAuraMs(unit, { SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_STUN_DISABLE_GRAVITY, SPELL_AURA_MOD_CONFUSE, SPELL_AURA_MOD_FEAR }) : 0;
}

// The delay before an enemy's next melee swing. `Unit::DoMeleeAttackIfReady` swings only when the unit is
// not casting, not charging and, for a creature, can melee: the first swing waits for the attack timer and for the
// bar that holds `UNIT_STATE_CASTING` (a generic spell preparing, a channel that does not allow actions).
// Returns false when the unit cannot swing at all.
uint32 MeleeHoldMs(Unit* enemy, bool rootToo)
{
    uint32 holdMs = 0;
    // A cast bar or a channel that stops its actions: no swing (and no step) until it ends.
    if (enemy->HasUnitState(UNIT_STATE_CASTING))
    {
        if (Spell const* spell = enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (spell->getState() == SPELL_STATE_PREPARING)
                holdMs = std::max<uint32>(holdMs, spell->GetTimer() > 0 ? uint32(spell->GetTimer()) : 0);
        if (Spell const* spell = enemy->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (spell->getState() == SPELL_STATE_CHANNELING && !spell->GetSpellInfo()->HasAttribute(SPELL_ATTR5_ALLOW_ACTIONS_DURING_CHANNEL))
                holdMs = std::max<uint32>(holdMs, spell->GetTimer() > 0 ? uint32(spell->GetTimer()) : 0);
    }
    // A stun, an incapacitate, a fear: no swing until its aura ends (`UNIT_STATE_CANNOT_AUTOATTACK`); a root holds the walk in.
    holdMs = std::max(holdMs, HelplessMs(enemy));
    if (rootToo && enemy->HasUnitState(UNIT_STATE_CONTROLLED | UNIT_STATE_ROOT))
        holdMs = std::max(holdMs, LongestAuraMs(enemy, { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 }));
    return holdMs;
}

bool MeleeSwingDelayMs(Unit* enemy, uint32& delayMs)
{
    if (enemy->HasUnitState(UNIT_STATE_CHARGING))
        return false;
    if (Creature* creature = enemy->ToCreature())
        if (!creature->CanMelee())
            return false;
    delayMs = std::max<uint32>(enemy->getAttackTimer(BASE_ATTACK), MeleeHoldMs(enemy, false));
    return true;
}

bool ChasesIntoMelee(Unit* enemy, Unit* victim)
{
    MovementGenerator const* const generator = enemy->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    if (!generator || generator->GetMovementGeneratorType() != CHASE_MOTION_TYPE)
        return false;
    ChaseMovementGenerator const* const chase = static_cast<ChaseMovementGenerator const*>(generator);
    if (chase->GetTarget() != victim)
        return false;
    // A chase held at a range past melee reach (a caster's) stops short of its victim.
    Optional<ChaseRange> const& range = chase->GetRange();
    return !range || range->MaxRange <= enemy->GetMeleeRange(victim);
}
} // namespace BotRotationDetail

namespace BotRotationDetail
{
    /// The fight a rotation row belongs to (the guide-step attempt and routed trip, 0 = none).
    BotEvent& FightSpan(BotEvent& ev, Player const* bot)
    {
        auto const ctx = sBotQuestMgr->GetCombatContext(bot);
        return ev.Span(ctx.Attempt, ctx.Trip);
    }

    /// Close the open `Combat.rotation.pool` span (`outcome` cast / rule_dropped / combat_end).
    void ClosePoolWait(Player* bot, BotRotationState& state, char const* outcome)
    {
        if (!state.Pool.Open)
            return;
        FightSpan(BotEvent("Combat", "rotation", "pool").Bot(bot), bot).Str("what", "close").UInt("spell", state.Pool.SpellId)
            .UInt("cast_id", state.Pool.CastId).UInt("line", state.Pool.Line)
            .UInt("waited_ms", getMSTimeDiff(state.Pool.StartMs, getMSTime())).Str("outcome", outcome).Emit();
        state.Pool.Open = false;
    }
} // namespace BotRotationDetail

namespace
{
    // How often the rotation is allowed to run per bot (Player::Update ticks far
    // more often). Fast enough to cast on every global cooldown, slow enough to
    // keep the grid scans cheap.
    constexpr uint32 ROTATION_INTERVAL_MS = 200;

    // A spell on the universal global cooldown category (StartRecoveryCategory 133, Crusader Strike);
    // only its category is read, to ask how long the bot's running global cooldown has left.
    constexpr uint32 ROTATION_GCD_PROBE_SPELL = 35395;
}

namespace BotRotationDetail
{
    // The name of the core's own cast result a refusal carries, so a
    // refusal line reads as the core's reason rather than a bare number. Covers the results a
    // rotation cast actually hits; anything else prints numerically, which is still the core's
    // value from `Spell::CheckCast`.
    char const* SpellCastResultName(SpellCastResult result)
    {
        switch (result)
        {
            case SPELL_CAST_OK:                                return "SPELL_CAST_OK";
            case SPELL_FAILED_NOT_READY:                       return "SPELL_FAILED_NOT_READY";
            case SPELL_FAILED_OUT_OF_RANGE:                    return "SPELL_FAILED_OUT_OF_RANGE";
            case SPELL_FAILED_LINE_OF_SIGHT:                   return "SPELL_FAILED_LINE_OF_SIGHT";
            case SPELL_FAILED_NO_POWER:                        return "SPELL_FAILED_NO_POWER";
            case SPELL_FAILED_ALREADY_AT_FULL_HEALTH:          return "SPELL_FAILED_ALREADY_AT_FULL_HEALTH";
            case SPELL_FAILED_BAD_TARGETS:                     return "SPELL_FAILED_BAD_TARGETS";
            case SPELL_FAILED_TARGETS_DEAD:                    return "SPELL_FAILED_TARGETS_DEAD";
            case SPELL_FAILED_CASTER_DEAD:                     return "SPELL_FAILED_CASTER_DEAD";
            case SPELL_FAILED_AFFECTING_COMBAT:                return "SPELL_FAILED_AFFECTING_COMBAT";
            case SPELL_FAILED_SPELL_IN_PROGRESS:               return "SPELL_FAILED_SPELL_IN_PROGRESS";
            case SPELL_FAILED_MOVING:                          return "SPELL_FAILED_MOVING";
            case SPELL_FAILED_NOT_SHAPESHIFT:                  return "SPELL_FAILED_NOT_SHAPESHIFT";
            case SPELL_FAILED_TARGET_AURASTATE:                return "SPELL_FAILED_TARGET_AURASTATE";
            case SPELL_FAILED_IMMUNE:                          return "SPELL_FAILED_IMMUNE";
            case SPELL_FAILED_TARGET_AFFECTING_COMBAT:         return "SPELL_FAILED_TARGET_AFFECTING_COMBAT";
            case SPELL_FAILED_TARGET_IN_COMBAT:                return "SPELL_FAILED_TARGET_IN_COMBAT";
            case SPELL_FAILED_NOT_IN_CONTROL:                  return "SPELL_FAILED_NOT_IN_CONTROL";
            case SPELL_FAILED_CASTER_AURASTATE:                return "SPELL_FAILED_CASTER_AURASTATE";
            case SPELL_FAILED_EQUIPPED_ITEM_CLASS:             return "SPELL_FAILED_EQUIPPED_ITEM_CLASS";
            case SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND:    return "SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND";
            case SPELL_FAILED_NOT_BEHIND:                      return "SPELL_FAILED_NOT_BEHIND";
            case SPELL_FAILED_UNIT_NOT_INFRONT:                return "SPELL_FAILED_UNIT_NOT_INFRONT";
            case SPELL_FAILED_NOT_INFRONT:                     return "SPELL_FAILED_NOT_INFRONT";
            case SPELL_FAILED_SPELL_UNAVAILABLE:               return "SPELL_FAILED_SPELL_UNAVAILABLE";
            case SPELL_FAILED_DONT_REPORT:                     return "SPELL_FAILED_DONT_REPORT";
            case SPELL_FAILED_AURA_BOUNCED:                    return "SPELL_FAILED_AURA_BOUNCED";
            case SPELL_FAILED_INTERRUPTED:                     return "SPELL_FAILED_INTERRUPTED";
            case SPELL_FAILED_TOO_CLOSE:                       return "SPELL_FAILED_TOO_CLOSE";
            case SPELL_FAILED_NOT_STANDING:                    return "SPELL_FAILED_NOT_STANDING";
            case SPELL_FAILED_ROOTED:                          return "SPELL_FAILED_ROOTED";
            case SPELL_FAILED_STUNNED:                         return "SPELL_FAILED_STUNNED";
            case SPELL_FAILED_UNIT_NOT_BEHIND:                 return "SPELL_FAILED_UNIT_NOT_BEHIND";
            default:                                           return nullptr;
        }
    }

    float KickReachYd(Unit* bot, SpellInfo const* kick, Unit const* caster)
    {
        float const range = kick->GetMaxRange(false, bot);
        if (!kick->RangeEntry || !(kick->RangeEntry->Flags & SPELL_RANGE_MELEE))
            return range;
        // A melee ability's range runs from centre to centre: the melee range, and what a talent adds to it (`Spell::GetMinMaxRange`).
        return bot->GetMeleeRange(caster) + std::max(0.0f, range - kick->RangeEntry->RangeMax[0]) - bot->GetCombatReach() - caster->GetCombatReach();
    }

    SpellInfo const* PetKickOf(Player* bot)
    {
        Pet* const pet = bot->GetPet();
        if (!pet || !pet->IsAlive() || pet->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return nullptr;
        for (auto const& [spellId, known] : pet->m_spells)
            if (known.state != PETSPELL_REMOVED)
                if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                    info && !info->IsPassive() && info->HasEffect(SPELL_EFFECT_INTERRUPT_CAST) && !pet->IsSilenced(info->GetSchoolMask()))
                    return info;
        return nullptr;
    }

    Unit* KickUnit(Player* bot, SpellInfo const* kick)
    {
        if (!kick || bot->HasSpell(kick->Id))
            return bot;
        Pet* const pet = bot->GetPet();
        return pet && pet->IsAlive() && pet->HasSpell(kick->Id) ? static_cast<Unit*>(pet) : bot;
    }

    ObjectGuid CloudBetween(Unit const* bot, SpellInfo const* kick, Unit const* caster)
    {
        if (kick->DmgClass == SPELL_DAMAGE_CLASS_MELEE || kick->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT))
            return ObjectGuid::Empty;
        for (AuraType const type : { SPELL_AURA_INTERFERE_ENEMY_TARGETING, SPELL_AURA_INTERFERE_ALL_TARGETING })
            for (auto const& [holder, other] : { std::pair(bot, caster), std::pair(caster, bot) })
                for (AuraEffect const* const effect : holder->GetAuraEffectsByType(type))
                    if (!other->HasAura(effect->GetId(), effect->GetCasterGUID())
                        && (type == SPELL_AURA_INTERFERE_ALL_TARGETING || !effect->GetCaster() || !bot->IsFriendlyTo(effect->GetCaster())))
                        return effect->GetCasterGUID();
        return ObjectGuid::Empty;
    }

    bool KickInRange(Unit* bot, SpellInfo const* kick, Unit* caster)
    {
        float const range = kick ? kick->GetMaxRange(false, bot) : 0.0f;
        if (range <= 8.0f)
        {
            if (!bot->IsWithinMeleeRange(caster))
                return false;
        }
        else if (!kick || bot->GetDistance(caster) > KickReachYd(bot, kick, caster))
            return false;
        if (kick && !CloudBetween(bot, kick, caster).IsEmpty())
            return false;
        // As `Spell::CheckCast` reads it: the line runs from the target to the caster, M2 models ignored.
        return caster->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
    }
} // namespace BotRotationDetail

namespace
{

    // Probe (Bot.Rotation.Debug only, no decision changes): the casting early
    // return in UpdateBot runs before the rotation's interrupt rule, so a casting bot cannot kick.
    // This logs, once per (victim cast instance, bot), an enemy cast the bot could have kicked.
    void ProbeInterruptMissedWhileCasting(Player* bot)
    {
        if (!sBotConfig->Rotation.Debug || !sBotRotationMgr->RotationHasInterrupt(bot))
            return;

        uint8 rank = BOT_INTERRUPT_NO_RANK;
        bool scheduled = false;
        int64 const window = InterruptWindowMs(bot, rank, scheduled);

        static std::mutex probeMutex;
        static std::set<std::pair<uint64, uint64>> seen;

        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, 40.0f };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, 40.0f);

        for (Unit* unit : units)
        {
            if (!bot->IsValidAttackTarget(unit))
                continue;
            int64 remaining = 0;
            Spell* const cast = FindInterruptibleCast(unit, bot, window, remaining);
            if (!cast)
                continue;
            std::lock_guard<std::mutex> lock(probeMutex);
            if (seen.size() > 20000)
                seen.clear();
            if (!seen.emplace(cast->m_castId.GetCounter(), bot->GetGUID().GetCounter()).second)
                continue;
            Spell* const own = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
                : bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "missed_casting").UInt("victim_entry", unit->GetEntry())
                .UInt("victim_guid", unit->GetGUID().GetCounter()).UInt("cast_id", cast->m_castId.GetCounter())
                .UInt("spell", cast->m_spellInfo ? cast->m_spellInfo->Id : 0).UInt("rank", uint32(rank)).UInt("remaining_ms", remaining)
                .UInt("own_spell", own && own->m_spellInfo ? own->m_spellInfo->Id : 0).Emit();
        }
    }

    // A casting bot may drop its own cast for a kick. True
    // when the bot has an interrupt rule whose kick spell is known and ready, an enemy cast is
    // inside this bot's window (claim honoured, via IsCastingInterruptible), and the bot's own
    // cast is not an item cast (the questing controller's channeled quest items, e.g. Milly's
    // Fire Extinguisher, must never be broken) nor a resurrection (a battle res raising the tank
    // outweighs one kick).
    bool CastingKickException(Player* bot)
    {
        if (!sBotConfig->Rotation.CastingKick)
            return false;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell* own = bot->GetCurrentSpell(CurrentSpellTypes(i)))
                if (own->m_CastItem || (own->m_spellInfo && (own->m_spellInfo->HasEffect(SPELL_EFFECT_RESURRECT)
                    || own->m_spellInfo->HasAttribute(SPELL_ATTR8_ENFORCE_IN_COMBAT_RESSURECTION_LIMIT))))
                    return false;

        // The rotation's kick rules resolve against the bot's current victim, so only a cast
        // on that victim can be kicked this tick; cancel at most once per cast instance.
        Unit* victim = bot->GetVictim();
        if (Unit* const assigned = sBotRotationMgr->AssignedKickCaster(bot))
            victim = assigned;
        if (!victim || !bot->IsValidAttackTarget(victim))
            return false;
        uint8 rank = BOT_INTERRUPT_NO_RANK;
        bool scheduled = false;
        int64 remaining = 0;
        Spell* const cast = FindInterruptibleCast(victim, bot, KickWindowFor(bot, victim, rank, scheduled), remaining);
        if (!cast || (victim != sBotRotationMgr->AssignedKickCaster(bot) && !IsCastingInterruptible(victim, bot)))
            return false;
        // Its own cast ends first and the kick still stops the enemy's.
        if (BotRotationDetail::KickWaitsForOwnCast(bot, cast, remaining))
            return false;
        // The rotation walk last: it is the costly test, and most casting ticks have no kickable victim cast.
        if (!sBotRotationMgr->InterruptKickReady(bot))
            return false;
        static std::mutex cancelMutex;
        static std::set<std::pair<uint64, uint64>> cancelled;
        std::lock_guard<std::mutex> lock(cancelMutex);
        if (cancelled.size() > 20000)
            cancelled.clear();
        return cancelled.emplace(cast->m_castId.GetCounter(), bot->GetGUID().GetCounter()).second;
    }
}

namespace
{
    constexpr uint32 SPELL_AUTO_SHOT = 75;

    /// Auto Shot is the auto-repeat spell a player's client casts (CMSG_CAST_SPELL 75) once it attacks with
    /// a ranged weapon; `Unit::Attack` starts the melee swing only, which a bow in the main hand never lands
    /// from range. Started here on the bot's victim, and again whenever the victim changes or the
    /// auto-repeat slot was emptied; the core keeps it firing at the ranged attack timer
    /// (`Unit::_UpdateAutoRepeatSpell`) and a refused start still queues it there (`Spell::prepare`).
    /// The core never ends an Auto Shot by itself (`Unit::AttackStop` stops the swing only): it is stopped
    /// here once the fight or the victim is gone, as the client stops it, and the bot turns to a victim
    /// behind it while it stands, as a player faces the target it shoots.
    void KeepAutoShot(Player* bot, Unit* victim, BotRotationState& state, uint32 now)
    {
        Spell const* const current = bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);
        bool const shooting = current && current->m_spellInfo->Id == SPELL_AUTO_SHOT;
        if (!victim || !victim->IsAlive() || !bot->IsInCombat() || bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        {
            if (shooting)
                bot->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
            return;
        }
        if (!bot->HasSpell(SPELL_AUTO_SHOT) || !bot->GetWeaponForAttack(RANGED_ATTACK, true))
            return;
        if (current && current->m_targets.GetUnitTargetGUID() == victim->GetGUID())
        {
            if (shooting && !bot->isMoving() && !bot->HasInArc(float(M_PI), victim))
                BotAI::FaceForAction(bot, victim);
            return;
        }
        if (state.AutoShotStartMs && getMSTimeDiff(state.AutoShotStartMs, now) < 1000)
            return;
        if (!bot->IsValidAttackTarget(victim))
            return;
        state.AutoShotStartMs = now;
        SpellCastResult const result = bot->CastSpell(victim, SPELL_AUTO_SHOT, CastSpellExtraArgs(TRIGGERED_NONE));
        Spell const* const queued = bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);
        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "starts_auto_shot")
            .Str("target", victim->GetName()).UInt("entry", victim->GetEntry()).Int("result", int32(result))
            .Bool("queued", queued && queued->m_spellInfo->Id == SPELL_AUTO_SHOT)
            .Real("distance", bot->GetDistance(victim)).UInt("weapon_speed_ms", bot->GetBaseAttackTime(RANGED_ATTACK))
            .UInt("ranged_round_ms", bot->m_unitData->RangedAttackRoundBaseTime)
            .Real("weapon_min", bot->GetWeaponDamageRange(RANGED_ATTACK, MINDAMAGE))
            .Real("weapon_max", bot->GetWeaponDamageRange(RANGED_ATTACK, MAXDAMAGE))
            .Real("ranged_ap", bot->GetTotalAttackPowerValue(RANGED_ATTACK)).Emit();
    }
}

uint32 BotRotationMgr::NextActionMs(Player const* bot)
{
    return StateFor(bot).NextActionMs;
}

void BotRotationMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    BotPerf::Scope const perfScope(BotPerf::Id::RotationUpdateBot);
    // Say *why* the rotation is not running for a bot, once per bot + reason per
    // level. Without this the two hardest cases look identical from the outside -
    // "the bot just stands there" - and both have happened: a step that cannot
    // succeed (a mounted bot, 13 786 failed casts) and a bot with no combat to
    // enter (its route is walking to a mob thousands of yards away).
    auto diag = [&](uint32 code, char const* why)
    {
        if (sBotConfig->Rotation.Debug &&
            SkipLogOnce(bot, 0xF0000000u | code))
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "idle").Str("why", why).Emit();
    };

    if (!_loaded || !bot || !bot->IsInWorld() || !bot->IsAlive())
        return;
    if (BotAfterTankOrders::LetsGo(bot))
        return;

    BotRotationState& state = StateFor(bot);

    // While any party member is in combat each bot's own update refreshes the party's list once it
    // is older than Bot.Timeline.RefreshMs (the readers keep getting the cached one); out of combat nothing builds.
    if (sBotTimeline->IsEnabled() && bot->GetMap())
    {
        bool engaged = bot->IsInCombat() || BleedsOut(bot);
        if (!engaged)
            if (Group const* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player const* const partyMember = reference.GetSource())
                        if (partyMember->GetMap() == bot->GetMap() && (partyMember->IsInCombat() || BleedsOut(partyMember)))
                        {
                            engaged = true;
                            break;
                        }
        if (engaged)
        {
            BotPerf::Scope const ordersScope(BotPerf::Id::RotationOrders);
            UpdateKickAssignments(bot, AcquireTimeline(bot));
            // Every tick, casting or not: the group cooldown orders are acknowledged before the rotation reads its gate.
            RunCooldownOrders(bot);
            // Every tick, casting or not: the external orders are acknowledged before the rotation reads its gates.
            RunExternalOrders(bot);
            // Every tick, casting or not: the dispel orders are acknowledged before the rotation reads its gates.
            RunDispelOrders(bot);
            // Every tick, casting or not: the battle res orders are acknowledged before the resurrection assistant reads them,
            // and a defensive order whose hit is due is cast.
            RunBattleResOrders(bot);
            // The heal to full comes before all others: its member is dying.
            RunFullHeal(bot);
            // The cast that ends a member's prison goes out as the prison lands.
            BotRootOrders::Act(bot);
            // A defensive ordered for a hit that is due comes before the steps of the party's guard plan, and those before the reactive defensives.
            // A member out of combat casts none on a passage its cast would give away.
            if (bot->IsInCombat() || !BotPassageOrders::CastUncovers(bot))
            {
                RunHealthReturn(bot);
                RunDefensiveOrders(bot);
                RunLastAnswer(bot);
                RunGuardOrders(bot);
            }
            AnswerThrows(bot);
            // While no tank stands, and in a raised member's first seconds: its own defensive or its threat drop.
            BotAfterTankOrders::Act(bot);
            // Every tick, casting or not: the lust order is acknowledged, and cast once the pull plan's moment has come.
            RunLustOrders(bot);
            // Every tick, casting or not: the tactic orders are acknowledged and a due link stops the bot's cast.
            bool cast = false;
            RunTacticOrders(bot, nullptr, false, cast, true);
        }
    }

    // Before the rotation asks who is interruptible, make sure
    // the party's interrupt ranks reflect the run this bot is (or is no longer)
    // in. Cheap - a group walk and a per-member rotation lookup - and it keeps the
    // schedule deterministic from the first tick to the last.
    {
        BotPerf::Scope const ranksScope(BotPerf::Id::RotationInterruptRanks);
        RefreshInterruptRanks(bot);
        // A claim whose enemy cast outlived its own remaining time is dropped here,
        // so a claim can never sit around blocking a backup even when nothing asks about the victim.
        ReleaseStaleInterruptClaims(bot);
    }

    bool const stopHeld = StopHoldsRotation(bot);

    // Resolve the post-cast ground-truth checks this bot is owed before
    // anything below can return, so a cast that landed nowhere is reported even on a tick the
    // rotation is skipped (out of combat, no spec, a channel in progress).
    {
        BotPerf::Scope const verifyScope(BotPerf::Id::RotationVerifyCasts);
        VerifyPendingCasts(bot);
        // A conjure cast whose item has landed in the bags since says so.
        CheckConjure(bot);
    }

    uint32 const now = getMSTime();

    // The out-of-melee book: it runs for the party's tank on every
    // tick, before anything below can return, because the number it keeps *is*
    // the comparison between the two strategies (a strategy whose rotation closes
    // the gap spends less of the fight out of reach). A tank's rotation is where
    // the strategy acts on it, below.
    if (bot->IsAlive())
    {
        BotPerf::Scope const meleeScope(BotPerf::Id::RotationOutOfMelee);
        TrackOutOfMelee(bot, bot->GetVictim(), now);
    }

    // The party's dead come before the rotation. Every rotation
    // target kind skips a corpse (the healer and peel kinds are alive-only), so a
    // dead member is invisible to the rotation however its rows are authored; the
    // assistant beside the rotation raises them. It is not a rotation step and has
    // its own switch (`Bot.Resurrect.Enabled`), so it runs before the rotation's
    // own one - a bot with its rotation turned off still brings its party back.
    {
        BotPerf::Scope const resScope(BotPerf::Id::RotationResurrect);
        if (TryResurrectPartyMember(bot, bot->IsInCombat()))
        {
            BotPerf::CountActed(BotPerf::Id::RotationResurrect);
            return;
        }
    }

    if (!sBotConfig->Rotation.Enabled)
        return;
    // The critical vendor trip's yak summon owns the bot out of combat: a rule's cast would dismount the yak
    // before its vendor is seated. A fight ends the summon (BotVendorMgr) and the rotation runs again.
    if (!bot->IsInCombat() && sBotVendorMgr->IsSummoning(bot))
        return;
    // A member using the party's boon at a gather's stand holds its rotation until the use's cast ends: a form shift or
    // a cast would end the boon's form or break its cast. While the run's recovery keeps the member no such use begins: it raises, heals and rebuffs.
    bool const othersHold = BotHoldOrders::HoldsBot(bot) || BotPassageOrders::HoldsBot(bot);
    if (othersHold || ((BotBoonOrders::HoldsBot(bot) || BotGateOrders::HoldsBot(bot)) && !BotRecoveryOrders::Owns(bot)))
    {
        // Harmful effects outlast the fight: the healer's care of a member under them goes on, unless its cast would uncover the party on its passage.
        if (!BotHoldOrders::HoldsBot(bot) && !BotPassageOrders::CastUncovers(bot) && RunAftercare(bot))
            return;
        if (!othersHold && !BotPaceOrders::Rides(bot))
            StealthOnErrand(bot);
        diag(14, "boon_use");
        return;
    }

    if (stopHeld)
    {
        diag(15, "stop_order");
        return;
    }
    if (PressPurge(bot, now))
        return;

    // The heal swap policy runs here, ahead of the return
    // below, because it is the one decision that has to be made *while the bot is
    // casting*: the `UNIT_STATE_CASTING` early-return is otherwise what freezes
    // the healer on its original target for the whole cast. When it swaps it
    // cancels that cast, so the ordinary rotation below re-aims in the same tick; a
    // swap that does not fire leaves everything exactly as it was.
    {
        BotPerf::Scope const swapScope(BotPerf::Id::RotationHealSwap);
        TryHealSwap(bot, now);
    }

    // Never interrupt an in-flight cast/channel: the questing controller uses
    // channeled quest items (e.g. Milly's Fire Extinguisher, 5 s) that would
    // otherwise be broken by the next rotation cast.
    // The pack retreat interrupts a running channel or cast-time spell and the rotation
    // below then starts instants only.
    bool const retreating = sBotQuestMgr->IsRetreating(bot);
    if (retreating && bot->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* const running = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
            ? bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) : bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (running && running->m_spellInfo && (running->m_spellInfo->IsChanneled() || running->GetCastTime() > 0))
        {
            FightSpan(BotEvent("Combat", "rotation", "interrupt").Bot(bot), bot).Str("what", "retreat_interrupt")
                .UInt("spell", running->m_spellInfo->Id).Str("site", BOT_ROTATION_SITE).Emit();
            bot->InterruptNonMeleeSpells(false);
        }
    }
    // A cast-time spell whose target died while it was being cast fails at its end (the cast-end check refuses a dead
    // target): it is stopped at once, so the rotation below aims the next cast at a living target instead of finishing
    // a cast that lands nowhere.
    if (Spell* const generic = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        generic && generic->getState() == SPELL_STATE_PREPARING && generic->GetCastTime() > 0)
        if (Unit* const castTarget = generic->m_targets.GetUnitTarget(); castTarget && castTarget != bot && !castTarget->IsAlive()
            && !generic->GetSpellInfo()->IsAllowingDeadTarget())
        {
            uint32 const spellId = generic->GetSpellInfo()->Id;
            int32 const leftMs = generic->GetTimer();
            FightSpan(BotEvent("Combat", "rotation", "interrupt").Bot(bot), bot).Str("what", "target_died")
                .UInt("spell", spellId).Str("target", castTarget->GetName()).Int("left_ms", leftMs).Int("cast_ms", generic->GetCastTime())
                .Str("site", BOT_ROTATION_SITE).Emit();
            BotCastCancelScope const cancelSite(BotCastCancelSite::TargetDied);
            bot->InterruptSpell(CURRENT_GENERIC_SPELL, false);
        }
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        BotPerf::Scope const castingScope(BotPerf::Id::RotationCasting);
        ProbeInterruptMissedWhileCasting(bot);
        // The healer drops a heal nobody needs before a timed blow.
        if (RunBlowOrders(bot, true))
            return;
        // A cast that keeps nobody alive gives way to the dispel of an aura that kills its bearer.
        if (RunDeadlyDispel(bot, true))
            return;
        if (CastingKickException(bot))
        {
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "casting_cancel").Emit();
            bot->InterruptNonMeleeSpells(false);
        }
        else
        {
            // The rotation's `cancel_channel` rules are asked while the bot casts or channels, in and
            // out of combat: out of combat a ready bot stands up from Recuperate / food / drink instead
            // of sitting it out, in combat a rule cuts a channel (Mana Tea 115294). Every other rule
            // waits for the cast.
            BotRotationState::ResolvedRotation const& castResolved = ResolveRotationCached(bot, state);
            if (castResolved.Spec && castResolved.Program && !castResolved.Program->CancelChannelRules().empty())
            {
                BotRotationDsl::Context castCtx(bot, bot->GetVictim(), *this);
                std::vector<BotRotationDsl::Rule> const& castRules = castResolved.Program->Rules();
                for (uint32 const index : castResolved.Program->CancelChannelRules())
                    if (BotRotationDsl::Program::Match(castRules[index], castCtx) && CancelChannel(bot))
                        return;
            }
            diag(1, "casting/channeling");
            return;
        }
    }
    // Harmful effects outlast the fight: the healer's rows wait for combat, its care of a member under them does not.
    if (RunAftercare(bot))
        return;
    // A cast out of combat (a buff, Stealth, Ghost Wolf) would end the ride: it waits until the pace lane sets the rider on foot.
    if (BotPaceOrders::Rides(bot))
    {
        diag(16, "rides");
        return;
    }

    BotPerf::Scope resolveScope(BotPerf::Id::RotationResolve);
    BotRotationState::ResolvedRotation const& resolved = ResolveRotationCached(bot, state);
    uint32 const spec = resolved.Spec;
    if (!spec)
    {
        diag(2, "no rotation spec");
        return;
    }

    // The bot's strategy: its rotation, else the config
    // default's rotation for this spec (logged once per bot, because a bot playing
    // another strategy's rotation is otherwise invisible).
    BotStrategy const* const strategy = resolved.Strategy;
    BotStrategy const* const rotationOwner = resolved.Owner;
    BotRotationDsl::Program const* const program = resolved.Program;
    if (!program)
    {
        diag(3, "spec has no rotation");
        return;
    }

    if (strategy && rotationOwner != strategy
        && SkipLogOnce(bot, 0xF0000020u))
        BotEvent("Combat", "spec", "rotation_fallback").Bot(bot).Str("spec", GetSpecName(spec)).Str("strategy", strategy->Name)
            .Str("used", rotationOwner ? rotationOwner->Name : _defaultStrategy).Emit();

    uint32& nextAction = state.NextActionMs;
    if (now < nextAction)
        return;
    // The barriers on every member need seconds to go up: their trinket comes before the heals ahead of the same blow.
    if (RunPartyShield(bot))
        return;
    // A member short of a timed blow comes before every other cast of the healer.
    if (RunBlowOrders(bot, false))
    {
        nextAction = now + ROTATION_INTERVAL_MS;
        return;
    }
    // The dispel of an aura that kills its bearer comes before the burst plan, the trinkets and the rows.
    if (RunDeadlyDispel(bot, false))
    {
        nextAction = now + ROTATION_INTERVAL_MS;
        return;
    }
    // The party's burst plan comes before the rows.
    if (RunBurstOrders(bot))
        return;
    BotPerf::CountActed(BotPerf::Id::RotationResolve);
    resolveScope.Stop();
    BotPerf::Scope preDslScope(BotPerf::Id::RotationPreDsl);
    nextAction = now + ROTATION_INTERVAL_MS;
    // A global cooldown that ends before the next interval wakes the rotation at its end, not up to an
    // interval later: a bot casting on every global cooldown lost ~100 ms per cast (a Holy Paladin at 93% busy with
    // no gap longer than a global cooldown).
    if (SpellInfo const* const gcdProbe = sSpellMgr->GetSpellInfo(ROTATION_GCD_PROBE_SPELL, DIFFICULTY_NONE))
        if (uint32 const gcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(gcdProbe).count());
            gcdLeftMs > 0 && gcdLeftMs < ROTATION_INTERVAL_MS)
            nextAction = now + gcdLeftMs;
    // So does the strike a healer has its global cooldown free for.
    if (uint32 const strikeMs = BotRotationDetail::CastStrikeInMs(bot); strikeMs && now + strikeMs < nextAction)
        nextAction = now + strikeMs + 1;

    bool const inCombat = bot->IsInCombat();

    // Make sure the bot has something to fight if it is already in combat (a
    // grouped/following bot defending itself never gets a victim assigned by
    // the quest controller).
    //
    // A dead victim is not a victim (a bot keeps attacking a dead monster, and the pack's death
    // never ends its combat). Nothing in the core clears it: the bot keeps
    // `attacking` the corpse, so its swings keep landing on a dead unit, its
    // melee keeps the combat reference alive (and the next `FindNearbyAttacker`
    // only replaces the victim if a *living* attacker is there at that instant).
    // Dropping the attack here is what lets the core's own out-of-combat timer
    // run: the pack's death ends the fight, and anything that is still hostile
    // and alive is re-acquired below (or by the assist) on the next tick.
    Unit* victim = bot->GetVictim();
    if (victim && !victim->IsAlive())
    {
        bot->AttackStop();
        victim = nullptr;
    }

    // A stealthed rogue engaged with the swing held (BotAI::EngageTarget) starts it once
    // Stealth is gone (the opener landed) or the hold lapsed (the opener could not fire).
    if (victim && bot->GetClass() == CLASS_ROGUE && !bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING)
        && !BotAI::StealthHoldsMelee(bot, victim))
    {
        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "starts_melee").Str("target", victim->GetName())
            .Str("why", bot->HasAuraType(SPELL_AURA_MOD_STEALTH) ? "stealth hold lapsed, opener did not fire" : "stealth gone")
            .Real("distance", bot->GetDistance(victim)).Bool("in_combat", bot->IsInCombat()).Bool("victim_targets_bot", victim->GetVictim() == bot).Emit();
        bot->Attack(victim, true);
    }

    // A spell that cancels the caster's attack (SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT: Spectral Illusion 1250385)
    // leaves a player's target selected, and the player casts on at it; a bot's target is its victim, which
    // `Unit::AttackStop` cleared. A victim that never attacks back (a training dummy, a fleeing or crowd-controlled
    // mob) is not found again among the attackers below, so the bot takes the cancelled victim back first.
    if (inCombat && !victim)
    {
        bool melee = false;
        uint32 cancelSpell = 0;
        if (Unit* const cancelled = BotAI::TakeAttackCancelledVictim(bot, melee, cancelSpell))
            if (bot->Attack(cancelled, melee))
            {
                victim = cancelled;
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "retake_victim")
                    .UInt("by_spell", cancelSpell).Str("target", victim->GetName()).UInt("entry", victim->GetEntry())
                    .Bool("melee", melee).Real("distance", bot->GetDistance(victim)).Emit();
            }
    }

    // A questing bot's victim is the target layer's (`BotTargetMgr`) - it answers the
    // attackers itself, and a travelling bot it lets keep moving must not be turned round here.
    if (inCombat && !victim && !sBotQuestMgr->TargetLayerOwns(bot))
    {
        // The in-instance party tank's victim has one owner - its threat view. The plain
        // nearest attacker would pick a mob already hitting the tank over one loose on the healer.
        if (bot->GetMap() && bot->GetMap()->Instanceable() && sBotLfgMgr->IsPartyTank(bot))
            victim = BotAI::TankThreatPick(bot);
        else
            victim = FindNearbyAttacker(bot);
        // An enemy its pet took off the bot is on no attacker list of the bot's. In an instance group the assist gives the
        // target, and the pet's enemy is not one.
        if (!victim && !(bot->GetGroup() && bot->GetMap() && bot->GetMap()->Instanceable()))
            if (Pet* const pet = bot->GetPet())
                victim = FindNearbyAttacker(bot, pet);
        if (victim)
        {
            // The same mount gate as the quest controller's attack: `Unit::Attack`
            // refuses a mounted player, so a bot attacked while riding could never
            // retaliate (the travel layer keeps a questing bot mounted).
            // (`BotAI::EngageTarget` dismounts: from range for a ranged posture.)
            BotAI::EngageTarget(bot, victim, MoveOwner::Assist, "no_victim_engage");
        }
    }

    KeepAutoShot(bot, bot->GetVictim(), state, now);

    bool const debug = sBotConfig->Rotation.Debug;

    // The out-of-melee behaviour, as a policy instead of a
    // call-site test: a tank inside an instance whose strategy does not ask for
    // the out-of-melee rows runs no rotation step while it is out of reach of its
    // victim (today's rule - the finding the item is built on). A strategy that
    // *does* ask for them - Voidspark's, whose rotation carries the ranged engage
    // and the gap closers - keeps running, which is the whole point of the row.
    if (!RunsOutOfMeleeRotation(bot) && victim && bot->GetMap() && bot->GetMap()->Instanceable()
        && sBotLfgMgr->IsPartyTank(bot) && !bot->IsWithinMeleeRange(victim))
    {
        diag(5, "the tank is out of melee reach (its strategy runs no out-of-melee rotation)");
        return;
    }

    // The rotation plays from the parsed DSL rules. One loader, one evaluator -
    // the row-based walker this replaces (`bot_rotation` + `bot_rotation_condition`) is gone with
    // its tables, so a rotation that is not DSL text has no representation left.
    if (!inCombat)
        diag(6, "out of combat (the rotation's own in_combat gates decide)");
    // A pool wait whose rule did not hold (or cast) on this walk is over - another rule cast or the
    // rule stopped matching, or the fight ended.
    // The engaged encounter's tactics (slow, stun, grip a walking add, ...) come before the spec's rotation.
    if (inCombat && RunEncounterTactics(bot, debug))
        return;
    preDslScope.Stop();
    BotPerf::Scope dslScope(BotPerf::Id::RotationDsl);
    BotRotationState& poolState = state;
    poolState.Pool.SeenThisTick = false;
    bool acted = false;
    // A hurt member that is about to lose more has the healer's next global cooldown. When no heal goes out, on a walk or with the heals on
    // cooldown, the damage spells have it.
    if (BotRotationDetail::HurtUnderDamage(bot))
    {
        BotRotationDetail::HealsFirstScope const healsFirst(true);
        acted = RunDslRotation(bot, *program, debug);
    }
    if (!acted)
        acted = RunDslRotation(bot, *program, debug);
    if (acted)
        BotPerf::CountActed(BotPerf::Id::RotationDsl);
    if (poolState.Pool.Open && !poolState.Pool.SeenThisTick)
        ClosePoolWait(bot, poolState, bot->IsInCombat() ? "rule_dropped" : "combat_end");
    if (!acted && inCombat && debug)
        NoteRotationIdle(bot, now);
}

namespace
{
    /// The one-rule program the tactic step casts `spellId` with: at `tactic_target`, or at the bot for a spell whose
    /// area is round the bot. Parsed once per (spell, self) and kept for the server's life.
    BotRotationDsl::Program const* TacticProgram(uint32 spellId, bool self)
    {
        static std::mutex mutex;
        static std::map<std::pair<uint32, bool>, std::unique_ptr<BotRotationDsl::Program>> programs;
        std::lock_guard<std::mutex> lock(mutex);
        std::unique_ptr<BotRotationDsl::Program>& slot = programs[{ spellId, self }];
        if (!slot)
        {
            slot = std::make_unique<BotRotationDsl::Program>();
            std::string const text = Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) -> cast {0} {1}",
                spellId, self ? "self" : "tactic_target");
            std::string error;
            if (!BotRotationDsl::Parse(text, *slot, error))
            {
                TC_LOG_ERROR("misc", "BotRotationMgr: tactic program '{}' does not parse: {}", text, error);
                slot = std::make_unique<BotRotationDsl::Program>();
            }
        }
        return slot->Empty() ? nullptr : slot.get();
    }

    /// The radius of the spell's area round its caster (0 when it has no such area or needs a target).
    float CasterAreaRadius(SpellInfo const* info, Player* bot)
    {
        if (info->NeedsExplicitUnitTarget() || (info->GetExplicitTargetMask() & TARGET_FLAG_DEST_LOCATION))
            return 0.0f;
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect() && effect.IsTargetingArea())
                radius = std::max({ radius, effect.CalcRadius(bot, SpellTargetIndex::TargetA).Max,
                    effect.CalcRadius(bot, SpellTargetIndex::TargetB).Max });
        return radius;
    }
}

namespace
{
    /// A hold with this little left is ending: the next link fires.
    constexpr uint32 BOT_TACTIC_HELD_SLACK_MS = 150;

    /// The reach of \a info cast by \a bot: the area round the bot for a spell whose area is round it, else its range.
    float TacticReachYd(SpellInfo const* info, Player* bot, bool& self)
    {
        float const areaYd = CasterAreaRadius(info, bot);
        self = areaYd > 0.0f;
        return self ? areaYd : info->GetMaxRange(false, bot);
    }

    /// The longest time left on \a unit's auras of \a types (0: none; a permanent one counts a minute); with
    /// \a playerOnly only auras a player or a player's pet cast.
    uint32 ControlLeftMs(Unit const* unit, std::initializer_list<AuraType> types, bool playerOnly)
    {
        int32 left = 0;
        for (AuraType type : types)
            for (AuraEffect const* effect : unit->GetAuraEffectsByType(type))
            {
                Aura const* const aura = effect->GetBase();
                if (playerOnly)
                {
                    Unit const* const caster = aura->GetCaster();
                    if (!caster || !caster->GetCharmerOrOwnerPlayerOrPlayerItself())
                        continue;
                }
                int32 const duration = aura->GetDuration() < 0 ? 60000 : aura->GetDuration();
                left = std::max(left, duration);
            }
        return uint32(left);
    }

    /// Why \a bot cannot carry out its tactic \a spell on \a target fired at \a fireAtMs, or None. \a atFire: the fire
    /// time has come (the reach is checked exactly, the cooldown must be back now).
    BotTacticPlan::Reason TacticOrderRefusal(Player* bot, Unit* target, Creature* boss, BotTacticPlan::Verb kind, uint32 spell,
        uint32 fireAtMs, uint32 nowMs, bool atFire)
    {
        using Reason = BotTacticPlan::Reason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(spell))
            return Reason::NotKnown;
        if (!bot->GetSpellHistory()->IsReady(info))
        {
            int64 const left = std::chrono::duration_cast<Milliseconds>(bot->GetSpellHistory()->GetRemainingCooldown(info)).count();
            if (atFire || left <= 0 || left > BotTacticPlan::Diff(fireAtMs, nowMs))
                return Reason::Cooldown;
        }
        if (!target || !target->IsAlive() || !bot->IsValidAttackTarget(target))
            return Reason::Unknown;
        bool self = false;
        float const reachYd = TacticReachYd(info, bot, self);
        if (bot->GetDistance(target) > reachYd + (atFire ? 0.0f : 2.0f))
            return Reason::Range;
        if (!bot->IsWithinLOSInMap(target))
            return Reason::LineOfSight;
        if (kind == BotTacticPlan::Verb::Knockback && boss && !BotEncounter::KnockbackPushesOut(bot, target, boss))
            return Reason::Direction;
        if (kind == BotTacticPlan::Verb::Grip && atFire && BotEncounter::WalkingAddGripTarget(bot) != target)
            return Reason::Direction;
        return Reason::None;
    }
}

namespace
{
    /// A free add (no stun or root on it, no open tactic order naming it) that walked free for this long gets a
    /// `Group.controller.tactic_gap` row, at most one per add per BOT_TACTIC_GAP_ROW_MS.
    constexpr uint32 BOT_TACTIC_GAP_FREE_MS = 1000;
    constexpr uint32 BOT_TACTIC_GAP_ROW_MS = 2000;

    /// The observation of the tactic planner's gaps: for every free add, how long it has walked free, its control state
    /// and, per agent, the planner's own verdict on it (`BotTacticPlan::ExplainGap`). \a adds runs beside
    /// `snapshot.Adds`; \a outside are the live adds on the arena floor the snapshot leaves out (neither walking nor held).
    void NoteTacticGaps(BotEncounterBoard& encounter, Map const* map, Player const* anchor, BotTacticPlan::Snapshot const& snapshot,
        BotTacticPlan::Lane const& lane, BotTacticPlan::Config const& config, std::vector<Creature*> const& adds,
        std::vector<Creature*> const& outside)
    {
        uint32 const now = snapshot.NowMs;
        auto& watch = encounter.TacticGapWatch;
        std::vector<ObjectGuid> seen;
        auto const ordered = [&](ObjectGuid guid)
        {
            for (BotTacticPlan::Order const& order : lane.Orders())
                if (order.Target == guid && BotTacticPlan::IsOpen(order.State))
                    return true;
            return false;
        };
        // Whether the row is due: the add is free since more than BOT_TACTIC_GAP_FREE_MS and its last row is old enough.
        auto const due = [&](ObjectGuid guid, uint32& freeMs)
        {
            seen.push_back(guid);
            auto [it, fresh] = watch.try_emplace(guid, now, 0);
            freeMs = uint32(std::max<int64>(0, BotTacticPlan::Diff(now, it->second.first)));
            if (fresh || freeMs <= BOT_TACTIC_GAP_FREE_MS)
                return false;
            if (it->second.second && BotTacticPlan::Diff(now, it->second.second) < int64(BOT_TACTIC_GAP_ROW_MS))
                return false;
            it->second.second = now;
            return true;
        };
        auto const row = [&](Creature const* add, uint32 freeMs, bool inSnapshot)
        {
            BotEvent event("Group", "controller", "tactic_gap");
            if (anchor)
                event.Bot(anchor);
            event.By("framework").UInt("instance", map ? map->GetInstanceId() : 0).UInt("add_guid", add->GetGUID().GetCounter())
                .UInt("add_entry", add->GetEntry()).Bool("in_snapshot", inSnapshot).Bool("walking", !add->movespline->Finalized())
                .Real("health_pct", add->GetHealthPct()).Real("add_x", add->GetPositionX()).Real("add_y", add->GetPositionY())
                .UInt("free_ms", freeMs);
            return event;
        };

        for (size_t i = 0; i < snapshot.Adds.size() && i < adds.size(); ++i)
        {
            BotTacticPlan::Add const& add = snapshot.Adds[i];
            if ((add.StunEndMs && BotTacticPlan::After(add.StunEndMs, now)) || (add.RootEndMs && BotTacticPlan::After(add.RootEndMs, now))
                || ordered(add.Guid))
                continue;
            uint32 freeMs = 0;
            if (!due(add.Guid, freeMs))
                continue;
            BotTacticPlan::Gap const gap = BotTacticPlan::ExplainGap(snapshot, lane, config, add);
            std::string verbs;
            for (BotTacticPlan::Verb verb : gap.Verbs)
                verbs += std::string(verbs.empty() ? "" : ",") + BotTacticPlan::VerbName(verb);
            std::map<std::string, uint32> mix;
            std::string agents = "[";
            for (BotTacticPlan::GapAgent const& agent : gap.Agents)
            {
                std::string const why = BotTacticPlan::SkipName(agent.Verdict.Why);
                ++mix[why];
                if (agents.size() > 1)
                    agents += ",";
                agents += Trinity::StringFormat("{{\"bot\":{},\"verb\":\"{}\",\"why\":\"{}\",\"cooldown_ms\":{}}}",
                    BotEvent::Quote(agent.Who->Name), BotTacticPlan::VerbName(agent.Kind), why, agent.Verdict.CooldownLeftMs);
            }
            agents += "]";
            std::string why = "{";
            for (auto const& [name, count] : mix)
                why += Trinity::StringFormat("{}\"{}\":{}", why.size() > 1 ? "," : "", name, count);
            why += "}";
            row(adds[i], freeMs, true).UInt("eta_ms", add.EtaMs).UInt("dr_stun", add.DrStun).UInt("dr_root", add.DrRoot)
                .UInt("slow_ms", add.SlowEndMs && BotTacticPlan::After(add.SlowEndMs, now) ? uint32(BotTacticPlan::Diff(add.SlowEndMs, now)) : 0)
                .Bool("displaced", gap.Displaced).Str("verbs", verbs).Json("why", why).Json("agents", agents).Emit();
        }
        for (Creature* const add : outside)
        {
            if (ordered(add->GetGUID()) || add->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT))
                continue;
            uint32 freeMs = 0;
            if (due(add->GetGUID(), freeMs))
                row(add, freeMs, false).UInt("dr_stun", uint32(add->GetDiminishing(DIMINISHING_STUN)))
                    .UInt("dr_root", uint32(add->GetDiminishing(DIMINISHING_ROOT))).Emit();
        }
        for (auto it = watch.begin(); it != watch.end();)
        {
            if (std::find(seen.begin(), seen.end(), it->first) == seen.end())
                it = watch.erase(it);
            else
                ++it;
        }
    }
}

void BotRotationMgr::PlanTacticOrders(BotInstanceController& controller, Map* map)
{
    BotTacticPlan::Lane board = controller.TacticLane();
    BotTacticPlan::Config const config;
    uint32 const now = getMSTime();
    BotTacticPlan::Snapshot snapshot;
    snapshot.NowMs = now;

    std::vector<Player*> members;
    for (ObjectGuid const& groupGuid : controller.RunGroups())
        if (Group* const group = sGroupMgr->GetGroupByGUID(groupGuid))
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                        members.push_back(member);

    BotEncounter::Policy const* policy = nullptr;
    Creature* boss = nullptr;
    std::vector<Creature*> adds;
    std::vector<Creature*> outside;
    for (Player* const member : members)
        if (member->IsAlive() && member->IsInCombat())
            if ((policy = BotEncounter::ActivePolicy(member, &boss)))
                break;
    // Under the target lane's boss-through strategy the walking adds are left to walk: no slow, root or stun order on them.
    if (policy && boss && !policy->Tactics.empty() && !controller.TargetBoard().BossThrough())
    {
        for (BotEncounter::TacticRule const& rule : policy->Tactics)
            snapshot.Rules.push_back({ BotTacticPlan::Verb(rule.Verb), rule.Roles, rule.Conditions });

        // The walking adds on the arena floor: walking, or held where they stand.
        Position const home = boss->GetHomePosition();
        for (uint32 entry : policy->SpreadAdds)
        {
            std::list<Creature*> found;
            boss->GetCreatureListWithEntryInGrid(found, entry, 150.0f);
            for (Creature* const add : found)
            {
                if (!add->IsAlive() || !BotEncounter::OnArenaFloor(add))
                    continue;
                if (!(BotEncounter::IsWalkingSpreadAdd(add) || add->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT)))
                {
                    outside.push_back(add);
                    continue;
                }
                BotTacticPlan::Add row;
                row.Guid = add->GetGUID();
                row.Entry = add->GetEntry();
                if (uint32 const left = ControlLeftMs(add, { SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_STUN_DISABLE_GRAVITY }, false))
                    row.StunEndMs = now + left;
                if (uint32 const left = ControlLeftMs(add, { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 }, false))
                    row.RootEndMs = now + left;
                if (uint32 const left = ControlLeftMs(add, { SPELL_AURA_MOD_DECREASE_SPEED }, true))
                    row.SlowEndMs = now + left;
                row.DrStun = uint8(add->GetDiminishing(DIMINISHING_STUN));
                row.DrRoot = uint8(add->GetDiminishing(DIMINISHING_ROOT));
                float const speed = std::max(0.5f, add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN));
                row.EtaMs = uint32(add->GetExactDist2d(home) / speed * 1000.0f);
                snapshot.Adds.push_back(row);
                adds.push_back(add);
            }
        }

        for (Player* const member : members)
        {
            BotTacticPlan::Agent agent;
            agent.Bot = member->GetGUID();
            agent.Name = member->GetName();
            agent.Party = member->GetGroup() ? member->GetGroup()->GetGUID() : ObjectGuid::Empty;
            agent.Roles = BotEncounter::TacticRoleOf(member);
            agent.Alive = member->IsAlive();
            agent.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
            for (BotEncounter::TacticRule const& rule : policy->Tactics)
            {
                if (!(rule.Roles & agent.Roles))
                    continue;
                for (uint32 spellId : BotEncounter::TacticAbilities(member, rule.Verb))
                {
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                    if (!info || !member->HasSpell(spellId))
                        continue;
                    BotTacticPlan::Ability ability;
                    ability.Kind = BotTacticPlan::Verb(rule.Verb);
                    ability.Spell = spellId;
                    ability.CastMs = uint32(std::max<int32>(0, info->CalcCastTime()));
                    if (!member->GetSpellHistory()->IsReady(info))
                        ability.CooldownLeftMs = uint32(std::max<int64>(1000,
                            std::chrono::duration_cast<Milliseconds>(member->GetSpellHistory()->GetRemainingCooldown(info)).count()));
                    agent.Abilities.push_back(ability);
                }
            }
            if (agent.Alive && agent.CanAct && !agent.Abilities.empty() && !adds.empty())
            {
                Unit const* const gripTarget = std::any_of(agent.Abilities.begin(), agent.Abilities.end(),
                    [](BotTacticPlan::Ability const& a) { return a.Kind == BotTacticPlan::Verb::Grip; }) ? BotEncounter::WalkingAddGripTarget(member) : nullptr;
                for (Creature* const add : adds)
                {
                    if (!member->IsValidAttackTarget(add))
                        continue;
                    float const distance = member->GetDistance(add);
                    int8 los = -1;
                    for (BotTacticPlan::Ability const& ability : agent.Abilities)
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
                        bool self = false;
                        if (distance > TacticReachYd(info, member, self))
                            continue;
                        if (ability.Kind == BotTacticPlan::Verb::Knockback && !BotEncounter::KnockbackPushesOut(member, add, boss))
                            continue;
                        if (ability.Kind == BotTacticPlan::Verb::Grip && gripTarget != add)
                            continue;
                        if (los < 0)
                            los = member->IsWithinLOSInMap(add) ? 1 : 0;
                        if (los)
                        {
                            float flightMs = 0.0f;
                            if (info->Speed > 0.0f)
                                flightMs = info->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC)
                                    ? info->Speed * 1000.0f : member->GetExactDist(add) / info->Speed * 1000.0f;
                            // A hold its script casts as a missile of its own (Storm Bolt's stun) lands with that missile.
                            if (uint32 const auraId = BotEncounter::ScriptedHoldAura(ability.Spell))
                                if (SpellInfo const* const aura = sSpellMgr->GetSpellInfo(auraId, DIFFICULTY_NONE); aura && aura->Speed > 0.0f
                                    && !aura->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
                                    flightMs = std::max(flightMs, std::max(member->GetExactDist(add), 5.0f) / aura->Speed * 1000.0f);
                            uint32 const leadMs = ability.CastMs + uint32(flightMs + info->LaunchDelay * 1000.0f);
                            snapshot.Reaches.push_back({ member->GetGUID(), add->GetGUID(), ability.Spell, true, leadMs });
                        }
                    }
                }
            }
            snapshot.Agents.push_back(std::move(agent));
        }
    }
    else
        for (Player* const member : members)
        {
            BotTacticPlan::Agent agent;
            agent.Bot = member->GetGUID();
            agent.Name = member->GetName();
            agent.Party = member->GetGroup() ? member->GetGroup()->GetGUID() : ObjectGuid::Empty;
            agent.Alive = member->IsAlive();
            snapshot.Agents.push_back(std::move(agent));
        }

    board.Sweep(snapshot, config);
    board.Commit(BotTacticPlan::PlanTactics(snapshot, board, config), now);
    BotOrder::EmitChanges(controller.OrderBoard(), map);
    NoteTacticGaps(controller.EncounterBoard(), map, members.empty() ? nullptr : members.front(), snapshot, board, config, adds, outside);
}

bool BotRotationMgr::RunTacticOrders(Player* bot, Creature* boss, bool debug, bool& cast, bool ackOnly)
{
    cast = false;
    struct Mine { uint64 Id; BotTacticPlan::OrderState State; ObjectGuid Target; BotTacticPlan::Verb Kind; uint32 Spell; uint32 FireAtMs; uint32 LeadMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        for (BotTacticPlan::Order const& order : controller->TacticLane().Orders())
            if (order.Bot == bot->GetGUID() && BotTacticPlan::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Target, order.Tactic.Verb, order.Spell, order.Tactic.FireAtMs, order.Tactic.CastMs });
    }
    if (mine.empty())
        return true;

    uint32 const now = getMSTime();
    std::vector<std::pair<uint64, BotTacticPlan::Reason>> answers;
    Mine const* due = nullptr;
    Unit* dueTarget = nullptr;
    for (Mine const& order : mine)
    {
        Unit* const target = ObjectAccessor::GetUnit(*bot, order.Target);
        bool const atFire = !BotTacticPlan::After(order.FireAtMs, now);
        BotTacticPlan::Reason const refusal = TacticOrderRefusal(bot, target, boss, order.Kind, order.Spell, order.FireAtMs, now, atFire);
        if (order.State == BotTacticPlan::OrderState::Issued || refusal != BotTacticPlan::Reason::None)
            answers.emplace_back(order.Id, refusal);
        // A hold that outlasts the link's lead (another unit put it on the target meanwhile): the link waits for its end
        // (the controller's sweep moves the fire time there).
        bool const held = target && ControlLeftMs(target, { SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_STUN_DISABLE_GRAVITY,
            SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 }, false) > order.LeadMs + BOT_TACTIC_HELD_SLACK_MS;
        if (refusal == BotTacticPlan::Reason::None && atFire && !held && !due)
        {
            due = &order;
            dueTarget = target;
        }
    }
    if (!answers.empty())
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        BotOrder::Board& board = controller->OrderBoard();
        for (auto const& [id, refusal] : answers)
            board.Ack(id, refusal, now);
        BotOrder::EmitChanges(board, bot->GetMap());
    }
    if (!due)
        return true;
    if (ackOnly)
    {
        // The link is due while the bot casts: the cast gives way, so the rotation step fires the link this tick.
        if (bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            bot->InterruptSpell(CURRENT_GENERIC_SPELL, false);
        if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL, true);
        return true;
    }

    SpellInfo const* const info = sSpellMgr->GetSpellInfo(due->Spell, DIFFICULTY_NONE);
    bool self = false;
    TacticReachYd(info, bot, self);
    BotRotationDsl::Program const* const program = TacticProgram(due->Spell, self);
    if (!program)
        return true;
    BotEncounter::SetTacticTarget(bot, dueTarget);
    bool const fired = RunDslRotation(bot, *program, debug);
    BotEncounter::SetTacticTarget(bot, nullptr);
    if (!fired)
    {
        // Held by the global cooldown: the rotation casts nothing that would hold the link longer.
        cast = BotAI::GlobalCooldownBars(bot, info);
        return true;
    }
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (controller)
        {
            controller->TacticLane().Fire(due->Id, now);
            BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
        }
    }
    cast = true;
    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "tactic")
        .Str("tactic", BotTacticPlan::VerbName(due->Kind)).UInt("spell", due->Spell).Str("target", dueTarget->GetName())
        .UInt("target_entry", dueTarget->GetEntry()).UInt("target_guid", dueTarget->GetGUID().GetCounter())
        .Real("target_distance", bot->GetDistance(dueTarget))
        .Real("target_home_yd", boss ? dueTarget->GetExactDist2d(boss->GetHomePosition()) : 0.0f)
        .Bool("victim", dueTarget == bot->GetVictim()).UInt("order_id", due->Id)
        .Int("late_ms", BotTacticPlan::Diff(now, due->FireAtMs)).Emit();
    return true;
}

bool BotRotationMgr::RunEncounterTactics(Player* bot, bool debug)
{
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot, &boss);
    if (!policy || policy->Tactics.empty())
        return false;
    uint8 const role = BotEncounter::TacticRoleOf(bot);
    // Once per bot and boss: the abilities it knows for each rule asked of its role (none: it skips the rule).
    if (boss && BotEncounter::TacticKitDue(bot, boss))
    {
        std::string kit;
        for (BotEncounter::TacticRule const& rule : policy->Tactics)
        {
            if (!(rule.Roles & role))
                continue;
            std::string known;
            for (uint32 spellId : BotEncounter::TacticAbilities(bot, rule.Verb))
                if (bot->HasSpell(spellId))
                    known += Trinity::StringFormat("{}{}", known.empty() ? "" : ",", spellId);
            kit += Trinity::StringFormat("{}{}={}", kit.empty() ? "" : " ", BotEncounter::TacticName(rule.Verb), known.empty() ? "none" : known);
        }
        FightSpan(BotEvent("Combat", "rotation", "tactic_kit").Bot(bot), bot).UInt("boss_entry", boss->GetEntry())
            .UInt("spec", uint32(bot->GetPrimarySpecialization())).UInt("role", role).Str("kit", kit.empty() ? "no rule for the role" : kit).Emit();
    }
    // On a map with a controller the bot carries out its tactic orders; elsewhere it picks its own targets.
    if (bool cast = false; RunTacticOrders(bot, boss, debug, cast))
        return cast;
    for (BotEncounter::TacticRule const& rule : policy->Tactics)
    {
        if (!(rule.Roles & role) || BotEncounter::TacticGapHeld(bot, rule.Verb, rule.BotGapMs))
            continue;
        for (uint32 spellId : BotEncounter::TacticAbilities(bot, rule.Verb))
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
            if (!info || !bot->HasSpell(spellId) || !bot->GetSpellHistory()->IsReady(info))
                continue;
            float const areaYd = CasterAreaRadius(info, bot);
            bool const self = areaYd > 0.0f;
            float const reachYd = self ? areaYd : info->GetMaxRange(false, bot);
            Unit* const target = BotEncounter::TacticTargetFor(bot, *policy, boss, rule, reachYd);
            if (!target)
                continue;
            BotRotationDsl::Program const* const program = TacticProgram(spellId, self);
            if (!program)
                continue;
            BotEncounter::SetTacticTarget(bot, target);
            bool const cast = RunDslRotation(bot, *program, debug);
            BotEncounter::SetTacticTarget(bot, nullptr);
            if (!cast)
                continue;
            BotEncounter::ClaimTactic(bot, target, rule.Verb);
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "tactic")
                .Str("tactic", BotEncounter::TacticName(rule.Verb)).UInt("spell", spellId).Str("target", target->GetName())
                .UInt("target_entry", target->GetEntry()).UInt("target_guid", target->GetGUID().GetCounter())
                .Real("target_distance", bot->GetDistance(target))
                .Real("target_home_yd", boss ? target->GetExactDist2d(boss->GetHomePosition()) : 0.0f)
                .Bool("victim", target == bot->GetVictim()).Emit();
            return true;
        }
    }
    return false;
}

void BotRotationMgr::NoteRotationIdle(Player* bot, uint32 now)
{
    // An in-combat tick whose rotation walk cast nothing, with the reason - the first rule
    // that wanted to cast and the gate or core result that stopped it, else nothing matched (with or
    // without a victim) - and the bot's movement and victim geometry, so an idle gap in a fight is
    // attributable. One event on a change of reason, else at most one per second.
    BotRotationState& state = StateFor(bot);
    Unit* const victim = bot->GetVictim();
    std::string why = state.IdleWhy;
    if (why.empty())
        why = victim ? "no_rule_matched" : "no_rule_matched_no_victim";
    if (why == state.IdleEmittedWhy && now - state.IdleEmittedMs < 1000)
        return;
    state.IdleEmittedWhy = why;
    state.IdleEmittedMs = now;

    BotEvent ev("Combat", "rotation", "idle");
    FightSpan(ev.Bot(bot), bot).Str("why", why).UInt("spell", state.IdleSpell).UInt("line", state.IdleLine)
        .Bool("moving", bot->isMoving())
        .UInt("motion", uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
        .Bool("victim", victim != nullptr)
        .Real("bot_hp", bot->GetHealthPct())
        .UInt("mana", bot->GetPower(POWER_MANA))
        .Int("power", bot->GetPower(bot->GetPowerType()))
        .Int("runes", bot->GetClass() == CLASS_DEATH_KNIGHT ? bot->GetPower(POWER_RUNES) : -1)
        .Int("runic_power", bot->GetClass() == CLASS_DEATH_KNIGHT ? bot->GetPower(POWER_RUNIC_POWER) : -1)
        .Real("haste_regen", bot->m_unitData->ModHasteRegen);
    // The auras that scale the haste-regen field (global cooldowns under SPELL_AURA_MOD_GLOBAL_COOLDOWN_BY_HASTE_REGEN, rune
    // regeneration): spell:amount pairs.
    std::string hasteAuras;
    for (AuraType type : { SPELL_AURA_MOD_MELEE_HASTE, SPELL_AURA_MOD_RANGED_HASTE, SPELL_AURA_MOD_MELEE_RANGED_HASTE,
        SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE })
        for (AuraEffect const* effect : bot->GetAuraEffectsByType(type))
            hasteAuras += Trinity::StringFormat("{}{}:{}", hasteAuras.empty() ? "" : ",", effect->GetId(), effect->GetAmount());
    ev.Str("haste_auras", hasteAuras);
    if (victim)
        ev.Str("victim_name", victim->GetName()).Real("victim_distance", bot->GetDistance(victim))
            .Bool("victim_los", bot->IsWithinLOSInMap(victim));
    ev.Emit();
}
