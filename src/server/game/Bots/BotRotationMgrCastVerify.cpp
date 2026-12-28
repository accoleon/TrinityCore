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
// BotRotationMgr: cast verification, the observed cancels, misses and heals, and recent damage.

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotDefensiveAura.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotPullPlanOrders.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotTacticPlanner.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotConsumables.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotVendorMgr.h"
#include "BotAggroMap.h"
#include "BotTankTools.h"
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
#include <bit>
#include <limits>
#include <cmath>
#include <cstring>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>

#include "BotRotationMgrInternal.h"

using namespace BotRotationDetail;


namespace
{

    // How long the core's own hit result for a missed cast stays
    // usable by the post-cast verification of that cast. The check resolves `cast time + 300 ms`
    // after the cast, and the core records the result when the spell reaches its target, so a
    // generous window costs nothing (one small record) and keeps a missile's travel time from
    // throwing the answer away.
    constexpr uint32 BOT_CAST_MISS_WINDOW_MS = 10000;
    // An instant cast's heal lands inside CastSpell, before the check is queued; 250 ms is far below any healing spell's global cooldown.
    constexpr uint32 BOT_HEAL_BEFORE_ENQUEUE_SLACK_MS = 250;

    // Cap on the records kept per bot, exactly like the pending-cast queue's.
    constexpr size_t BOT_CAST_MISS_QUEUE_MAX = 16;

    // The name of the core's own *hit* result, for the verification
    // line that has to tell a legitimate no-effect (a miss, a resist, an immunity) from a cast
    // that applied nothing. The value comes from the core's own computation
    // (`Spell::TargetInfo::PreprocessTarget`, `Spell.cpp`), never from a second roll.
    char const* SpellMissInfoName(SpellMissInfo miss)
    {
        switch (miss)
        {
            case SPELL_MISS_NONE:    return "SPELL_MISS_NONE";
            case SPELL_MISS_MISS:    return "SPELL_MISS_MISS (the hit roll missed the target)";
            case SPELL_MISS_RESIST:  return "SPELL_MISS_RESIST (the target resisted the mechanic)";
            case SPELL_MISS_DODGE:   return "SPELL_MISS_DODGE";
            case SPELL_MISS_PARRY:   return "SPELL_MISS_PARRY";
            case SPELL_MISS_BLOCK:   return "SPELL_MISS_BLOCK";
            case SPELL_MISS_EVADE:   return "SPELL_MISS_EVADE (the target is evading attacks)";
            case SPELL_MISS_IMMUNE:  return "SPELL_MISS_IMMUNE (the target is immune to this spell)";
            case SPELL_MISS_IMMUNE2: return "SPELL_MISS_IMMUNE2 (the target is immune to this spell)";
            case SPELL_MISS_DEFLECT: return "SPELL_MISS_DEFLECT";
            case SPELL_MISS_ABSORB:  return "SPELL_MISS_ABSORB";
            case SPELL_MISS_REFLECT: return "SPELL_MISS_REFLECT (the spell was reflected)";
        }
        return "an unmapped SpellMissInfo";
    }

    // A cast whose effects are scripted dummies or triggers aimed at an ally (Renewing Mist 115151: two dummies on
    // TARGET_UNIT_TARGET_ALLY, its script casts 119611) has no effect of its own to read; what it does is the aura its
    // triggered spell applies to that ally, matched to this cast by the triggered spell's original cast id.
    bool SpellEffectTriggersOnAlly(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_DUMMY) && !effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL))
                continue;
            switch (effect.TargetA.GetTarget())
            {
                case TARGET_UNIT_TARGET_ALLY:
                case TARGET_UNIT_TARGET_PARTY:
                case TARGET_UNIT_TARGET_RAID:
                case TARGET_UNIT_TARGET_ANY:
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

    // Whether a spell's effect is observable by the post-cast check - a
    // health change or an aura. A summon, a teleport, a dispel or a quest cast moves neither, so
    // those are *not* verified rather than reported as "did nothing": the check must not lie.
    bool SpellEffectIsObservable(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;

            if (effect.ApplyAuraName != SPELL_AURA_NONE)
                return true;

            switch (effect.Effect)
            {
                case SPELL_EFFECT_SCHOOL_DAMAGE:
                case SPELL_EFFECT_HEAL:
                case SPELL_EFFECT_HEAL_MAX_HEALTH:
                case SPELL_EFFECT_HEALTH_LEECH:
                case SPELL_EFFECT_INSTAKILL:
                case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                case SPELL_EFFECT_WEAPON_DAMAGE:
                case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                    return true;
                // A scripted strike (Chaos Strike's dummy) or a trigger (Demon's Bite -> its damage
                // spell) aimed at the enemy target deals its damage through the spell it starts:
                // the target's health is still the observable outcome of the cast.
                case SPELL_EFFECT_DUMMY:
                case SPELL_EFFECT_TRIGGER_SPELL:
                    if (effect.TargetA.GetTarget() == TARGET_UNIT_TARGET_ENEMY)
                        return true;
                    break;
                // A jump that casts a spell on arrival (Heroic Leap 6544 -> 52174, its
                // weapon damage on the enemies around the landing) is observable through that
                // spell's damage on the victim. The spell comes from the effect's TriggerSpell or
                // from the jump_charge_params row its MiscValue names.
                case SPELL_EFFECT_JUMP_CHARGE:
                    if (effect.TriggerSpell)
                        return true;
                    if (JumpChargeParams const* params = sObjectMgr->GetJumpChargeParams(effect.MiscValue))
                        if (params->TriggerSpellId)
                            return true;
                    break;
                default:
                    break;
            }
        }

        return false;
    }

    // The missile-travel half of the core's own landing time, mirrored
    // from `Spell::AddUnitTarget` (`Spell.cpp`). The core stores `TimeDelay = floor(hitDelay * 1000)`
    // on the target, and `Spell::handle_delayed` applies the effect - and with it the hit that
    // `NoteSpellMiss` records - only once that delay has run out, with
    //   hitDelay = LaunchDelay + max(max(dist, 5) / Speed, MinDuration)  for Speed > 0, and
    //   hitDelay = LaunchDelay + max(Speed, MinDuration)                 for
    //                                                                    SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC.
    // A self-cast has `TimeDelay` 0; a bouncy-chain missile's later targets also inherit their
    // predecessors' delays (a rotation cast never queues a separate target for one, so that arm is
    // not mirrored). At the ranged band this term is not slack: Frostbolt 116 (Speed 35) flies 20 yd
    // in 571 ms and Fireball 133 (Speed 45) in 444 ms - every one past a bare 300 ms, which is why a
    // landed ranged cast read as "the core applied nothing measurable".
    uint32 MissileTravelMs(WorldObject const* caster, WorldObject const* target, SpellInfo const* spellInfo)
    {
        if (!spellInfo || caster == target)
            return 0;

        float hitDelay = spellInfo->LaunchDelay;
        if (spellInfo->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
            hitDelay += std::max(spellInfo->Speed, spellInfo->MinDuration);
        else if (spellInfo->Speed > 0.0f)
        {
            float const dist = std::max(caster->GetDistance(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()), 5.0f);
            hitDelay += std::max(dist / spellInfo->Speed, spellInfo->MinDuration);
        }

        return hitDelay > 0.0f ? uint32(std::floor(hitDelay * 1000.0f)) : 0;
    }

}

namespace
{
    /// Names the order a checked cast carried out.
    BotEvent& Ordered(BotEvent& event, char const* by) { return by ? event.Str("ordered_by", by) : event; }

    char const* SecondPowerField(Player const* bot) { return bot->GetClass() == CLASS_DEATH_KNIGHT ? "runes_before" : "points_before"; }
}

int32 BotRotationMgr::SecondPower(Player const* bot)
{
    switch (bot->GetClass())
    {
        case CLASS_DEATH_KNIGHT:
            return int32(std::popcount(bot->GetRunesState()));
        case CLASS_ROGUE:
        case CLASS_DRUID:
            return bot->GetPower(POWER_COMBO_POINTS);
        case CLASS_PALADIN:
            return bot->GetPower(POWER_HOLY_POWER);
        case CLASS_MONK:
            return bot->GetPower(POWER_CHI);
        case CLASS_WARLOCK:
            return bot->GetPower(POWER_SOUL_SHARDS);
        case CLASS_EVOKER:
            return bot->GetPower(POWER_ESSENCE);
        default:
            return -1;
    }
}

void BotRotationMgr::QueueCastVerification(Player* bot, Unit* target, uint32 spellId, SpellInfo const* spellInfo, char const* site, uint64 healthBefore,
    int32 powerBefore, int32 secondPowerBefore, int64 poolBefore, char const* orderedBy)
{
    // Every early return names its reason, so an accepted rotation cast always reaches a result line.
    char const* skipReason = nullptr;
    bool triggeredAuraOnly = false;
    if (!target)
        skipReason = "no target";
    else if (!spellInfo)
        skipReason = "no spell info";
    else if (poolBefore < 0 && !SpellEffectIsObservable(spellInfo))
    {
        triggeredAuraOnly = SpellEffectTriggersOnAlly(spellInfo);
        if (!triggeredAuraOnly)
            skipReason = "no observable effect (no aura, damage or heal effect)";
    }

    // The cast id the triggered spell carries as its original cast id. An instant cast is still the bot's current
    // generic spell (finished, or launched with a missile) right after CastSpell returns; a cast-time spell is the preparing one.
    ObjectGuid triggerCastId;
    if (triggeredAuraOnly)
    {
        if (Spell const* current = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (current->m_spellInfo && current->m_spellInfo->Id == spellInfo->Id)
                triggerCastId = current->m_castId;
        if (triggerCastId.IsEmpty())
            skipReason = "no observable effect of its own and no cast id to match its triggered aura";
    }
    if (skipReason)
    {
        Ordered(BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), orderedBy)
            .UInt("spell", spellId).Str("site", site).Str("why", skipReason).Int("power_before", powerBefore).Int(SecondPowerField(bot), secondPowerBefore).Emit();
        return;
    }

    // An instant effect lands on the next tick; a cast-time spell lands when its cast finishes, and a
    // spell with a missile speed lands later still - `MissileTravelMs` is the core's own `TimeDelay`
    // term, mirrored above, and without it a ranged cast is always read before its effect lands.
    // 300 ms of slack on top lets the core's own effect application run before the check reads.
    int32 const castTime = spellInfo->CalcCastTime();
    uint32 const castMs = castTime > 0 ? uint32(castTime) : 0;
    uint32 const delay = castMs + MissileTravelMs(bot, target, spellInfo) + 300;

    // A cast-time spell is tracked by the core's cast id, so the check can wait for the
    // cast's real end (a damage pushback moves it past `castMs`) and can tell a cast the core
    // cancelled (`NoteSpellCancel`) from one that completed and applied nothing.
    ObjectGuid castGuid;
    if (castMs)
        if (Spell const* running = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (running->m_spellInfo && running->getState() == SPELL_STATE_PREPARING)
                castGuid = running->m_castId;

    std::deque<PendingCast>& queue = StateFor(bot).PendingCasts;
    if (queue.size() >= 16)
    {
        // The oldest pending check is discarded to make room; it says so instead of vanishing.
        Ordered(BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), queue.front().OrderedBy)
            .UInt("spell", queue.front().SpellId).Str("site", queue.front().Site).Str("why", "dropped_unchecked_queue_full").Emit();
        queue.pop_front();
    }

    // A spell cast on an enemy is read as damage even when the core rates it positive (a scripted
    // strike's DUMMY effect, Chaos Strike): its outcome on that target is the health it removes.
    bool const positive = spellInfo->IsPositive() && !bot->IsValidAttackTarget(target);
    queue.push_back(PendingCast{ target->GetGUID(), spellId, healthBefore,
        positive, getMSTime(), delay, site, bot->GetDistance(target), castGuid, castMs, 0, nullptr, powerBefore, secondPowerBefore, poolBefore,
        triggerCastId, triggeredAuraOnly, orderedBy });
}

SpellCastResult BotRotationMgr::CastOrdered(Player* bot, Unit* target, SpellInfo const* info, char const* orderedBy)
{
    uint64 const healthBefore = target->GetHealth();
    int32 const powerBefore = int32(bot->GetPower(bot->GetPowerType()));
    int32 const secondPowerBefore = SecondPower(bot);
    int64 const poolBefore = info->Id == BotTankTools::DEFER_CLEAR_SPELL ? BotTankTools::DeferredPool(bot) : -1;
    SpellCastResult const result = bot->CastSpell(target, info->Id);
    if (result == SPELL_CAST_OK)
        QueueCastVerification(bot, target, info->Id, info, orderedBy, healthBefore, powerBefore, secondPowerBefore, poolBefore, orderedBy);
    return result;
}

namespace
{
    // Cast spell id -> the periodic damage aura its script's triggered cast applied; written once per pair, read by
    // every rotation thread.
    std::mutex LearnedDotAuraLock;
    std::unordered_map<uint32, uint32> LearnedDotAuras;
}

uint32 BotRotationMgr::LearnedDotAura(uint32 castSpellId) const
{
    std::lock_guard<std::mutex> lock(LearnedDotAuraLock);
    auto const it = LearnedDotAuras.find(castSpellId);
    return it != LearnedDotAuras.end() ? it->second : 0;
}

void BotRotationMgr::NoteTriggeredAura(WorldObject* caster, ObjectGuid originalCastId, Unit const* target, uint32 auraSpellId)
{
    // Called for every aura a triggered spell applies; a non-bot pays the two tests below.
    if (originalCastId.IsEmpty() || !caster || caster->GetTypeId() != TYPEID_PLAYER || !target)
        return;
    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;

    // The cast id carries the original cast's spell id: a periodic damage aura of the same name a different spell's
    // cast led to is that cast's damage over time on the target (Thrash 106830 -> 405233). A differently named one is
    // a side effect (Mortal Strike's Deep Wounds, Rip's Tear) and does not stand for the cast.
    uint32 const castSpellId = originalCastId.GetEntry();
    SpellInfo const* const castInfo = castSpellId && castSpellId != auraSpellId ? sSpellMgr->GetSpellInfo(castSpellId, DIFFICULTY_NONE) : nullptr;
    if (castInfo)
        if (SpellInfo const* const auraInfo = sSpellMgr->GetSpellInfo(auraSpellId, DIFFICULTY_NONE))
            if ((auraInfo->HasAura(SPELL_AURA_PERIODIC_DAMAGE) || auraInfo->HasAura(SPELL_AURA_PERIODIC_LEECH)
                || auraInfo->HasAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT))
                && castInfo->SpellName && auraInfo->SpellName && std::strcmp(castInfo->SpellName->Str[DEFAULT_LOCALE], auraInfo->SpellName->Str[DEFAULT_LOCALE]) == 0)
            {
                std::lock_guard<std::mutex> lock(LearnedDotAuraLock);
                auto const [it, inserted] = LearnedDotAuras.try_emplace(castSpellId, auraSpellId);
                if (inserted)
                    TC_LOG_DEBUG("bots.rotation", "dot_still_running: cast {} leaves periodic aura {} (triggered cast seen on {})",
                        castSpellId, auraSpellId, bot->GetName());
            }

    BotRotationState* const state = FindState(bot);
    if (!state)
        return;

    std::lock_guard<std::mutex> lock(state->ObservedMissLock);
    if (state->ObservedTriggeredAuras.size() >= BOT_CAST_MISS_QUEUE_MAX)
        state->ObservedTriggeredAuras.pop_front();
    state->ObservedTriggeredAuras.push_back(BotRotationState::ObservedTriggeredAura{ originalCastId, target->GetGUID(), auraSpellId, getMSTime() });
}

void BotRotationMgr::NoteHealLanded(Player* bot, uint32 spellId, Unit const* target)
{
    if (!bot || !target || !spellId)
        return;
    BotRotationState* const state = FindState(bot);
    if (!state)
        return;
    std::lock_guard<std::mutex> lock(state->ObservedMissLock);
    if (state->ObservedHeals.size() >= BOT_CAST_MISS_QUEUE_MAX)
        state->ObservedHeals.pop_front();
    state->ObservedHeals.push_back(BotRotationState::ObservedHeal{ spellId, target->GetGUID(), getMSTime() });
}

namespace
{
    double DecayRecentDamage(double amount, uint32 fromMs, uint32 toMs)
    {
        uint32 const elapsed = getMSTimeDiff(fromMs, toMs);
        return amount * std::exp2(-double(elapsed) / double(BotRotationMgr::RECENT_DAMAGE_HALF_LIFE_MS));
    }
}

void BotRotationMgr::NoteDamageDealt(Unit* attacker, Unit const* victim, uint32 amount)
{
    if (!attacker || !victim || !amount || attacker == victim)
        return;
    Player* const player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!player || !player->GetGroup() || victim->GetTypeId() == TYPEID_PLAYER)
        return;
    uint32 const now = getMSTime();
    std::lock_guard<std::mutex> lock(_recentDamageMutex);
    if (_recentDamage.size() >= 4096)
        std::erase_if(_recentDamage, [now](auto const& entry) { return getMSTimeDiff(entry.second.AtMs, now) > 10 * RECENT_DAMAGE_HALF_LIFE_MS; });
    if (_lossOf.size() >= 4096)
        std::erase_if(_lossOf, [now](auto const& entry) { return getMSTimeDiff(entry.second.AtMs, now) > 10 * BotCastTiming::LOSS_HALF_LIFE_MS; });
    _lossOf[victim->GetGUID()].Note(double(amount), now);
    RecentDamageSum& sum = _recentDamage[player->GetGUID()];
    sum.Amount = DecayRecentDamage(sum.Amount, sum.AtMs, now) + double(amount);
    sum.AtMs = now;
}

bool BotRotationMgr::DiesBeforeCast(Unit const* creature, uint32 landsMs) const
{
    std::lock_guard<std::mutex> lock(_recentDamageMutex);
    auto const it = _lossOf.find(creature->GetGUID());
    return it != _lossOf.end() && BotCastTiming::DiesBefore(double(creature->GetHealth()), it->second.PerSec(getMSTime()), landsMs);
}

Unit* BotRotationMgr::OutlivesCast(Player* bot, Unit* target, SpellInfo const* info) const
{
    if (!target->IsCreature() || info->IsChanneled())
        return nullptr;
    // A spell that leaves its own periodic damage on its target was chosen for that target.
    for (SpellEffectInfo const& effect : info->GetEffects())
        if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) || effect.IsAura(SPELL_AURA_PERIODIC_LEECH))
            return nullptr;
    int32 castMs = int32(info->CalcCastTime());
    if (castMs > 0)
        bot->ModSpellCastTime(info, castMs);
    if (castMs <= 0)
        return nullptr;
    auto const landsMs = [&](Unit const* unit)
    {
        return uint32(castMs) + (info->Speed > 0.0f ? uint32(bot->GetDistance(unit) / info->Speed * 1000.0f) : 0u);
    };
    if (!DiesBeforeCast(target, landsMs(target)))
        return nullptr;
    // The one nearest to it, in the reach of the same area spells.
    Unit* best = nullptr;
    float bestYd = 0.0f;
    float const range = info->GetMaxRange(false, bot);
    for (auto const& [guid, reference] : bot->GetCombatManager().GetPvECombatRefs())
    {
        Creature* const other = reference->GetOther(bot)->ToCreature();
        if (!other || other == target || !other->IsAlive() || other->IsControlledByPlayer() || !bot->IsValidAttackTarget(other)
            || other->HasBreakableByDamageCrowdControlAura() || other->IsImmunedToDamage(bot, info)
            || !bot->IsWithinCombatRange(other, range) || !other->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
            || DiesBeforeCast(other, landsMs(other)))
            continue;
        float const yd = other->GetExactDist2d(target);
        if (!best || yd < bestYd)
        {
            best = other;
            bestYd = yd;
        }
    }
    return best;
}

bool BotRotationDetail::TakesLongCooldown(Player const* bot, Unit const* target, uint32 spell)
{
    // The creatures this near to the target are the pack it fights in.
    constexpr float BESIDE_YD = 10.0f;
    if (!target->IsCreature() || BotDungeonDetail::IsEncounterBoss(target->ToCreature()))
        return true;
    if (BotAI::PrisonerIn(target, bot->GetGroup()))
        return false;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    uint32 const leastMs = info ? BotCastTiming::LeastLifeMs(uint32(std::max(0, info->GetMaxDuration())), std::max(info->RecoveryTime, info->CategoryRecoveryTime)) : 0;
    if (!leastMs || !sBotRotationMgr->DiesBeforeCast(target, leastMs))
        return true;
    return std::ranges::none_of(bot->GetCombatManager().GetPvECombatRefs(), [&](auto const& entry)
    {
        Creature const* const other = entry.second->GetOther(bot)->ToCreature();
        return other && other != target && other->IsAlive() && !other->IsControlledByPlayer() && other->IsWithinDistInMap(target, BESIDE_YD)
            && bot->IsValidAttackTarget(other) && !BotAI::PrisonerIn(other, bot->GetGroup()) && !sBotRotationMgr->DiesBeforeCast(other, leastMs);
    });
}

double BotRotationMgr::RecentDamage(ObjectGuid player) const
{
    std::lock_guard<std::mutex> lock(_recentDamageMutex);
    auto const it = _recentDamage.find(player);
    if (it == _recentDamage.end())
        return 0.0;
    return DecayRecentDamage(it->second.Amount, it->second.AtMs, getMSTime());
}

namespace
{
    thread_local BotCastCancelSite tlCancelSite = BotCastCancelSite::Interrupt;
    thread_local uint32 tlCancelBySpell = 0;

    char const* BotCastCancelSiteName(uint8 site)
    {
        switch (BotCastCancelSite(site))
        {
            case BotCastCancelSite::Moving:   return "moving (Spell::update: the caster moved during a cast movement breaks)";
            case BotCastCancelSite::Replaced: return "replaced (Unit::SetCurrentCastSpell: a new generic cast)";
            case BotCastCancelSite::CastEnd:  return "cast end (Spell::_cast: the cast-end CheckCast failed)";
            case BotCastCancelSite::TargetDied: return "target died (BotRotationMgr::UpdateBot: the cast's target died before it ended)";
            default:                          return "interrupt (Unit::InterruptSpell/InterruptNonMeleeSpells)";
        }
    }

    // The aura a triggered spell of this cast id applied to this target, consumed; records past the miss window go.
    Optional<uint32> TakeObservedTriggeredAura(BotRotationState& state, ObjectGuid castId, ObjectGuid target)
    {
        if (castId.IsEmpty())
            return {};
        uint32 const now = getMSTime();
        Optional<uint32> found;
        std::lock_guard<std::mutex> lock(state.ObservedMissLock);
        for (auto entry = state.ObservedTriggeredAuras.begin(); entry != state.ObservedTriggeredAuras.end();)
        {
            if (!found && entry->OriginalCastId == castId && entry->Target == target)
            {
                found = entry->AuraSpellId;
                entry = state.ObservedTriggeredAuras.erase(entry);
                continue;
            }
            if (getMSTimeDiff(entry->Ms, now) > BOT_CAST_MISS_WINDOW_MS)
            {
                entry = state.ObservedTriggeredAuras.erase(entry);
                continue;
            }
            ++entry;
        }
        return found;
    }

    // A direct heal of this spell the bot landed on anyone at or after the cast was enqueued, or at most
    // BOT_HEAL_BEFORE_ENQUEUE_SLACK_MS before it (an instant cast heals inside CastSpell), consumed. Records past the
    // miss window go, and so does a same-spell record from before that, so a heal that verified an earlier cast by
    // health cannot verify a later one.
    Optional<ObjectGuid> TakeObservedHeal(BotRotationState& state, uint32 spellId, uint32 enqueueMs)
    {
        uint32 const now = getMSTime();
        uint32 const sinceEnqueue = getMSTimeDiff(enqueueMs, now);
        Optional<ObjectGuid> found;
        std::lock_guard<std::mutex> lock(state.ObservedMissLock);
        for (auto entry = state.ObservedHeals.begin(); entry != state.ObservedHeals.end();)
        {
            if (getMSTimeDiff(entry->Ms, now) > BOT_CAST_MISS_WINDOW_MS)
            {
                entry = state.ObservedHeals.erase(entry);
                continue;
            }
            if (entry->SpellId == spellId)
            {
                if (getMSTimeDiff(enqueueMs, entry->Ms) <= sinceEnqueue || getMSTimeDiff(entry->Ms, enqueueMs) <= BOT_HEAL_BEFORE_ENQUEUE_SLACK_MS)
                {
                    if (!found)
                        found = entry->Target;
                    entry = state.ObservedHeals.erase(entry);
                    continue;
                }
                entry = state.ObservedHeals.erase(entry);
                continue;
            }
            ++entry;
        }
        return found;
    }

    // The cancel record for one cast id, consumed; nothing when the core never cancelled it.
    Optional<BotRotationState::ObservedCancel> TakeObservedCancel(BotRotationState& state, ObjectGuid castId)
    {
        if (castId.IsEmpty())
            return {};
        std::lock_guard<std::mutex> lock(state.ObservedMissLock);
        for (auto entry = state.ObservedCancels.begin(); entry != state.ObservedCancels.end(); ++entry)
        {
            if (entry->CastId != castId)
                continue;
            BotRotationState::ObservedCancel const found = *entry;
            state.ObservedCancels.erase(entry);
            return found;
        }
        return {};
    }
}

BotCastCancelScope::BotCastCancelScope(BotCastCancelSite site, uint32 bySpell)
    : _prevSite(tlCancelSite), _prevBySpell(tlCancelBySpell)
{
    tlCancelSite = site;
    tlCancelBySpell = bySpell;
}

BotCastCancelScope::~BotCastCancelScope()
{
    tlCancelSite = _prevSite;
    tlCancelBySpell = _prevBySpell;
}

BotCastCancelSite BotCastCancelScope::CurrentSite() { return tlCancelSite; }
uint32 BotCastCancelScope::CurrentBySpell() { return tlCancelBySpell; }

void BotRotationMgr::NoteSpellCancel(Spell const* spell, SpellCastResult result)
{
    // Called from `Spell::cancel` for every cancel of a preparing/launched cast; a non-bot pays
    // the two tests below.
    WorldObject* const caster = spell ? spell->GetCaster() : nullptr;
    if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
        return;
    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotRotationState* const state = FindState(bot);
    if (!state)
        return;

    BotRotationState::ObservedCancel record{ spell->m_castId, spell->m_spellInfo->Id, result,
        spell->GetTimer(), spell->GetCastTime(), uint8(BotCastCancelScope::CurrentSite()),
        BotCastCancelScope::CurrentBySpell(), bot->isMoving(), getMSTime(), !bot->IsAlive() };

    if (sBotConfig->Rotation.Debug && record.CastMs > 0)
        BotEvent("Combat", "rotation", "cast_cancelled").Bot(bot).UInt("spell", record.SpellId).Str("cancel_site", BotCastCancelSiteName(record.Site))
            .Str("result", SpellCastResultName(result) ? std::string(SpellCastResultName(result)) : std::to_string(uint32(result)))
            .UInt("left_ms", record.LeftMs).UInt("cast_ms", record.CastMs).Bool("moving", record.Moving).UInt("by_spell", record.BySpell).Emit();

    std::lock_guard<std::mutex> lock(state->ObservedMissLock);
    if (state->ObservedCancels.size() >= BOT_CAST_MISS_QUEUE_MAX)
        state->ObservedCancels.pop_front();
    state->ObservedCancels.push_back(record);
}

void BotRotationMgr::NoteSpellMiss(WorldObject* caster, ObjectGuid target, uint32 spellId, SpellMissInfo miss)
{
    // Called from the core's hit path for every unit of every cast that missed; the two cheap
    // tests below are the whole cost of a non-bot, so nothing here is on the hot path.
    if (miss == SPELL_MISS_NONE || !caster || caster->GetTypeId() != TYPEID_PLAYER)
        return;

    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;

    // The bot's own state, under its narrow `ObservedMissLock` - this is the one
    // per-bot write made from the core's spell processing rather than from the bot's tick.
    BotRotationState* const state = FindState(bot);
    if (!state)
        return;

    // The miss counterpart of the `spellhit:` line (Bot.Debug.SpellHits): a triggered strike's
    // miss/dodge/parry is recorded under the triggered spell's id, which the log then names.
    if (sBotCombatMetrics->IsSpellHitsEnabled())
    {
        Unit const* const victim = ObjectAccessor::GetUnit(*bot, target);
        BotEvent("Combat", "rotation", "cast_miss").Bot(bot).UInt("spell", spellId)
            .Str("target", victim ? victim->GetName() : target.ToString()).Str("result", SpellMissInfoName(miss)).Emit();
    }

    std::lock_guard<std::mutex> missLock(state->ObservedMissLock);
    std::deque<ObservedMiss>& queue = state->ObservedMisses;
    if (queue.size() >= BOT_CAST_MISS_QUEUE_MAX)
        queue.pop_front();

    queue.push_back(ObservedMiss{ target, spellId, miss, getMSTime() });
}

SpellMissInfo BotRotationMgr::TakeObservedMiss(BotRotationState& state, ObjectGuid target, uint32 spellId)
{
    std::lock_guard<std::mutex> missLock(state.ObservedMissLock);
    std::deque<ObservedMiss>& queue = state.ObservedMisses;
    if (queue.empty())
        return SPELL_MISS_NONE;

    uint32 const now = getMSTime();
    SpellMissInfo found = SPELL_MISS_NONE;

    for (auto entry = queue.begin(); entry != queue.end();)
    {
        if (getMSTimeDiff(entry->Ms, now) > BOT_CAST_MISS_WINDOW_MS)
        {
            entry = queue.erase(entry);
            continue;
        }

        if (found == SPELL_MISS_NONE && entry->Target == target && entry->SpellId == spellId)
        {
            found = entry->Miss;
            entry = queue.erase(entry);
            continue;
        }

        ++entry;
    }

    return found;
}

void BotRotationMgr::VerifyPendingCasts(Player* bot)
{
    BotRotationState& state = StateFor(bot);
    std::deque<PendingCast>& queue = state.PendingCasts;
    if (queue.empty())
        return;

    uint32 const now = getMSTime();

    while (!queue.empty() && getMSTimeDiff(queue.front().EnqueueMs, now) >= queue.front().DelayMs)
    {
        PendingCast pending = queue.front();

        // Every deferral below re-reads later rather than reading an effect that has not landed
        // yet; together they are bounded so a stuck cast or charge is still reported.
        if (pending.Deferrals < 12)
        {
            uint32 const elapsed = getMSTimeDiff(pending.EnqueueMs, now);
            uint32 deferMs = 0;
            char const* deferredBy = nullptr;

            // A charge (Charge 100 -> `spell_warr_charge` -> 198337 `Spell::EffectCharge`)
            // moves the bot along a spline and lands its effect (126664) on arrival: the hit moment
            // is the spline's duration. While the bot is still charging, read at the arrival
            // (+ the same 300 ms slack).
            // A jump (Heroic Leap 6544, `MotionMaster::MoveJump`) sets
            // UNIT_STATE_JUMPING and casts its arrival spell (52174) on landing: same arithmetic.
            if (bot->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_JUMPING))
            {
                int32 const left = bot->movespline->Finalized() ? 0 : bot->movespline->Duration() - bot->movespline->timePassed();
                deferMs = uint32(std::max<int32>(left, 0)) + 300;
                deferredBy = bot->HasUnitState(UNIT_STATE_JUMPING) ? "the leap's arrival" : "the charge's arrival";
            }
            else if (!pending.CastId.IsEmpty())
            {
                if (Spell const* running = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                {
                    if (running->m_castId == pending.CastId && running->getState() == SPELL_STATE_PREPARING)
                    {
                        // A cast-time spell that is still being cast is read at its real
                        // end - each damage pushback (`Spell::Delayed`) moves the end later. 
                        // its missile still has to fly after that end (Steady Shot 56641, Speed 75),
                        // so the re-read keeps the missile term at the current distance.
                        Unit const* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
                        deferMs = uint32(std::max<int32>(running->GetTimer(), 0))
                            + (target ? MissileTravelMs(bot, target, running->m_spellInfo) : 0) + 300;
                        deferredBy = "the cast's end and its missile";
                    }
                    else if (running->m_castId == pending.CastId && running->getState() == SPELL_STATE_LAUNCHED)
                    {
                        // The cast completed and its missile is still in flight (the
                        // spell stays the current generic spell until its delayed hit finishes).
                        deferMs = 200;
                        deferredBy = "the missile in flight";
                    }
                }
            }

            if (deferMs)
            {
                PendingCast& front = queue.front();
                front.DelayMs = elapsed + deferMs;
                front.DeferredBy = deferredBy;
                ++front.Deferrals;
                break;
            }
        }

        queue.pop_front();

        // The core cancelled the cast before it finished - it never ran, so it applied
        // nothing; that is the cast's real outcome, not the silent no-op the check is for.
        if (Optional<BotRotationState::ObservedCancel> const cancel = TakeObservedCancel(state, pending.CastId))
        {
            char const* const rn = SpellCastResultName(cancel->Result);
            // The cast ran to its end and the core's cast-end `CheckCast(false)` refused it
            // (`Spell::_cast` -> `cleanupSpell`): it never launched, so it applied nothing - name the
            // core's result instead of reading it as a silent no-op.
            if (BotCastCancelSite(cancel->Site) == BotCastCancelSite::CastEnd)
            {
                Unit const* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
                Ordered(BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
                    .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "failed_cast_end")
                    .Str("cancel_site", BotCastCancelSiteName(cancel->Site)).Str("result", rn ? std::string(rn) : std::to_string(uint32(cancel->Result)))
                    .UInt("cast_ms", cancel->CastMs).Bool("moving", cancel->Moving).Real("distance", target ? bot->GetDistance(target) : -1.0f)
                    .Real("cast_distance", pending.CastDistance).Bool("caster_dead", cancel->CasterDead).Emit();
                continue;
            }
            Ordered(BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
                .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "cancelled_by_core")
                .Str("cancel_site", BotCastCancelSiteName(cancel->Site)).Str("result", rn ? std::string(rn) : std::to_string(uint32(cancel->Result)))
                .UInt("left_ms", cancel->LeftMs).UInt("cast_ms", cancel->CastMs).Bool("moving", cancel->Moving)
                .UInt("by_spell", cancel->BySpell).Bool("caster_dead", cancel->CasterDead).Emit();
            continue;
        }

        Unit* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
        if (!target)
        {
            Ordered(BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
                .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "target_gone").Emit();
            continue;
        }

        // A cast whose outcome is the bot's own pool of deferred damage is read from
        // that pool. A purify clears at least half of it; one drain tick in the read window takes a
        // twentieth, so a drop of a quarter or more is the cast's own.
        if (pending.PoolBefore >= 0)
        {
            int64 const poolAfter = BotTankTools::DeferredPool(bot);
            bool const cleared = pending.PoolBefore > 0 && poolAfter * 4 <= pending.PoolBefore * 3;
            Ordered(BotEvent("Combat", "rotation", cleared ? "cast_verified" : "cast_unverified")
                .Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .Int("pool_from", pending.PoolBefore).Int("pool_to", poolAfter).Str("site", pending.Site)
                .Str("why", cleared ? "" : (pending.PoolBefore > 0 ? "the deferred damage did not drop by a quarter" : "no deferred damage at the cast"))
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now))
                .Int("power_before", pending.PowerBefore).Int(SecondPowerField(bot), pending.SecondPowerBefore).Emit();
            continue;
        }

        // A scripted cast with no effect of its own (Renewing Mist 115151) is read only from the aura its triggered
        // spell applied to the target with this cast's id as the original cast id - a health change from anyone else's heal
        // cannot verify it.
        if (pending.TriggeredAuraOnly)
        {
            Optional<uint32> const triggeredAura = TakeObservedTriggeredAura(state, pending.TriggerCastId, pending.Target);
            if (triggeredAura)
                TakeObservedMiss(state, pending.Target, pending.SpellId);
            SpellMissInfo const coreMiss = triggeredAura ? SPELL_MISS_NONE : TakeObservedMiss(state, pending.Target, pending.SpellId);
            Ordered(BotEvent("Combat", "rotation", triggeredAura ? "cast_verified" : "cast_unverified")
                .Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .UInt("triggered_aura", triggeredAura ? *triggeredAura : 0).Bool("aura", bool(triggeredAura)).Str("site", pending.Site)
                .Str("why", triggeredAura ? std::string() : coreMiss != SPELL_MISS_NONE
                    ? Trinity::StringFormat("the core's hit result for this cast was {} - a legitimate no-effect, not a silent no-op", SpellMissInfoName(coreMiss))
                    : std::string("no aura from the cast's triggered spell on the target"))
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now)).UInt("deferrals", pending.Deferrals)
                .Int("power_before", pending.PowerBefore).Int(SecondPowerField(bot), pending.SecondPowerBefore).Emit();
            continue;
        }

        uint64 const healthAfter = target->GetHealth();
        bool const auraLanded = target->HasAura(BotDefensiveAura::Of(pending.SpellId));
        bool const healthMoved = pending.Positive ? healthAfter > pending.HealthBefore : healthAfter < pending.HealthBefore;

        // An area heal cast on the bot itself reads the caster's own health; at full health that moves
        // nothing while the heal landed on the party, so the heal records of this spell count too.
        bool const healLanded = !healthMoved && !auraLanded && pending.Positive && TakeObservedHeal(state, pending.SpellId, pending.EnqueueMs);

        if (healthMoved || auraLanded || healLanded)
        {
            // Consume the record this cast's own hit path may have written: a *partial* block still
            // delivers `PreprocessTarget`'s `MissCondition` into `NoteSpellMiss` *and* moves health,
            // so leaving it queued lets the next check for the same (target, spellId) read it back
            // as this later cast's reason. The record is per cast, so both branches resolve it.
            TakeObservedMiss(state, pending.Target, pending.SpellId);
            Ordered(BotEvent("Combat", "rotation", "cast_verified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .UInt("hp_from", pending.HealthBefore).UInt("hp_to", healthAfter).Bool("aura", auraLanded).Bool("heal_landed", healLanded).Str("site", pending.Site)
                .Real("cast_distance", pending.CastDistance).Real("read_distance", bot->GetDistance(target)).UInt("deferrals", pending.Deferrals)
                .Str("deferred_by", pending.Deferrals ? (pending.DeferredBy ? pending.DeferredBy : "the cast's end") : "")
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now))
                .Int("power_before", pending.PowerBefore).Int(SecondPowerField(bot), pending.SecondPowerBefore).Emit();
            continue;
        }

        // The cast was accepted and applied nothing. Before that reads as the silent no-op this
        // check exists to expose, ask the record the *core's own* hit path wrote for this cast
        // (`NoteSpellMiss`, called from `Spell::TargetInfo::PreprocessTarget`): a roll that missed,
        // a resist or an immunity is a legitimate no-effect and must not look like the defect. No
        // record means the core concluded a hit and the effect still moved nothing - the class the
        // check is for.
        SpellMissInfo const coreMiss = TakeObservedMiss(state, pending.Target, pending.SpellId);

        std::string why;
        if (coreMiss != SPELL_MISS_NONE)
            why = Trinity::StringFormat("the core's hit result for this cast was {} - a legitimate no-effect, not a silent no-op",
                SpellMissInfoName(coreMiss));
        else if (target->GetHealth() == target->GetMaxHealth())
            why = "the core applied nothing measurable (no health change and no aura): the target is at full health";
        else if (!target->IsAlive())
            why = "the core applied nothing measurable (no health change and no aura): the target is dead";
        else
            why = "the core applied nothing measurable (no health change and no aura)";


        Ordered(BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip), pending.OrderedBy)
            .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("site", pending.Site).Str("why", why)
            .UInt("hp_from", pending.HealthBefore).UInt("hp_to", healthAfter)
            .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now)).UInt("deferrals", pending.Deferrals).Emit();
    }

}
