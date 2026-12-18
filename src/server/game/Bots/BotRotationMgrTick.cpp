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

// BotRotationMgr: the combat tick - incoming-damage prediction and the timeline, heals and heal swaps, derived spells,
// resurrects, unit resolution, cast verification and cancels, RunDslRotation, kick assignment, UpdateBot.

#include "BotRotationMgr.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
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
#include "CellImpl.h"
#include "Config.h"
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

using namespace BotRotationDetail;

namespace
{
// The delay before an enemy's next melee swing. `Unit::DoMeleeAttackIfReady` swings only when the unit is
// not casting, not charging and, for a creature, can melee: the first swing waits for the attack timer and for the
// bar that holds `UNIT_STATE_CASTING` (a generic spell preparing, a channel that does not allow actions).
// Returns false when the unit cannot swing at all.
bool MeleeSwingDelayMs(Unit* enemy, uint32& delayMs)
{
    if (enemy->HasUnitState(UNIT_STATE_CHARGING))
        return false;
    if (Creature* creature = enemy->ToCreature())
        if (!creature->CanMelee())
            return false;
    delayMs = enemy->getAttackTimer(BASE_ATTACK);
    if (enemy->HasUnitState(UNIT_STATE_CASTING))
    {
        if (Spell const* spell = enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (spell->getState() == SPELL_STATE_PREPARING)
                delayMs = std::max<uint32>(delayMs, spell->GetTimer() > 0 ? uint32(spell->GetTimer()) : 0);
        if (Spell const* spell = enemy->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (spell->getState() == SPELL_STATE_CHANNELING && !spell->GetSpellInfo()->HasAttribute(SPELL_ATTR5_ALLOW_ACTIONS_DURING_CHANNEL))
                delayMs = std::max<uint32>(delayMs, spell->GetTimer() > 0 ? uint32(spell->GetTimer()) : 0);
    }
    return true;
}
}

namespace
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
}

namespace
{
    // How often the rotation is allowed to run per bot (Player::Update ticks far
    // more often). Fast enough to cast on every global cooldown, slow enough to
    // keep the grid scans cheap.
    constexpr uint32 ROTATION_INTERVAL_MS = 200;
    /// How far a caster may walk while its own caster-centred area aura (Starfall 191034, a periodic trigger round the
    /// caster) still ticks: the area-open test reaches this much further for such a spell.
    constexpr float BOT_FOLLOWING_AREA_WALK_YD = 15.0f;

    // A spell on the universal global cooldown category (StartRecoveryCategory 133, Crusader Strike);
    // only its category is read, to ask how long the bot's running global cooldown has left.
    constexpr uint32 ROTATION_GCD_PROBE_SPELL = 35395;

    // The heal swap policy's three numbers: the in-flight cast must still have at least this much left
    // before abandoning it can buy anything (a cast about to land is never
    // cancelled - "never below the floor"), the emergency member must be at least
    // this many percentage points below the member the cast is aimed at, and two
    // cancels by one bot must never follow each other closer than this.
    constexpr uint32 BOT_HEAL_SWAP_FLOOR_MS = 1000;
    constexpr uint8 BOT_HEAL_SWAP_DELTA_PCT = 30;
    constexpr uint32 BOT_HEAL_SWAP_INTERVAL_MS = 1500;

    // How often the resurrection spell of a bot that knows none is looked for
    // again: the scan walks the whole spellbook, and "this class has not learned
    // its resurrection yet" is a state that changes with a level-up or a spec
    // change, not per tick.
    constexpr uint32 BOT_RESURRECT_RESCAN_MS = 60000;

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

    // Whether a spell moves its caster (a charge, a jump, a leap back). Started while the
    // caster is already on a charge or jump spline, it replaces that spline's movement generator
    // (`MotionMaster::DirectAdd` removes it with movementInform=false), so the first movement's
    // arrival cast (Heroic Leap's 52174 damage) never fires.
    bool SpellMovesCaster(SpellInfo const* info)
    {
        // Charge 100 has no charge effect of its own: `spell_warr_charge` casts Charge Effect 198337
        // (`Spell::EffectCharge`) from its dummy effect, so the spell is named here.
        if (info->Id == 100)
            return true;

        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_CHARGE:
                case SPELL_EFFECT_CHARGE_DEST:
                case SPELL_EFFECT_JUMP:
                case SPELL_EFFECT_JUMP_DEST:
                case SPELL_EFFECT_JUMP_CHARGE:
                case SPELL_EFFECT_LEAP_BACK:
                    return true;
                default:
                    break;
            }
        }

        return false;
    }

    // Whether a spell carries its caster to its target or destination: a charge or a jump forward (not a leap back), or
    // Deep Breath 357210, whose flight to its destination is scripted.
    bool SpellLandsCaster(SpellInfo const* info)
    {
        // Deep Breath; Felblade, whose dummy's script casts the charge (213243) at the target; Skull Bash, whose dummy's
        // script casts the charge (221514) at the target.
        if (info->Id == 357210 || info->Id == 232893 || info->Id == 106839)
            return true;
        if (!SpellMovesCaster(info))
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_LEAP_BACK))
                return false;
        return true;
    }

    // Where a charge at a unit puts the caster: `Spell::CheckCast` shortens the charge path to the target's combat reach
    // (`ShortenPathUntilDist`), on the caster's side of the target. Charge 100 (whose script casts Charge Effect 198337),
    // Felblade 232893 (its script casts 213243), Skull Bash 106839 (its script casts 221514) and a SPELL_EFFECT_CHARGE spell with an explicit unit target land there;
    // a jump or leap lands at the target's own point.
    bool ChargeLandsAtReach(SpellInfo const* info)
    {
        if (info->Id == 100 || info->Id == 232893 || info->Id == 106839)
            return true;
        return info->HasEffect(SPELL_EFFECT_CHARGE) && info->NeedsExplicitUnitTarget();
    }

    void ChargeLandingPoint(Player const* bot, Unit const* target, SpellInfo const* info, float& x, float& y)
    {
        x = target->GetPositionX();
        y = target->GetPositionY();
        if (!ChargeLandsAtReach(info))
            return;
        float const dx = bot->GetPositionX() - x;
        float const dy = bot->GetPositionY() - y;
        float const length = std::hypot(dx, dy);
        float const reach = std::min(target->GetCombatReach(), length);
        if (length <= 0.01f)
            return;
        x += dx / length * reach;
        y += dy / length * reach;
    }

    // Whether the core would refuse the cast at `target` with SPELL_FAILED_OUT_OF_RANGE: the range `Spell::CheckRange`
    // reads at the cast's start (`Spell::GetMinMaxRange(true)`): a melee-range spell reaches `Unit::GetMeleeRange`, any
    // other spell its SpellRange row widened by both combat reaches, 8/3 yd more when both units run, and the range spell
    // modifiers. `maxOut` and `distOut` carry the range and the centre-to-centre distance for the refusal line.
    bool CastOutOfRange(Player* bot, Unit* target, SpellInfo const* info, float& maxOut, float& distOut)
    {
        maxOut = 0.0f;
        distOut = 0.0f;
        if (!info->RangeEntry || !target || target == bot || info->IsNextMeleeSwingSpell())
            return false;
        float rangeMod = 0.0f;
        SpellRange range;
        if (info->RangeEntry->Flags & SPELL_RANGE_MELEE)
            rangeMod = bot->GetMeleeRange(target);
        else
        {
            float const meleeRange = (info->RangeEntry->Flags & SPELL_RANGE_RANGED) ? bot->GetMeleeRange(target) : 0.0f;
            range = bot->GetSpellMinMaxRangeForTarget(target, info);
            range.Min += meleeRange;
            rangeMod = bot->GetCombatReach() + target->GetCombatReach();
            if (range.Min > 0.0f && !(info->RangeEntry->Flags & SPELL_RANGE_RANGED))
                range.Min += rangeMod;
        }
        if (Spell::CanIncreaseRangeByMovement(target) && Spell::CanIncreaseRangeByMovement(bot)
            && ((info->RangeEntry->Flags & SPELL_RANGE_MELEE) || target->GetTypeId() == TYPEID_PLAYER))
            rangeMod += 8.0f / 3.0f;
        if (info->HasAttribute(SPELL_ATTR0_USES_RANGED_SLOT))
            if (Item* ranged = bot->GetWeaponForAttack(RANGED_ATTACK, true))
                range.Max *= ranged->GetTemplate()->GetRangedModRange() * 0.01f;
        bot->ApplySpellMod(info, SpellModOp::Range, range.Max);
        range.Max += rangeMod;

        float const distSq = bot->GetExactDistSq(target);
        maxOut = range.Max;
        distOut = std::sqrt(distSq);
        return distSq > range.Max * range.Max || (range.Min > 0.0f && distSq < range.Min * range.Min);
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

    // Purifying Brew 119582 is two DUMMY effects (`spell_monk_purifying_brew`): it moves no
    // health and applies no aura, its outcome is the Stagger it clears - the remaining-damage total
    // (EFFECT_1) of Light/Moderate/Heavy Stagger 124275/124274/124273. The check reads that pool.
    constexpr uint32 SPELL_PURIFYING_BREW = 119582;

    int64 StaggerPool(Unit const* unit)
    {
        for (uint32 tier : { 124275u, 124274u, 124273u })
            if (AuraEffect const* total = unit->GetAuraEffect(tier, EFFECT_1))
                return int64(total->GetAmount());
        return 0;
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

    // Whether the spell is one of the two the core answers with a resurrection
    // *request*: `Spell::EffectResurrect` (`SPELL_EFFECT_RESURRECT`) and
    // `Spell::EffectResurrectWithAura` (`SPELL_EFFECT_RESURRECT_WITH_AURA`). The
    // third handler, `Spell::EffectResurrectNew`, has no entry in the effect table
    // in this revision, so nothing can reach it.
    bool HasResurrectEffect(SpellInfo const* spell)
    {
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect()
                && (effect.Effect == SPELL_EFFECT_RESURRECT || effect.Effect == SPELL_EFFECT_RESURRECT_WITH_AURA))
                return true;
        return false;
    }

    // Whether one of the bot's *other* party members is already casting a
    // resurrection at \a target. A resurrection's cast takes seconds and only
    // leaves a request when it lands, so the "already has a request" test does not
    // cover a healer mid-cast: without this two healers raise the same corpse, and
    // the core refuses the second request (the cast is wasted). The same
    // suppression `mod-playerbots` makes in `IsTargetOfResurrectSpell`.
    bool IsResurrectInFlightOn(Group* group, Player* bot, Player* target)
    {
        if (!group || !target)
            return false;

        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == bot || !member->IsNonMeleeSpellCast(false))
                continue;

            for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            {
                Spell* const spell = member->GetCurrentSpell(CurrentSpellTypes(i));
                if (!spell || !spell->m_spellInfo)
                    continue;
                if (spell->m_targets.GetUnitTargetGUID() != target->GetGUID())
                    continue;
                if (HasResurrectEffect(spell->m_spellInfo))
                    return true;
            }
        }

        return false;
    }

    // Whether the victim is in the middle of a cast an interrupt could stop, banded in time on top of that test: a cast with less than
    // `BOT_INTERRUPT_MIN_REMAINING_MS` left is let finish (the kick would land after it) and
    // one with more than the per-bot cap left is left alone (a human reads the cast bar
    // first), so a group's kicks stagger across the cast. The rank
    // schedule on top (see `InterruptWindowMs`) and then the **kick claim**: a cast another
    // bot has already committed its kick to is not this bot's to interrupt, so the whole
    // group never wastes a second kick on one cast.
    // Whether \a bot's \a kick spell reaches \a caster from where the bot stands (a melee
    // kick is the melee range, a ranged one its spell range) with line of sight.
    // Whether \a kick can stop \a caster's cast at all: a caster immune to the kick (Silence on a boss immune to the
    // silence mechanic) keeps casting whoever is in range.
    bool KickStopsCaster(Unit* bot, SpellInfo const* kick, Unit* caster)
    {
        return kick && caster && !caster->IsImmunedToSpell(kick, MAX_EFFECT_MASK, bot);
    }

    bool KickInRange(Unit* bot, SpellInfo const* kick, Unit* caster)
    {
        float const range = kick ? kick->GetMaxRange(false, bot) : 0.0f;
        if (range <= 8.0f)
        {
            if (!bot->IsWithinMeleeRange(caster))
                return false;
        }
        else if (bot->GetDistance(caster) > range)
            return false;
        return bot->IsWithinLOSInMap(caster);
    }

    // The bot's own in-flight *cast-time* heal - the spell it
    // is preparing that puts health back on a party member. Exactly this is what
    // the swap policy may cancel: an instant heal leaves no window to act in, a
    // channel is a stream of ticks rather than one cast, and a non-heal cast is
    // none of the healer's business.
    Spell* InFlightHealCast(Player* bot)
    {
        if (!bot->IsNonMeleeSpellCast(false))
            return nullptr;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* const spell = bot->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell || !spell->m_spellInfo)
                continue;

            // Only a cast in PREPARING has a remaining time to weigh against the
            // floor, and only a cast-time one has a window at all.
            if (spell->getState() != SPELL_STATE_PREPARING || spell->GetCastTime() <= 0)
                continue;
            if (!IsDirectHealingSpell(spell->m_spellInfo))
                continue;

            return spell;
        }

        return nullptr;
    }

}

// ---------------------------------------------------------------------------------------------
// The rotation DSL - the parser, the gate table and the evaluator.
//
// The rotation of a `bot_rotation_strategies` row is text (grammar:
// `tools/voidspark-compiler/dslcheck.py`, the reference parser; gate vocabulary:
// `tools/voidspark-compiler/aplmap.py`'s `GATES`). Everything below is read once per rotation at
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

    // -----------------------------------------------------------------------------------------
    // The evaluator.
    // -----------------------------------------------------------------------------------------
    namespace
    {

        bool HasDispellableDebuff(Unit* unit)
        {
            if (!unit || DoNotDispelAuraOn(unit, DISPEL_NONE))
                return false;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && !entry.second->IsPositive() && info->Dispel != DISPEL_NONE)
                    return true;
            }

            return false;
        }
    }

    /// The `party_member` band a rule's own guard names (`target_hp_pct <= N`): the same number
    /// the row engine hands `ResolvePartyHealTarget` as `condition.TargetHpMax`. Without it the
    /// candidate list would be filtered *after* the pick instead of before it, and a healer would
    /// aim at the lowest member rather than at the lowest member below its band.
    void FindHealBand(Expr const& node, uint8& band)
    {
        if (node.Type == Expr::Kind::Cmp && node.Op == OpLe && node.Args.size() == 2
            && node.Args[0]->Type == Expr::Kind::Gate
            && (node.Args[0]->Gate == G_TargetHpPct || node.Args[0]->Gate == G_TargetProjectedHpPct)
            && node.Args[1]->Type == Expr::Kind::Number)
        {
            band = uint8(std::min<int64>(100, std::max<int64>(0, node.Args[1]->Number)));
            return;
        }

        for (Expr const* const arg : node.Args)
            FindHealBand(*arg, band);
    }
}

namespace
{
    // A spell whose explicit target is an enemy and never an ally, party or raid member: it is cast on a hostile unit
    // whatever `IsPositive()` says (a DUMMY-effect spell - Hand of Gul'dan, Call Dreadstalkers - rates positive).
    bool SpellNeedsEnemyTarget(SpellInfo const* info)
    {
        uint32 const mask = info->GetExplicitTargetMask();
        return (mask & TARGET_FLAG_UNIT_ENEMY) && !(mask & (TARGET_FLAG_UNIT_ALLY | TARGET_FLAG_UNIT_PARTY | TARGET_FLAG_UNIT_RAID));
    }

    // The effects whose amount is a hit on the target (periodic aura damage is out of scope).
    bool IsHitDamageEffect(SpellEffectInfo const& effect)
    {
        return effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH)
            || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
            || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }

    bool IsAreaTarget(SpellImplicitTargetInfo const& target)
    {
        SpellTargetSelectionCategories const category = target.GetSelectionCategory();
        return category == TARGET_SELECT_CATEGORY_AREA || category == TARGET_SELECT_CATEGORY_CONE;
    }

    /// One hit of \a caster's \a info on \a member - the learned store's average for the
    /// creature's entry, spell and difficulty once it has seen the spell land, else the SpellInfo
    /// estimate: the school-damage effects as `Spell::EffectSchoolDMG` computes them for this caster
    /// (the cast's own `Spell` when there is one), the weapon effects from the caster's weapon
    /// damage, scaled like `Unit::DealDamageMods`. A share-damage spell's school-damage effect is divided by
    /// \a damageSplit, the members inside its radius, as `Spell::EffectSchoolDMG` divides it by its target count;
    /// the learned store's hits are already per target.
    float EstimateHitDamage(Unit* caster, SpellInfo const* info, Unit* member, Spell* spell, bool& learned, bool skipLearned = false,
        uint32 damageSplit = 1)
    {
        learned = false;
        if (!skipLearned && caster->IsCreature() && caster->GetMap() && sBotHealPredict->IsIncomingEnabled())
        {
            float average = 0.0f;
            uint32 hits = 0;
            if (sBotHealPredict->Learned(caster->GetEntry(), info->Id, uint8(caster->GetMap()->GetDifficultyID()), average, hits))
            {
                learned = true;
                return average;
            }
        }

        float const levelScale = caster->GetDamageMultiplierForTarget(member);
        float const weapon = (float(*caster->m_unitData->MinDamage) + float(*caster->m_unitData->MaxDamage)) / 2.0f;
        float damage = 0.0f;
        float physical = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH))
            {
                int32 base = int32(spell ? spell->CalculateDamage(effect, member) : effect.CalcValue(caster, nullptr, member));
                if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && damageSplit > 1 && info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE))
                    base /= int32(damageSplit);
                damage += float(caster->SpellDamageBonusDone(member, info, base, SPELL_DIRECT_DAMAGE, effect, 1, spell)) * levelScale;
            }
            else if (effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE))
                physical += weapon * float(effect.CalcValue(caster, nullptr, member)) / 100.0f * levelScale;
            else
                physical += (weapon + float(effect.CalcValue(caster, nullptr, member))) * levelScale;
        }
        if (physical > 0.0f)
            damage += Unit::IsDamageReducedByArmor(info->GetSchoolMask())
                ? float(Unit::CalcArmorReducedDamage(caster, member, uint32(physical), info, BASE_ATTACK))
                : physical;
        return std::max(0.0f, damage);
    }

    /// How a predicted cast picks its target, whichever script predicts it (a SmartAI
    /// target type or a boss script's cast call): the one input of the victim classifier below.
    /// PT_CAST_BAR: the cast in progress (its own unit target). PT_AREA: no single target (an area
    /// effect or a caster-centred spell).
    enum PredictTarget : int32 { PT_CAST_BAR = -1, PT_VICTIM = 0, PT_RANDOM, PT_RANDOM_NOT_TOP, PT_AREA };

    /// The one victim classifier of the cast-bar term and the predicted-cast term - the
    /// share of the cast's damage that lands on \a member. An area effect (around the caster, its
    /// destination or its target, a cone included) hits every member inside its radius in full; a
    /// single target is the cast bar's unit target, or, before the cast, the SmartAI target: the
    /// caster's victim (PT_VICTIM) in full, a random hostile (PT_RANDOM,
    /// _NOT_TOP) split over the members in range. \a smartTarget == PT_CAST_BAR is a cast bar. \a splitOver
    /// receives the split's member count. A share-damage area spell's damage is divided over the members
    /// inside its radius: \a damageSplit receives their count (1 otherwise) while the share stays 1.
    float IncomingShare(Unit* caster, SpellInfo const* info, Unit* member, Group const* group,
        ObjectGuid unitTarget, WorldLocation const* dest, int32 smartTarget, float smartMaxDist, uint32& splitOver,
        uint32& damageSplit)
    {
        splitOver = 1;
        damageSplit = 1;
        bool area = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (!IsAreaTarget(target))
                    continue;
                float const radius = effect.CalcRadius(caster, index).Max;
                if (radius <= 0.0f)
                    continue;

                // The area's centre: the caster (its own position or a source at it), the cast's
                // destination, or the unit it is cast at (before the cast: the caster's victim).
                WorldObject const* centreUnit = nullptr;
                Position const* centre = nullptr;
                switch (target.GetReferenceType())
                {
                    case TARGET_REFERENCE_TYPE_CASTER:
                    case TARGET_REFERENCE_TYPE_SRC:
                        centreUnit = caster;
                        break;
                    case TARGET_REFERENCE_TYPE_DEST:
                        // A cast bar or a predicted cast has no implicit destination yet (Spell::_cast selects it): the
                        // effect's TargetA names it - the caster's own position whatever the cast is aimed at, else the
                        // unit the spell is cast at.
                        if (dest)
                            centre = dest;
                        else if (effect.TargetA.GetTarget() == TARGET_DEST_CASTER)
                            centreUnit = caster;
                        else if (smartTarget == PT_CAST_BAR)
                        {
                            if (effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_TARGET)
                                centreUnit = unitTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*caster, unitTarget);
                        }
                        else if (smartTarget == PT_VICTIM)
                            centreUnit = caster->GetVictim();
                        break;
                    case TARGET_REFERENCE_TYPE_TARGET:
                        if (smartTarget == PT_CAST_BAR)
                            centreUnit = unitTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*caster, unitTarget);
                        else if (smartTarget == PT_VICTIM)
                            centreUnit = caster->GetVictim();
                        break;
                    default:
                        break;
                }
                if (!centre && !centreUnit)
                    continue;
                area = true;
                float const distance = centre ? member->GetExactDist(centre) : member->GetExactDist(centreUnit);
                if (distance <= radius)
                {
                    if (info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE))
                    {
                        uint32 inside = 0;
                        auto const count = [&](Unit const* unit)
                        {
                            if (!unit || !unit->IsAlive() || unit->GetMap() != caster->GetMap())
                                return;
                            if ((centre ? unit->GetExactDist(centre) : unit->GetExactDist(centreUnit)) <= radius)
                                ++inside;
                        };
                        if (group)
                        {
                            for (GroupReference const& reference : group->GetMembers())
                                count(reference.GetSource());
                        }
                        else
                            count(member);
                        damageSplit = splitOver = std::max<uint32>(1, inside);
                    }
                    return 1.0f;
                }
            }
        }
        if (area)
            return 0.0f;

        if (smartTarget == PT_CAST_BAR)
            return !unitTarget.IsEmpty() && unitTarget == member->GetGUID() ? 1.0f : 0.0f;

        switch (smartTarget)
        {
            case PT_VICTIM:
                return caster->GetVictim() == member ? 1.0f : 0.0f;
            case PT_RANDOM:
            case PT_RANDOM_NOT_TOP:
            {
                float const range = smartMaxDist > 0.0f ? smartMaxDist : std::max(5.0f, info->GetMaxRange(false, caster));
                std::vector<Unit const*> inRange;
                auto const consider = [&](Unit const* unit)
                {
                    if (unit && unit->IsAlive() && unit->GetMap() == caster->GetMap() && caster->IsWithinDist(unit, range)
                        && caster->IsValidAttackTarget(unit))
                        inRange.push_back(unit);
                };
                if (group)
                {
                    for (GroupReference const& reference : group->GetMembers())
                        consider(reference.GetSource());
                }
                else
                    consider(member);
                // _NOT_TOP leaves the top of the threat list out while anyone else is there.
                if (smartTarget == PT_RANDOM_NOT_TOP && inRange.size() > 1)
                    std::erase(inRange, caster->GetVictim());
                if (std::find(inRange.begin(), inRange.end(), member) == inRange.end())
                    return 0.0f;
                splitOver = uint32(inRange.size());
                return 1.0f / float(splitOver);
            }
            default:
                return 0.0f;
        }
    }

    /// One cast an engaged enemy's script will start - the event id, its spell, how it
    /// picks its target (a PredictTarget, filled by SmartAI or a boss script alike) and the time to its start.
    struct PredictedCast
    {
        uint32 EventId = 0;
        int32 Target = PT_AREA;
        float MaxDist = 0.0f;       // a random target's range (0: the spell's)
        uint32 BandPct = 0;         // HEALTH_PCT: the event's upper band
        uint32 Chance = 100;        // the event's own chance, %
        SpellInfo const* Info = nullptr;
        uint32 DueMs = 0;           // to the cast's start
        uint32 LandMs = 0;          // the start plus the spell's own cast time
        char const* Source = "";
        float HpPct = 0.0f;         // HEALTH_PCT: the caster's health now
        float DrainPctPerSec = 0.0f;
        bool InterruptsPrevious = false;    // SmartAI: SMARTCAST_INTERRUPT_PREVIOUS (the cast does not wait for the one in progress)
    };

    /// Ms from a cast's end to its hit on \a member, as `Spell::AddUnitTarget` computes it: the spell's
    /// LaunchDelay, plus max(Speed, MinDuration) seconds when SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC, else
    /// max(max(distance, 5 yd) / Speed, MinDuration) when the spell has a speed. The distance runs from the caster's
    /// position now to the member, or to \a dest for an area spell with a destination. None for a self cast.
    uint32 SpellHitDelayMs(Unit const* caster, SpellInfo const* info, Unit const* member, Position const* dest)
    {
        if (!caster || !member || caster == member)
            return 0;
        float delay = info->LaunchDelay;
        if (info->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
            delay += std::max(info->Speed, info->MinDuration);
        else if (info->Speed > 0.0f)
        {
            float const distance = dest ? caster->GetDistance(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ())
                : caster->GetDistance(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());
            delay += std::max(std::max(distance, 5.0f) / info->Speed, info->MinDuration);
        }
        return uint32(std::floor(delay * 1000.0f));
    }

    /// A `bot_boss_event_cast` row's target kind as a PredictTarget: victim, random (split over the
    /// members in range), aoe and self (the spell's own area; no area damage effect, no share), spellinfo as
    /// `UnitAI::DoCast(spell)` resolves it from the spell's AISpellInfo; -2 for other (no prediction).
    int32 BossCastTarget(Creature* creature, uint32 spellId, BotHealPredict::BossTarget kind)
    {
        switch (kind)
        {
            case BotHealPredict::BossTarget::Victim:
                return PT_VICTIM;
            case BotHealPredict::BossTarget::Random:
                return PT_RANDOM;
            case BotHealPredict::BossTarget::Aoe:
            case BotHealPredict::BossTarget::Self:
                return PT_AREA;
            case BotHealPredict::BossTarget::SpellInfo:
            {
                AISpellInfoType const* const aiInfo = GetAISpellInfo(spellId, creature->GetMap()->GetDifficultyID());
                switch (aiInfo ? aiInfo->target : AITARGET_SELF)
                {
                    case AITARGET_VICTIM:
                        return PT_VICTIM;
                    case AITARGET_ENEMY:
                        return PT_RANDOM;
                    case AITARGET_DEBUFF:
                        // The victim unless it carries the aura already, then a random enemy without it.
                        return creature->GetVictim() && !creature->GetVictim()->HasAura(spellId) ? PT_VICTIM : PT_RANDOM;
                    default:
                        return PT_AREA;
                }
            }
            case BotHealPredict::BossTarget::Other:
            default:
                return -2;
        }
    }

    /// The learned per-cast damage total of \a creature's \a spellId on one player (0 when none was learned).
    float LearnedCastTotal(Creature* creature, uint32 spellId)
    {
        float total = 0.0f, hits = 0.0f, duration = 0.0f;
        uint32 casts = 0;
        if (!sBotHealPredict->LearnedCast(creature->GetEntry(), spellId, uint8(creature->GetMap()->GetDifficultyID()), total, hits, duration, casts))
            return 0.0f;
        return std::max(0.0f, total);
    }

    /// The damaging/silence filter and the PredictedCast of one boss cast, shared by the `bot_boss_event_cast`
    /// rows and the script's own timeline. Harmful and damaging: a hit-damage effect or a periodic damage aura (a
    /// ground area such as Rain of Fire included) on a spell that is not positive. Buffs (positive spells) and pure
    /// auras are skipped. A learned per-cast damage on a player is damaging whatever SpellInfo's positivity says: a
    /// dummy with no target (Echoing Maul 1242860) reads as positive, and its script casts the damage spell credited
    /// to it. \a castInfo is the spell the creature casts (its cast time, its silence check); \a hitInfo the spell
    /// whose hit deals the damage (the filter, the learned key and the prediction's spell: the timeline fills the
    /// targets from it), \a castInfo itself unless the script names a damage spell its dummy leads to. \a target is a
    /// PredictTarget (-2: none, no prediction). Returns true when a prediction was added.
    bool AppendBossCast(Creature* creature, SpellInfo const* castInfo, SpellInfo const* hitInfo, int32 target, uint32 eventId,
        char const* source, uint32 startMs, uint32 horizonMs, std::vector<PredictedCast>& out)
    {
        bool damages = false;
        for (SpellEffectInfo const& effect : hitInfo->GetEffects())
            damages = damages || IsHitDamageEffect(effect)
                || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE
                    || effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH));
        if (!(LearnedCastTotal(creature, hitInfo->Id) > 0.0f || (damages && !hitInfo->IsPositive())))
            return false;
        if (creature->IsSilenced(castInfo->GetSchoolMask()) && castInfo->PreventionType & SPELL_PREVENTION_TYPE_SILENCE)
            return false;
        if (target == -2)
            return false;

        PredictedCast cast;
        cast.EventId = eventId;
        cast.Target = target;
        cast.Info = hitInfo;
        cast.Source = source;
        cast.DueMs = startMs;
        cast.LandMs = cast.DueMs + castInfo->CalcCastTime();
        if (cast.LandMs > horizonMs)
            return false;
        out.push_back(cast);
        return true;
    }

    /// The casts a script AI declares through ScriptedCastTimeline (an energy-gated rotation, a
    /// private TaskScheduler): each one's due time is relative to now. They run one at a time like the events of
    /// CollectBossEventCasts (a cast with a cast time holds the next; \a freeAtMs is the end of the casts before). A
    /// cast HeldByCasts counts ticks that stop while the creature casts, so the cast in progress (\a busyMs) and each
    /// of \a eventCasts (the boss_event predictions of the same creature) starting before it push it back by their
    /// cast time instead.
    void CollectScriptTimelineCasts(Creature* creature, ScriptedCastTimeline const& timeline, uint32 busyMs, uint32 horizonMs,
        std::vector<PredictedCast> const& eventCasts, std::vector<PredictedCast>& out)
    {
        std::vector<ScriptedCastTimeline::UpcomingCast> upcoming;
        timeline.GetUpcomingCasts(upcoming);
        std::sort(upcoming.begin(), upcoming.end(), [](auto const& a, auto const& b) { return a.Due < b.Due; });
        Difficulty const difficulty = creature->GetMap()->GetDifficultyID();
        // The event casts' (start, cast time), in start order; their LandMs - DueMs is the cast time.
        std::vector<std::pair<uint32, uint32>> holds;
        for (PredictedCast const& held : eventCasts)
            holds.emplace_back(held.DueMs, held.LandMs - held.DueMs);
        std::sort(holds.begin(), holds.end());
        uint32 freeAtMs = busyMs;
        for (ScriptedCastTimeline::UpcomingCast const& next : upcoming)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(next.SpellId, difficulty);
            if (!info)
                continue;
            SpellInfo const* const hitInfo = next.HitSpellId ? sSpellMgr->GetSpellInfo(next.HitSpellId, difficulty) : info;
            if (!hitInfo)
                continue;
            uint32 startMs = uint32(next.Due.count());
            if (next.HeldByCasts)
            {
                startMs += busyMs;
                for (auto const& [heldStart, heldCast] : holds)
                    if (heldStart < startMs)
                        startMs += heldCast;
            }
            startMs = std::max<uint32>(startMs, freeAtMs);
            freeAtMs = std::max<uint32>(freeAtMs, startMs + info->CalcCastTime());
            int32 target = -2;
            switch (next.Kind)
            {
                case ScriptedCastTimeline::Target::Victim: target = PT_VICTIM; break;
                case ScriptedCastTimeline::Target::Random: target = PT_RANDOM; break;
                case ScriptedCastTimeline::Target::Aoe:
                case ScriptedCastTimeline::Target::Self: target = PT_AREA; break;
            }
            AppendBossCast(creature, info, hitInfo, target, 0, "script_timeline", startMs, horizonMs, out);
        }
    }

    /// The creatures that hold \a unit on their threat list and declare their casts (ScriptedCastTimeline), added
    /// beside its attackers: a stationary caster (Fractured Shivercore: no combat movement) is no attacker of anyone
    /// between its casts, yet its next cast is known.
    void AddTimelineCasters(Unit const* unit, Map const* map, std::vector<Unit*>& enemies)
    {
        for (auto const& entry : unit->GetThreatManager().GetThreatenedByMeList())
        {
            Creature* const owner = entry.second->GetOwner();
            if (owner && owner->IsAlive() && owner->GetMap() == map && owner->AI()
                && dynamic_cast<ScriptedCastTimeline const*>(owner->AI())
                && std::find(enemies.begin(), enemies.end(), owner) == enemies.end())
                enemies.push_back(owner);
        }
    }

    /// The casts a BossAI/WorldBossAI script's EventMap will start within \a horizonMs: each
    /// pending phase-active event of the creature's ScriptName with rows in `bot_boss_event_cast`, one
    /// prediction per cast call (the table's `site`). The alternative spells of one call (a member variable
    /// the script reassigns, a ternary, a difficulty pick) are cast one at a time, so one of them is kept: the
    /// one this creature cast most recently, else the lowest spell id. Only the kept spell holds the boss:
    /// `BossAI::UpdateAI` runs nothing while the boss is casting, so an event waits for the cast in progress
    /// (\a busyMs) and for the kept casts of the events due before it. The target kind maps through
    /// BossCastTarget. A spell with a learned per-cast damage on a player is predicted; else a positive spell
    /// or one with no hit-damage effect or periodic damage aura (a buff, a pure aura) is skipped. The learned
    /// damage covers a dummy spell whose script casts the damage as a second spell credited to it, which
    /// SpellInfo reads as positive (Echoing Maul 1242860).
    void CollectBossEventCasts(Creature* creature, EventMap const& events, uint32 busyMs, uint32 horizonMs,
        std::vector<PredictedCast>& out)
    {
        std::string const scriptName = creature->GetScriptName();
        if (scriptName.empty())
            return;
        // The events run one at a time in due order: a cast with a cast time holds the next one until it ends
        // (`BossAI::UpdateAI` returns while the boss is casting), so each event starts at the later of its own
        // due time and the end of the casts before it.
        uint32 freeAtMs = busyMs;
        for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
        {
            if (!events.IsPhaseActive(pending.Phase))
                continue;
            auto const* const casts = sBotHealPredict->BossEventCasts(scriptName, pending.Id);
            if (!casts)
                continue;
            uint32 const startMs = std::max<uint32>(uint32(pending.Due.count()), freeAtMs);
            // One alternative per cast call (site): the one this creature cast last, else the lowest spell id.
            struct Kept
            {
                BotHealPredict::BossCast const* Cast = nullptr;
                uint32 LastCastMs = 0;          // 0: not cast by this creature
            };
            std::vector<Kept> kept;
            for (BotHealPredict::BossCast const& boss : *casts)
            {
                uint32 const last = sBotHealPredict->LastCastMs(creature, boss.SpellId);
                auto const site = std::find_if(kept.begin(), kept.end(), [&boss](Kept const& k) { return k.Cast->Site == boss.Site; });
                if (site == kept.end())
                    kept.push_back({ &boss, last });
                else if (last > site->LastCastMs || (last == site->LastCastMs && boss.SpellId < site->Cast->SpellId))
                    *site = { &boss, last };
            }
            for (Kept const& keep : kept)
            {
                BotHealPredict::BossCast const& boss = *keep.Cast;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(boss.SpellId, creature->GetMap()->GetDifficultyID());
                if (!info)
                    continue;
                freeAtMs = std::max<uint32>(freeAtMs, startMs + info->CalcCastTime());
                AppendBossCast(creature, info, info, BossCastTarget(creature, boss.SpellId, boss.Target), pending.Id,
                    "boss_event", startMs, horizonMs, out);
            }
        }
    }

    /// The casts \a enemy's SmartAI timers will start within \a horizonMs (to the hit).
    /// SMART_EVENT_UPDATE_IC: the event's own timer (it only counts down while engaged); a due
    /// timer on a caster that is casting lands after the current cast and after the casts of the
    /// events due before it, unless the action interrupts it (SMARTCAST_INTERRUPT_PREVIOUS;
    /// `SmartScript::UpdateTimer` re-queues it otherwise), and after a school lockout on its spell.
    /// SMART_EVENT_HEALTH_PCT: the timer, or the time the caster's health drain (its own 5 s
    /// window) takes to reach the event's band, whichever is later. A stunned, silenced or pacified
    /// caster is skipped. Only SMART_ACTION_CAST events count.
    void CollectPredictedCasts(Unit* enemy, uint32 horizonMs, std::vector<PredictedCast>& out)
    {
        Creature* const creature = enemy->ToCreature();
        if (!creature || !creature->IsEngaged() || creature->IsInEvadeMode())
            return;
        if (creature->HasUnitState(UNIT_STATE_STUNNED) || creature->HasUnitFlag(UNIT_FLAG_PACIFIED))
            return;
        // The caster's own cast in progress: a due timer waits for it.
        uint32 busyMs = 0;
        for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell* const current = creature->GetCurrentSpell(type))
                if (current->getState() == SPELL_STATE_PREPARING || current->getState() == SPELL_STATE_CHANNELING)
                    busyMs = std::max<uint32>(busyMs, uint32(std::max<int32>(0, current->GetTimer())));

        CreatureAI* const creatureAI = creature->AI();
        // A script that declares its upcoming casts (ScriptedCastTimeline), beside the boss_event rows;
        // the boss_event casts come first, so a timeline count the casts hold is pushed back by them.
        std::vector<PredictedCast> eventCasts;
        bool boss = false;
        if (BossAI* const bossAI = dynamic_cast<BossAI*>(creatureAI))
        {
            CollectBossEventCasts(creature, bossAI->GetBossEvents(), busyMs, horizonMs, eventCasts);
            boss = true;
        }
        else if (WorldBossAI* const worldBossAI = dynamic_cast<WorldBossAI*>(creatureAI))
        {
            CollectBossEventCasts(creature, worldBossAI->GetBossEvents(), busyMs, horizonMs, eventCasts);
            boss = true;
        }
        ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(creatureAI);
        if (timeline)
            CollectScriptTimelineCasts(creature, *timeline, busyMs, horizonMs, eventCasts, out);
        out.insert(out.end(), eventCasts.begin(), eventCasts.end());
        if (boss || timeline)
            return;
        SmartAI* const ai = dynamic_cast<SmartAI*>(creatureAI);
        if (!ai)
            return;
        SmartScript* const script = ai->GetScript();

        std::vector<PredictedCast> timed;
        for (SmartScriptHolder const& e : script->GetEvents())
        {
            if (e.GetActionType() != SMART_ACTION_CAST || !e.action.cast.spell)
                continue;
            if (!script->IsEventPhaseActive(e.event.event_phase_mask))
                continue;
            if ((e.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE) && e.runOnce)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(e.action.cast.spell, creature->GetMap()->GetDifficultyID());
            if (!info)
                continue;
            // A silenced caster casts nothing of the silenced schools.
            if (creature->IsSilenced(info->GetSchoolMask()) && info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE)
                continue;

            PredictedCast cast;
            cast.EventId = e.event_id;
            cast.Info = info;
            switch (e.GetTargetType())
            {
                case SMART_TARGET_VICTIM:
                    cast.Target = PT_VICTIM;
                    break;
                case SMART_TARGET_HOSTILE_RANDOM:
                    cast.Target = PT_RANDOM;
                    cast.MaxDist = float(e.target.hostilRandom.maxDist);
                    break;
                case SMART_TARGET_HOSTILE_RANDOM_NOT_TOP:
                    cast.Target = PT_RANDOM_NOT_TOP;
                    cast.MaxDist = float(e.target.hostilRandom.maxDist);
                    break;
                default:
                    cast.Target = PT_AREA;
                    break;
            }
            cast.BandPct = e.event.minMaxRepeat.max;
            cast.Chance = e.event.event_chance && e.event.event_chance < 100 ? e.event.event_chance : 100;
            if (e.GetEventType() == SMART_EVENT_UPDATE_IC)
            {
                cast.Source = "update_ic";
                cast.DueMs = e.timer;
            }
            else if (e.GetEventType() == SMART_EVENT_HEALTH_PCT)
            {
                cast.Source = "health_pct";
                float const hpPct = creature->GetHealthPct();
                cast.HpPct = hpPct;
                uint32 const minPct = e.event.minMaxRepeat.min;
                uint32 const maxPct = e.event.minMaxRepeat.max;
                // `SmartScript::ProcessEvent` reads the health as a truncated integer percent.
                if (uint32(hpPct) < minPct)
                    continue;
                uint32 toBandMs = 0;
                if (uint32(hpPct) > maxPct)
                {
                    BotHealPredict::Window const window = sBotHealPredict->Read(creature->GetGUID());
                    if (!window.Damage || !window.CoveredMs)
                        continue;
                    float const drain = float(window.Damage) * 100.0f / float(std::max<uint64>(1, creature->GetMaxHealth()))
                        / std::max(1.0f, float(window.CoveredMs) / 1000.0f);
                    cast.DrainPctPerSec = drain;
                    if (drain <= 0.0f)
                        continue;
                    toBandMs = uint32((hpPct - float(maxPct + 1)) / drain * 1000.0f);
                }
                cast.DueMs = std::max(e.timer, toBandMs);
            }
            else
                continue;

            cast.InterruptsPrevious = (e.action.cast.castFlags & SMARTCAST_INTERRUPT_PREVIOUS) != 0;
            // An interrupt's school lockout fails the cast until it ends; `SmartScript::ProcessAction` then retries the
            // event when the lockout ends.
            if ((info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE) && !info->HasAttribute(SPELL_ATTR9_IGNORE_SCHOOL_LOCKOUT))
            {
                int64 const lockoutMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                    creature->GetSpellHistory()->GetRemainingSchoolLockout(info->GetSchoolMask())).count();
                if (lockoutMs > 0)
                    cast.DueMs = std::max(cast.DueMs, uint32(lockoutMs));
            }
            timed.push_back(cast);
        }

        // `SmartScript::UpdateTimer` holds a due cast event while the caster is casting (unless the action interrupts
        // the cast), so the events run one at a time in due order: each starts at the later of its own timer and the end
        // of the cast in progress and of the casts due before it.
        std::stable_sort(timed.begin(), timed.end(), [](PredictedCast const& a, PredictedCast const& b) { return a.DueMs < b.DueMs; });
        uint32 freeAtMs = busyMs;
        for (PredictedCast& cast : timed)
        {
            if (!cast.InterruptsPrevious)
                cast.DueMs = std::max(cast.DueMs, freeAtMs);
            uint32 const castMs = uint32(std::max<int32>(0, cast.Info->CalcCastTime()));
            if (castMs)
                freeAtMs = std::max(freeAtMs, cast.DueMs + castMs);
            cast.LandMs = cast.DueMs + castMs;
            if (cast.LandMs > horizonMs)
                continue;
            out.push_back(cast);
        }
    }

    // ---- The party enemy ability timeline's builder and readers ----------------------------

    bool IsPeriodicDamageEffect(SpellEffectInfo const& effect)
    {
        return effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH);
    }

    bool SpellHasAreaHit(Unit* caster, SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (IsAreaTarget(target) && effect.CalcRadius(caster, index).Max > 0.0f)
                    return true;
            }
        }
        return false;
    }

    // The kick danger of one spell from its effects alone (no spell list): 2 = it heals
    // (HEAL, HEAL_PCT, HEAL_MAX_HEALTH, a periodic heal or percent heal (OBS_MOD_HEALTH), a leech - HEALTH_LEECH and
    // PERIODIC_LEECH count as heals; one level of triggered spell), 3 = it puts a crowd-control aura on its target (stun, fear, confuse, polymorph,
    // charm, silence, pacify, root), 4 = anything else. Rank 1 (deadly) and the 4/5 split on damage are the
    // entry's. \a what names the effect that decided it.
    char const* HealEffectName(SpellInfo const* info, int depth)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_HEAL:             return "HEAL";
                case SPELL_EFFECT_HEAL_PCT:         return "HEAL_PCT";
                case SPELL_EFFECT_HEAL_MAX_HEALTH:  return "HEAL_MAX_HEALTH";
                case SPELL_EFFECT_HEALTH_LEECH:     return "HEALTH_LEECH";
                default: break;
            }
            if (effect.IsAura(SPELL_AURA_PERIODIC_HEAL))
                return "PERIODIC_HEAL";
            if (effect.IsAura(SPELL_AURA_OBS_MOD_HEALTH))
                return "OBS_MOD_HEALTH";
            if (effect.IsAura(SPELL_AURA_PERIODIC_LEECH))
                return "PERIODIC_LEECH";
            if (depth < 1 && effect.TriggerSpell
                && (effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    if (char const* const name = HealEffectName(triggered, depth + 1))
                        return name;
        }
        return nullptr;
    }

    // What a hostile spell does to the player it hits that takes control from it, from its effects, auras and
    // mechanics (no spell list): stun, disorient, fear, horror, polymorph, charm, sleep, incapacitate, silence,
    // pacify, root, slow (movement, melee, ranged or casting speed), knockback, pull, and a damage-over-time aura.
    // Returns the deciding name or nullptr.
    char const* ControlName(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsEffect(SPELL_EFFECT_KNOCK_BACK) || effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST))
                return "KNOCKBACK";
            if (effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS) || effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS_DEST))
                return "PULL";
            if (!effect.IsAura())
                continue;
            if (effect.IsAura(SPELL_AURA_MOD_STUN))      return "STUN";
            if (effect.IsAura(SPELL_AURA_MOD_FEAR) || effect.IsAura(SPELL_AURA_MOD_FEAR_2)) return "FEAR";
            if (effect.IsAura(SPELL_AURA_MOD_CONFUSE))   return "CONFUSE";
            if (effect.IsAura(SPELL_AURA_MOD_CHARM) || effect.IsAura(SPELL_AURA_AOE_CHARM)) return "CHARM";
            if (effect.IsAura(SPELL_AURA_MOD_SILENCE))   return "SILENCE";
            if (effect.IsAura(SPELL_AURA_MOD_PACIFY) || effect.IsAura(SPELL_AURA_MOD_PACIFY_SILENCE)) return "PACIFY";
            if (effect.IsAura(SPELL_AURA_MOD_ROOT) || effect.IsAura(SPELL_AURA_MOD_ROOT_2)) return "ROOT";
            if (effect.IsAura(SPELL_AURA_TRANSFORM) && (effect.Mechanic == MECHANIC_POLYMORPH || info->Mechanic == MECHANIC_POLYMORPH))
                return "POLYMORPH";
        }
        // A mechanic on a hostile spell that holds, disorients, frightens, sleeps or incapacitates.
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura() || info->IsPositiveEffect(uint8(effect.EffectIndex)))
                continue;
            for (uint32 const mechanic : { uint32(effect.Mechanic), uint32(info->Mechanic) })
                switch (mechanic)
                {
                    case MECHANIC_CHARM:        return "MECHANIC_CHARM";
                    case MECHANIC_DISORIENTED:  return "MECHANIC_DISORIENTED";
                    case MECHANIC_FEAR:         return "MECHANIC_FEAR";
                    case MECHANIC_HORROR:       return "MECHANIC_HORROR";
                    case MECHANIC_SLEEP:        return "MECHANIC_SLEEP";
                    case MECHANIC_KNOCKOUT:     return "MECHANIC_INCAPACITATE";
                    case MECHANIC_SAPPED:       return "MECHANIC_SAPPED";
                    case MECHANIC_POLYMORPH:    return "MECHANIC_POLYMORPH";
                    case MECHANIC_BANISH:       return "MECHANIC_BANISH";
                    case MECHANIC_SHACKLE:      return "MECHANIC_SHACKLE";
                    case MECHANIC_STUN:         return "MECHANIC_STUN";
                    case MECHANIC_FREEZE:       return "MECHANIC_FREEZE";
                    case MECHANIC_ROOT:         return "MECHANIC_ROOT";
                    case MECHANIC_SILENCE:      return "MECHANIC_SILENCE";
                    case MECHANIC_TURN:         return "MECHANIC_TURN";
                    default: break;
                }
        }
        // Slows: a negative speed or haste aura on a hostile spell (attack and cast slows count).
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura() || info->IsPositiveEffect(uint8(effect.EffectIndex)))
                continue;
            switch (effect.ApplyAuraName)
            {
                case SPELL_AURA_MOD_DECREASE_SPEED:
                case SPELL_AURA_MOD_SPELL_SLOW_NO_STACK:
                case SPELL_AURA_MOD_MELEE_SLOW_NO_STACK:
                case SPELL_AURA_MOD_MELEE_RANGED_CASTING_SLOW_NO_STACK:
                case SPELL_AURA_MOD_CASTING_SLOW_NO_STACK:
                case SPELL_AURA_MOD_RANGED_SLOW_NO_STACK:
                    return effect.ApplyAuraName == SPELL_AURA_MOD_DECREASE_SPEED ? "SLOW" : "SLOW_HASTE";
                case SPELL_AURA_MOD_INCREASE_SPEED:
                case SPELL_AURA_MOD_SPEED_NOT_STACK:
                    if (effect.CalcValueAsInt() < 0)
                        return "SLOW";
                    break;
                case SPELL_AURA_MOD_MELEE_HASTE:
                case SPELL_AURA_MOD_RANGED_HASTE:
                case SPELL_AURA_MOD_MELEE_RANGED_HASTE:
                case SPELL_AURA_MOD_CASTING_SPEED:
                    if (effect.CalcValueAsInt() < 0)
                        return "SLOW_HASTE";
                    break;
                default: break;
            }
        }
        // A damage-over-time aura on the player (a leech is a heal, ranked before this).
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE))          return "DOT:PERIODIC_DAMAGE";
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT))  return "DOT:PERIODIC_DAMAGE_PERCENT";
            if (effect.IsAura(SPELL_AURA_PERIODIC_LEECH))           return "DOT:PERIODIC_LEECH";
        }
        return nullptr;
    }

    // The danger rank of a spell on its own (2 heal, 3 crowd control, 4 otherwise) with the deciding effect.
    int SpellKickDanger(SpellInfo const* info, std::string& what)
    {
        if (char const* const heal = HealEffectName(info, 0))
        {
            what = std::string("heal:") + heal;
            return 2;
        }
        if (char const* const control = ControlName(info))
        {
            what = std::string("control:") + control;
            return 3;
        }
        what = "damage";
        return 4;
    }

    // An entry's danger rank (1 deadly, 2 heal, 3 crowd control, 4 damage on players, 5 the rest) and why.
    int EntryKickDanger(BotTimeline::Entry const& entry, SpellInfo const* info, std::string& reason)
    {
        if (entry.DeadlyIfUnkicked)
        {
            std::string names;
            for (BotTimeline::Target const& target : entry.Targets)
                if (target.DeadlyIfUnkicked)
                    names += (names.empty() ? "" : ",") + target.Name;
            reason = "deadly:" + names;
            return 1;
        }
        int const spellRank = SpellKickDanger(info, reason);
        if (spellRank < 4)
            return spellRank;
        for (BotTimeline::Target const& target : entry.Targets)
            if (target.HitDamage > 0.0f || target.Total > 0.0f)
            {
                reason = "damage";
                return 4;
            }
        reason = "other";
        return 5;
    }

    bool IsCastBarSource(BotTimeline::Entry const& entry)
    {
        return std::string_view(entry.Source) == "cast_bar";
    }

    /// One entry's damage on one member, the share landing within \a windowMs of a list that is \a ageMs old.
    /// \a periodic = 0: the direct hit alone, when it lands in the window.
    float TimelineDamageWithin(BotTimeline::Entry const& entry, BotTimeline::Target const& target, uint32 ageMs, uint32 windowMs, bool periodic)
    {
        auto const shift = [ageMs](uint32 value) { return value > ageMs ? value - ageMs : 0u; };
        if (!entry.SpellId)
        {
            if (!entry.InRange)
                return 0.0f;
            uint32 const next = shift(entry.DueMs);
            if (next > windowMs)
                return 0.0f;
            return target.HitDamage * float(1 + (windowMs - next) / std::max<uint32>(1, entry.IntervalMs));
        }
        if (!periodic)
            return shift(target.ImpactMs) <= windowMs ? target.HitDamage : 0.0f;
        if (target.Hits < 1.5f)
            return shift(target.ImpactMs) <= windowMs ? target.Total : 0.0f;
        uint32 const hits = uint32(std::lround(target.Hits));
        uint32 const interval = target.DurationMs / std::max<uint32>(1, hits);
        uint32 const first = shift(target.TickStartMs);
        if (first > windowMs)
            return 0.0f;
        uint32 const within = interval ? std::min<uint32>(hits, 1 + (windowMs - first) / interval) : hits;
        return target.Total * float(within) / float(hits);
    }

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

    /// The members one effect of \a healer's \a info reaches: the cast's unit target for a single-target effect, the
    /// members inside the radius of the centre for an area effect (capped by the spell's target cap) and the chain's
    /// jumps (`ChainTargets`, each within the radius of the one before) for a chain effect. Chain jumps come in
    /// order, so the caller scales each by `ChainAmplitude`.
    std::vector<Player*> ResolveHealTargets(Player* healer, SpellInfo const* info, SpellEffectInfo const& effect, Unit* explicitTarget,
        std::vector<Player*> const& members)
    {
        std::vector<Player*> out;
        bool const useB = effect.TargetB.GetTarget() != 0;
        SpellImplicitTargetInfo const& pick = useB ? effect.TargetB : effect.TargetA;
        if (!pick.GetTarget())
            return out;
        SpellTargetIndex const index = useB ? SpellTargetIndex::TargetB : SpellTargetIndex::TargetA;
        bool const fromCaster = pick.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER
            || (useB && effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER && !explicitTarget);
        Unit* const centre = fromCaster || !explicitTarget ? static_cast<Unit*>(healer) : explicitTarget;
        auto const isMember = [&](Unit* unit) -> Player*
        {
            for (Player* const member : members)
                if (member == unit)
                    return member;
            return nullptr;
        };
        switch (pick.GetSelectionCategory())
        {
            case TARGET_SELECT_CATEGORY_AREA:
            case TARGET_SELECT_CATEGORY_CONE:
            {
                float const radius = effect.CalcRadius(healer, index).Max;
                if (radius <= 0.0f)
                    return out;
                for (Player* const member : members)
                    if (centre->IsWithinDist(member, radius, true))
                        out.push_back(member);
                std::sort(out.begin(), out.end(), [centre, explicitTarget](Player* a, Player* b)
                {
                    if ((a == explicitTarget) != (b == explicitTarget))
                        return a == explicitTarget;
                    return centre->GetExactDistSq(a) < centre->GetExactDistSq(b);
                });
                if (info->MaxAffectedTargets && out.size() > info->MaxAffectedTargets)
                    out.resize(info->MaxAffectedTargets);
                return out;
            }
            default:
                break;
        }
        if (pick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY || effect.ChainTargets > 1)
        {
            {
                Player* current = isMember(explicitTarget);
                if (!current)
                    return out;
                float const radius = std::max(effect.CalcRadius(healer, index).Max, 0.0f);
                uint32 const count = uint32(std::max(1, effect.ChainTargets));
                out.push_back(current);
                while (out.size() < count)
                {
                    Player* next = nullptr;
                    float best = radius * radius;
                    for (Player* const member : members)
                    {
                        if (std::find(out.begin(), out.end(), member) != out.end())
                            continue;
                        float const distSq = current->GetExactDistSq(member);
                        if (distSq <= best)
                        {
                            best = distSq;
                            next = member;
                        }
                    }
                    if (!next)
                        break;
                    out.push_back(next);
                    current = next;
                }
                return out;
            }
        }
        if (fromCaster)
        {
            if (Player* const self = isMember(healer))
                out.push_back(self);
        }
        else if (Player* const target = isMember(explicitTarget))
            out.push_back(target);
        return out;
    }

    bool IsHealEffect(SpellEffectInfo const& effect)
    {
        return effect.IsEffect(SPELL_EFFECT_HEAL) || effect.IsEffect(SPELL_EFFECT_HEAL_PCT);
    }

    bool SpellHealsOrShields(SpellInfo const* info, uint32 depth = 0)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (IsHealEffect(effect) || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL || effect.ApplyAuraName == SPELL_AURA_SCHOOL_ABSORB)))
                return true;
            if (depth < 2 && effect.TriggerSpell
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE)
                    || (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    if (SpellHealsOrShields(triggered, depth + 1))
                        return true;
        }
        return false;
    }

    /// What \a info, cast by \a healer on \a explicitTarget and landing \a landMs from now (\a remainingMs of a channel
    /// or cast bar left), does for the party: every heal effect on the members it reaches (a chain jump scaled by the
    /// chain amplitude), the hot ticks and shield an applied aura holds inside \a horizonMs, and what a triggered spell
    /// or a periodic trigger (a channel's tick) does in turn. \a chance scales a proc's expected amount.
    void CollectHealEffects(Player* healer, SpellInfo const* info, Unit* explicitTarget, std::vector<Player*> const& members,
        uint32 landMs, uint32 remainingMs, bool channeled, uint32 horizonMs, float chance, uint32 depth, std::vector<HealHit>& out)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            bool const hot = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL;
            bool const shield = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_SCHOOL_ABSORB;
            bool const periodicTrigger = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL && effect.TriggerSpell;
            bool const trigger = effect.TriggerSpell && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE));
            if (periodicTrigger)
            {
                SpellInfo const* const triggered = depth < 2 ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr;
                if (!triggered || !SpellHealsOrShields(triggered, depth + 1))
                    continue;
                uint32 const period = std::max<uint32>(1, effect.ApplyAuraPeriod);
                uint32 const span = channeled ? remainingMs : uint32(std::max<int32>(0, info->GetMaxDuration()));
                for (uint32 tick = period; tick <= span && landMs + tick <= horizonMs; tick += period)
                    CollectHealEffects(healer, triggered, explicitTarget, members, landMs + tick, 0, false, horizonMs, chance, depth + 1, out);
                continue;
            }
            if (trigger)
            {
                if (SpellInfo const* const triggered = depth < 2 ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr)
                    if (SpellHealsOrShields(triggered, depth + 1))
                        CollectHealEffects(healer, triggered, explicitTarget, members, landMs, 0, false, horizonMs, chance, depth + 1, out);
                continue;
            }
            if (!IsHealEffect(effect) && !hot && !shield)
                continue;
            std::vector<Player*> const victims = ResolveHealTargets(healer, info, effect, explicitTarget, members);
            float const amplitude = effect.ChainAmplitude > 0.0f ? effect.ChainAmplitude : 1.0f;
            float scale = 1.0f;
            SpellImplicitTargetInfo const& chainPick = effect.TargetB.GetTarget() ? effect.TargetB : effect.TargetA;
            bool const chain = chainPick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY || (effect.ChainTargets > 1 && !chainPick.IsArea());
            for (Player* const victim : victims)
            {
                float amount;
                if (effect.IsEffect(SPELL_EFFECT_HEAL_PCT))
                    amount = float(victim->CountPctFromMaxHealth(float(effect.CalcValue(healer))));
                else
                {
                    int32 value = healer->SpellHealingBonusDone(victim, info, effect.CalcValue(healer), hot ? DOT : HEAL, effect);
                    value = victim->SpellHealingBonusTaken(healer, info, value, hot ? DOT : HEAL);
                    amount = float(std::max(0, value));
                }
                amount *= scale * chance;
                if (chain)
                    scale *= amplitude;
                if (amount <= 0.0f)
                    continue;
                if (hot)
                {
                    uint32 const period = std::max<uint32>(1, effect.ApplyAuraPeriod);
                    uint32 const duration = uint32(std::max<int32>(0, info->GetMaxDuration()));
                    uint32 ticks = 0;
                    for (uint32 tick = period; tick <= duration && landMs + tick <= horizonMs; tick += period)
                        ++ticks;
                    if (ticks)
                        out.push_back({ victim, amount * float(ticks), landMs + period, false, ticks, info->Id, period });
                }
                else
                    out.push_back({ victim, amount, landMs, shield, 1, info->Id, 0 });
            }
        }
        if (depth)
            return;
        // The talent-added heals: an aura on the healer that procs a heal off this spell's family, as the
        // proc system would fire it, at the proc's chance.
        for (AuraType const type : { SPELL_AURA_PROC_TRIGGER_SPELL, SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE })
            for (AuraEffect const* const auraEffect : healer->GetAuraEffectsByType(type))
            {
                SpellProcEntry const* const proc = sSpellMgr->GetSpellProcEntry(auraEffect->GetSpellInfo());
                if (!proc || !proc->SpellFamilyName || proc->SpellFamilyName != info->SpellFamilyName || !(proc->SpellFamilyMask & info->SpellFamilyFlags))
                    continue;
                if (!(proc->ProcFlags & (PROC_FLAG_DEAL_HELPFUL_SPELL | PROC_FLAG_DEAL_HELPFUL_ABILITY | PROC_FLAG_DEAL_HELPFUL_PERIODIC)))
                    continue;
                if (!auraEffect->GetSpellEffectInfo().TriggerSpell)
                    continue;
                SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(auraEffect->GetSpellEffectInfo().TriggerSpell, DIFFICULTY_NONE);
                if (!triggered || !SpellHealsOrShields(triggered))
                    continue;
                float const procChance = proc->Chance > 0.0f ? proc->Chance : float(auraEffect->GetSpellInfo()->ProcChance);
                float const factor = procChance > 0.0f ? std::min(procChance, 100.0f) / 100.0f : 1.0f;
                CollectHealEffects(healer, triggered, explicitTarget, members, landMs, 0, false, horizonMs, chance * factor, depth + 1, out);
            }
    }

    /// One party's list on one map: the enemy casts in progress and predicted, the melee streams, and each member's
    /// survival projection. Built on the thread of \a anchor's map.
    std::shared_ptr<BotTimeline::List> BuildTimeline(Group const* group, Player* anchor, ObjectGuid key, uint64 mapKey)
    {
        using TL = BotTimeline;
        Map* const map = anchor->GetMap();
        uint32 const now = GameTime::GetGameTimeMS();
        auto list = std::make_shared<TL::List>();
        list->Key = key;
        list->MapId = map->GetId();
        list->MapKey = mapKey;
        list->InstanceId = map->GetInstanceId();
        list->BuiltMs = now;
        bool const periodicCounting = sBotTimeline->PeriodicCounting();
        bool const predict = sBotHealPredict->IsIncomingEnabled();

        std::vector<Player*> members;
        if (group)
        {
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember->GetMap() == map && partyMember->IsAlive())
                        members.push_back(partyMember);
        }
        else if (anchor->IsAlive())
            members.push_back(anchor);

        // The farthest hit the list holds: the survival horizon and every look-ahead a reader asks.
        uint32 const horizonMs = std::max({ sBotTimeline->HorizonMs(), sBotHealPredict->GetPredictMs(),
            sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb), sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External),
            sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal) });
        list->HorizonMs = horizonMs;

        std::vector<Unit*> enemies;
        for (Player* const partyMember : members)
            for (Unit* attacker : partyMember->getAttackers())
                if (attacker && attacker->IsAlive() && attacker->GetMap() == map && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                    enemies.push_back(attacker);
        for (Player* const partyMember : members)
            AddTimelineCasters(partyMember, map, enemies);

        int8 interruptReady = -1;
        auto const partyInterruptReady = [&]() -> bool
        {
            if (interruptReady < 0)
            {
                interruptReady = 0;
                if (group)
                    for (GroupReference const& reference : group->GetMembers())
                    {
                        Player* const partyMember = reference.GetSource();
                        if (partyMember && partyMember->IsAlive() && partyMember->GetMap() == map
                            && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()) && sBotRotationMgr->InterruptKickReady(partyMember))
                        {
                            interruptReady = 1;
                            break;
                        }
                    }
            }
            return interruptReady == 1;
        };

        uint8 const difficulty = uint8(map->GetDifficultyID());

        // One enemy ability's damage on every member: the victim share, the direct hit and
        // the cast's whole damage with its periodic ticks and triggered hits.
        auto const fillTargets = [&](TL::Entry& entry, Unit* enemy, SpellInfo const* info, Spell* spell, uint32 landMs,
            int32 smartTarget, float maxDist, uint32 chance, uint32 channelRemainingMs)
        {
            bool const castTime = info->CalcCastTime() > 0;
            bool hasHit = false;
            uint32 periodMs = 0;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                hasHit = hasHit || IsHitDamageEffect(effect);
                if (IsPeriodicDamageEffect(effect))
                    periodMs = std::max<uint32>(periodMs, effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000);
            }
            entry.PeriodMs = periodMs;
            if (Creature const* const creature = enemy->ToCreature())
                entry.Boss = creature->IsDungeonBoss() || creature->isWorldBoss();
            if (!members.empty())
                entry.Interruptible = info->CanBeInterrupted(members.front(), enemy);
            bool const area = SpellHasAreaHit(enemy, info);
            for (Player* const member : members)
            {
                uint32 splitOver = 1, damageSplit = 1;
                float const share = IncomingShare(enemy, info, member, group,
                    spell ? spell->m_targets.GetUnitTargetGUID() : ObjectGuid::Empty,
                    spell && spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr, smartTarget, maxDist, splitOver, damageSplit);
                if (share <= 0.0f)
                    continue;
                TL::Target target;
                target.Member = member->GetGUID();
                target.Name = member->GetName();
                target.Share = share;
                target.SplitOver = splitOver;
                WorldLocation const* const dest = spell && spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr;
                target.ImpactMs = landMs + SpellHitDelayMs(enemy, info, member, dest);
                if (target.ImpactMs > horizonMs && !periodMs)
                    continue;
                bool learned = false;
                float const raw = EstimateHitDamage(enemy, info, member, spell, learned, false, damageSplit);
                float const factor = share * (chance < 100 ? float(chance) / 100.0f : 1.0f);
                target.Halved = predict && castTime && info->CanBeInterrupted(member, enemy) && partyInterruptReady();
                float const half = target.Halved ? 0.5f : 1.0f;
                target.HitDamage = raw * factor * half;
                target.Learned = learned;
                target.Total = target.HitDamage;
                target.Hits = 1.0f;
                target.TickStartMs = target.ImpactMs;

                float total = 0.0f, hits = 0.0f, duration = 0.0f;
                uint32 casts = 0;
                if (enemy->IsCreature() && sBotHealPredict->LearnedCast(enemy->GetEntry(), info->Id, difficulty, total, hits, duration, casts))
                {
                    if (channelRemainingMs && duration > 0.0f)
                    {
                        float const fraction = std::clamp(float(channelRemainingMs) / duration, 0.0f, 1.0f);
                        total *= fraction;
                        hits = std::max(1.0f, hits * fraction);
                        duration = float(channelRemainingMs);
                    }
                    target.Total = total * factor * half;
                    target.Hits = std::max(1.0f, hits);
                    target.DurationMs = uint32(duration);
                    target.LearnedCast = true;
                    uint32 const interval = uint32(duration / target.Hits);
                    target.TickStartMs = channelRemainingMs ? interval : target.ImpactMs + (hasHit ? 0 : interval);
                }
                else if (periodMs)
                {
                    float const levelScale = enemy->GetDamageMultiplierForTarget(member);
                    float periodicTotal = 0.0f;
                    uint32 ticks = 0;
                    for (SpellEffectInfo const& effect : info->GetEffects())
                    {
                        if (!IsPeriodicDamageEffect(effect))
                            continue;
                        uint32 const period = effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000;
                        int32 const durationMs = channelRemainingMs ? int32(channelRemainingMs) : info->GetDuration();
                        if (durationMs <= 0)
                            continue;
                        uint32 const count = std::max<uint32>(1, uint32(durationMs) / period);
                        int32 const base = int32(spell ? spell->CalculateDamage(effect, member) : effect.CalcValue(enemy, nullptr, member));
                        periodicTotal += float(enemy->SpellDamageBonusDone(member, info, base, DOT, effect, 1, spell)) * levelScale * float(count);
                        ticks = std::max(ticks, count);
                    }
                    target.Total = (raw + periodicTotal) * factor * half;
                    target.Hits = std::max(1.0f, float(ticks) + (raw > 0.0f ? 1.0f : 0.0f));
                    target.DurationMs = ticks * periodMs;
                    target.TickStartMs = channelRemainingMs ? periodMs : target.ImpactMs + (hasHit ? 0 : periodMs);
                }
                entry.Targets.push_back(std::move(target));
                entry.Interruptible = entry.Interruptible || entry.Targets.back().Halved || info->CanBeInterrupted(member, enemy);
            }
            entry.Shape = area ? TL::Shape::Area : periodMs ? TL::Shape::Periodic : TL::Shape::Single;
            if (!area && !periodMs)
                for (TL::Target const& target : entry.Targets)
                    if (target.Hits >= 1.5f)
                        entry.Shape = TL::Shape::MultiHit;
        };

        for (Unit* enemy : enemies)
        {
            // (a) A cast in progress.
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            {
                Spell* const spell = enemy->GetCurrentSpell(type);
                if (!spell)
                    continue;
                SpellState const state = spell->getState();
                if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                    continue;
                SpellInfo const* const info = spell->GetSpellInfo();
                uint32 const remaining = uint32(std::max<int32>(0, spell->GetTimer()));
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = info->Id;
                entry.SpellName = (*info->SpellName)[LOCALE_enUS];
                entry.Source = "cast_bar";
                entry.DueMs = 0;
                entry.LandMs = remaining;
                entry.Channeled = type == CURRENT_CHANNELED_SPELL;
                fillTargets(entry, enemy, info, spell, remaining, PT_CAST_BAR, 0.0f, 100, entry.Channeled ? remaining : 0);
                bool damaging = false;
                for (TL::Target const& target : entry.Targets)
                    damaging = damaging || target.HitDamage > 0.0f || target.Total > 0.0f;
                // A boss's dummy cast whose script casts the damage as a second spell credited to it (Echoing Maul
                // 1242860) carries no unit target and no damage effect, so the cast bar alone shares it with nobody:
                // the learned per-cast damage lands where the boss script's cast call aims (its
                // `bot_boss_event_cast` target kind).
                if (!damaging)
                    if (Creature* const creature = enemy->ToCreature())
                        if (!creature->GetScriptName().empty() && LearnedCastTotal(creature, info->Id) > 0.0f)
                        {
                            BotHealPredict::BossTarget kind;
                            if (sBotHealPredict->BossSpellTarget(creature->GetScriptName(), info->Id, kind))
                            {
                                int32 const target = BossCastTarget(creature, info->Id, kind);
                                if (target != -2)
                                {
                                    entry.Targets.clear();
                                    fillTargets(entry, enemy, info, spell, remaining, target, 0.0f, 100, entry.Channeled ? remaining : 0);
                                    for (TL::Target const& member : entry.Targets)
                                        damaging = damaging || member.HitDamage > 0.0f || member.Total > 0.0f;
                                }
                            }
                        }
                // An interruptible heal or crowd-control cast with no damage is an entry too, so
                // the kick assignment ranks it.
                std::string kickWhat;
                if (!damaging && sBotTimeline->KickAssign() && SpellKickDanger(info, kickWhat) <= 3 && info->CanBeInterrupted(anchor, enemy))
                {
                    entry.Interruptible = true;
                    damaging = true;
                }
                if (damaging)
                    list->Entries.push_back(std::move(entry));
            }

            // (c) The casts the enemy's scripts will start.
            if (predict)
            {
                std::vector<PredictedCast> predicted;
                CollectPredictedCasts(enemy, horizonMs, predicted);
                for (PredictedCast const& p : predicted)
                {
                    TL::Entry entry;
                    entry.Caster = enemy->GetGUID();
                    entry.CasterEntry = enemy->GetEntry();
                    entry.CasterName = enemy->GetName();
                    entry.SpellId = p.Info->Id;
                    entry.SpellName = (*p.Info->SpellName)[LOCALE_enUS];
                    entry.Source = p.Source;
                    entry.EventId = p.EventId;
                    entry.TargetKind = p.Target;
                    entry.MaxDist = p.MaxDist;
                    entry.HpPct = p.HpPct;
                    entry.BandPct = p.BandPct;
                    entry.DrainPctPerSec = p.DrainPctPerSec;
                    entry.Chance = p.Chance;
                    entry.DueMs = p.DueMs;
                    entry.LandMs = p.LandMs;
                    fillTargets(entry, enemy, p.Info, nullptr, p.LandMs, p.Target, p.MaxDist, p.Chance, 0);
                    list->Entries.push_back(std::move(entry));
                }
            }

            // (b) The melee swing stream on a member.
            Unit* const victim = enemy->GetVictim();
            Player* victimMember = nullptr;
            for (Player* const member : members)
                if (member == victim)
                    victimMember = member;
            uint32 swingDelayMs = 0;
            if (victimMember && enemy->IsEngaged() && MeleeSwingDelayMs(enemy, swingDelayMs))
            {
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = 0;
                entry.SpellName = "melee";
                entry.Source = "melee";
                entry.DueMs = swingDelayMs;
                entry.LandMs = entry.DueMs;
                entry.IntervalMs = std::max<uint32>(1, enemy->GetBaseAttackTime(BASE_ATTACK));
                entry.InRange = enemy->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && enemy->IsWithinMeleeRange(victimMember);
                float const levelScale = enemy->GetDamageMultiplierForTarget(victimMember);
                float const average = (float(*enemy->m_unitData->MinDamage) + float(*enemy->m_unitData->MaxDamage)) / 2.0f * levelScale;
                uint32 const reduced = Unit::IsDamageReducedByArmor(SPELL_SCHOOL_MASK_NORMAL)
                    ? Unit::CalcArmorReducedDamage(enemy, victimMember, uint32(std::max(0.0f, average)), nullptr, BASE_ATTACK)
                    : uint32(std::max(0.0f, average));
                TL::Target target;
                target.Member = victimMember->GetGUID();
                target.Name = victimMember->GetName();
                target.Share = 1.0f;
                target.ImpactMs = entry.DueMs;
                target.TickStartMs = entry.DueMs;
                target.HitDamage = float(reduced);
                float total = 0.0f, hits = 0.0f, duration = 0.0f;
                uint32 casts = 0;
                if (periodicCounting && enemy->IsCreature() && sBotHealPredict->LearnedCast(enemy->GetEntry(), 0, difficulty, total, hits, duration, casts))
                {
                    target.HitDamage = total;
                    target.LearnedCast = true;
                }
                // Every swing is not a landed hit: the learned share of landed swings for this creature and victim role.
                if (enemy->IsCreature())
                    target.HitDamage *= sBotHealPredict->LandedShare(enemy->GetEntry(), difficulty, sBotLfgMgr->IsPartyTank(victimMember));
                target.Total = target.HitDamage;
                entry.Targets.push_back(std::move(target));
                list->Entries.push_back(std::move(entry));
            }
        }

        // The survival projection of every member over the horizon.
        uint32 const survivalMs = sBotTimeline->HorizonMs();
        uint32 const windowMs = sBotTimeline->HealWindowMs();
        // A healer counts for a member while it is alive, inside its heal reach (`HealRange`), in line of sight, not
        // refused by a targeting-interference aura, and holds 10% mana.
        auto const canHeal = [](Player* healer, Player* member)
        {
            if (!healer->IsAlive() || !healer->IsWithinDistInMap(member, sBotRotationMgr->HealRange(healer)) || !healer->IsWithinLOSInMap(member)
                || InterferenceRefuses(healer, member))
                return false;
            int32 const maxMana = healer->GetMaxPower(POWER_MANA);
            return !maxMana || healer->GetPower(POWER_MANA) * 10 >= int32(maxMana);
        };

        // (a) Each party healer's heal cast in progress: the members it reaches and what it lands on each.
        struct CastHit { Player* Healer; HealHit Hit; SpellInfo const* Cast; };
        std::vector<CastHit> castHits;
        std::map<ObjectGuid, uint32> healerLandMs;      // the land time of each healer's heal cast in progress
        for (Player* const healer : members)
        {
            if (!sBotRotationMgr->IsPartyHealer(healer))
                continue;
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            {
                Spell* const spell = healer->GetCurrentSpell(type);
                if (!spell)
                    continue;
                SpellState const state = spell->getState();
                if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                    continue;
                SpellInfo const* const info = spell->GetSpellInfo();
                if (!SpellHealsOrShields(info))
                    continue;
                uint32 const remaining = uint32(std::max<int32>(0, spell->GetTimer()));
                bool const channeled = type == CURRENT_CHANNELED_SPELL;
                uint32& landMs = healerLandMs[healer->GetGUID()];
                landMs = std::max(landMs, remaining);
                std::vector<HealHit> hits;
                CollectHealEffects(healer, info, spell->m_targets.GetUnitTarget(), members, channeled ? 0 : remaining, remaining, channeled,
                    survivalMs, 1.0f, 0, hits);
                for (HealHit const& hit : hits)
                    if (canHeal(healer, hit.Member))
                        castHits.push_back({ healer, hit, info });
            }
        }

        for (Player* const member : members)
        {
            TL::Member projection;
            projection.Guid = member->GetGUID();
            projection.Name = member->GetName();
            projection.Health = member->GetHealth();
            projection.MaxHealth = std::max<uint64>(1, member->GetMaxHealth());

            // The damage landing on the member, hit by hit at its land time.
            using Ev = TL::PathEvent;   // Kind: 0 damage, 1 heal, 2 shield
            std::vector<Ev> events;
            for (uint32 i = 0; i < list->Entries.size(); ++i)
            {
                TL::Entry const& entry = list->Entries[i];
                for (uint32 t = 0; t < entry.Targets.size(); ++t)
                {
                    TL::Target const& target = entry.Targets[t];
                    if (target.Member != member->GetGUID())
                        continue;
                    if (!entry.SpellId)
                    {
                        if (!entry.InRange || target.HitDamage <= 0.0f)
                            continue;
                        for (uint32 at = entry.DueMs; at <= survivalMs; at += std::max<uint32>(1, entry.IntervalMs))
                            events.push_back({ at, 0, target.HitDamage, int32(i), t });
                    }
                    else if (!periodicCounting)
                    {
                        if (target.ImpactMs <= survivalMs && target.HitDamage > 0.0f)
                            events.push_back({ target.ImpactMs, 0, target.HitDamage, int32(i), t });
                    }
                    else if (target.Hits < 1.5f)
                    {
                        if (target.ImpactMs <= survivalMs && target.Total > 0.0f)
                            events.push_back({ target.ImpactMs, 0, target.Total, int32(i), t });
                    }
                    else
                    {
                        uint32 const hits = uint32(std::lround(target.Hits));
                        uint32 const interval = target.DurationMs / std::max<uint32>(1, hits);
                        for (uint32 k = 0; k < hits; ++k)
                        {
                            uint32 const at = target.TickStartMs + k * interval;
                            if (at <= survivalMs && target.Total > 0.0f)
                                events.push_back({ at, 0, target.Total / float(hits), int32(i), t });
                        }
                    }
                }
            }

            auto const addPart = [&](char const* kind, std::string const& healer, uint32 spell, std::string const& name, float amount, uint32 at, uint32 ticks)
            {
                TL::HealPart part;
                part.Kind = kind;
                part.Healer = healer;
                part.SpellId = spell;
                part.SpellName = name;
                part.Amount = amount;
                part.AtMs = at;
                part.Ticks = ticks;
                projection.Healing += amount;
                projection.Parts.push_back(std::move(part));
            };
            std::vector<ObjectGuid> healersCounted;
            auto const countHealer = [&](Player* healer)
            {
                if (std::find(healersCounted.begin(), healersCounted.end(), healer->GetGUID()) == healersCounted.end())
                    healersCounted.push_back(healer->GetGUID());
            };

            // (a) casts in progress that reach the member
            for (CastHit const& castHit : castHits)
            {
                if (castHit.Hit.Member != member)
                    continue;
                std::string name = (*castHit.Cast->SpellName)[LOCALE_enUS];
                if (castHit.Hit.HealSpell != castHit.Cast->Id)
                    name += Trinity::StringFormat(" via {}", castHit.Hit.HealSpell);
                addPart(castHit.Hit.Shield ? "shield" : "cast", castHit.Healer->GetName(), castHit.Cast->Id, name, castHit.Hit.Amount, castHit.Hit.AtMs, castHit.Hit.Ticks);
                countHealer(castHit.Healer);
                if (castHit.Hit.Shield)
                    events.push_back({ castHit.Hit.AtMs, 2, castHit.Hit.Amount, -1, 0 });
                else
                    for (uint32 k = 0; k < castHit.Hit.Ticks; ++k)
                        events.push_back({ castHit.Hit.AtMs + k * castHit.Hit.PeriodMs, 1, castHit.Hit.Amount / float(castHit.Hit.Ticks), -1, 0 });
            }

            // (b) hot ticks and absorb shields already on the member
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(SPELL_AURA_PERIODIC_HEAL))
            {
                Player* caster = nullptr;
                for (Player* const candidate : members)
                    if (candidate->GetGUID() == auraEffect->GetCasterGUID())
                        caster = candidate;
                int32 const period = auraEffect->GetPeriod();
                if (!caster || period <= 0)
                    continue;
                int32 const duration = auraEffect->GetBase()->GetDuration();
                int32 value = caster->SpellHealingBonusDone(member, auraEffect->GetSpellInfo(), auraEffect->GetAmountAsInt(), DOT,
                    auraEffect->GetSpellEffectInfo(), auraEffect->GetBase()->GetStackAmount(), nullptr, auraEffect);
                value = member->SpellHealingBonusTaken(caster, auraEffect->GetSpellInfo(), value, DOT);
                if (value <= 0)
                    continue;
                uint32 ticks = 0, first = 0;
                for (int32 at = std::max(1, auraEffect->GetPeriodicTimer()); at <= int32(survivalMs) && (duration < 0 || at <= duration); at += period)
                {
                    if (!ticks)
                        first = uint32(at);
                    events.push_back({ uint32(at), 1, float(value), -1, 0 });
                    ++ticks;
                }
                if (ticks)
                    addPart("hot", caster->GetName(), auraEffect->GetId(), (*auraEffect->GetSpellInfo()->SpellName)[LOCALE_enUS], float(value) * float(ticks), first, ticks);
            }
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            {
                if (auraEffect->GetAmount() <= 0)
                    continue;
                Unit* const caster = auraEffect->GetCaster();
                addPart("shield", caster ? caster->GetName() : std::string("?"), auraEffect->GetId(), (*auraEffect->GetSpellInfo()->SpellName)[LOCALE_enUS],
                    float(auraEffect->GetAmount()), 0, 1);
                events.push_back({ 0, 2, float(auraEffect->GetAmount()), -1, 0 });
            }

            // (c) the member's measured healing from the party's healers, over the window, for the rest of the horizon
            for (Player* const healer : members)
            {
                if (!sBotRotationMgr->IsPartyHealer(healer) || !canHeal(healer, member))
                    continue;
                uint64 amount = 0;
                if (!sBotTimeline->MeasuredHealing(healer->GetGUID(), member->GetGUID(), now, windowMs, amount))
                    continue;
                float const perMs = float(amount) / float(windowMs);
                constexpr uint32 STEP_MS = 250;
                // From the land time of the healer's own cast in progress (0 when it is not casting).
                auto const landItr = healerLandMs.find(healer->GetGUID());
                uint32 const fromMs = landItr != healerLandMs.end() ? landItr->second : 0;
                for (uint32 at = std::max(STEP_MS, (fromMs + STEP_MS - 1) / STEP_MS * STEP_MS); at <= survivalMs; at += STEP_MS)
                    events.push_back({ at, 1, perMs * float(STEP_MS), -1, 0 });
                addPart("measured", healer->GetName(), 0, "", perMs * float(survivalMs > fromMs ? survivalMs - fromMs : 0), fromMs, 1);
                countHealer(healer);
            }
            projection.Healers = uint32(healersCounted.size());
            for (char const* kind : { "cast", "hot", "shield", "measured" })
                for (TL::HealPart const& part : projection.Parts)
                    if (std::string_view(part.Kind) == kind)
                    {
                        projection.HealSource += projection.HealSource.empty() ? "" : "+";
                        projection.HealSource += kind;
                        break;
                    }
            if (projection.HealSource.empty())
                projection.HealSource = "none";

            // The path in time order: damage at each hit's land time, healing at its land/tick time, health capped at
            // the maximum at every step, shields absorbing before health.
            std::stable_sort(events.begin(), events.end(), [](Ev const& a, Ev const& b) { return a.Ms != b.Ms ? a.Ms < b.Ms : a.Kind == 0 && b.Kind != 0; });
            projection.Events = events;
            float const maxHealth = float(projection.MaxHealth);
            float const floorAbs = maxHealth * float(sBotTimeline->DeadlyFloorPct()) / 100.0f;
            // One walk of the path; \a unhalve doubles the halved damage of that entry (the
            // entry as it lands when its kick is not made), -1 walks the list as it is.
            struct Walk { float Health = 0.0f, Lowest = 0.0f, Damage = 0.0f; int32 Crossing = -1; uint32 CrossingTarget = 0; };
            auto const walk = [&](int32 unhalve)
            {
                Walk w;
                w.Health = float(projection.Health);
                w.Lowest = w.Health;
                float shield = 0.0f;
                for (Ev const& ev : events)
                {
                    if (ev.Kind == 2)
                        shield += ev.Amount;
                    else if (ev.Kind == 1)
                        w.Health = std::min(maxHealth, w.Health + ev.Amount);
                    else
                    {
                        float amount = ev.Amount;
                        if (ev.Entry == unhalve && list->Entries[uint32(ev.Entry)].Targets[ev.TargetIndex].Halved)
                            amount *= 2.0f;
                        w.Damage += amount;
                        float const absorbed = std::min(shield, amount);
                        shield -= absorbed;
                        w.Health -= amount - absorbed;
                        w.Lowest = std::min(w.Lowest, w.Health);
                        if (w.Crossing < 0 && w.Health < floorAbs)
                        {
                            w.Crossing = ev.Entry;
                            w.CrossingTarget = ev.TargetIndex;
                        }
                        if (w.Health <= 0.0f)
                            break;
                    }
                }
                return w;
            };
            Walk const base = walk(-1);
            projection.DamageWithinHorizon = base.Damage;
            projection.ProjectionPct = base.Health * 100.0f / maxHealth;
            projection.LowestPct = base.Lowest * 100.0f / maxHealth;
            projection.Deadly = base.Lowest < floorAbs && projection.Health > 0;
            if (projection.Deadly && base.Crossing >= 0)
            {
                projection.Drivers.push_back(uint32(base.Crossing));
                list->Entries[uint32(base.Crossing)].Targets[base.CrossingTarget].Deadly = true;
                list->Entries[uint32(base.Crossing)].Deadly = true;
            }
            // Deadly if unkicked: an entry with halved damage on this member, walked at its full damage.
            for (uint32 i = 0; i < list->Entries.size(); ++i)
            {
                TL::Entry& entry = list->Entries[i];
                for (uint32 t = 0; t < entry.Targets.size(); ++t)
                {
                    TL::Target& target = entry.Targets[t];
                    if (target.Member != member->GetGUID() || projection.Health == 0)
                        continue;
                    if (!target.Halved)
                    {
                        if (target.Deadly)
                            target.DeadlyIfUnkicked = entry.DeadlyIfUnkicked = true;
                        continue;
                    }
                    Walk const full = walk(int32(i));
                    if (full.Lowest < floorAbs && (!projection.Deadly || full.Crossing == int32(i)))
                        target.DeadlyIfUnkicked = entry.DeadlyIfUnkicked = true;
                }
            }
            list->Members.push_back(std::move(projection));
        }
        // The kick danger rank of each interruptible entry and why (`.bots timeline`, the kick assignment).
        for (TL::Entry& entry : list->Entries)
            if (entry.Interruptible && entry.SpellId)
                if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, map->GetDifficultyID()))
                    entry.KickRank = uint8(EntryKickDanger(entry, info, entry.KickReason));
        // What the party's members really did against the casts that read the projection (the follow-ups).
        for (Player* const member : members)
            sBotTimeline->Observe(member->GetGUID(), member->GetHealthPct(), true, now);
        if (group)
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember->GetMap() == map && !partyMember->IsAlive())
                        sBotTimeline->Observe(partyMember->GetGUID(), 0.0f, false, now);
        return list;
    }

    /// The fresh list of \a member's party on its map, built by the first reader of a refresh period.
    BotTimeline::ListPtr AcquireTimeline(Unit* member)
    {
        Player* const memberPlayer = member->ToPlayer();
        if (!memberPlayer || !member->GetMap())
            return nullptr;
        Group const* const group = memberPlayer->GetGroup();
        ObjectGuid const key = group ? group->GetGUID() : memberPlayer->GetGUID();
        uint64 const mapKey = (uint64(member->GetMap()->GetInstanceId()) << 32) | member->GetMap()->GetId();
        uint32 const now = GameTime::GetGameTimeMS();
        if (BotTimeline::ListPtr fresh = sBotTimeline->Fresh(key, mapKey, now))
            return fresh;
        std::shared_ptr<BotTimeline::List> list = BuildTimeline(group, memberPlayer, key, mapKey);
        sBotTimeline->Publish(list);
        return list;
    }
}

float BotRotationMgr::IncomingCastPct(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
    uint32 sumWithinMs) const
{
    if (!member || !member->IsAlive())
        return 0.0f;
    if (!sBotTimeline->IsEnabled() || !member->IsPlayer())
        return IncomingCastPctLegacy(bot, member, horizonMs, out, sumWithinMs);

    // Every reader of a refresh period reads the party's one list.
    BotTimeline::ListPtr const list = AcquireTimeline(member);
    if (!list)
        return IncomingCastPctLegacy(bot, member, horizonMs, out, sumWithinMs);
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    bool const predict = sBotHealPredict->IsIncomingEnabled();
    bool const periodic = sBotTimeline->PeriodicCounting();
    uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
    Group const* const group = member->ToPlayer()->GetGroup();
    bool const logPredictions = bot && predict && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

    float total = 0.0f;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.SpellId)
            continue;
        bool const castBar = IsCastBarSource(entry);
        if (!castBar)
        {
            if (!predict)
                continue;
            if (logPredictions)
                if (Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster))
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, caster->GetMap()->GetDifficultyID()))
                        LogPredictedCast(bot, caster, info->Id, entry.Source, entry.EventId, entry.TargetKind,
                            entry.DueMs > age ? entry.DueMs - age : 0, entry.LandMs > age ? entry.LandMs - age : 0, entry.HpPct, entry.BandPct,
                            entry.DrainPctPerSec, group, entry.MaxDist);
        }
        BotTimeline::Target const* target = nullptr;
        for (BotTimeline::Target const& candidate : entry.Targets)
            if (candidate.Member == member->GetGUID())
                target = &candidate;
        if (!target)
            continue;
        uint32 const hitMs = target->ImpactMs > age ? target->ImpactMs - age : 0;
        uint32 const sumMs = std::min(sumWithinMs, horizonMs);
        float const listDamage = TimelineDamageWithin(entry, *target, age, horizonMs, periodic);
        // A direct hit is listed while it lands within the horizon.
        if (!periodic && hitMs > horizonMs)
            continue;
        if (periodic && listDamage <= 0.0f && hitMs > horizonMs)
            continue;
        if (castBar && listDamage <= 0.0f)
            continue;
        float const sumDamage = TimelineDamageWithin(entry, *target, age, sumMs, periodic);
        total += sumDamage * 100.0f / maxHealth;
        if (out)
        {
            HealProjection::Cast cast;
            cast.SpellId = entry.SpellId;
            cast.Caster = entry.CasterName;
            cast.Pct = listDamage * 100.0f / maxHealth;
            cast.InSeconds = float(castBar ? (entry.LandMs > age ? entry.LandMs - age : 0) : (entry.DueMs > age ? entry.DueMs - age : 0)) / 1000.0f;
            cast.LandsInSeconds = float(hitMs) / 1000.0f;
            cast.Source = castBar ? nullptr : entry.Source;
            cast.SplitOver = target->SplitOver;
            cast.Learned = target->Learned;
            cast.Halved = target->Halved;
            out->push_back(std::move(cast));
        }
    }
    return total;
}

float BotRotationMgr::IncomingCastPctLegacy(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
    uint32 sumWithinMs) const
{
    if (!member || !member->IsAlive())
        return 0.0f;
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    bool const predict = sBotHealPredict->IsIncomingEnabled();

    // The enemy set: every party member's attackers (the member's own when it has no party).
    std::vector<Unit*> enemies;
    auto const addAttackers = [&](Unit const* unit)
    {
        for (Unit* attacker : unit->getAttackers())
            if (attacker && attacker->IsAlive() && attacker->GetMap() == member->GetMap()
                && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                enemies.push_back(attacker);
        AddTimelineCasters(unit, member->GetMap(), enemies);
    };
    Player const* const memberPlayer = member->ToPlayer();
    Group const* const group = memberPlayer ? memberPlayer->GetGroup() : (bot ? bot->GetGroup() : nullptr);
    if (group)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const partyMember = reference.GetSource())
                if (partyMember->GetMap() == member->GetMap())
                    addAttackers(partyMember);
    }
    else
        addAttackers(member);

    // An interruptible cast is expected at half its damage while a party bot has an
    // interrupt ready. Asked at most once per call.
    int8 interruptReady = -1;
    auto const partyInterruptReady = [&]() -> bool
    {
        if (interruptReady < 0)
        {
            interruptReady = 0;
            if (group)
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const partyMember = reference.GetSource();
                    if (partyMember && partyMember->IsAlive() && partyMember->GetMap() == member->GetMap()
                        && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()) && InterruptKickReady(partyMember))
                    {
                        interruptReady = 1;
                        break;
                    }
                }
        }
        return interruptReady == 1;
    };
    auto const halve = [&](Unit* caster, SpellInfo const* info) -> bool
    {
        return predict && info->CalcCastTime() > 0 && info->CanBeInterrupted(member, caster) && partyInterruptReady();
    };

    float total = 0.0f;
    for (Unit* enemy : enemies)
    {
        // (a) A cast in progress that lands on the member within the horizon.
        for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = enemy->GetCurrentSpell(type);
            if (!spell)
                continue;
            SpellState const state = spell->getState();
            if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                continue;
            int32 const remainingMs = std::max<int32>(0, spell->GetTimer());
            SpellInfo const* const info = spell->GetSpellInfo();
            WorldLocation const* const dest = spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr;
            // The hit on the member is the cast's end plus the missile's flight to it.
            uint32 const hitMs = uint32(remainingMs) + SpellHitDelayMs(enemy, info, member, dest);
            if (hitMs > horizonMs)
                continue;
            uint32 splitOver = 1, damageSplit = 1;
            float const share = IncomingShare(enemy, info, member, group, spell->m_targets.GetUnitTargetGUID(), dest, -1, 0.0f, splitOver, damageSplit);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float damage = EstimateHitDamage(enemy, info, member, spell, learned, false, damageSplit) * share;
            bool const halved = halve(enemy, info);
            if (halved)
                damage *= 0.5f;
            if (damage <= 0.0f)
                continue;

            float const pct = damage * 100.0f / maxHealth;
            if (hitMs <= sumWithinMs)
                total += pct;
            if (out)
            {
                HealProjection::Cast cast;
                cast.SpellId = info->Id;
                cast.Caster = enemy->GetName();
                cast.Pct = pct;
                cast.InSeconds = float(remainingMs) / 1000.0f;
                cast.LandsInSeconds = float(hitMs) / 1000.0f;
                cast.Learned = learned;
                cast.Halved = halved;
                out->push_back(std::move(cast));
            }
        }

        // (c) The casts the enemy's SmartAI timers will start, landing within the horizon.
        if (!predict)
            continue;
        std::vector<PredictedCast> predicted;
        CollectPredictedCasts(enemy, horizonMs, predicted);
        for (PredictedCast const& p : predicted)
        {
            uint32 splitOver = 1, damageSplit = 1;
            float const share = IncomingShare(enemy, p.Info, member, group, ObjectGuid::Empty, nullptr, p.Target, p.MaxDist, splitOver, damageSplit);
            if (bot && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false))
                LogPredictedCast(bot, enemy, p.Info->Id, p.Source, p.EventId, p.Target, p.DueMs, p.LandMs,
                    p.HpPct, p.BandPct, p.DrainPctPerSec, group, p.MaxDist);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float damage = EstimateHitDamage(enemy, p.Info, member, nullptr, learned, false, damageSplit) * share;
            if (p.Chance < 100)
                damage *= float(p.Chance) / 100.0f;
            bool const halved = halve(enemy, p.Info);
            if (halved)
                damage *= 0.5f;
            float const pct = damage * 100.0f / maxHealth;
            uint32 const hitMs = p.LandMs + SpellHitDelayMs(enemy, p.Info, member, nullptr);
            if (hitMs > horizonMs)
                continue;
            if (hitMs <= sumWithinMs)
                total += pct;
            if (out)
            {
                HealProjection::Cast cast;
                cast.SpellId = p.Info->Id;
                cast.Caster = enemy->GetName();
                cast.Pct = pct;
                cast.InSeconds = float(p.DueMs) / 1000.0f;
                cast.LandsInSeconds = float(hitMs) / 1000.0f;
                cast.Source = p.Source;
                cast.SplitOver = splitOver;
                cast.Learned = learned;
                cast.Halved = halved;
                out->push_back(std::move(cast));
            }
        }
    }
    return total;
}

void BotRotationMgr::LogPredictedCast(Player const* bot, Unit* caster, uint32 spellId, char const* source, uint32 eventId,
    int32 smartTarget, uint32 dueMs, uint32 landMs, float hpPct, uint32 bandPct, float drainPctPerSec, Group const* group,
    float maxDist) const
{
    // One line per prediction: the caster, its event and the second the cast is due.
    uint32 const nowMs = GameTime::GetGameTimeMS();
    uint64 const key = (uint64(caster->GetGUID().GetCounter()) << 24) ^ (uint64(eventId) << 16) ^ uint64((nowMs + dueMs) / 1000)
        ^ (uint64(spellId) << 40);
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        auto& logged = _predictLogged[bot->GetGUID()];
        // Forget the predictions older than a minute.
        if (logged.size() > 64)
            std::erase_if(logged, [nowMs](auto const& entry) { return nowMs - entry.second > 60000; });
        if (!logged.emplace(key, nowMs).second)
            return;
    }

    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID());
    std::string victims;
    uint32 count = 0;
    uint32 hitMs = 0;   // the first victim's hit when the missile's flight puts it after the cast's end
    float const maxHealthScale = 100.0f;
    if (group && info)
    {
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const partyMember = reference.GetSource();
            if (!partyMember || !partyMember->IsAlive() || partyMember->GetMap() != caster->GetMap())
                continue;
            uint32 splitOver = 1, damageSplit = 1;
            float const share = IncomingShare(caster, info, partyMember, group, ObjectGuid::Empty, nullptr, smartTarget, maxDist, splitOver, damageSplit);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float const damage = EstimateHitDamage(caster, info, partyMember, nullptr, learned, false, damageSplit) * share;
            // The absolute amounts behind the percentage: the learned store's average and hit count,
            // and the SpellInfo estimate (the store skipped), both before the victim share.
            float average = 0.0f;
            uint32 hits = 0;
            bool const seen = caster->IsCreature() && sBotHealPredict->Learned(caster->GetEntry(), spellId,
                uint8(caster->GetMap()->GetDifficultyID()), average, hits);
            bool unused = false;
            float const estimate = EstimateHitDamage(caster, info, partyMember, nullptr, unused, true, damageSplit);
            victims += Trinity::StringFormat("{}'{}' {:.1f}%{} [damage {:.0f}; store {}; SpellInfo estimate {:.0f}]",
                victims.empty() ? "" : ", ", partyMember->GetName(),
                damage * maxHealthScale / float(std::max<uint64>(1, partyMember->GetMaxHealth())), learned ? " learned" : "",
                damage, seen ? Trinity::StringFormat("avg {:.0f} over {} hits", average, hits) : std::string("empty"), estimate * share);
            uint32 const delayMs = SpellHitDelayMs(caster, info, partyMember, nullptr);
            if (delayMs)
            {
                victims += Trinity::StringFormat(" [hit_ms {}; distance {:.1f}]", landMs + delayMs, caster->GetDistance(partyMember));
                if (!hitMs)
                    hitMs = landMs + delayMs;
            }
            ++count;
        }
    }
    char const* const how = smartTarget == PT_VICTIM ? "victim"
        : smartTarget == PT_RANDOM ? "random hostile"
        : smartTarget == PT_RANDOM_NOT_TOP ? "random hostile not top"
        : "area";
    BotEvent ev("Combat", "heal", "enemy_timer");
    ev.Bot(bot).Str("caster", caster->GetName()).UInt("entry", caster->GetEntry()).Str("source", source).UInt("event", eventId)
        .UInt("spell", spellId).UInt("cast_ms", dueMs).UInt("land_ms", landMs).Str("target_kind", how).UInt("game_ms", GameTime::GetGameTimeMS());
    if (hitMs)
        ev.UInt("hit_ms", hitMs);
    if (std::string_view(source) == "health_pct")
        ev.Real("health_pct", hpPct).UInt("band_pct", bandPct).Real("drain_pct_per_sec", drainPctPerSec);
    if (count > 1 && (smartTarget == PT_RANDOM || smartTarget == PT_RANDOM_NOT_TOP))
        ev.UInt("split_over", count);
    ev.UInt("victim_count", count).Str("victims", victims.empty() ? std::string("nobody in the party") : victims).Emit();
}

float BotRotationMgr::ProjectedHealthPct(Player const* bot, Unit* member, HealProjection* out) const
{
    float const nowPct = member ? member->GetHealthPct() : 0.0f;
    if (out)
    {
        *out = HealProjection();
        out->NowPct = nowPct;
        out->ProjectedPct = nowPct;
    }
    if (!member || !member->IsAlive() || !sBotHealPredict->IsEnabled())
        return nowPct;

    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    uint32 const lookAheadMs = sBotHealPredict->GetPredictMs();
    float const lookAheadS = float(lookAheadMs) / 1000.0f;
    bool const predict = sBotHealPredict->IsIncomingEnabled();

    // The net rate: (healing received - damage taken) over the time the window actually covers,
    // at least 1 s, so a member hit once a moment ago does not read as an infinite rate.
    BotHealPredict::Window const window = sBotHealPredict->Read(member->GetGUID());
    float const windowS = std::max(1.0f, float(window.CoveredMs) / 1000.0f);
    float const damagePct = float(window.Damage) * 100.0f / maxHealth;
    float const healPct = float(window.Heal) * 100.0f / maxHealth;
    float const netPctPerSec = (healPct - damagePct) / windowS;

    // (a) cast bars and (c) predicted casts landing within the look-ahead.
    // The heal line (\a out) lists the predicted casts of the longest lead time too; the
    // projection counts the look-ahead's.
    std::vector<HealProjection::Cast>* const casts = out ? &out->Casts : nullptr;
    uint32 const listMs = out && predict ? std::max({ lookAheadMs, sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb),
        sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External), sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal) }) : lookAheadMs;
    float const incomingPct = IncomingCastPct(bot, member, listMs, casts, lookAheadMs);

    // (b) The melee swings due within the look-ahead from an attacker on the member, inside its
    // reach: the first when the attack timer runs out, then one per attack speed. Each is the
    // attacker's average weapon damage after the member's armor.
    float swingPct = 0.0f;
    float swings = 0.0f;
    BotTimeline::ListPtr const timeline = sBotTimeline->IsEnabled() && member->IsPlayer() ? AcquireTimeline(member) : nullptr;
    if (timeline)
    {
        // The list's melee streams on the member, inside the attacker's reach.
        uint32 const age = GameTime::GetGameTimeMS() - timeline->BuiltMs;
        for (BotTimeline::Entry const& entry : timeline->Entries)
        {
            if (entry.SpellId || !entry.InRange)
                continue;
            for (BotTimeline::Target const& target : entry.Targets)
            {
                if (target.Member != member->GetGUID())
                    continue;
                uint32 const timer = entry.DueMs > age ? entry.DueMs - age : 0;
                uint32 const speed = std::max<uint32>(1, entry.IntervalMs);
                if (timer > lookAheadMs)
                    continue;
                float const count = predict ? std::max(1.0f, float(lookAheadMs) / float(speed))
                    : float(1 + (lookAheadMs - timer) / speed);
                swings += count;
                swingPct += count * target.HitDamage * 100.0f / maxHealth;
            }
        }
    }
    else
    for (Unit* enemy : member->getAttackers())
    {
        if (!enemy || !enemy->IsAlive() || enemy->GetMap() != member->GetMap())
            continue;
        if (enemy->GetVictim() != member || !enemy->HasUnitState(UNIT_STATE_MELEE_ATTACKING)
            || !enemy->IsWithinMeleeRange(member))
            continue;
        uint32 timer = 0;
        if (!MeleeSwingDelayMs(enemy, timer))
            continue;
        uint32 const speed = std::max<uint32>(1, enemy->GetBaseAttackTime(BASE_ATTACK));
        if (timer > lookAheadMs)
            continue;
        // With the predicted casts on, the first swing due and then the attacker's swing
        // rate - max(1, look-ahead / speed) - so a look-ahead that happens to straddle two swings
        // does not read as twice the melee rate; with `Bot.Heal.IncomingPredict = 0` every swing due counts.
        float const count = predict ? std::max(1.0f, float(lookAheadMs) / float(speed))
            : float(1 + (lookAheadMs - timer) / speed);
        float const levelScale = enemy->GetDamageMultiplierForTarget(member);
        float const average = (float(*enemy->m_unitData->MinDamage) + float(*enemy->m_unitData->MaxDamage)) / 2.0f * levelScale;
        uint32 const reduced = Unit::IsDamageReducedByArmor(SPELL_SCHOOL_MASK_NORMAL)
            ? Unit::CalcArmorReducedDamage(enemy, member, uint32(std::max(0.0f, average)), nullptr, BASE_ATTACK)
            : uint32(std::max(0.0f, average));
        swings += count;
        swingPct += float(count) * float(reduced) * 100.0f / maxHealth;
    }

    float projected;
    float damageRate = 0.0f, healRate = 0.0f, rateLoss = 0.0f, eventsLoss = 0.0f, loss = 0.0f;
    if (!predict)
    {
        // The projection (`Bot.Heal.IncomingPredict` on): the window's net rate plus every
        // cast bar and swing due.
        projected = std::clamp(nowPct + netPctPerSec * lookAheadS - incomingPct - swingPct, 0.0f, 100.0f);
    }
    else
    {
        // The loss is the larger of the window's damage rate over the look-ahead and the
        // hits already due (cast bars, predicted casts, swings) - the window's rate already holds
        // the past hits of the same sources, so the two are never added. The rate leaves out the
        // window's opening hit (one hit a moment ago is the window's start, not a rate).
        float const rateDamagePct = float(window.Damage - window.FirstDamage) * 100.0f / maxHealth;
        float const rateHealPct = float(window.Heal - window.FirstHeal) * 100.0f / maxHealth;
        damageRate = rateDamagePct / windowS;
        healRate = rateHealPct / windowS;
        rateLoss = damageRate * lookAheadS;
        eventsLoss = incomingPct + swingPct;
        loss = std::max(rateLoss, eventsLoss);
        projected = std::clamp(nowPct - loss + healRate * lookAheadS, 0.0f, 100.0f);
    }

    if (out)
    {
        out->ProjectedPct = projected;
        out->NetPctPerSec = netPctPerSec;
        out->WindowDamagePct = damagePct;
        out->WindowHealPct = healPct;
        out->WindowSeconds = windowS;
        out->WindowHits = window.Hits;
        out->SwingPct = swingPct;
        out->Swings = swings;
        out->IncomingPredict = predict;
        out->DamageRatePctPerSec = damageRate;
        out->HealRatePctPerSec = healRate;
        out->RateLossPct = rateLoss;
        out->EventsLossPct = eventsLoss;
        out->LossPct = loss;
    }
    return projected;
}

BotRotationMgr::HealPick BotRotationMgr::ResolvePartyHealTarget(Player* bot, uint8 healBandPct) const
{
    HealPick pick;

    // An ungrouped bot's candidate set is itself: the same band / projection / in-flight / range
    // rules run over that one member, so a solo healer heals itself like a grouped one heals its party.
    Group* const group = bot->GetGroup();

    float const range = HealRange(bot);
    // The rule's band: 100 means the rule asks for no band at all, which is how a
    // "keep this up on everyone" rule (a HoT whose aura gate is the real rule)
    // says so.
    float const band = float(healBandPct);

    bool healthy = false, inFlight = false, outOfRange = false, interfered = false;
    float bestScore = -1.0f;
    float bestNowScore = -1.0f;

    auto const consider = [&](Player* const member)
    {
        if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive())
            return;

        // The member is banded and ranked on its projected health `Bot.Heal.PredictMs`
        // ahead (equal to the health now with the key at 0). The health now still bands and ranks
        // the counterfactual pick below, which is only ever logged.
        float const nowPct = member->GetHealthPct();
        float const projectedPct = ProjectedHealthPct(bot, member);
        bool const hurtNow = nowPct < band;
        if (projectedPct >= band && !hurtNow)
        {
            healthy = true;
            return;
        }

        // "A heal is already on them": a heal some other party member - the human
        // included - is already casting at them, or the rule's own aura gate said
        // so (that half is the rule's guard now, `not own_aura_up(...)`), so a
        // second heal here lands as overheal, which is the one thing this gate
        // exists to stop.
        if (IsHealInFlightOn(bot, member))
        {
            inFlight = true;
            return;
        }

        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member))
        {
            outOfRange = true;
            return;
        }

        // A targeting-interference aura on the healer or the member refuses every heal between them
        // (SPELL_FAILED_VISION_OBSCURED).
        if (InterferenceRefuses(bot, member))
        {
            interfered = true;
            return;
        }

        // The member with the highest urgency score wins, so a
        // tank at 70% does not outrank a damage dealer at 15%. The role priority is what the
        // position is worth - 100 tank, 90 a real player, 80 a healer, 50 the
        // rest - and `(100 - health%)` is how hurt the member is. A tie keeps the
        // first member the group walk reached (strict `>`), so the loop order
        // stays deterministic.
        uint8 rolePriority;
        char const* why;
        if (sBotLfgMgr->IsPartyTank(member))
        {
            rolePriority = 100;
            why = "it is the party's tank";
        }
        else if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
        {
            rolePriority = 90;
            why = "it is a player";
        }
        else if (IsPartyHealer(member))
        {
            rolePriority = 80;
            why = "it is a healer";
        }
        else
        {
            rolePriority = 50;
            why = "it has the highest urgency score";
        }

        // The pick by the health now alone (the selection without the projection), for the log.
        if (hurtNow)
        {
            float const nowScore = float(rolePriority) + (100.0f - nowPct);
            if (!pick.NowPick || nowScore > bestNowScore)
            {
                pick.NowPick = member;
                pick.NowPickNowPct = nowPct;
                pick.NowPickProjectedPct = projectedPct;
                bestNowScore = nowScore;
            }
        }

        if (projectedPct >= band)
        {
            healthy = true;
            return;
        }

        ++pick.Candidates;

        float const score = float(rolePriority) + (100.0f - projectedPct);
        if (!pick.Target || score > bestScore)
        {
            pick.Target = member;
            pick.Why = why;
            pick.TargetNowPct = nowPct;
            pick.TargetProjectedPct = projectedPct;
            bestScore = score;
        }
    };

    if (group)
    {
        for (GroupReference const& reference : group->GetMembers())
            consider(reference.GetSource());
    }
    else
        consider(bot);

    if (!pick.Target)
        pick.Reason = healthy ? (group ? "nobody in the party is below its band" : "it is above its band")
            : inFlight ? (group ? "a heal is already in flight on every hurt member" : "a heal is already in flight on it")
            : outOfRange ? (group ? "every hurt member is out of range" : "it is out of line of sight")
            : interfered ? "a targeting-interference aura refuses the heal on every hurt member"
            : "there is nobody else in the party on this map";

    return pick;
}

SpellInfo const* BotRotationMgr::NextRotationHeal(Player* bot, BotRotationDsl::Program const& program, Unit* target,
    uint32 gcdBeforeMs, RotationHealRefusal* refusal) const
{
    // The heal swap policy's instant-only half and its clock half, over the DSL rotation: the first rule
    // whose action is a heal that can land on *another* party member and whose own guard is true
    // **with \a target as its target** - the rule's `target_hp_pct` band, its aura gates and its
    // power gate read the member the swap is re-aiming at, which is what "the rule the rotation would
    // use on the new member" means. Inside the heal reach (`HealRange`) with line of sight, and ready: off the
    // spell's own cooldown, and off the *global* cooldown or - for a swap, \a gcdBeforeMs > 0 -
    // within \a gcdBeforeMs of it. Null when no rule of the rotation can.
    //
    // The clock half exists because the two clocks are not the same thing. The per-tick path leaves
    // \a gcdBeforeMs at 0 and keeps the loop's own rule (a rule whose global cooldown has not come
    // up is not "next"), but the rule a swap weighs is one whose cooldown is the *in-flight cast's*:
    // every instant heal shares the cast's cooldown category (133, started when the cast started),
    // so "off the global cooldown" alone refuses every instant rule of every shipped rotation until
    // the cast has all but landed. An instant whose cooldown ends before the cast would
    // have landed is a heal that arrives earlier, not a stutter: the two 2000 ms heals a shipped
    // rotation carries (Holy Light 82326, Enveloping Mist 124682) leave 500 ms of room.
    //
    // A rule held back by its own cooldown, a band, an aura or a power gate is *not* recorded in
    // \a refusal - none of those is a clock the swap can beat. \a refusal names the first rule the
    // global cooldown alone held back, and how much of that cooldown was still running, which is
    // what lets the swap's decline line say which clock refused it instead of the bare `spell 0`
    // ("no rule of the rotation at all").
    //
    // The caller requires the answer to be an instant cast, so a swap never trades a
    // nearly-finished cast-time heal for another cast-time heal. The heal rotations are authored
    // instant-first (the `HEALER_STEPS` comment in `tools/rotation-compiler/compile_rotations.py`
    // and the rows it emitted into `contrib/bots/rotations/native/*` spell the order out: the cheap
    // instant heals first, the slow fillers behind them), which is what makes the rule this
    // returns the one the loop's next tick picks.
    float const range = HealRange(bot);
    BotRotationDsl::Context ctx(bot, bot->GetVictim(), *this);

    for (BotRotationDsl::Rule const& rule : program.Rules())
    {
        BotRotationDsl::Action const& action = rule.Action;
        if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
            continue;

        // The rule has to be one the loop could aim at *this* member: the two party selectors are
        // the heal-target kinds, `self`/`none` and the enemy kinds cannot land on another member.
        if (action.Target != BotRotationDsl::TargetKind::PartyMember
            && action.Target != BotRotationDsl::TargetKind::LowestAlly)
            continue;

        SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
        if (!spellInfo || spellInfo->IsPassive() || !IsDirectHealingSpell(spellInfo))
            continue;
        if (!bot->HasSpell(action.SpellId))
            continue;

        // The rule is evaluated for *this* member: `StepTarget` is what the rule's own target-side
        // gates read, and the band its `target_hp_pct` gate names is the party selection's band.
        ctx.StepTarget = target;
        ctx.HealBandPct = 100;
        if (rule.Guard)
            BotRotationDsl::FindHealBand(*rule.Guard, ctx.HealBandPct);

        // A shipped heal rule carries `ready(<spell>)` *inside* its guard, so the readiness test is
        // the guard and the clock clause has to reach it through the context rather than through a
        // test beside it. First the loop's own rule (empty clause). Then - for a swap - the same
        // guard with this rule's cooldown out of the way, which is what tells "the clock held
        // it back" apart from "a band, an aura, the power gate or its own cooldown held it back".
        ctx.Clock = {};
        bool const guardHolds = BotRotationDsl::Program::Match(rule, ctx);
        if (!guardHolds)
        {
            if (!gcdBeforeMs)
                continue;

            ctx.Clock.SpellId = action.SpellId;
            ctx.Clock.IgnoreGcd = true;
            bool const clockIsTheOnlyObstacle = BotRotationDsl::Program::Match(rule, ctx);
            ctx.Clock = {};
            if (!clockIsTheOnlyObstacle)
                continue;
        }

        if (!bot->IsWithinDistInMap(target, range) || !bot->IsWithinLOSInMap(target) || InterferenceRefuses(bot, target))
            continue;

        // The clock the swap buys time on, and the one it never can: the spell's *own* cooldown is
        // asked first and refused whatever \a gcdBeforeMs says.
        if (!bot->GetSpellHistory()->IsReady(spellInfo))
            continue;
        if (bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        {
            uint32 const gcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(spellInfo).count());
            if (!gcdBeforeMs || gcdLeftMs >= gcdBeforeMs)
            {
                // The rule is held back by the clock, not by its own cooldown (asked above), and not
                // by a band, an aura, the power gate or another cooldown either - the guard held as
                // it stands, or held once this cooldown was out of the way - so the swap's decline
                // line can name it.
                if (refusal && !refusal->SpellId)
                    *refusal = RotationHealRefusal{ action.SpellId, gcdLeftMs };
                continue;
            }
        }

        return spellInfo;
    }

    return nullptr;
}

Unit* BotRotationMgr::ResolvePeelTarget(Player* bot, float range) const
{
    // Voidspark's `untaunted_enemy()`, read off the threat lists: a mob whose current
    // victim is a party member other than this bot (and not another party tank) - whatever this
    // bot's threat on it, because a mob the tank touched once and then lost is exactly the one to
    // taunt back. Excluded: the bot's own victim (the own-target rule, `target_loose`, covers it)
    // and a mob already under a taunt aura of the bot's. The order: on the healer first, then the
    // nearest, inside the rule's radius.
    struct Candidate
    {
        Unit* Target = nullptr;
        bool OnHealer = false;
        float Distance = 0.0f;
    };
    Candidate best;
    // The controller's tank lane gives each boss of its encounter its tank and taunts it: no peel taunt on those.
    BotEncounter::Policy const* const tankLane = [bot]() -> BotEncounter::Policy const*
    {
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
        return policy && policy->TankEachBoss ? policy : nullptr;
    }();

    for (Unit* const mob : BotAI::PartyFightEnemies(bot))
    {
        if (mob == bot->GetVictim() || !ThreatManager::CanHaveThreatList(mob))
            continue;
        if (tankLane && std::find(tankLane->BossEntries.begin(), tankLane->BossEntries.end(), mob->GetEntry()) != tankLane->BossEntries.end())
            continue;
        if (!bot->IsValidAttackTarget(mob) || !bot->IsWithinDistInMap(mob, range))
            continue;
        if (mob->HasAuraTypeWithCaster(SPELL_AURA_MOD_TAUNT, bot->GetGUID()))
            continue;
        // An encounter's walking add goes to its goal whatever its threat: a taunt on it is spent for nothing.
        if (BotEncounter::IsWalkingSpreadAdd(mob))
            continue;

        Player* const on = BotAI::LooseVictim(bot, mob);
        if (!on)
            continue;

        bool const onHealer = IsPartyHealer(on);
        float const distance = bot->GetDistance(mob);
        if (!best.Target || (onHealer && !best.OnHealer)
            || (onHealer == best.OnHealer && distance < best.Distance))
            best = Candidate{ mob, onHealer, distance };
    }

    return best.Target;
}

int64 BotRotationMgr::BotFactOf(Player* bot, BotRotationDsl::BotFact fact) const
{
    if (fact == BotRotationDsl::BotFact::Leaving)
        return sBotQuestMgr->IsLeaving(bot) ? 1 : 0;
    return 0;
}

// The `TargetSource` seam for `untaunted_enemy(range)`, so the gate body reaches
// the same peel scan `TargetKind::Untaunted` resolves through.
Unit* BotRotationMgr::PeelTargetFiltered(Player* bot, float range) const
{
    return ResolvePeelTarget(bot, range);
}

bool BotRotationMgr::IsHealInFlightOn(Player* bot, Unit* target) const
{
    Group* const group = bot->GetGroup();
    if (!group || !target)
        return false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || member->GetMap() != bot->GetMap())
            continue;
        if (!member->IsNonMeleeSpellCast(false))
            continue;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* const spell = member->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell || !spell->m_spellInfo)
                continue;
            if (spell->m_targets.GetUnitTargetGUID() != target->GetGUID())
                continue;

            // Same effect set the reference's `IsTargetOfHealingSpell` predicate
            // tests: anything that puts health *back* counts as a heal in flight.
            SpellInfo const* const info = spell->m_spellInfo;
            if (info->HasEffect(SPELL_EFFECT_HEAL) || info->HasEffect(SPELL_EFFECT_HEAL_PCT)
                || info->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH) || info->HasEffect(SPELL_EFFECT_HEAL_MECHANICAL))
                return true;
        }
    }

    return false;
}

bool BotRotationMgr::TryHealSwap(Player* bot, uint32 now)
{
    // The heal swap policy - and the one piece of the rotation
    // that runs *while the bot is casting*. The healer is committed to a
    // cast-time heal on one member, and a second member falls far enough below
    // that one that finishing the cast is the wrong thing to do. The block sits
    // at the top of `UpdateBot`, ahead of the `UNIT_STATE_CASTING` early-return:
    // that return is exactly what otherwise freezes the healer on its original
    // target for the whole cast. Cancelling here lets the ordinary rotation run in
    // the same tick, and it re-aims at the member that now needs it.
    //
    // Off by default (`Bot.Heal.SwapEnabled = 0`): the policy ships behind the
    // A/B its round decided, so an unmodified server heals exactly as before.
    if (!sConfigMgr->GetBoolDefault("Bot.Heal.SwapEnabled", false))
        return false;

    // The in-instance healer's two halves: the bot is the party's
    // healer, the switch that can turn the healer off is on, and the party stands
    // inside an instance - the same gate every `PartyMember` rule has.
    if (!sConfigMgr->GetBoolDefault("Bot.Heal.Enabled", true))
        return false;
    if (!bot->GetMap() || !bot->GetMap()->Instanceable() || !IsPartyHealer(bot))
        return false;

    Spell* const cast = InFlightHealCast(bot);
    if (!cast)
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;


    // Never twice for one cast instance: the cast a swap was already spent on.
    // The cast is gone once it is cancelled, but a refused cancel (an immune or
    // uninterruptible cast) leaves it running, and this is what stops the tick
    // that follows from trying again.
    if (StateFor(bot).LastSwapCastId == cast->m_castId)
        return false;

    // Never chain cancels: two swaps by the same bot stay an interval apart.
    if (now < StateFor(bot).NextSwapMs)
        return false;

    // Never below the floor: a cast with less than `SwapFloorMs` left is about to
    // land, so abandoning it trades a heal that is nearly in for one that has not
    // started.
    uint32 const floorMs = uint32(sConfigMgr->GetIntDefault("Bot.Heal.SwapFloorMs", BOT_HEAL_SWAP_FLOOR_MS));
    if (cast->GetRemainingCastTime() < int32(floorMs))
        return false;

    // The member the cast is aimed at - the *old* target of the swap. Only a
    // party member is a comparison base: a self cast, an untargeted cast or a
    // friendly non-member is not the run's business.
    Unit* const from = cast->m_targets.GetUnitTarget();
    if (!from || !from->IsPlayer())
        return false;

    float const delta = float(sConfigMgr->GetIntDefault("Bot.Heal.SwapDeltaPct", BOT_HEAL_SWAP_DELTA_PCT));
    float const range = HealRange(bot);
    float const fromPct = from->GetHealthPct();

    // One pass over the party: prove the cast's target is one of them, and find
    // the member at least `SwapDeltaPct` further down that is not already covered
    // - "a heal is in flight on them" is the selector's own anti-overheal test,
    // so a swap never lands a second heal where one is already coming.
    bool fromIsMember = (from == bot);
    Player* to = nullptr;
    float worst = 101.0f;
    uint32 notFarEnough = 0, outOfRange = 0, covered = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != bot->GetMap())
            continue;

        if (member == from)
        {
            fromIsMember = true;
            continue;
        }

        if (member == bot || !member->IsAlive())
            continue;
        if (member->GetHealthPct() > fromPct - delta)
        {
            ++notFarEnough;
            continue;
        }
        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member) || InterferenceRefuses(bot, member))
        {
            ++outOfRange;
            continue;
        }
        if (IsHealInFlightOn(bot, member))
        {
            ++covered;
            continue;
        }

        if (member->GetHealthPct() < worst)
        {
            worst = member->GetHealthPct();
            to = member;
        }
    }

    bool const debug = sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

    if (!fromIsMember)
        return false;

    if (!to)
    {
        // Declining is invisible from the outside - "the healer never swapped" and
        // "it never had a cast worth swapping" read the same in the log - so say
        // which half held, once per bot (the skip log's throttle, like the rest of
        // the manager's diagnostics), behind the same `Bot.Rotation.Debug` switch.
        if (debug && SkipLogOnce(bot, 0xF0000050u))
            BotEvent("Combat", "heal", "swap_declined").Bot(bot).UInt("spell", cast->m_spellInfo->Id).Str("target", from->GetName())
                .Real("target_hp", fromPct).UInt("delta", uint32(delta)).UInt("not_far_enough", notFarEnough)
                .UInt("out_of_range", outOfRange).UInt("covered", covered).Emit();
        return false;
    }

    // Instant-only, with the clock clause that makes it reachable. The rule the rotation would use on
    // the new member must be an instant cast - the cancel must never trade a nearly-finished
    // cast-time heal for another cast-time heal - and, when that instant's own *global* cooldown is
    // still running, the cooldown must end before the cast this would abandon had landed. The
    // second half is the margin `NextRotationHeal` is given: that rule's category (133, every instant
    // heal's) is the in-flight cast's own, started when that cast started, so "off the GCD" alone
    // refuses every instant rule of every shipped rotation until the cast has all but landed. An instant
    // whose cooldown ends before the cast does is a heal that arrives earlier, not a stutter: for
    // the 2000 ms casts a shipped rotation carries (Holy Light 82326, Enveloping Mist 124682), the
    // cooldown is over 500 ms before they land.
    BotRotationDsl::Program const* const rotation = ResolveRotationProgram(bot, GetRotationSpec(bot));
    if (!rotation)
        return false;

    int32 const remainingMs = cast->GetRemainingCastTime();
    RotationHealRefusal refusal;
    SpellInfo const* const replacement = NextRotationHeal(bot, *rotation, to, uint32(remainingMs), &refusal);
    if (!replacement || replacement->IsChanneled() || replacement->CalcCastTime() > 0)
    {
        if (debug && SkipLogOnce(bot, 0xF0000051u))
        {
            // Which half of the gate held, in the policy's own terms: a rule that is not an
            // instant, a rule on a global cooldown that outlasts the cast's own landing time, or
            // nothing the rotation can put on the member at all. The middle one is the case the
            // clock clause turns into a swap whenever the cooldown ends *first*, and it is why the
            // line no longer prints a bare `spell 0`, which reads as "no rule of the rotation at all".
            std::string why;
            if (replacement)
                why = fmt::format("the rotation's next heal for it (spell {}) is not an instant cast", replacement->Id);
            else if (refusal.SpellId)
                why = fmt::format("the rotation's next heal for it (spell {}) is on its global cooldown for another {} ms - past the {} ms the in-flight cast has left",
                    refusal.SpellId, refusal.GcdLeftMs, uint32(remainingMs));
            else
                why = "no rule of its rotation can reach it";

            BotEvent("Combat", "heal", "swap_kept").Bot(bot).Str("to", to->GetName()).Real("to_hp", to->GetHealthPct())
                .Str("from", from->GetName()).Real("from_hp", fromPct).Str("why", why).UInt("spell", cast->m_spellInfo->Id).Emit();
        }
        return false;
    }

    // Everything the log line and the two state fields need, read *before* the
    // interrupt: `InterruptNonMeleeSpells` ends the cast and the `Spell` object
    // is freed by the time it returns.
    uint32 const cancelledId = cast->m_spellInfo->Id;
    ObjectGuid const castId = cast->m_castId;

    // The admitted rule's own global cooldown, read here for the same reason as the rest of this
    // block - and because interrupting a PREPARING cast clears the global cooldown it started
    // (`Spell::cancel` -> `CancelGlobalCooldown`), which is also why the re-aimed instant goes out
    // at once rather than at the end of the cooldown this reads. Non-zero means the rule was
    // admissible *because* that cooldown ends before the cast would have landed, i.e. the clock
    // clause is what fired; a rule that was simply ready reads 0.
    uint32 const replacementGcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(replacement).count());

    // The cast this swap is spent on, and the throttle that stops the next one.
    // The gap since the *previous* cancel is `next - interval` (the field the
    // last swap stored), which the log line carries so the "never chain cancels"
    // bound is checkable from the log and not only by construction.
    uint32 const intervalMs = uint32(sConfigMgr->GetIntDefault("Bot.Heal.SwapIntervalMs", BOT_HEAL_SWAP_INTERVAL_MS));
    uint32 const sinceLastMs = StateFor(bot).NextSwapMs ? now - (StateFor(bot).NextSwapMs - intervalMs) : 0;
    StateFor(bot).LastSwapCastId = castId;
    StateFor(bot).NextSwapMs = now + intervalMs;

    bot->InterruptNonMeleeSpells(false, cancelledId, false);

    // The tail of the line names the clock clause when it is what fired: the rule was on the global
    // cooldown the in-flight cast owns, and it was taken anyway because that cooldown ends before
    // the cast would have landed. A rule that was simply ready reads exactly as it did before.
    BotEvent("Combat", "heal", "swap").Bot(bot).Str("cast_id", castId.ToString()).Str("to", to->GetName()).Real("to_hp", to->GetHealthPct())
        .UInt("delta", uint32(delta)).Str("from", from->GetName()).Real("from_hp", fromPct).UInt("cancelled_spell", cancelledId)
        .Real("left_s", float(remainingMs) / 1000.0f).UInt("replacement_spell", replacement->Id)
        .UInt("replacement_gcd_left_ms", replacementGcdLeftMs).UInt("remaining_ms", uint32(remainingMs)).UInt("since_last_ms", sinceLastMs).Emit();

    return true;
}

namespace
{
    char const* DerivedSpellName(BotRotationDsl::DerivedSpell spell)
    {
        for (BotRotationDsl::DerivedSpellInfo const& info : BotRotationDsl::DERIVED_SPELLS)
            if (info.Id == spell)
                return info.Name;
        return "?";
    }

    /// The class taunt of \a bot, discovered from the class-ability data.
    ///
    /// The measurement that decides its shape (client DB2 build 69933, `dev-tools/wowdb2`): five of
    /// the six class taunts are class abilities that carry `SPELL_EFFECT_ATTACK_ME` themselves - 355
    /// warrior, 62124 paladin, 56222 death knight, 6795 druid, 185245 demon hunter - so the walk
    /// below finds them with no id written down anywhere.
    ///
    /// **Monk Provoke (115546) is the one exception**, and it is a verified exception: 115546 IS the
    /// class ability (its `SkillLineAbility` row carries class mask 0x200) but its *only* effect is
    /// `SPELL_EFFECT_DUMMY` with no `EffectTriggerSpell`, while the taunt effect
    /// (`SPELL_EFFECT_ATTACK_ME`) lives on **116189**, which the core's monk script casts and which
    /// has **no `SkillLineAbility` row at all**. There is no data relation from the monk's ability to
    /// its taunt, so the walk finds nothing for a monk: the constant below is that gap, said once,
    /// instead of 115546 pasted into the monk's rotations where it would read as a fact about the
    /// rotation rather than about the client data.
    constexpr uint32 MONK_PROVOKE = 115546;

    uint32 DiscoverClassTaunt(Player* bot)
    {
        if (bot->GetClass() == CLASS_MONK)
            return MONK_PROVOKE;

        int32 const classBit = int32(1) << (bot->GetClass() - 1);

        // A row without a class mask takes its class from its skill line, so the class's skill
        // lines come from the rows that do carry the mask - the same derivation
        // `GetResurrectSpells` makes from `SkillLineAbility`.
        std::set<uint16> classSkillLines;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
            if (ability->ClassMask & classBit)
                classSkillLines.insert(ability->SkillLine);

        uint32 found = 0;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
        {
            if (!ability->Spell)
                continue;
            if (!(ability->ClassMask & classBit)
                && !(!ability->ClassMask && classSkillLines.count(ability->SkillLine)))
                continue;

            SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(ability->Spell), DIFFICULTY_NONE);
            if (!info || info->IsPassive() || info->BaseLevel > bot->GetLevel()
                || !info->HasEffect(SPELL_EFFECT_ATTACK_ME) || !bot->HasSpell(info->Id))
                continue;

            // The lowest id wins, so the pick is stable across builds and rows.
            if (!found || uint32(ability->Spell) < found)
                found = uint32(ability->Spell);
        }

        return found;
    }

    /// The ordered variant pair a derived value-helper pick resolves through (mapper spec
    /// §1.3). `Mode` mirrors the helper's own body: 0 = `knows(primary) ? primary : knows(secondary)
    /// ? secondary : 0` (`PickKnown`, `KnownCorruption`, ...); 1 = primary when known **and** ready,
    /// else secondary when known (`DoBladeDance`); 2 = the first of the pair that is known **and**
    /// ready (`BestShadowstepSpell`/`BestRollTheBonesSpell`/`BestShurikenStormSpell`).
    struct DerivedSpec { uint32 Primary; uint32 Secondary; uint8 Mode; };
    constexpr DerivedSpec DERIVED_SPECS[] =
    {
        { 0, 0, 0 },                 // None
        { 0, 0, 0 },                 // Taunt (discovered separately)
        { 321028, 203720, 0 },       // demon_spikes: Vengeance variant, legacy 203720
        { 320962, 204021, 0 },       // fiery_brand
        { 320639, 212084, 0 },       // fel_devastation
        { 320794, 204596, 0 },       // sigil_of_flame
        { 204157, 185123, 0 },       // throw_glaive
        { 146739, 172, 0 },          // corruption: modern, legacy
        { 231811, 20707, 0 },        // soulstone
        { 193541, 348, 0 },          // immolate: Destro, generic
        { 394932, 36554, 2 },        // shadowstep: Assassination, base (known && ready)
        { 1214909, 315508, 2 },      // roll_the_bones: modern, classic (known && ready)
        { 1279401, 197835, 2 },      // shuriken_storm: modern, classic (known && ready)
        { 2825, 32182, 0 },          // bloodlust: Bloodlust, Heroism
        { 320402, 188499, 1 }        // blade_dance: Havoc when known && ready, else base
    };

    uint32 ResolveDerivedVariant(Player* bot, DerivedSpec const& spec)
    {
        auto known = [&](uint32 id) { return id != 0 && bot->HasSpell(id); };
        auto ready = [&](uint32 id)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            SpellHistory* const history = bot->GetSpellHistory();
            return info && history && history->IsReady(info);
        };

        switch (spec.Mode)
        {
            case 2:
                if (known(spec.Primary) && ready(spec.Primary))
                    return spec.Primary;
                if (known(spec.Secondary) && ready(spec.Secondary))
                    return spec.Secondary;
                return 0;
            case 1:
                if (known(spec.Primary) && ready(spec.Primary))
                    return spec.Primary;
                return known(spec.Secondary) ? spec.Secondary : 0;
            default:
                if (known(spec.Primary))
                    return spec.Primary;
                return known(spec.Secondary) ? spec.Secondary : 0;
        }
    }
}

uint32 BotRotationMgr::ResolveDerivedSpellId(Player* bot, BotRotationDsl::DerivedSpell spell)
{
    if (!bot || uint8(spell) == 0 || uint8(spell) >= uint8(BotRotationDsl::DerivedSpell::Count))
        return 0;

    DerivedSpells& known = StateFor(bot).Derived;

    // A ready-dependent pick (`Mode` 1/2) answers about *this* tick, so it is never cached: the
    // cache only holds the known-spell picks, whose answer moves with a level-up.
    bool const readyDependent = DERIVED_SPECS[uint8(spell)].Mode != 0;
    if (!readyDependent && (!known.Scanned || known.Level != bot->GetLevel()))
    {
        // First ask, or the bot's level moved: the ability-level gate is part of the answer, so
        // every slot is recomputed in one scan. The walk is a per-bot cost, not a per-tick one.
        known = DerivedSpells{};
        known.Level = bot->GetLevel();
        known.Scanned = true;

        // The variant walk starts after the Taunt slot. Its `DERIVED_SPECS` row is the
        // empty `{0, 0, 0}` placeholder, so walking it overwrote the discovered class taunt with 0
        // and `ready(taunt)` / `cast taunt` never fired for any tank.
        known.Id[uint8(BotRotationDsl::DerivedSpell::Taunt)] = DiscoverClassTaunt(bot);
        for (uint8 slot = uint8(BotRotationDsl::DerivedSpell::Taunt) + 1; slot < uint8(BotRotationDsl::DerivedSpell::Count); ++slot)
            if (DERIVED_SPECS[slot].Mode == 0)
                known.Id[slot] = ResolveDerivedVariant(bot, DERIVED_SPECS[slot]);
    }

    uint32 const resolved = readyDependent
        ? ResolveDerivedVariant(bot, DERIVED_SPECS[uint8(spell)])
        : known.Id[uint8(spell)];

    // `Bot.Rotation.Debug`: one line per (bot, derived spell, level) - the level resets the
    // throttle with the answer, since a level-up can move the resolved id. This is what makes the
    // per-class matrix provable from the log without a single fight.
    if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false)
        && SkipLogOnce(bot, 0xF0000030u | uint8(spell)))
        BotEvent("Combat", "rotation", "derived_spell").Bot(bot).Str("derived", DerivedSpellName(spell)).UInt("resolved", resolved).Emit();

    return resolved;
}

float BotRotationMgr::ResurrectRange(Player* bot, bool inCombat)
{
    float const fallback = sConfigMgr->GetFloatDefault("Bot.Resurrect.Range", BOT_RESURRECT_RANGE);
    if (!bot)
        return fallback;
    ResurrectSpells const spells = GetResurrectSpells(bot);
    float best = 0.0f;
    for (uint32 const spellId : { inCombat ? 0u : spells.OutOfCombat, spells.BattleRes })
        if (spellId)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
                best = std::max(best, info->GetMaxRange(true, bot));
    return best > 0.0f ? best : fallback;
}

BotRotationMgr::ResurrectSpells BotRotationMgr::GetResurrectSpells(Player* bot)
{
    // `ResurrectSpellOf` asks this of other party members (humans included), so the
    // cache is not the asking bot's own state: read and write it under `_resurrectMutex`, and do
    // the spellbook scan outside the lock.
    ObjectGuid const guid = bot->GetGUID();
    ResurrectSpells known;
    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        auto const itr = _resurrectSpells.find(guid);
        if (itr != _resurrectSpells.end())
            known = itr->second;
    }

    uint32 const now = getMSTime();
    bool scan = !known.Scanned
        || (known.OutOfCombat && !bot->HasSpell(known.OutOfCombat))
        || (known.BattleRes && !bot->HasSpell(known.BattleRes));
    if (!scan && !known.OutOfCombat && !known.BattleRes
        && getMSTimeDiff(known.LastScanMs, now) >= BOT_RESURRECT_RESCAN_MS)
        scan = true;

    if (!scan)
        return known;

    known = ResurrectSpells{};
    known.Scanned = true;
    known.LastScanMs = now;

    // The bot's *own* spellbook, not a table of ids: whatever class and spec it
    // is, its resurrection - the right rank, the spec variant, a future class's -
    // is exactly what this bot has learned. The effect list is the same data the
    // core's two answerable handlers switch on.
    for (auto const& [spellId, playerSpell] : bot->GetSpellMap())
    {
        if (playerSpell.state == PLAYERSPELL_REMOVED || !playerSpell.active)
            continue;

        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info || info->IsPassive() || !HasResurrectEffect(info))
            continue;

        // The spell's own combat-usability flag, not a hand list: the flagged one
        // is the class's out-of-combat resurrection, the unflagged one its battle
        // res. The lowest id wins each slot so the pick is stable.
        uint32& slot = info->CanBeUsedInCombat(bot) ? known.BattleRes : known.OutOfCombat;
        if (!slot || spellId < slot)
            slot = spellId;
    }

    BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "known").UInt("known_spells", bot->GetSpellMap().size())
        .UInt("out_of_combat", known.OutOfCombat).UInt("battle_res", known.BattleRes).Emit();

    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        _resurrectSpells[guid] = known;
    }
    return known;
}

uint32 BotRotationMgr::ResurrectSpellOf(Player* player)
{
    if (!player)
        return 0;

    ResurrectSpells const spells = GetResurrectSpells(player);
    return spells.OutOfCombat ? spells.OutOfCombat : spells.BattleRes;
}

bool BotRotationMgr::TryResurrectPartyMember(Player* bot, bool inCombat)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Resurrect.Enabled", true))
        return false;

    // The in-instance party behaviour, the same gate the healer and peel kinds use
    //: outside an instance a dead groupmate is the corpse
    // recovery's business, not a cast this assistant makes.
    if (!bot->GetMap() || !bot->GetMap()->Instanceable())
        return false;

    // A resurrect is a cast like any other: nothing is started on top of an
    // in-flight cast or channel.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    // Nothing below acts without a dead member on the bot's map: the walk that picks one skips every other member.
    bool anyDead = false;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != bot && !member->IsAlive() && member->IsInWorld()
            && member->GetMap() == bot->GetMap())
        {
            anyDead = true;
            break;
        }
    if (!anyDead)
        return false;

    float const range = ResurrectRange(bot, inCombat);

    // While an encounter of an instance whose controller plans the battle res is in progress, every resurrection spends one
    // of its charges (a bot out of combat, just raised, included): the bot raises only the member its accepted order names,
    // so the controller chooses the raiser and the target and keeps the casts within the encounter's charges.
    std::optional<ObjectGuid> const ordered = BattleResOrderTarget(bot);
    if (ordered && ordered->IsEmpty())
        return false;

    Player* target = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || member->IsAlive() || !member->IsInWorld()
            || member->GetMap() != bot->GetMap())
            continue;
        if (ordered && member->GetGUID() != *ordered)
            continue;

        // One pending request at a time - the core's own guard on all three
        // resurrect effects - so a member that already carries one is skipped
        // rather than cast at (the cast would be refused and the slot burnt).
        if (member->IsResurrectRequested())
            continue;

        // ... and nobody else is already *casting* at it (a cast leaves no request
        // until it lands), or two healers burn a ten-second cast on one corpse.
        if (IsResurrectInFlightOn(group, bot, member))
            continue;

        if (!bot->IsWithinDistInMap(member, range))
            continue;

        target = member;
        break;
    }

    if (!target)
        return false;

    ResurrectSpells const spells = GetResurrectSpells(bot);

    // The dead member is worth a line when the bot has nothing to raise it with:
    // a class that never learned its resurrection (a bot created before its spec
    // kit was taken, or below the ability's level) is otherwise indistinguishable
    // from a party with nobody dead.
    if (!spells.OutOfCombat && !spells.BattleRes)
    {
        if (SkipLogOnce(bot, 0xF0000040u))
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "no_spell").Str("target", target->GetName()).Emit();
        return false;
    }

    // In combat only a spell the game allows there is considered at all
    // (`Spell::CheckCast` refuses a `SPELL_ATTR0_NOT_IN_COMBAT_ONLY_PEACEFUL` spell
    // mid-fight): that is the battle res. Out of combat the class's own
    // out-of-combat resurrection comes first - it is the one that is *for* this -
    // and the battle res is the fallback for a bot whose only resurrection is that
    // one (a druid's Rebirth works out of combat too).
    uint32 const attempts[2] = { inCombat ? spells.BattleRes : spells.OutOfCombat,
                                 inCombat ? 0u : spells.BattleRes };

    for (uint32 const spellId : attempts)
    {
        if (!spellId)
            continue;

        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            continue;
        if (!bot->GetSpellHistory()->IsReady(info) || bot->GetSpellHistory()->HasGlobalCooldown(info))
            continue;

        // The same two cast preconditions the rotation applies: a mounted caster can
        // cast nothing that is not mount-allowed, and the target must be in front. A bot in the air on a flight leg
        // casts after the landing (BotTravelMgr::OnFlightLeg).
        if (BotTravelMgr::OnFlightLeg(bot))
            continue;
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        BotAI::FaceForAction(bot, target);

        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Resurrect);
            result = bot->CastSpell(static_cast<WorldObject*>(target), spellId);
        }
        if (result == SPELL_CAST_OK)
        {
            uint64 const orderId = ordered ? FireBattleResOrder(bot, target, spellId) : 0;
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "raised").Str("target", target->GetName()).UInt("spell", spellId)
                .Bool("in_combat", inCombat).Real("distance", bot->GetDistance(target)).UInt("map", bot->GetMapId())
                .UInt("order_id", orderId).Emit();
            return true;
        }

        // Throttled like the rotation's own refusals: this is attempted on every tick
        // the party has a corpse, and the structural refusals are the interesting
        // ones to see once (out of the spell's own reach, or an encounter whose
        // battle-res charge is spent - SPELL_FAILED_TARGET_CANNOT_BE_RESURRECTED).
        if (SkipLogOnce(bot, spellId))
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "refused").Str("target", target->GetName()).UInt("spell", spellId)
                .UInt("result", uint32(result)).Emit();
    }

    return false;
}

namespace
{

    uint32 CountNearbyEnemies(Player* bot, WorldObject* center, float range)
    {
        BotPerf::Scope const scanScope(BotPerf::Id::RotationEnemyScan);
        std::vector<Unit*> units;
        EnemyCountCheck check{ center, bot, range };
        Trinity::UnitListSearcher searcher(center, units, check);
        Cell::VisitGridObjects(center, searcher, range);

        uint32 count = 0;
        for (Unit* unit : units)
            if (bot->IsValidAttackTarget(unit))
                ++count;

        return count;
    }

    // The interrupt window of \a bot for \a caster's cast: the whole cast while the bot holds the instance controller's
    // kick order on it (the order keeps every other kicker off the cast, so the kick does not wait for the rank window's
    // last moments, in which a hazard or a knockback can carry the kicker out of reach), else the rank window.
    int64 KickWindowFor(Player* bot, Unit* caster, uint8& rank, bool& scheduled)
    {
        int64 const window = InterruptWindowMs(bot, rank, scheduled);
        if (caster && sBotRotationMgr->AssignedKickCaster(bot) == caster)
            return std::numeric_limits<int32>::max();
        return window;
    }

    // Probe (Bot.Rotation.Debug only, no decision changes): the casting early
    // return in UpdateBot runs before the rotation's interrupt rule, so a casting bot cannot kick.
    // This logs, once per (victim cast instance, bot), an enemy cast the bot could have kicked.
    void ProbeInterruptMissedWhileCasting(Player* bot)
    {
        if (!sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false) || !sBotRotationMgr->RotationHasInterrupt(bot))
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
    // Fire Extinguisher, must never be broken).
    bool CastingKickException(Player* bot)
    {
        if (!sConfigMgr->GetBoolDefault("Bot.Rotation.CastingKick", true))
            return false;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell* own = bot->GetCurrentSpell(CurrentSpellTypes(i)))
                if (own->m_CastItem)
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

    Unit* FindNearbyAttacker(Player* bot)
    {
        Unit* best = nullptr;
        float bestDistance = 0.0f;

        for (Unit* attacker : bot->getAttackers())
        {
            if (!attacker || !attacker->IsAlive())
                continue;
            if (!bot->IsValidAttackTarget(attacker))
                continue;

            float const distance = bot->GetDistance(attacker);
            if (!best || distance < bestDistance)
            {
                best = attacker;
                bestDistance = distance;
            }
        }

        return best;
    }
}

namespace
{
    // The nearest hostile unit near the bot: the DSL's `nearby_enemy` action target and the
    // head of the family's `nearby_enemies` set (`attacker` is `FindNearbyAttacker`, above).
    Unit* FindNearbyEnemy(Player* bot, float range)
    {
        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, range };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, range);

        Unit* best = nullptr;
        float bestDistance = 0.0f;
        for (Unit* unit : units)
        {
            if (!bot->IsValidAttackTarget(unit))
                continue;

            float const distance = bot->GetDistance(unit);
            if (!best || distance < bestDistance)
            {
                best = unit;
                bestDistance = distance;
            }
        }

        return best;
    }
}

// The DSL's engine facts. Every one of these is the *existing* resolver or
// scan the row-based walker uses, so a `lowest_ally` rule and a `lowest_ally` row cannot pick
// different members, and a `party_member` heal goes through `ResolvePartyHealTarget` itself.
Unit* BotRotationMgr::UnitFor(Player* bot, Unit* victim, BotRotationDsl::TargetKind kind, uint8 healBandPct) const
{
    switch (kind)
    {
        case BotRotationDsl::TargetKind::None:
        case BotRotationDsl::TargetKind::PointerGate:
            return nullptr;
        case BotRotationDsl::TargetKind::Self:
            return bot;
        case BotRotationDsl::TargetKind::Victim:
        case BotRotationDsl::TargetKind::CurrentTarget:
            return victim && victim->IsAlive() ? victim : nullptr;
        case BotRotationDsl::TargetKind::Untaunted:
            return ResolvePeelTarget(bot, BOT_DSL_ENEMY_RANGE);
        case BotRotationDsl::TargetKind::Interruptible:
        case BotRotationDsl::TargetKind::Kick:
        {
            // The cast the party's assignment gave this bot, whoever its victim is, once it
            // is inside the bot's window and the kick reaches it (a stepping-in bot first walks to it).
            if (Unit* const assigned = AssignedKickCaster(bot))
            {
                uint8 assignedRank = BOT_INTERRUPT_NO_RANK;
                bool scheduled = false;
                int64 remaining = 0;
                if (assigned->IsAlive() && KickInRange(bot, ReadyKickSpell(bot), assigned)
                    && FindInterruptibleCast(assigned, bot, KickWindowFor(bot, assigned, assignedRank, scheduled), remaining))
                    return assigned;
            }
            return victim && victim->IsAlive() && IsCastingInterruptible(victim, bot) ? victim : nullptr;
        }
        case BotRotationDsl::TargetKind::PartyMember:
        {
            // The in-instance healer's gate, on the selection itself so
            // no caller can reach the kind without it: the bot *is* the party's healer, the party
            // stands inside an instance, and `Bot.Heal.Enabled` (read here) is on - off means the operator who turned the healer off gets no heal
            // cast at all, not a healer that heals through a disabled switch. `Bot.Heal.OpenWorld` lifts only the instance term (default 0 keeps the old gate
            // byte-for-byte), so a healer can be asked to heal the party outdoors as well. An
            // ungrouped bot selects only itself, so neither the instance nor the OpenWorld term
            // applies to it.
            //
            // Then the member itself: the one with the highest urgency score among those inside
            // the rule's band, skipping anyone not actually hurt or already the
            // target of a heal in flight - `ResolvePartyHealTarget` is the authority (native's
            // `target_type = 3` rows reach the same selection), and the rule's own gates then apply
            // on top of the member it picked.
            bool const openWorld = sConfigMgr->GetBoolDefault("Bot.Heal.OpenWorld", false);
            if ((bot->GetGroup() && !openWorld && (!bot->GetMap() || !bot->GetMap()->Instanceable())) || !IsPartyHealer(bot)
                || !sConfigMgr->GetBoolDefault("Bot.Heal.Enabled", true))
                return nullptr;
            return ResolvePartyHealTarget(bot, healBandPct).Target;
        }
        case BotRotationDsl::TargetKind::LowestAlly:
            // Voidspark's `lowest_hp_on_map(...)`: the role/range-filtered scan below, with the
            // engine's own defaults (`map_id` 0 = any, `role` 0 = any, the family's 45-yard reach).
            return LowestHpOnMapFiltered(bot, 0, BOT_DSL_ALLY_RANGE, 0);
        case BotRotationDsl::TargetKind::LowestManaAlly:
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            Unit* best = nullptr;
            float bestPct = 101.0f;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
                    continue;
                if (member->GetPowerType() != POWER_MANA)   // a *mana* caster is who this gate means
                    continue;
                if (!bot->IsWithinDistInMap(member, BOT_DSL_ALLY_RANGE) || !bot->IsWithinLOSInMap(member)
                    || InterferenceRefuses(bot, member))
                    continue;

                float const pct = member->GetPowerPct(member->GetPowerType());
                if (!best || pct < bestPct)
                {
                    best = member;
                    bestPct = pct;
                }
            }

            return best;
        }
        case BotRotationDsl::TargetKind::GroupTank:
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            // On a map with an instance controller a healer takes one of the living tanks: its rank among the group's
            // healers on the map (dead ones too, in guid order) modulo the number of living tanks (in guid order).
            if (IsPartyHealer(bot) && BotControllerRef::OfObject(bot))
            {
                std::vector<Player*> tanks;
                std::vector<ObjectGuid> healers;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || member->GetMap() != bot->GetMap())
                        continue;
                    if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                        tanks.push_back(member);
                    else if (IsPartyHealer(member))
                        healers.push_back(member->GetGUID());
                }
                if (tanks.size() > 1)
                {
                    std::sort(tanks.begin(), tanks.end(), [](Player const* a, Player const* b) { return a->GetGUID() < b->GetGUID(); });
                    std::sort(healers.begin(), healers.end());
                    size_t const rank = size_t(std::find(healers.begin(), healers.end(), bot->GetGUID()) - healers.begin());
                    Player* const tank = tanks[rank % tanks.size()];
                    return InterferenceRefuses(bot, tank) ? nullptr : tank;
                }
            }

            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->IsAlive() && member->GetMap() == bot->GetMap() && sBotLfgMgr->IsPartyTank(member))
                    return InterferenceRefuses(bot, member) ? nullptr : member;
            }

            return nullptr;
        }
        case BotRotationDsl::TargetKind::Attacker:
            return FindNearbyAttacker(bot);
        case BotRotationDsl::TargetKind::NearbyEnemy:
            return FindNearbyEnemy(bot, BOT_DSL_ENEMY_RANGE);
        case BotRotationDsl::TargetKind::Focus:
        {
            // The bot's selected target is a GUID here, so the unit is looked up the way every
            // other selection in this file does.
            ObjectGuid const guid = bot->GetTarget();
            Unit* const target = !guid.IsEmpty() ? ObjectAccessor::GetUnit(*bot, guid) : nullptr;
            return target && target->IsAlive() && target->GetMap() == bot->GetMap() && bot->IsValidAttackTarget(target) ? target : nullptr;
        }
        case BotRotationDsl::TargetKind::DispelCandidate:
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->IsAlive() && member->GetMap() == bot->GetMap()
                    && bot->IsWithinDistInMap(member, BOT_HEAL_RANGE) && !InterferenceRefuses(bot, member)
                    && !sBotRotationMgr->DispelClaimed(bot, member) && BotRotationDsl::HasDispellableDebuff(member))
                    return member;
            }

            return nullptr;
        }
    }

    return nullptr;
}

Unit* BotRotationMgr::LowestHpOnMapFiltered(Player* bot, uint8 role, float range, uint32 mapId) const
{
    // Voidspark's `lowest_hp_on_map(map_id, role, range)`: the living member of the bot's party on
    // the bot's own map with the lowest health, inside \a range and in line of sight, optionally
    // restricted to \a role (0 = any) and to \a mapId (0 = any - the emitted argument is the bot's
    // own map id, so this is behaviour-preserving), never the bot itself and never a member at full
    // health ("not actually hurt" - the rotation's own `lowest_hp_on_map_guid != self_guid` clause and
    // the family's guard say the same). `role` follows the family's order: 1 tank, 2 healer, 3 damage.
    Group* const group = bot->GetGroup();
    if (!group)
        return nullptr;

    Unit* best = nullptr;
    float bestPct = 101.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
            continue;
        if (mapId != 0 && member->GetMapId() != mapId)
            continue;
        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member) || InterferenceRefuses(bot, member))
            continue;

        if (role)
        {
            uint8 const memberRole = sBotLfgMgr->IsPartyTank(member) ? 1
                : (sBotRotationMgr->IsPartyHealer(member) ? 2 : 3);
            if (memberRole != role)
                continue;
        }

        float const pct = member->GetHealthPct();
        if (pct >= 100.0f)
            continue;
        if (!best || pct < bestPct)
        {
            best = member;
            bestPct = pct;
        }
    }

    return best;
}

uint32 BotRotationMgr::EnemiesWithin(Player* bot, WorldObject* center, float range) const
{
    return CountNearbyEnemies(bot, center, range);
}

void BotRotationMgr::CollectSet(Player* bot, Unit* victim, BotRotationDsl::Set set, std::vector<BotRotationDsl::Element>& out) const
{
    out.clear();

    switch (set)
    {
        case BotRotationDsl::Set::Attackers:
        case BotRotationDsl::Set::AliveAttackers:
        case BotRotationDsl::Set::FightableAttackers:
        {
            for (Unit* attacker : bot->getAttackers())
            {
                if (!attacker)
                    continue;
                if (set != BotRotationDsl::Set::Attackers && !attacker->IsAlive())
                    continue;
                if (set == BotRotationDsl::Set::FightableAttackers && !bot->IsValidAttackTarget(attacker))
                    continue;

                out.push_back(BotRotationDsl::Element{ attacker, nullptr });
            }
            return;
        }
        case BotRotationDsl::Set::AliveNearbyEnemies:
        {
            std::vector<Unit*> units;
            EnemyCountCheck check{ bot, bot, AOE_COUNT_RANGE };
            Trinity::UnitListSearcher searcher(bot, units, check);
            Cell::VisitGridObjects(bot, searcher, AOE_COUNT_RANGE);

            for (Unit* unit : units)
                if (bot->IsValidAttackTarget(unit))
                    out.push_back(BotRotationDsl::Element{ unit, nullptr });
            return;
        }
        case BotRotationDsl::Set::OwnAuras:
        case BotRotationDsl::Set::TargetAuras:
        {
            Unit* const owner = set == BotRotationDsl::Set::OwnAuras ? static_cast<Unit*>(bot) : victim;
            if (!owner)
                return;

            for (auto const& entry : owner->GetAppliedAuras())
                out.push_back(BotRotationDsl::Element{ nullptr, entry.second->GetBase() });
            return;
        }
        case BotRotationDsl::Set::InTheWay:
        case BotRotationDsl::Set::Objectives:
        case BotRotationDsl::Set::PartyFights:
        case BotRotationDsl::Set::InRange:
            // The target blocks' sets - only the target layer's source collects them.
            return;
        case BotRotationDsl::Set::PartyMembers:
        {
            // The family's `ctx.group.members()` - the bot's party on its own map, the
            // bot included (a group's member list carries it), and the bot alone when ungrouped
            // (the solo branches). Dead members are skipped, exactly as the family's own loops do.
            bool grouped = false;
            if (Group* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                {
                    grouped = true;
                    Player* const member = reference.GetSource();
                    if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive())
                        continue;
                    out.push_back(BotRotationDsl::Element{ member, nullptr });
                }
            if (!grouped)
                out.push_back(BotRotationDsl::Element{ bot, nullptr });
            return;
        }
    }
}

void BotRotationMgr::QueueCastVerification(Player* bot, Unit* target, uint32 spellId, SpellInfo const* spellInfo, char const* site, uint64 healthBefore,
    int32 powerBefore, int32 runesBefore, int64 poolBefore)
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
        BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
            .UInt("spell", spellId).Str("site", site).Str("why", skipReason).Int("power_before", powerBefore).Int("runes_before", runesBefore).Emit();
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
        BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
            .UInt("spell", queue.front().SpellId).Str("site", queue.front().Site).Str("why", "dropped_unchecked_queue_full").Emit();
        queue.pop_front();
    }

    // A spell cast on an enemy is read as damage even when the core rates it positive (a scripted
    // strike's DUMMY effect, Chaos Strike): its outcome on that target is the health it removes.
    bool const positive = spellInfo->IsPositive() && !bot->IsValidAttackTarget(target);
    queue.push_back(PendingCast{ target->GetGUID(), spellId, healthBefore,
        positive, getMSTime(), delay, site, bot->GetDistance(target), castGuid, castMs, 0, nullptr, powerBefore, runesBefore, poolBefore,
        triggerCastId, triggeredAuraOnly });
}

void BotRotationMgr::NoteTriggeredAura(WorldObject* caster, ObjectGuid originalCastId, Unit const* target, uint32 auraSpellId)
{
    // Called for every aura a triggered spell applies; a non-bot pays the two tests below.
    if (originalCastId.IsEmpty() || !caster || caster->GetTypeId() != TYPEID_PLAYER || !target)
        return;
    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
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
    RecentDamageSum& sum = _recentDamage[player->GetGUID()];
    sum.Amount = DecayRecentDamage(sum.Amount, sum.AtMs, now) + double(amount);
    sum.AtMs = now;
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

    if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false) && record.CastMs > 0)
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
                BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                    .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "failed_cast_end")
                    .Str("cancel_site", BotCastCancelSiteName(cancel->Site)).Str("result", rn ? std::string(rn) : std::to_string(uint32(cancel->Result)))
                    .UInt("cast_ms", cancel->CastMs).Bool("moving", cancel->Moving).Real("distance", target ? bot->GetDistance(target) : -1.0f)
                    .Real("cast_distance", pending.CastDistance).Bool("caster_dead", cancel->CasterDead).Emit();
                continue;
            }
            BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "cancelled_by_core")
                .Str("cancel_site", BotCastCancelSiteName(cancel->Site)).Str("result", rn ? std::string(rn) : std::to_string(uint32(cancel->Result)))
                .UInt("left_ms", cancel->LeftMs).UInt("cast_ms", cancel->CastMs).Bool("moving", cancel->Moving)
                .UInt("by_spell", cancel->BySpell).Bool("caster_dead", cancel->CasterDead).Emit();
            continue;
        }

        Unit* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
        if (!target)
        {
            BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "target_gone").Emit();
            continue;
        }

        // A cast whose outcome is the bot's own Stagger pool (Purifying Brew) is read from
        // that pool. A purify clears at least half of it; one drain tick in the read window takes a
        // twentieth, so a drop of a quarter or more is the cast's own.
        if (pending.PoolBefore >= 0)
        {
            int64 const poolAfter = StaggerPool(bot);
            bool const cleared = pending.PoolBefore > 0 && poolAfter * 4 <= pending.PoolBefore * 3;
            BotEvent("Combat", "rotation", cleared ? "cast_verified" : "cast_unverified")
                .Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .Int("pool_from", pending.PoolBefore).Int("pool_to", poolAfter).Str("site", pending.Site)
                .Str("why", cleared ? "" : (pending.PoolBefore > 0 ? "the Stagger pool did not drop by a quarter" : "no Stagger pool at the cast"))
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now))
                .Int("power_before", pending.PowerBefore).Int("runes_before", pending.RunesBefore).Emit();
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
            BotEvent("Combat", "rotation", triggeredAura ? "cast_verified" : "cast_unverified")
                .Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .UInt("triggered_aura", triggeredAura ? *triggeredAura : 0).Bool("aura", bool(triggeredAura)).Str("site", pending.Site)
                .Str("why", triggeredAura ? std::string() : coreMiss != SPELL_MISS_NONE
                    ? Trinity::StringFormat("the core's hit result for this cast was {} - a legitimate no-effect, not a silent no-op", SpellMissInfoName(coreMiss))
                    : std::string("no aura from the cast's triggered spell on the target"))
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now)).UInt("deferrals", pending.Deferrals)
                .Int("power_before", pending.PowerBefore).Int("runes_before", pending.RunesBefore).Emit();
            continue;
        }

        uint64 const healthAfter = target->GetHealth();
        bool const auraLanded = target->HasAura(pending.SpellId);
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
            BotEvent("Combat", "rotation", "cast_verified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .UInt("hp_from", pending.HealthBefore).UInt("hp_to", healthAfter).Bool("aura", auraLanded).Bool("heal_landed", healLanded).Str("site", pending.Site)
                .Real("cast_distance", pending.CastDistance).Real("read_distance", bot->GetDistance(target)).UInt("deferrals", pending.Deferrals)
                .Str("deferred_by", pending.Deferrals ? (pending.DeferredBy ? pending.DeferredBy : "the cast's end") : "")
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now))
                .Int("power_before", pending.PowerBefore).Int("runes_before", pending.RunesBefore).Emit();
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


        BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
            .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("site", pending.Site).Str("why", why)
            .UInt("hp_from", pending.HealthBefore).UInt("hp_to", healthAfter)
            .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now)).UInt("deferrals", pending.Deferrals).Emit();
    }

}

namespace
{
    // The conjure log. A rotation cast of Conjure Refreshment (190336) or Create Healthstone
    // (6201) that the core accepts remembers the carried count of the item it makes; a later tick
    // that sees the count rise says so once (`conjured:`). Read from the bags only - no core hook.
    struct ConjureWatch
    {
        uint32 Spell = 0;
        std::array<uint32, 2> Items{};
        std::array<uint32, 2> Before{};
        uint32 StartMs = 0;
    };
    constexpr uint32 CONJURE_WATCH_MS = 15000;
    std::mutex ConjureLock;
    std::unordered_map<ObjectGuid, ConjureWatch> ConjureWatches;

    std::array<uint32, 2> ConjureItems(uint32 spellId)
    {
        switch (spellId)
        {
            case 190336: return { 80610, 0 };       // Conjure Refreshment -> Conjured Mana Pudding (solo)
            case 6201:   return { 5512, 235895 };   // Create Healthstone -> Healthstone / Bloodstone
            default:     return { 0, 0 };
        }
    }

    void NoteConjureCast(Player* bot, uint32 spellId)
    {
        std::array<uint32, 2> const items = ConjureItems(spellId);
        if (!items[0])
            return;
        ConjureWatch watch;
        watch.Spell = spellId;
        watch.Items = items;
        for (size_t i = 0; i < items.size(); ++i)
            watch.Before[i] = items[i] ? bot->GetItemCount(items[i]) : 0;
        watch.StartMs = getMSTime();
        std::lock_guard<std::mutex> lock(ConjureLock);
        ConjureWatches[bot->GetGUID()] = watch;
    }

    void CheckConjure(Player* bot)
    {
        ConjureWatch watch;
        {
            std::lock_guard<std::mutex> lock(ConjureLock);
            auto const itr = ConjureWatches.find(bot->GetGUID());
            if (itr == ConjureWatches.end())
                return;
            watch = itr->second;
        }

        bool risen = false;
        for (size_t i = 0; i < watch.Items.size(); ++i)
        {
            if (!watch.Items[i])
                continue;
            uint32 const now = bot->GetItemCount(watch.Items[i]);
            if (now > watch.Before[i])
            {
                risen = true;
                BotEvent("Items", "gear", "conjured").Bot(bot).UInt("spell", watch.Spell).UInt("item", watch.Items[i])
                    .UInt("count", now - watch.Before[i]).Emit();
            }
        }

        if (risen || GetMSTimeDiffToNow(watch.StartMs) > CONJURE_WATCH_MS)
        {
            std::lock_guard<std::mutex> lock(ConjureLock);
            ConjureWatches.erase(bot->GetGUID());
        }
    }
}

bool BotRotationMgr::RunDslRotation(Player* bot, BotRotationDsl::Program const& program, bool debug)
{
    BotRotationDsl::Context ctx(bot, bot->GetVictim(), *this);
    // The first rule that wanted to cast and what stopped it, for `Combat.rotation.idle`.
    BotRotationState& idleState = StateFor(bot);
    BotStrategy const* const strategy = ResolveRotationCached(bot, idleState).Strategy;
    std::string const& strategyName = strategy ? strategy->Name : _defaultStrategy;
    idleState.IdleWhy.clear();
    idleState.IdleSpell = 0;
    idleState.IdleLine = 0;
    auto noteBlocked = [&idleState](std::string why, uint32 blockedSpell, uint32 line)
    {
        if (!idleState.IdleWhy.empty())
            return;
        idleState.IdleWhy = std::move(why);
        idleState.IdleSpell = blockedSpell;
        idleState.IdleLine = line;
    };

    bool const sittingToRecover = !bot->IsInCombat() && !bot->IsStandState()
        && (sBotQuestMgr->IsDrinking(bot) || sBotQuestMgr->IsEating(bot)) && !IsReadyForCombat(bot);

    // Whether a hostile cast target sees the bot, by the core's own test (`Spell::CheckCast`: the line runs from the
    // target to the caster, M2 models ignored; a charge's line ignores none), read once per unit per walk.
    Unit* sightUnit = nullptr;
    bool sightSees = true;
    auto seesForCast = [&](Unit* unit, SpellInfo const* info)
    {
        if (info->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT) || DisableMgr::IsDisabledFor(DISABLE_TYPE_SPELL, info->Id, nullptr, SPELL_DISABLE_LOS)
            || (unit->IsCreature() && unit->ToCreature()->CanIgnoreLineOfSightWhenCastingOnMe()))
            return true;
        if (info->HasEffect(SPELL_EFFECT_CHARGE) && info->NeedsExplicitUnitTarget())
            return unit->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
        if (sightUnit != unit)
        {
            sightUnit = unit;
            sightSees = unit->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
        }
        return sightSees;
    };

    for (BotRotationDsl::Rule const& rule : program.Rules())
    {
        // The early match reads the target-side gates on whatever `StepTarget` the previous rule
        // left (or the victim). A `party_member` or `group_tank` rule's health gate is about the
        // ally it is about to resolve, so the early match does not veto that rule: it is matched
        // after the target resolves (a projected band read on the victim refused Life
        // Cocoon whenever the healer had one, and Time Dilation / Blessing of Sacrifice read the
        // tank's projection the same way). The early answer still gates the rule's "heals nothing"
        // line, as before.
        ctx.PartyMemberStep = false;
        BotPerf::Scope earlyScope(BotPerf::Id::RotationGuardMatch);
        bool const earlyMatch = BotRotationDsl::Program::Match(rule, ctx);
        earlyScope.Stop();
        if (!earlyMatch && rule.Action.Target != BotRotationDsl::TargetKind::PartyMember
            && rule.Action.Target != BotRotationDsl::TargetKind::GroupTank)
            continue;

        BotRotationDsl::Action const& action = rule.Action;

        // Out of combat a bot sitting with a drink or food aura below its `ready` line casts nothing: the
        // cast stands it up (NoteCastPrepared), the aura ends and the drink rule uses the next item - a Holy
        // paladin's Beacon of Light swap burned its 20 Conjured Mana Buns in seconds. `use_item` and
        // `cancel_channel` (the stand-up once ready) still run.
        if (sittingToRecover && (action.Kind == BotRotationDsl::ActionKind::Cast || action.Kind == BotRotationDsl::ActionKind::CastAt
            || action.Kind == BotRotationDsl::ActionKind::PetCast))
            continue;

        // `noop` (the mapper's `DoNothing`) is an idle rule that consumes the tick, and
        // `cancel_cast` (the heal swap's `DoCancelHealForSwap`) drops the in-flight cast; both are
        // id-less and target-less, and both block later rules exactly like a cast.
        if (action.Kind == BotRotationDsl::ActionKind::Noop)
            return true;
        if (action.Kind == BotRotationDsl::ActionKind::CancelCast)
        {
            bot->InterruptNonMeleeSpells(false);
            return true;
        }
        // `cancel_channel` ends the channel / stands the bot up; nothing to cancel falls
        // through to the next rule.
        if (action.Kind == BotRotationDsl::ActionKind::CancelChannel)
        {
            if (!CancelChannel(bot))
                continue;
            return true;
        }

        // `use_item <category>` uses the strongest usable bag item of the category on the bot
        // itself. No item, a cooldown or the item's aura already up falls through to the next rule
        // (the tick is not consumed), like an unresolved cast.
        if (action.Kind == BotRotationDsl::ActionKind::UseItem)
        {
            BotConsumables::Category const category = BotConsumables::Category(action.ItemCategory);
            uint32 itemEntry = 0, itemSpell = 0;
            if (BotConsumables::Use(bot, category, bot->IsInCombat(), itemEntry, itemSpell) != BotConsumables::UseResult::Used)
                continue;
            sBotQuestMgr->NoteConsumable(bot, category, itemSpell);
            return true;
        }

        // `use_trinket` uses the first ready on-use trinket effect. Nothing ready falls through like an unresolved
        // cast. A use ends the tick even off the global cooldown: an instant cast prepared this tick executes on the
        // spell's next update, and a cast started in the same tick would cancel it.
        if (action.Kind == BotRotationDsl::ActionKind::UseTrinket)
        {
            if (sittingToRecover)
                continue;
            uint32 itemEntry = 0, itemSpell = 0;
            if (BotConsumables::UseTrinket(bot, ctx.UnitFor(BotRotationDsl::TargetKind::Victim), itemEntry, itemSpell)
                != BotConsumables::UseResult::Used)
                continue;
            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "use_trinket").Str("strategy", strategyName)
                    .UInt("item", itemEntry).UInt("spell", itemSpell).UInt("line", rule.Line).Emit();
            return true;
        }

        if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
        {
            // `start_attack a else b else c`: the first kind that resolves wins (the grammar's own
            // chain), and the bot then swings at it - the same `Attack` + `MoveChase` the row-based
            // walker's engage does, including the mount gate (`Unit::Attack` refuses a mounted bot).
            Unit* target = nullptr;
            for (BotRotationDsl::TargetKind kind : action.Chain)
            {
                target = ctx.UnitFor(kind);
                if (target)
                    break;
            }
            if (!target)
                continue;

            // The posture's engage (dismount, attack, chase).
            BotAI::EngageTarget(bot, target, MoveOwner::Assist, "start_attack");
            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "start_attack").Str("strategy", strategyName)
                    .Str("target", target->GetName()).UInt("line", rule.Line).Emit();
            return true;
        }

        // The action's spell: a literal id, or the derived one resolved for *this* bot (a rotation's
        // `cast taunt` is the warrior's 355, the monk's 115546, ... - one rule, every class). A
        // derived spell the bot does not resolve (below the ability's level, a class with no taunt)
        // is not a match, exactly like an unknown literal id.
        BotPerf::Scope lookupScope(BotPerf::Id::RotationSpellLookup);
        uint32 const spellId = action.Derived == BotRotationDsl::DerivedSpell::None
            ? action.SpellId
            : sBotRotationMgr->ResolveDerivedSpellId(bot, action.Derived);
        if (!spellId)
            continue;

        SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo || spellInfo->IsPassive())
            continue;
        if (!bot->HasSpell(spellId))
            continue;

        // Resolve the engine override (Divine Toll -> Hammer of Light, ...) like the player
        // path. resolved before the default target and the gates, because both must read the
        // spell that is actually cast - Divine Toll's 60 s cooldown is always running while its override
        // Hammer of Light is offered, and Divine Toll's DUMMY effects rate it positive (default target:
        // the bot), while Hammer of Light needs an enemy. With no override `castInfo` is `spellInfo`.
        uint32 castId = spellId;
        TriggerCastFlags castFlags = TRIGGERED_NONE;
        SpellInfo const* castInfo = spellInfo;
        {
            Unit::GetCastSpellInfoResult const resolved = static_cast<Unit const*>(bot)->GetCastSpellInfo(spellInfo);
            if (resolved.SpellInfo && resolved.SpellInfo->Id != spellId)
            {
                castId = resolved.SpellInfo->Id;
                castFlags = resolved.TriggerFlag;
                castInfo = resolved.SpellInfo;
            }
        }
        lookupScope.Stop();
        // A passive override is not castable (Radiant Glory: Avenging Wrath 31884 -> the passive
        // Radiant Glory 462048, which only marks the button) - not a match, before the target and gates.
        if (castInfo->IsPassive())
        {
            // A talent can turn the button passive for good (Lifetreading 1217941 on Efflorescence 145205): the rule never
            // casts, which only this debug line shows.
            if (debug && StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 12u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "passive_override")
                    .Str("strategy", strategyName).UInt("spell", spellId).UInt("cast_id", castId).Str("site", BOT_ROTATION_SITE)
                    .UInt("line", rule.Line).Emit();
            continue;
        }
        // The refusal lines name the resolved spell when it differs from the rotation's.
        std::string const gateSpell = castId == spellId
            ? std::to_string(spellId) : Trinity::StringFormat("{} (-> {})", spellId, castId);
        // A seated bot casts only what its seat allows - the core's own answer (SpellInfo::CheckVehicle: the
        // seat's flags against the spell's, Crowley's Horse seat 5106 has no CAN_ATTACK/CAN_CAST bit), not a blanket
        // vehicle check, since some seats do cast. The rule is not a match, so the next one gets the tick; the core
        // would refuse the cast with SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW (215).
        if (bot->GetVehicle() && castInfo->CheckVehicle(bot) != SPELL_CAST_OK)
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 6u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "vehicle_seat")
                    .Str("strategy", strategyName).Str("spell", gateSpell)
                    .UInt("vehicle_entry", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("vehicle_seat", castId, rule.Line);
            continue;
        }

        // The action's own target: resolved *before* the guard, because the rule's target-side
        // gates (`target_hp_pct`, `target_aura`, `target_enemies_within`, `dot_still_running`)
        // read it - the row walker's `gateTarget`. A kind that resolves to nothing this tick is
        // not a match (the next rule gets its chance), which is the row walker's `continue` for
        // every target kind it could not fill either.
        //
        // `party_member` is the one kind whose *selection* needs the rule's own band
        // (`target_hp_pct <= N`, native's healer rules carry theirs there), so the band is read
        // off the guard before the member is picked. A rule with no band is "no band" (100), never
        // the band an earlier rule of the walk left in the context (the bandless Power Word:
        // Shield row read Pain Suppression's 30).
        if (action.Target == BotRotationDsl::TargetKind::PartyMember
            || (action.TargetExpr && BotRotationDsl::TargetPicksOnIncoming(*action.TargetExpr)))
        {
            ctx.HealBandPct = 100;
            if (rule.Guard)
                BotRotationDsl::FindHealBand(*rule.Guard, ctx.HealBandPct);
        }

        // A generic `at <pointer-gate>` / `at first(...)` target carries its gate expression on the
        // action; a named target resolves through the cached `UnitFor`.
        // The target's gate reads the row's spell: a dispel walk skips a type the row's dispel does not remove.
        ctx.StepSpell = action.SpellId;
        BotPerf::Scope targetScope(BotPerf::Id::RotationTargetResolve);
        Unit* target = action.TargetExpr ? BotRotationDsl::ResolveUnitGate(*action.TargetExpr, ctx)
                                         : ctx.UnitFor(action.Target);
        targetScope.Stop();
        ctx.StepSpell = 0;
        // An interrupt rule's kick goes to the cast the bot is assigned, not only its victim's.
        if (RuleIsInterruptAction(rule))
            if (Unit* const assigned = AssignedKickCaster(bot))
                if (assigned->IsAlive() && ctx.UnitFor(BotRotationDsl::TargetKind::Interruptible) == assigned)
                    target = assigned;
        Unit* castTarget = target;
        if (action.Target == BotRotationDsl::TargetKind::None && !action.TargetExpr)
        {
            // `cast <id>` with no target: the engine's derived default - the current victim when the spell
            // can only target an enemy (its explicit target mask names an enemy and no ally/party/raid; a
            // dummy-effect spell such as Hand of Gul'dan rates positive yet needs one), else the bot when
            // the spell is positive, else the victim (the row walker's own derivation for a step with no
            // condition row). A hostile spell with nothing to cast it on is not a match.
            castTarget = !SpellNeedsEnemyTarget(castInfo) && castInfo->IsPositive()
                ? static_cast<Unit*>(bot)
                : ctx.UnitFor(BotRotationDsl::TargetKind::Victim);
            if (!castTarget)
                continue;
        }
        else if (!target)
        {
            // A `party_member` rule with nobody to heal is the healer's own "heals nothing" line
            //, logged on *change* rather than once per tick: it is the one
            // place both halves of the anti-overheal gate are visible ("nobody is below the band",
            // "a heal is already in flight"), which a human watching the party frame cannot see
            // any other way.
            if (action.Target == BotRotationDsl::TargetKind::PartyMember && earlyMatch)
            {
                HealPick const pick = ResolvePartyHealTarget(bot, ctx.HealBandPct);
                HealLogState& log = StateFor(bot).HealLog;
                if (log.Reason != pick.Reason)
                {
                    log.SpellId = spellId;
                    log.Target.Clear();
                    log.Reason = pick.Reason;
                    FightSpan(BotEvent("Combat", "heal", "nothing").Bot(bot), bot).Str("reason", pick.Reason).UInt("spell", spellId)
                        .UInt("band_pct", uint32(ctx.HealBandPct)).Emit();
                }
            }
            continue;
        }

        // `StepTarget` stays null for an action that named no target: the target-side gates then
        // read the victim, exactly as they do for a `self`/no-target action.
        ctx.StepTarget = target;
        ctx.StepSpell = action.SpellId;

        ctx.PartyMemberStep = action.Target == BotRotationDsl::TargetKind::PartyMember;
        BotPerf::Scope stepScope(BotPerf::Id::RotationGuardMatch);
        bool const matched = BotRotationDsl::Program::Match(rule, ctx);
        stepScope.Stop();
        ctx.PartyMemberStep = false;
        ctx.StepSpell = 0;
        if (!matched)
            continue;
        BotPerf::Scope gatesScope(BotPerf::Id::RotationCastGates);

        // A charge or leap is not started while one is already moving the bot (see
        // `SpellMovesCaster`); the walk goes on to the next rule, which is not a refusal.
        if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING) && SpellMovesCaster(castInfo))
            continue;

        // While the bot moves, a spell the core would refuse or break for the move (`Spell::CheckMovement`: a cast time
        // with the Movement interrupt flag, or a channel that does not allow movement, unless the caster may cast it
        // while moving) is not started: the walk goes on to the instants below it in the same tick, and the bot is not
        // turned to face a target for a cast the core refuses with SPELL_FAILED_MOVING. The cast time is the one the core
        // casts with: the caster's cast time modifiers (`WorldObject::ModSpellCastTime`) make a spell instant (Maelstrom
        // Weapon's Lightning Bolt at 5 stacks).
        int32 movingCastTime = 0;
        if (bot->isMoving())
        {
            movingCastTime = int32(castInfo->CalcCastTime());
            if (movingCastTime > 0)
                bot->ModSpellCastTime(castInfo, movingCastTime);
        }
        if (bot->isMoving() && !bot->CanCastSpellWhileMoving(castInfo)
            && ((movingCastTime > 0 && castInfo->InterruptFlags.HasFlag(SpellInterruptFlags::Movement))
                || (castInfo->IsChanneled() && !castInfo->IsMoveAllowedChannel())))
        {
            if (debug && StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 13u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "moving")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("moving", castId, rule.Line);
            continue;
        }

        // A hostile spell at an enemy the bot does not see is not started: the core refuses it with
        // SPELL_FAILED_LINE_OF_SIGHT. The stand (`BotAI::UpdateStandSpot`) walks the bot back into sight, or the target
        // rule (`BotAI::DropSightBlockedVictim`) leaves the enemy for one it sees.
        if (castTarget && castTarget != bot && !castInfo->IsPositive() && !bot->IsFriendlyTo(castTarget)
            && !seesForCast(castTarget, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 14u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "out_of_sight")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                    .Str("target", castTarget->GetName()).Emit();
            noteBlocked("out_of_sight", castId, rule.Line);
            continue;
        }

        // A spell at a hostile unit outside its range is not started: the core refuses it with SPELL_FAILED_OUT_OF_RANGE
        // (`Spell::CheckRange`). A melee step while the bot is still on its way to its victim falls through to the next
        // rule (a gap closer, a ranged filler); the walk brings the victim into reach.
        if (action.Kind == BotRotationDsl::ActionKind::Cast && castTarget && castTarget != bot && !bot->IsFriendlyTo(castTarget)
            && (castInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_CORPSE_MASK)))
        {
            float maxRange = 0.0f, distance = 0.0f;
            if (CastOutOfRange(bot, castTarget, castInfo, maxRange, distance))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 18u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "out_of_range")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("distance", distance).Real("max_range", maxRange)
                        .Bool("moving", bot->isMoving()).Emit();
                noteBlocked("out_of_range", castId, rule.Line);
                continue;
            }
        }

        // In a dungeon run a charge or leap at a unit lands where the bot's own walk there would be refused (an
        // un-engaged creature's aggro radius reaches the unit's point: a Shadowy Attendant 12 yd from Baron Silverlaine),
        // so it is not started; a `Group.pull.move_refused` row (kind gap_closer) says so, and the walk goes on.
        if (SpellMovesCaster(castInfo) && castTarget && castTarget != bot && bot->GetMap() && bot->GetMap()->IsDungeon()
            && !sBotDungeonMgr->MemberMoveAllowed(bot, castTarget->GetPositionX(), castTarget->GetPositionY(),
                castTarget->GetPositionZ(), "gap_closer"))
            continue;

        // A charge or leap is not started while the bot walks out of an encounter cast aimed at it, carries a carried aura's
        // area to its drop or waits on the drop for the aura to end, or escapes a hazard: a Charge back to its victim undoes
        // the walk.
        if (SpellMovesCaster(castInfo))
            if (BotAI const* const walker = dynamic_cast<BotAI const*>(bot->GetAI()))
            {
                float dropX = 0.0f;
                float dropY = 0.0f;
                if (walker->IsEncounterWalkingOut() || walker->IsHazardEscaping() || walker->GetCarriedSpot(dropX, dropY))
                    continue;
            }

        // A charge or leap whose way to its target runs through an announced line or cone (Soul Transfer's beam) is not
        // started: it lands the bot in the shape as it lands.
        if (SpellMovesCaster(castInfo) && castTarget && castTarget != bot
            && BotEncounter::WalkEntersFrontShape(bot, castTarget->GetPositionX(), castTarget->GetPositionY()))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 17u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "through_front_shape")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                    .Str("target", castTarget->GetName()).Emit();
            noteBlocked("through_front_shape", castId, rule.Line);
            continue;
        }

        // A charge or leap that lands inside an engaged encounter's no-go disk (a well that hurts whoever stands in it)
        // is not started, and the walk goes on to the next rule. A leap lands at the target's point, a charge at the
        // target's combat reach on the bot's side (`ChargeLandingPoint`). A bot already standing in the disk's clearance
        // band at its target (in melee of a boss beside the well) is not moved deeper by a charge that lands no more than
        // a yard further in, so that charge is cast.
        if (SpellLandsCaster(castInfo) && castTarget && castTarget != bot)
        {
            BotEncounter::NoGo noGo;
            float landX = 0.0f, landY = 0.0f;
            ChargeLandingPoint(bot, castTarget, castInfo, landX, landY);
            float const clearance = bot->GetCombatReach() + 1.0f;
            if (BotEncounter::ActiveNoGo(bot, noGo)
                && BotEncounter::InsideNoGo(noGo, landX, landY, clearance)
                && (!BotEncounter::InsideNoGo(noGo, bot->GetPositionX(), bot->GetPositionY(), clearance)
                    || std::hypot(landX - noGo.X, landY - noGo.Y) < std::hypot(bot->GetPositionX() - noGo.X, bot->GetPositionY() - noGo.Y) - 1.0f))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 15u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_no_go")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName())
                        .Real("target_no_go_yd", std::hypot(castTarget->GetPositionX() - noGo.X, castTarget->GetPositionY() - noGo.Y))
                        .Real("land_no_go_yd", std::hypot(landX - noGo.X, landY - noGo.Y)).Emit();
                noteBlocked("lands_in_no_go", castId, rule.Line);
                continue;
            }
            // Nor one that lands in a liquid that hurts the bot (a flying target over a venom pool): the liquid step-out
            // walks the bot back out at once. A bot in melee reach of its target is not carried far.
            if (!bot->IsImmuneToEnvironmentalDamage() && !bot->IsWithinMeleeRange(castTarget))
            {
                float landZ = bot->GetMap()->GetHeight(bot->GetPhaseShift(), landX, landY, castTarget->GetPositionZ() + 2.0f, true, 50.0f);
                if (!std::isfinite(landZ) || landZ <= INVALID_HEIGHT)
                    landZ = castTarget->GetPositionZ();
                if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(bot, landX, landY, landZ); liquid.Contact && liquid.Harmful)
                {
                    if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 19u))
                        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_liquid")
                            .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                            .Str("target", castTarget->GetName()).UInt("liquid", liquid.Entry).Real("land_x", landX).Real("land_y", landY)
                            .Real("land_z", landZ).Emit();
                    noteBlocked("lands_in_liquid", castId, rule.Line);
                    continue;
                }
            }
        }

        if (action.Kind == BotRotationDsl::ActionKind::PetCast)
        {
            Pet* const pet = bot->GetPet();
            if (!pet)
                continue;
            if (Unit* const petTarget = pet->GetVictim())
                castTarget = petTarget;
        }

        if (!castTarget)
            castTarget = bot;

        // A refusal names the `file:line` that made it, once per
        // (bot, spell, reason). The two checks below are the engine's own gates - the spell's own
        // cooldown and the global cooldown - and the cast-result line below carries the core's
        // own result. Without the citation a rotation that casts nothing is a silent no-op.
        // During the route's pack retreat only instants start - a cast-time or channelled
        // spell roots the bot while the retreat's re-aim needs it to move.
        if ((castInfo->IsChanneled() || castInfo->CalcCastTime() > 0) && sBotQuestMgr->IsRetreating(bot))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 5u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "retreat_cast_time")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("retreat_cast_time", castId, rule.Line);
            continue;
        }
        // While the in-instance hazard escape is under way, a spell that would hold the
        // bot in place does not start - the escape cancelled the last one, and a new one would
        // stop the point move again before it launches (MotionMaster runs before the AI tick).
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
            ai && ai->IsHazardEscaping() && BotAI::CastHoldsInPlace(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 7u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "hazard_escape")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("hazard_escape", castId, rule.Line);
            continue;
        }
        // Nor a cast or channel that would still run when a scripted impact the bot stands in is due to be walked out of
        // (`BotHazard::ImpactDueInMs`): the walk would stop it. The instants go out meanwhile.
        if (BotAI::CastHoldsInPlace(bot, castInfo))
        {
            int32 const dueInMs = BotHazard::ImpactDueInMs(bot);
            int32 const holdMs = castInfo->IsChanneled() ? std::max(castInfo->GetDuration(), 0) : int32(castInfo->CalcCastTime());
            if (dueInMs >= 0 && holdMs > dueInMs)
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 23u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "impact_due")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Int("due_in_ms", dueInMs).Int("hold_ms", holdMs)
                        .Str("site", BOT_ROTATION_SITE).Emit();
                noteBlocked("impact_due", castId, rule.Line);
                continue;
            }
        }
        // Nor while the stand walks the bot back into casting reach or sight of its victim: the cast would stop the walk
        // where the victim is still out of reach, and the instants below it still go out on the way.
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
            ai && ai->IsStandWalking() && BotAI::CastHoldsInPlace(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 16u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "stand_walk")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("stand_walk", castId, rule.Line);
            continue;
        }
        // A friendly non-melee cast at another unit is not started while a targeting-interference aura refuses it
        // (the `Spell::CheckCast` test, SPELL_FAILED_VISION_OBSCURED): a target expression the heal selectors do not
        // filter (`first(party_members, ...)`) falls through to the next rule instead of failing every tick.
        if (castTarget && castTarget != bot && bot->IsFriendlyTo(castTarget) && castInfo->DmgClass != SPELL_DAMAGE_CLASS_MELEE
            && !castInfo->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT) && InterferenceRefuses(bot, castTarget))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 10u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "interference")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName())
                    .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("interference", castId, rule.Line);
            continue;
        }
        // A stun or root at a spread add that a hold covers, or that another bot's tactic order holds, is left to the
        // tactic orders (an area one by its main target: the cast target, or the victim of a spell cast round the bot).
        if (uint32 heldMs = 0; char const* const why = BotEncounter::RotationHoldRefusal(bot,
                castTarget && castTarget != bot ? castTarget : bot->GetVictim(), castInfo, heldMs))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 29u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "tactic_hold")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("reason", why).UInt("held_ms", heldMs)
                    .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("tactic_hold", castId, rule.Line);
            continue;
        }
        if (!bot->GetSpellHistory()->IsReady(castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 1u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "ready")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("ready", castId, rule.Line);
            continue;
        }
        if (bot->GetSpellHistory()->HasGlobalCooldown(castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 2u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "gcd")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("gcd", castId, rule.Line);
            continue;
        }

        // A dispel cure removes every aura of its type, so a target (or the bot itself)
        // carrying a listed do-not-dispel aura of a type this spell covers is not cast on; the rule
        // falls through like any other gate-false. Only an effect that removes something counts: its
        // value with the caster's spell mods is the count `Spell::EffectDispel` removes, so a 0-point
        // effect (Purify 527's disease effect without the talent) does not refuse the cure's live type.
        if (castTarget && castInfo->HasEffect(SPELL_EFFECT_DISPEL) && BotRotationDsl::DoNotDispelAuraOn(castTarget, DISPEL_NONE))
        {
            uint32 covered = 0;
            for (SpellEffectInfo const& effect : castInfo->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_DISPEL)
                    && bot->ApplyEffectModifiers(castInfo, effect.EffectIndex, effect.CalcValue(bot, nullptr, castTarget)) > 0.0)
                    covered |= SpellInfo::GetDispelMask(DispelType(effect.MiscValue));
            uint32 listed = 0;
            for (uint32 type = DISPEL_MAGIC; !listed && type < DISPEL_MAX; ++type)
                if (covered & (1u << type))
                    listed = BotRotationDsl::DoNotDispelAuraOn(castTarget, DispelType(type));
            if (listed)
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 9u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "do_not_dispel")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName()).UInt("aura", listed)
                        .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
                noteBlocked("do_not_dispel", castId, rule.Line);
                continue;
            }
        }
        // Only the tank opens - a non-tank's hostile spell does not start on a creature that is not already
        // fighting the party while the run's tank is alive (`BotDungeonMgr::OpenAllowed`).
        if (castTarget != bot && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo)) && !sBotDungeonMgr->OpenAllowed(bot, castTarget, "rotation"))
        {
            noteBlocked("only_tank_opens", castId, rule.Line);
            continue;
        }
        // ... and an area spell does not start where it would reach one (Multi-Shot, Shuriken Storm, a pet's area):
        // any spell with an enemy area (its own or a periodic trigger's - a self aura reads as positive), the
        // tank's too (`AreaOpenAllowed` lets the tank's pack and whatever fights the party through).
        {
            bool casterCentered = false;
            float areaRadius = BotDungeonMgr::EnemyAreaRadius(castInfo, bot, casterCentered);
            // An area that ticks round the caster for the aura's duration moves with it: the walk the caster may make
            // meanwhile is part of what it reaches.
            if (areaRadius > 0.0f && (casterCentered || castTarget == bot) && castInfo->GetDuration() > 0
                && std::any_of(castInfo->GetEffects().begin(), castInfo->GetEffects().end(), [](SpellEffectInfo const& effect)
                    {
                        return effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                            || effect.IsAura(SPELL_AURA_AREA_TRIGGER);
                    }))
                areaRadius += BOT_FOLLOWING_AREA_WALK_YD;
            Unit const* const centre = casterCentered || castTarget == bot ? static_cast<Unit const*>(bot) : castTarget;
            if (areaRadius > 0.0f && !sBotDungeonMgr->AreaOpenAllowed(bot, centre->GetPositionX(), centre->GetPositionY(),
                    centre->GetPositionZ(), areaRadius, "rotation_area", castInfo->Id, true, bot, castTarget))
            {
                noteBlocked("only_tank_opens", castId, rule.Line);
                continue;
            }
        }
        // ... nor where its area reaches the body of a creature that is not hostile and must not be fought
        // (BotAggroMap::IsStrikeHazard): the area lands on it and starts that fight. A creature the spell's own area
        // selection drops (`BotDungeonMgr::AreaSelects`: Dark Harvest and Darkglare reach only the caster's dotted enemies)
        // is not reached.
        {
            bool casterCentered = false;
            float const areaRadius = BotDungeonMgr::EnemyAreaRadius(castInfo, bot, casterCentered);
            Unit* const centre = casterCentered || !castTarget || castTarget == bot ? bot : castTarget;
            if (areaRadius > 0.0f)
            {
                BotPerf::Scope const hazardScope(BotPerf::Id::RotationStrikeHazard);
                int32 const above = sConfigMgr->GetIntDefault("Bot.Target.MaxLevelAbove", 3);
                std::list<Creature*> around;
                Trinity::AllWorldObjectsInRange check(centre, areaRadius + 60.0f);
                Trinity::CreatureListSearcher searcher(centre, around, check);
                Cell::VisitGridObjects(centre, searcher, areaRadius + 60.0f);
                Creature const* hazard = nullptr;
                for (Creature const* c : around)
                    if (c != castTarget && BotAggroMap::IsStrikeHazard(c, bot, above)
                        && centre->GetExactDist(c) <= areaRadius + c->GetCombatReach() + 1.0f
                        && BotDungeonMgr::AreaSelects(bot, castInfo, castTarget, const_cast<Creature*>(c)))
                    {
                        hazard = c;
                        break;
                    }
                if (hazard)
                {
                    if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 11u))
                        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "strike_hazard")
                            .Str("strategy", strategyName).Str("spell", gateSpell).UInt("hazard_entry", hazard->GetEntry())
                            .Real("radius", areaRadius).Real("hazard_yd", centre->GetExactDist(hazard)).Str("site", BOT_ROTATION_SITE)
                            .UInt("line", rule.Line).Emit();
                    noteBlocked("strike_hazard", castId, rule.Line);
                    continue;
                }
            }
        }
        if (castTarget != bot)
        {
            BotAI::FaceForAction(bot, castTarget);
            // A spell whose heal lands later with no explicit target (Verdant
            // Embrace: jump 373514 -> 396557 -> 361195) falls back to the caster's selection
            // (Spell::InitExplicitTargets), as a player's would. A player selects the ally it heals;
            // a bot that never selects heals itself.
            if (castTarget->IsPlayer() && bot->IsFriendlyTo(castTarget))
                bot->SetSelection(castTarget->GetGUID());
        }
        if (BotTravelMgr::OnFlightLeg(bot))
        {
            noteBlocked("on_flight_leg", castId, rule.Line);
            continue;
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        // Ghost Wolf refuses every spell marked not-while-shapeshifted (SPELL_FAILED_NOT_SHAPESHIFT); a player's
        // client leaves the form before such a cast. The kit holds the form while the bot breaks off (`leaving`,
        // the pack retreat); afterwards the first such cast drops it, so the rotation casts again.
        // The aura is the test, not a form id: Ghost Wolf applies two shapeshift effects (forms 16 and 48, both
        // "Ghost Wolf" in SpellShapeshiftForm) and the unit's form is the last one applied, 48.
        if (BotAI::InGhostWolf(bot) && castInfo->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK
            && !sBotQuestMgr->IsRetreating(bot) && !sBotQuestMgr->IsLeaving(bot))
        {
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "unshift").UInt("form", uint32(bot->GetShapeshiftForm()))
                .Str("strategy", strategyName).UInt("spell", castId).UInt("line", rule.Line).Emit();
            BotAI::LeaveGhostWolf(bot);
        }

        // `cast ... pool` - the rule's gates pass; when the spell costs more power than the bot
        // has, the tick ends on this rule (no lower rule spends the power it waits for; the swing goes on)
        // and one `Combat.rotation.pool` span covers the wait. The cost is the core's own (`CalcPowerCost`,
        // with the bot's modifiers), read before `CastSpell`, so a pooled wait is never a NO_POWER refusal.
        if (action.Pool)
        {
            Powers shortPower = POWER_MANA;
            int32 shortNow = 0;
            int32 shortCost = 0;
            bool shortfall = false;
            for (SpellPowerCost const& cost : castInfo->CalcPowerCost(bot, castInfo->GetSchoolMask()))
                if (cost.Amount > 0 && int32(bot->GetPower(cost.Power)) < cost.Amount)
                {
                    shortfall = true;
                    shortPower = cost.Power;
                    shortNow = int32(bot->GetPower(cost.Power));
                    shortCost = cost.Amount;
                    break;
                }
            if (shortfall)
            {
                BotRotationState& state = StateFor(bot);
                state.Pool.SeenThisTick = true;
                if (state.Pool.Open && (state.Pool.CastId != castId || state.Pool.Line != rule.Line))
                    ClosePoolWait(bot, state, "rule_dropped");
                if (!state.Pool.Open)
                {
                    state.Pool.Open = true;
                    state.Pool.SpellId = spellId;
                    state.Pool.CastId = castId;
                    state.Pool.Line = rule.Line;
                    state.Pool.StartMs = getMSTime();
                    float const regen = bot->GetPowerRegen(shortPower);
                    uint32 const expectedMs = regen > 0.0f ? uint32(float(shortCost - shortNow) * 1000.0f / regen) : 0;
                    FightSpan(BotEvent("Combat", "rotation", "pool").Bot(bot), bot).Str("what", "open").Str("strategy", strategyName)
                        .UInt("spell", spellId).UInt("cast_id", castId).UInt("line", rule.Line).Int("power", int32(shortPower))
                        .Int("power_now", shortNow).Int("cost", shortCost).Real("regen", regen).UInt("expected_ms", expectedMs).Emit();
                }
                return true;
            }
        }

        // Capture the enemy cast instance this rule is aimed
        // at *before* the kick lands - an instant interrupt clears the victim's cast inside the
        // CastSpell call, and with it the instance the claim and the kick line are keyed on.
        bool const interruptAction = RuleIsInterruptAction(rule);
        Spell* interruptCast = nullptr;
        ObjectGuid interruptCastId;
        uint32 interruptSpellId = 0;
        int64 interruptRemainingMs = 0;
        uint8 interruptRank = BOT_INTERRUPT_NO_RANK;
        if (interruptAction && castTarget && castTarget != bot)
        {
            bool scheduled = false;
            int64 const window = KickWindowFor(bot, castTarget, interruptRank, scheduled);
            interruptCast = FindInterruptibleCast(castTarget, bot, window, interruptRemainingMs);
            if (interruptCast)
            {
                // An instant kick frees the victim's `Spell` inside the CastSpell call, so the
                // instance must be recorded before that call, not read after it.
                interruptCastId = interruptCast->m_castId;
                interruptSpellId = interruptCast->m_spellInfo ? interruptCast->m_spellInfo->Id : 0;
            }
        }

        // Take the claim here, immediately before the cast is issued - never on a mere predicate
        // evaluation. A cast the core then refuses releases it below, so a backup can still kick.
        bool const interruptClaimEnabled = sConfigMgr->GetBoolDefault("Bot.Rotation.InterruptClaim", true);
        bool const kickWasAssigned = interruptCast && AssignedKickCaster(bot) == castTarget;
        // An instance with a controller records the kick on its order board at SPELL_CAST_OK (`FireKickOrder`).
        bool const kickOrders = interruptCast && KickOrdersControlled(castTarget);
        if (interruptCast && interruptClaimEnabled && !kickOrders)
            sBotRotationMgr->ClaimInterruptCast(bot, castTarget, interruptCast, interruptRemainingMs);

        // Fault injection (`Bot.Debug.InterruptClaimMiss`): the first taker of a
        // cast claims it but does not cast, simulating a kick that was accepted and then missed.
        // Other bots then log `interrupt-claim-skip`, the claim is freed as `kick-missed` after the
        // grace, and a backup really casts on the same cast instance.
        if (interruptCast && interruptClaimEnabled
            && sConfigMgr->GetBoolDefault("Bot.Debug.InterruptClaimMiss", false)
            && sBotRotationMgr->InterruptInjectMiss(interruptCastId, interruptRemainingMs))
        {
            sBotRotationMgr->MarkInterruptClaimKicked(castTarget);
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "claim_inject").UInt("victim_entry", castTarget->GetEntry())
                .UInt("victim_guid", castTarget->GetGUID().GetCounter()).UInt("cast_id", interruptCastId.GetCounter())
                .UInt("spell", interruptSpellId).UInt("rank", uint32(interruptRank)).UInt("remaining_ms", interruptRemainingMs).Emit();
            continue;
        }

        // A raid buff (Fortitude, Arcane Intellect, Battle Shout, Mark of the Wild, Skyfury) recast while the same
        // members within its reach still lack it changes nothing: a repeat waits a minute, any repeat ten seconds.
        if (spellId == 21562 || spellId == 1459 || spellId == 6673 || spellId == 1126 || spellId == 462854)
        {
            uint32 lacking = 0;
            if (Group const* const group = bot->GetGroup())
            {
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player const* const member = reference.GetSource();
                    if (member && member->IsAlive() && member->GetMap() == bot->GetMap() && bot->GetDistance(member) <= 40.0f
                        && !member->HasAura(spellId))
                        ++lacking;
                }
            }
            else if (!bot->HasAura(spellId))
                lacking = 1;
            uint32 const nowMs = GameTime::GetGameTimeMS();
            auto& last = StateFor(bot).RaidBuffCasts[spellId];
            if (last.first && getMSTimeDiff(last.first, nowMs) < (last.second == lacking ? 60000u : 10000u))
                continue;
            last = { nowMs ? nowMs : 1, lacking };
        }

        gatesScope.Stop();
        BotPerf::Scope const castScope(BotPerf::Id::RotationCastIssue);
        // An instant spell applies its damage inside `CastSpell`, so the verifier's baseline is read
        // here, before the cast, not after it.
        uint64 const healthBeforeCast = castTarget->GetHealth();
        uint64 const casterHealthBefore = bot->GetHealth();
        // The resource the cast spends, read before it (the cast's verification line carries it).
        int32 const powerBeforeCast = int32(bot->GetPower(bot->GetPowerType()));
        int32 const runesBeforeCast = bot->GetClass() == CLASS_DEATH_KNIGHT ? int32(std::popcount(bot->GetRunesState())) : -1;
        // Purifying Brew's outcome is the Stagger pool it clears, read before the cast.
        int64 const poolBeforeCast = castId == SPELL_PURIFYING_BREW ? StaggerPool(bot) : -1;

        // The party heal line's projection, read before the cast (an instant heal lands
        // inside `CastSpell` and would already be in the member's window), and only when the line
        // will print. `healPick` is the selection as this rule saw it, for the `heal predict:` line.
        bool const partyHeal = action.Target == BotRotationDsl::TargetKind::PartyMember
            || (action.TargetExpr && BotRotationDsl::TargetPicksOnIncoming(*action.TargetExpr));
        HealProjection healProjection;
        HealPick healPick;
        bool healLineDue = false;
        if (partyHeal)
        {
            HealLogState const& log = StateFor(bot).HealLog;
            healLineDue = log.SpellId != spellId || log.Target != castTarget->GetGUID() || !log.Reason.empty();
            if (healLineDue)
            {
                ProjectedHealthPct(bot, castTarget, &healProjection);
                if (debug)
                    healPick = ResolvePartyHealTarget(bot, ctx.HealBandPct);
            }
        }

        // The override's pre-cast line only under Bot.Rotation.Debug (an accepted override logs below).
        if (castId != spellId && debug)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "override").UInt("spell", spellId).UInt("cast_id", castId).Emit();
        SpellCastResult const result = castId == spellId
            ? bot->CastSpell(static_cast<WorldObject*>(castTarget), spellId)
            : bot->CastSpell(static_cast<WorldObject*>(castTarget), castId, CastSpellExtraArgs(castFlags));
        if (spellId == 34428 && result == SPELL_CAST_OK) // Victory Rush: its AfterCast heals the caster 10% (118779)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "victory_rush_heal").UInt("hp_from", casterHealthBefore)
                .UInt("hp_to", bot->GetHealth()).UInt("max_hp", bot->GetMaxHealth())
                .Int("gain", int64(bot->GetHealth()) - int64(casterHealthBefore)).UInt("ten_pct", bot->CountPctFromMaxHealth(10)).Emit();
        if (spellId == 1231411) // per-cast classification of the Recuperate rule (P1)
        {
            char const* const rn = SpellCastResultName(result);
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "recuperate")
                .Str("result", result == SPELL_CAST_OK ? std::string("success") : (rn ? std::string(rn) : std::to_string(uint32(result))))
                .Bool("mounted", bot->IsMounted()).Bool("resting", sBotQuestMgr->IsResting(bot)).Real("hp", bot->GetHealthPct()).Emit();
        }
        if (result == SPELL_CAST_OK)
            NoteConjureCast(bot, spellId);
        // A raid haste spell or a cooldown of a minute or more cast in an instance: whether it was a boss fight and
        // whether the pre-pull phase's opener row cast it (the cooldown reserve's and the opener's measure).
        if (result == SPELL_CAST_OK && bot->GetMap() && bot->GetMap()->Instanceable())
        {
            static constexpr uint32 hasteSpells[] = { 80353, 2825, 32182, 390386, 264667 };
            bool const haste = std::find(std::begin(hasteSpells), std::end(hasteSpells), castId) != std::end(hasteSpells);
            uint32 const cooldownMs = std::max(castInfo->RecoveryTime, castInfo->CategoryRecoveryTime);
            bool const opener = rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_PrePullOpener);
            if (opener)
                NotePrePullOpenerCast(bot);
            if (haste || cooldownMs >= 60000 || opener)
            {
                InstanceScript const* const instance = bot->GetInstanceScript();
                Unit* const victimNow = bot->GetVictim();
                FightSpan(BotEvent("Combat", "cooldown", "cast").Bot(bot), bot).UInt("spell", castId).UInt("line", rule.Line)
                    .Bool("haste", haste).Bool("opener", opener).UInt("cooldown_ms", cooldownMs)
                    .Bool("encounter", instance && instance->IsEncounterInProgress()).Bool("in_combat", bot->IsInCombat())
                    .UInt("target_entry", castTarget->ToCreature() ? castTarget->GetEntry() : 0)
                    .UInt("victim_entry", victimNow && victimNow->ToCreature() ? victimNow->GetEntry() : 0).Emit();
            }
        }
        // A cast started while the bot walks: what its walk is spent on.
        if (result == SPELL_CAST_OK && bot->isMoving() && bot->IsInCombat())
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "moving_cast").UInt("spell", castId)
                .UInt("line", rule.Line).Emit();
        if (result == SPELL_CAST_OK && castTarget->IsPlayer())
            if (char const* const externalRow = ExternalRowKind(rule))
            {
                // An external row's cast fires its order on the controller's board (or is recorded as the bot's own).
                uint64 const orderId = FireExternalOrder(bot, castTarget, castInfo);
                FightSpan(BotEvent("Combat", "rotation", "external_cast").Bot(bot), bot).UInt("spell", castId)
                    .Str("target", castTarget->GetName()).UInt("target_guid", castTarget->GetGUID().GetCounter()).UInt("line", rule.Line)
                    .Str("row", externalRow).UInt("order_id", orderId).Real("target_hp_pct", castTarget->GetHealthPct()).Emit();
            }
        if (result == SPELL_CAST_OK && castTarget->IsPlayer() && castInfo->HasEffect(SPELL_EFFECT_DISPEL) && bot->IsFriendlyTo(castTarget))
        {
            // A dispel row's cast fires its order on the controller's board (or is recorded as the bot's own).
            uint64 const orderId = FireDispelOrder(bot, castTarget, castInfo);
            FightSpan(BotEvent("Combat", "rotation", "dispel_cast").Bot(bot), bot).UInt("spell", castId)
                .Str("target", castTarget->GetName()).UInt("target_guid", castTarget->GetGUID().GetCounter()).UInt("line", rule.Line)
                .Str("row", action.TargetExpr && ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_AssignedDispelTarget) ? "assigned" : "own")
                .UInt("order_id", orderId).Emit();
        }
        if (result == SPELL_CAST_OK && rule.Guard)
        {
            // A row that reads the projection's gates takes its claim and reports it.
            if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_SelfDeadly))
                OnTimelineDefensiveCast(bot, castInfo);
            else if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_GroupCooldownClaimed))
                OnTimelineGroupCooldownCast(bot, castInfo);
            else if (castTarget->IsPlayer() && castTarget != bot)
            {
                bool const reservation = action.TargetExpr && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_ElemDeadly)
                    || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_ElemDeadlyByAbility));
                OnTimelineExternalCast(bot, castTarget, castInfo, reservation);
            }
        }
        if (result == SPELL_CAST_OK)
        {
            // An accepted override cast (one line per cast; the pre-cast line is Bot.Rotation.Debug's).
            if (castId != spellId && !debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "override").UInt("spell", spellId).UInt("cast_id", castId).Emit();
            // The pooled rule cast - its wait is over.
            if (action.Pool)
            {
                BotRotationState& state = StateFor(bot);
                state.Pool.SeenThisTick = true;
                if (state.Pool.Open)
                    ClosePoolWait(bot, state, state.Pool.CastId == castId && state.Pool.Line == rule.Line ? "cast" : "rule_dropped");
            }

            // Hand the rule's `empower N` rank to the channel; `Spell::update` releases at N.
            if (action.EmpowerRank && castInfo->IsEmpowerSpell())
                for (CurrentSpellTypes type : { CURRENT_CHANNELED_SPELL, CURRENT_GENERIC_SPELL })
                    if (Spell* current = bot->GetCurrentSpell(type))
                        if (current->GetSpellInfo()->Id == castId)
                        {
                            current->SetEmpowerWantedRank(action.EmpowerRank);
                            break;
                        }

            // One line per interrupt actually cast - the acceptance's unit
            // of measurement, keyed on the enemy cast instance (`cast <castKey>`) so the A/B can
            // count kicks per cast. `claim claimed` is a kick this bot claimed; `off` is a kick
            // cast with the claim feature disabled.
            if (interruptCast)
            {
                BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "kick").UInt("victim_entry", castTarget->GetEntry())
                    .UInt("victim_guid", castTarget->GetGUID().GetCounter()).UInt("cast_id", interruptCastId.GetCounter())
                    .UInt("spell", interruptSpellId).UInt("rank", uint32(interruptRank)).UInt("remaining_ms", interruptRemainingMs)
                    .Str("claim", interruptClaimEnabled ? "claimed" : "off").Bool("assigned", kickWasAssigned)
                    .Bool("own_victim", castTarget == bot->GetVictim()).Emit();
                // Stamp the accepted kick so a cast still running
                // after the grace is released as `kick-missed` and a backup can take over.
                if (kickOrders)
                    sBotRotationMgr->FireKickOrder(bot, castTarget, interruptCastId, interruptSpellId, spellId);
                else
                    sBotRotationMgr->MarkInterruptClaimKicked(castTarget);
            }

            // The party heal gets its own line, once per decision change: who
            // healed whom is what a human in the dungeon looks for in the log, and the rotation's
            // generic cast line is behind `Bot.Rotation.Debug`.
            if (partyHeal && healLineDue)
            {
                HealLogState& log = StateFor(bot).HealLog;
                log.SpellId = spellId;
                log.Target = castTarget->GetGUID();
                log.Reason = std::string_view();

                // The projection the pick ranked on, and its terms - the net rate of the
                // member's window (with the window's own damage, healing, hits and span, so a reader
                // can recompute the rate), each enemy cast landing inside the look-ahead, and the
                // melee swings due. The terms are omitted with the key at 0 (projected = now).
                HealProjection const& p = healProjection;
                bool const predicting = sBotHealPredict->IsEnabled();
                std::string incoming;
                std::string predicted;
                if (predicting)
                {
                    for (HealProjection::Cast const& cast : p.Casts)
                    {
                        if (!cast.Source)
                            incoming += Trinity::StringFormat("{}{:.0f}% spell {} from '{}' in {:.1f} s{}{}{}",
                                incoming.empty() ? "" : " + ", cast.Pct, cast.SpellId, cast.Caster, cast.InSeconds,
                                cast.LandsInSeconds > cast.InSeconds + 0.05f
                                    ? Trinity::StringFormat(", hit in {:.1f} s", cast.LandsInSeconds) : std::string(),
                                cast.Learned ? " learned" : "", cast.Halved ? " halved" : "");
                        else
                            predicted += Trinity::StringFormat("{}{:.0f}% spell {} from '{}' ({}) on '{}' in {:.1f} s, hit in {:.1f} s{}{}{}",
                                predicted.empty() ? "" : " + ", cast.Pct, cast.SpellId, cast.Caster, cast.Source,
                                castTarget->GetName(), cast.InSeconds, cast.LandsInSeconds,
                                cast.SplitOver > 1 ? Trinity::StringFormat(" split over {}", cast.SplitOver) : std::string(),
                                cast.Learned ? " learned" : "", cast.Halved ? " halved" : "");
                    }
                    if (p.Swings > 0.0f)
                        incoming += Trinity::StringFormat("{}swing {:.0f}% ({:.4g} swings)", incoming.empty() ? "" : " + ",
                            p.SwingPct, p.Swings);
                }
                {
                    BotEvent ev("Combat", "heal", "cast");
                    FightSpan(ev.Bot(bot), bot).Str("target", castTarget->GetName()).UInt("spell", spellId).UInt("band_pct", uint32(ctx.HealBandPct))
                        .Real("now_pct", p.NowPct).Real("projected_pct", p.ProjectedPct);
                    if (predicting)
                        ev.Real("net_pct_per_sec", p.NetPctPerSec).UInt("window_hits", p.WindowHits).Real("window_damage_pct", p.WindowDamagePct)
                            .Real("window_heal_pct", p.WindowHealPct).Real("window_s", p.WindowSeconds).Str("incoming", incoming);
                    // Which side of the loss term won, and the SmartAI predicted casts.
                    if (predicting && p.IncomingPredict)
                        ev.Real("loss_pct", p.LossPct).Real("rate_loss_pct", p.RateLossPct).Real("damage_rate_pct_per_sec", p.DamageRatePctPerSec)
                            .Real("look_ahead_s", float(sBotHealPredict->GetPredictMs()) / 1000.0f).Real("due_pct", p.EventsLossPct)
                            .Real("heal_rate_pct_per_sec", p.HealRatePctPerSec).Str("predicted", predicted);
                    ev.Emit();
                }

                // The projection changed the pick: the health now alone would have healed another member.
                if (debug && healPick.Target == castTarget && healPick.NowPick && healPick.NowPick != castTarget)
                    FightSpan(BotEvent("Combat", "heal", "predict").Bot(bot), bot).Str("target", castTarget->GetName())
                        .Real("now_pct", healPick.TargetNowPct).Real("projected_pct", healPick.TargetProjectedPct)
                        .Str("over", healPick.NowPick->GetName()).Real("over_now_pct", healPick.NowPickNowPct)
                        .Real("over_projected_pct", healPick.NowPickProjectedPct).Emit();
            }

            // The peel chain gets its own line: a `Taunt` on the enemy that is
            // on a party member, or an `Intervene`-style peel onto the dying member, is exactly
            // what the strategy A/B counts.
            if ((action.Target == BotRotationDsl::TargetKind::Untaunted
                 || action.Target == BotRotationDsl::TargetKind::LowestAlly) && castTarget)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "peel").Str("strategy", strategyName)
                    .UInt("spell", spellId).Str("target", castTarget->GetName()).UInt("target_entry", castTarget->GetEntry())
                    .Real("target_hp", castTarget->GetHealthPct())
                    .Str("on", action.Target == BotRotationDsl::TargetKind::Untaunted && castTarget->GetVictim()
                        ? castTarget->GetVictim()->GetName() : std::string()).Emit();

            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "cast").Str("strategy", strategyName)
                    .UInt("spell", spellId).Str("target", castTarget->GetName()).UInt("line", rule.Line).Emit();

            // A summon-pet cast logs the pet state the rotation's `has_pet`/`pet_is_summon_of`
            // gates read on this tick (`summon-of` is the gate's answer for this spell): a
            // re-summon while the pet is out names which gate passed.
            if (debug && spellInfo->HasEffect(SPELL_EFFECT_SUMMON_PET))
            {
                Pet* const pet = bot->GetPet();
                std::string marks;
                for (uint32 mark : { 17735u, 19647u, 30213u, 3110u })
                    marks += Trinity::StringFormat(" {}={}", mark, pet && pet->HasSpell(mark) ? 1 : 0);
                uint32 summonEntry = 0;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    if (effect.IsEffect(SPELL_EFFECT_SUMMON_PET))
                        summonEntry = uint32(effect.MiscValue);
                marks += Trinity::StringFormat(" summon-of={}", pet && summonEntry && pet->GetEntry() == summonEntry ? 1 : 0);
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "pet_probe").Str("strategy", strategyName)
                    .UInt("spell", spellId).UInt("line", rule.Line).Str("pet_guid", bot->GetPetGUID().ToString())
                    .Bool("resolved", pet != nullptr).UInt("pet_entry", pet ? pet->GetEntry() : 0).Bool("alive", pet && pet->IsAlive())
                    .Bool("in_world", pet && pet->IsInWorld()).Bool("loading", pet && pet->IsLoading())
                    .UInt("pet_spells", pet ? uint32(pet->m_spells.size()) : 0).Str("marks", marks).Emit();
            }

            // Queue the ground-truth check for this accepted cast.
            QueueCastVerification(bot, castTarget, castId, castInfo, BOT_ROTATION_SITE, healthBeforeCast, powerBeforeCast, runesBeforeCast, poolBeforeCast);
            return true;
        }

        // The kick never started (range, line of sight, silenced, dead, ...):
        // release the claim so a backup gets its turn rather than the cast being left unkicked
        // behind a stale claim.
        if (interruptCast && interruptClaimEnabled && !kickOrders)
            sBotRotationMgr->ReleaseInterruptClaim(castTarget, "cast-failed");
        {
            char const* const refusedName = SpellCastResultName(result);
            noteBlocked(refusedName ? refusedName : std::to_string(uint32(result)), castId, rule.Line);
        }

        // The core's own refusal, named. The result is the core's
        // `Spell::CheckCast` (`Spell.cpp:5745`, reached through `WorldObject::CastSpell`,
        // `Object.cpp:2222`); the site is this call. One line per (bot, spell) per 5 s bucket, so a
        // rotation that keeps asking for an impossible cast does not flood and a lasting refusal stays visible.
        bool logRefusal;
        if (result == SPELL_FAILED_NO_POWER)
        {
            uint32 const bucket = getMSTime() / 5000u + 1;
            uint32& stored = StateFor(bot).NoPowerLogBucket[castId];
            logRefusal = stored != bucket;
            stored = bucket;
        }
        else
            logRefusal = StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 3u);
        if (logRefusal)
        {
            char const* const resultName = SpellCastResultName(result);
            BotEvent refused("Combat", "rotation", "cast_refused");
            FightSpan(refused.Bot(bot), bot).Str("strategy", strategyName).Str("spell", gateSpell)
                .Str("result", resultName ? resultName : "unmapped result").UInt("result_id", uint32(result))
                .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                .Str("target", castTarget ? castTarget->GetName() : std::string()).Bool("target_friendly", castTarget && bot->IsFriendlyTo(castTarget));
            if (result == SPELL_FAILED_NO_POWER)
            {
                // Which power is short, and by how much.
                Powers const pt = bot->GetPowerType();
                refused.Int("power", int(pt)).UInt("power_now", bot->GetPower(pt)).UInt("power_max", bot->GetMaxPower(pt));
                int p2 = -1;
                for (uint32 p = 0; p < MAX_POWERS; ++p)
                    if (Powers(p) != pt && bot->GetPowerIndex(Powers(p)) < MAX_POWERS_PER_CLASS && bot->GetMaxPower(Powers(p)) > 0)
                    {
                        p2 = int(p);
                        break;
                    }
                if (p2 >= 0)
                    refused.Int("power2", p2).UInt("power2_now", bot->GetPower(Powers(p2))).UInt("power2_max", bot->GetMaxPower(Powers(p2)));
                else
                    refused.Int("power2", -1).UInt("power2_now", 0).UInt("power2_max", 0);
                std::string cost;
                for (SpellPowerCost const& c : castInfo->CalcPowerCost(bot, castInfo->GetSchoolMask()))
                    cost += Trinity::StringFormat("{}{}:{}", cost.empty() ? "" : " ", int(c.Power), c.Amount);
                refused.Str("cost", cost);
            }
            refused.Emit();
        }
        else if (castId != spellId && debug)
        {
            // Under Bot.Rotation.Debug an override cast prints its pre-cast line on every attempt; its
            // refusal is closed the same way when the throttled REFUSED line was written earlier (without the debug key neither line is written, so the override follows the refusal throttle).
            char const* const resultName = SpellCastResultName(result);
            FightSpan(BotEvent("Combat", "rotation", "cast_refused").Bot(bot), bot).Bool("again", true).Str("strategy", strategyName)
                .Str("spell", gateSpell).Str("result", resultName ? resultName : "unmapped result").UInt("result_id", uint32(result))
                .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
        }
    }

    return false;
}

// ---------------------------------------------------------------------------------------------------------
// Per-cast kick assignment from the party timeline.
// ---------------------------------------------------------------------------------------------------------

namespace
{
    constexpr int64 BOT_KICK_STEP_IN_MIN_LEFT_MS = BOT_INTERRUPT_MIN_REMAINING_MS;   // arrive with this much of the cast left
    constexpr float BOT_KICK_MELEE_KICK_RANGE = 8.0f;                                // a kick up to this far is a melee kick

    // The enemy cast instance of \a caster that is the timeline entry \a spellId, or null.
    Spell* KickableCast(Unit* caster, uint32 spellId, Unit* kicker)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* spell = caster->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell || !spell->m_spellInfo || spell->m_spellInfo->Id != spellId)
                continue;
            if ((spell->getState() == SPELL_STATE_CHANNELING
                || (spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0.0f))
                && spell->m_spellInfo->CanBeInterrupted(kicker, caster))
                return spell;
        }
        return nullptr;
    }

    enum KickFit : int { KICK_NONE = 0, KICK_IN_RANGE = 1, KICK_STEP_IN = 2 };

    // Whether \a bot can kick \a caster with \a remainingMs of the cast left: where it stands (in range with line of
    // sight), by stepping in (a melee damage dealer, caster within Bot.Timeline.KickStepInYards, arriving with
    // >= 350 ms left) or not. \a why is the verdict's reason.
    KickFit EvaluateKicker(Player* bot, SpellInfo const* kick, Unit* caster, int64 remainingMs, std::string& why)
    {
        if (!bot->IsAlive())
        {
            why = "dead";
            return KICK_NONE;
        }
        if (!kick)
        {
            why = "not_ready";
            return KICK_NONE;
        }
        if (!KickStopsCaster(bot, kick, caster))
        {
            why = "caster_immune";
            return KICK_NONE;
        }
        if (KickInRange(bot, kick, caster))
        {
            why = "in_range";
            return KICK_IN_RANGE;
        }
        float const range = kick->GetMaxRange(false, bot);
        if (range > BOT_KICK_MELEE_KICK_RANGE)
        {
            why = bot->GetDistance(caster) > range ? "out_of_range" : "no_los";
            return KICK_NONE;
        }
        if (sBotLfgMgr->IsPartyTank(bot))
        {
            why = "tank_no_step_in";
            return KICK_NONE;
        }
        if (sBotRotationMgr->IsPartyHealer(bot))
        {
            why = "healer_no_step_in";
            return KICK_NONE;
        }
        float const distance = bot->GetDistance(caster);
        if (distance > sBotTimeline->KickStepInYards())
        {
            why = Trinity::StringFormat("beyond_step_in_yards({:.1f})", distance);
            return KICK_NONE;
        }
        float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
        int64 const travelMs = int64(std::max(0.0f, distance - 4.0f) / speed * 1000.0f);
        if (remainingMs - travelMs < BOT_KICK_STEP_IN_MIN_LEFT_MS)
        {
            why = Trinity::StringFormat("too_late_to_arrive(travel {} ms of {})", travelMs, remainingMs);
            return KICK_NONE;
        }
        why = Trinity::StringFormat("step_in(travel {} ms)", travelMs);
        return KICK_STEP_IN;
    }

    /// The kick order board's timing: the interrupt band's last window, the miss grace and the step-in arrival.
    BotKickPlan::Config KickPlanConfig()
    {
        BotKickPlan::Config config;
        config.MinRemainingMs = uint32(BOT_INTERRUPT_MIN_REMAINING_MS);
        config.MissGraceMs = BOT_INTERRUPT_CLAIM_MISS_GRACE_MS;
        config.StepInMinLeftMs = uint32(BOT_KICK_STEP_IN_MIN_LEFT_MS);
        return config;
    }

    bool KickSkipOnce(ObjectGuid bot, uint64 castKey, uint32 higherSpell)
    {
        static std::mutex lock;
        static std::set<std::tuple<ObjectGuid, uint64, uint32>> logged;
        std::lock_guard<std::mutex> guard(lock);
        if (logged.size() > 4000)
            logged.clear();
        return logged.emplace(bot, castKey, higherSpell).second;
    }
}

// ---- The consumers of the survival projection. ----

namespace
{
    /// What \a info does for \a target when cast by \a healer, read from its effects: damage taken reduced
    /// (SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN), damage redirected (SPELL_AURA_SPLIT_DAMAGE_PCT), an absorb
    /// (SPELL_AURA_SCHOOL_ABSORB, through the heal reader's shield amount) and a death turned into a share of the
    /// maximum health (a healing-modifier aura beside a dummy effect that names the share). True when it protects.
    bool ProtectionOf(Player* healer, Unit* target, SpellInfo const* info, BotTimeline::ExternalClaim& claim)
    {
        bool healingMod = false;
        float dummyPct = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN)
            {
                float const value = float(effect.CalcValue(healer, nullptr, target));
                if (value < 0.0f)
                    claim.ReducePct += -value / 100.0f;
            }
            else if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_SPLIT_DAMAGE_PCT)
                claim.SplitPct += float(effect.CalcValue(healer, nullptr, target)) / 100.0f;
            else if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_MOD_HEALING_PCT)
                healingMod = true;
            else if (effect.IsEffect(SPELL_EFFECT_DUMMY))
                dummyPct = float(effect.CalcValue(healer, nullptr, target));
        }
        if (healingMod && dummyPct > 0.0f && dummyPct <= 100.0f)
            claim.RescuePct = dummyPct / 100.0f;
        if (Player* const targetPlayer = target->ToPlayer())
            if (SpellHealsOrShields(info))
            {
                std::vector<HealHit> hits;
                CollectHealEffects(healer, info, target, { targetPlayer }, 0, 0, false, 60000, 1.0f, 0, hits);
                for (HealHit const& hit : hits)
                    if (hit.Shield && hit.Member == targetPlayer)
                        claim.Absorb += hit.Amount;
            }
        claim.ReducePct = std::min(claim.ReducePct, 1.0f);
        claim.SplitPct = std::min(claim.SplitPct, 1.0f);
        return claim.ReducePct > 0.0f || claim.SplitPct > 0.0f || claim.Absorb > 0.0f || claim.RescuePct > 0.0f;
    }

    std::string DriverTextOf(BotTimeline::Entry const& entry)
    {
        return Trinity::StringFormat("{} '{}' spell {} '{}' ({})", entry.SpellId ? "cast" : "melee", entry.CasterName, entry.SpellId,
            entry.SpellName, entry.Source);
    }

    std::pair<ObjectGuid, uint64> PartyKeyOf(Unit* member)
    {
        Player* const player = member->ToPlayer();
        Group const* const group = player ? player->GetGroup() : nullptr;
        return { group ? group->GetGUID() : member->GetGUID(), (uint64(member->GetMap()->GetInstanceId()) << 32) | member->GetMap()->GetId() };
    }
}

BotTimeline::View BotRotationMgr::TimelineViewOf(Unit* member, BotTimeline::ExternalClaim const* extra, BotTimeline::ListPtr* listOut, BotTimeline::View* afterOut) const
{
    BotTimeline::View view;
    if (!sBotTimeline->IsEnabled() || !member || !member->IsPlayer() || !member->IsAlive() || !member->GetMap())
        return view;
    BotTimeline::ListPtr const list = listOut && *listOut ? *listOut : AcquireTimeline(member);
    if (listOut)
        *listOut = list;
    if (!list)
        return view;
    uint32 index = 0;
    for (; index < list->Members.size(); ++index)
        if (list->Members[index].Guid == member->GetGUID())
            break;
    if (index >= list->Members.size())
        return view;
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 const age = now - list->BuiltMs;
    auto const [partyKey, mapKey] = PartyKeyOf(member);
    std::vector<BotTimeline::ExternalClaim> claims = sBotTimeline->ClaimsFor(partyKey, mapKey, member->GetGUID(), now);
    // With \a afterOut the view is walked twice on the same kick decisions: as it stands, and with \a extra's effect.
    std::vector<BotTimeline::ExternalClaim> claimsWithExtra = claims;
    if (extra)
        claimsWithExtra.push_back(*extra);
    if (extra && !afterOut)
        claims = claimsWithExtra;

    // A cast bar entry is covered when its caster holds an open kick assignment (not yet kicked) whose kicker is ready
    // and reaches the caster (in range, or a step-in that arrives with the cast's last 350 ms).
    auto const kicked = [&](uint32 entryIndex) -> bool
    {
        BotTimeline::Entry const& entry = list->Entries[entryIndex];
        if (!sBotTimeline->KickAssign() || !entry.SpellId || !entry.Interruptible)
            return false;
        {
            // An instance with a controller: the cast is covered while an order on it is open and its kicker is alive.
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(member);
            if (kickBoard.Controlled())
            {
                for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
                    if (order.Target == entry.Caster && order.Spell == entry.SpellId && BotKickPlan::IsOpen(order.State))
                        if (Player const* const holder = ObjectAccessor::GetPlayer(*member, order.Bot); holder && holder->IsAlive())
                            return true;
                return false;
            }
        }
        if (!IsCastBarSource(entry))
        {
            // A predicted cast whose bar opens within the assignment's reaction time (500 ms) is covered when a party kicker
            // is ready and reaches the caster: the assignment is made the moment the bar exists.
            if (entry.DueMs > age + 500)
                return false;
            Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster);
            Group const* const group = member->ToPlayer()->GetGroup();
            if (!caster || !caster->IsAlive() || !group)
                return false;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const kicker = reference.GetSource())
                    if (kicker->IsAlive() && kicker->GetMap() == member->GetMap() && sBotMgr->IsBotLoggedIn(kicker->GetGUID()))
                        if (SpellInfo const* const kick = ReadyKickSpell(kicker))
                        {
                            std::string why;
                            if (EvaluateKicker(kicker, kick, caster, int64(entry.LandMs), why) != KICK_NONE)
                                return true;
                        }
            return false;
        }
        ObjectGuid holderGuid;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(member);
            auto const itr = kickBoard->InterruptClaims.find(entry.Caster);
            if (itr == kickBoard->InterruptClaims.end() || !itr->second.Assigned || itr->second.KickIssuedMs != 0 || itr->second.SpellId != entry.SpellId)
                return false;
            holderGuid = itr->second.Holder;
        }
        Player* const holder = ObjectAccessor::FindPlayer(holderGuid);
        Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster);
        if (!holder || !caster || !caster->IsAlive())
            return false;
        SpellInfo const* const kick = ReadyKickSpell(holder);
        std::string why;
        int64 const remaining = int64(entry.LandMs) - int64(age);
        return kick && EvaluateKicker(holder, kick, caster, remaining, why) != KICK_NONE;
    };
    std::map<uint32, bool> memo;
    auto const memoKicked = [&](uint32 entryIndex) -> bool
    {
        auto const found = memo.find(entryIndex);
        if (found != memo.end())
            return found->second;
        return memo[entryIndex] = kicked(entryIndex);
    };
    BotTimeline::View const result = sBotTimeline->Evaluate(*list, index, now, memoKicked, claims);
    if (afterOut)
        *afterOut = sBotTimeline->Evaluate(*list, index, now, memoKicked, claimsWithExtra);
    return result;
}

uint32 BotRotationMgr::TimelineDeadlyCount(Unit* anchor) const
{
    if (!sBotTimeline->IsEnabled() || !anchor || !anchor->IsPlayer() || !anchor->GetMap())
        return 0;
    Group const* const group = anchor->ToPlayer()->GetGroup();
    uint32 count = 0;
    if (!group)
        return TimelineViewOf(anchor).DeadlyClaimed ? 1 : 0;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const partyMember = reference.GetSource())
            if (partyMember->GetMap() == anchor->GetMap() && partyMember->IsAlive() && TimelineViewOf(partyMember).DeadlyClaimed)
                ++count;
    return count;
}

bool BotRotationMgr::HasOtherPartyHealer(Player* bot) const
{
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const partyMember = reference.GetSource())
                if (partyMember != bot && partyMember->IsAlive() && partyMember->GetMap() == bot->GetMap() && IsPartyHealer(partyMember)
                    && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()))
                    return true;
    return false;
}

bool BotRotationMgr::GroupCooldownBlocked(Player* bot, uint32 spell) const
{
    if (!sBotTimeline->GroupCooldown() || !bot->GetMap())
        return true;
    // On a map with a controller the group cooldown board answers (its planner ranks the healers first).
    if (std::optional<bool> const planned = CooldownOrderGate(bot, spell))
        return *planned;
    uint32 const now = GameTime::GetGameTimeMS();
    auto const [partyKey, mapKey] = PartyKeyOf(bot);
    if (sBotTimeline->GroupClaimed(partyKey, mapKey, now))
        return true;
    // Healers first: a party healer that is alive has the first 1.5 s of a window to answer with its own cooldown.
    uint32 const since = sBotTimeline->NoteGroupDeadly(partyKey, mapKey, TimelineDeadlyCount(bot) >= sBotTimeline->GroupCooldownMembers(), now);
    if (since && !IsPartyHealer(bot) && now - since < 1500)
        if (Group const* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember != bot && partyMember->IsAlive() && partyMember->GetMap() == bot->GetMap() && IsPartyHealer(partyMember)
                        && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()))
                        return true;
    return false;
}

void BotRotationMgr::OnTimelineExternalCast(Player* healer, Unit* target, SpellInfo const* info, bool reservationRow)
{
    if (!sBotTimeline->ExternalReserve() || !target || !target->IsPlayer() || !target->GetMap() || !info)
        return;
    BotTimeline::ExternalClaim claim;
    if (!ProtectionOf(healer, target, info, claim))
        return;
    if (!reservationRow && claim.ReducePct <= 0.0f && claim.SplitPct <= 0.0f)
        return;
    BotTimeline::ListPtr list;
    BotTimeline::View after;
    BotTimeline::View before;
    {
        // The claim's effect needs the driver first: walk once as it stands, then again with the effect below.
        before = TimelineViewOf(target, nullptr, &list);
    }
    if (!list || !before.Present || before.Driver < 0)
        return;
    BotTimeline::Entry const& driver = list->Entries[uint32(before.Driver)];
    uint32 const now = GameTime::GetGameTimeMS();
    auto const [partyKey, mapKey] = PartyKeyOf(target);
    claim.Party = partyKey;
    claim.MapKey = mapKey;
    claim.Caster = driver.Caster;
    claim.CasterEntry = driver.CasterEntry;
    claim.Spell = driver.SpellId;
    claim.DriverText = DriverTextOf(driver);
    claim.Target = target->GetGUID();
    claim.TargetName = target->GetName();
    claim.Healer = healer->GetGUID();
    claim.HealerName = healer->GetName();
    claim.ExternalSpell = info->Id;
    claim.ExternalName = (*info->SpellName)[LOCALE_enUS];
    claim.TakenMs = now;
    uint32 impact = 0;
    for (BotTimeline::Target const& t : driver.Targets)
        if (t.Member == target->GetGUID())
            impact = std::max(t.ImpactMs, driver.SpellId ? t.ImpactMs : driver.DueMs);
    uint32 const age = now - list->BuiltMs;
    claim.ReleaseMs = list->BuiltMs + std::max(impact, age) + 700;
    int32 const duration = info->GetDuration();
    claim.EffectEndMs = now + uint32(duration > 0 ? duration : 10000);
    BotTimeline::View const base = TimelineViewOf(target, &claim, &list, &after);
    std::string const driverText = claim.DriverText;
    float const hitPct = base.DriverAlonePct;
    if (!sBotTimeline->TakeExternal(claim))
        return;
    BotEvent("Combat", "timeline", "external").Bot(healer).Str("target", target->GetName()).UInt("target_guid", target->GetGUID().GetCounter())
        .UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS]).Str("driver", driverText)
        .UInt("driver_spell", driver.SpellId).UInt("driver_caster_guid", driver.Caster.GetCounter()).Bool("by_ability", base.ByAbility)
        .Real("driver_pct", hitPct).Real("before_lowest_pct", base.ClaimedLowestPct).Real("after_lowest_pct", after.Present ? after.ClaimedLowestPct : base.ClaimedLowestPct)
        .Bool("before_deadly", base.DeadlyClaimed).Bool("after_deadly", after.Present ? after.DeadlyClaimed : base.DeadlyClaimed)
        .Real("reduce_pct", claim.ReducePct * 100.0f).Real("split_pct", claim.SplitPct * 100.0f).Real("absorb", claim.Absorb)
        .Real("rescue_pct", claim.RescuePct * 100.0f).Bool("reservation_row", reservationRow).Bool("self", target == healer)
        .Real("hp_pct", target->GetHealthPct()).Emit();
    sBotTimeline->AddWatch("external", { { target->GetGUID(), target->GetName() } }, healer->GetName(), info->Id, now, driverText);
}

void BotRotationMgr::OnTimelineDefensiveCast(Player* bot, SpellInfo const* info)
{
    if (!sBotTimeline->PredictedDefensive() || !info)
        return;
    // The defensive fires the bot's defensive order on the controller's board (or is recorded as its own).
    FireDefensiveOrder(bot, info);
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    BotTimeline::View const view = TimelineViewOf(bot);
    if (!list || !view.Present)
        return;
    std::string drivers = view.Driver >= 0 ? DriverTextOf(list->Entries[uint32(view.Driver)]) : std::string("-");
    uint32 const now = GameTime::GetGameTimeMS();
    BotEvent("Combat", "timeline", "defensive").Bot(bot).UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS])
        .Real("projection_pct", view.ClaimedLowestPct).Real("raw_projection_pct", view.LowestPct).Str("drivers", drivers)
        .Bool("by_ability", view.ByAbility).Bool("skipped_for_external", false).Real("hp_pct", bot->GetHealthPct()).Emit();
    sBotTimeline->AddWatch("defensive", { { bot->GetGUID(), bot->GetName() } }, bot->GetName(), info->Id, now, drivers);
    // The defensive stands as a claim on the member too: a second protection on the same predicted hit is not wanted.
    if (view.Driver >= 0)
    {
        BotTimeline::ExternalClaim claim;
        if (ProtectionOf(bot, bot, info, claim))
        {
            BotTimeline::Entry const& driver = list->Entries[uint32(view.Driver)];
            auto const [partyKey, mapKey] = PartyKeyOf(bot);
            claim.Party = partyKey;
            claim.MapKey = mapKey;
            claim.Caster = driver.Caster;
            claim.CasterEntry = driver.CasterEntry;
            claim.Spell = driver.SpellId;
            claim.DriverText = drivers;
            claim.Target = bot->GetGUID();
            claim.TargetName = bot->GetName();
            claim.Healer = bot->GetGUID();
            claim.HealerName = bot->GetName();
            claim.ExternalSpell = info->Id;
            claim.ExternalName = (*info->SpellName)[LOCALE_enUS];
            claim.TakenMs = now;
            uint32 impact = 0;
            for (BotTimeline::Target const& t : driver.Targets)
                if (t.Member == bot->GetGUID())
                    impact = t.ImpactMs;
            claim.ReleaseMs = list->BuiltMs + std::max(impact, now - list->BuiltMs) + 700;
            int32 const duration = info->GetDuration();
            claim.EffectEndMs = now + uint32(duration > 0 ? duration : 10000);
            sBotTimeline->TakeExternal(std::move(claim));
        }
    }
}

void BotRotationMgr::OnTimelineGroupCooldownCast(Player* bot, SpellInfo const* info)
{
    if (!sBotTimeline->GroupCooldown() || !info || !bot->GetMap())
        return;
    uint64 const orderId = FireCooldownOrder(bot, info);
    uint32 const now = GameTime::GetGameTimeMS();
    auto const [partyKey, mapKey] = PartyKeyOf(bot);
    BotTimeline::GroupClaim claim;
    claim.Party = partyKey;
    claim.MapKey = mapKey;
    claim.Healer = bot->GetGUID();
    claim.HealerName = bot->GetName();
    claim.Spell = info->Id;
    claim.TakenMs = now;
    claim.ExpireMs = now + sBotTimeline->HorizonMs();
    std::vector<std::pair<ObjectGuid, std::string>> deadly;
    std::string names;
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const partyMember = reference.GetSource())
                if (partyMember->GetMap() == bot->GetMap() && partyMember->IsAlive() && TimelineViewOf(partyMember).DeadlyClaimed)
                {
                    deadly.emplace_back(partyMember->GetGUID(), partyMember->GetName());
                    names += (names.empty() ? "" : ",") + partyMember->GetName();
                }
    if (!sBotTimeline->TakeGroup(claim))
        return;
    BotEvent("Combat", "timeline", "group_cooldown").Bot(bot).UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS])
        .UInt("members_deadly", uint32(deadly.size())).Str("members", names).UInt("threshold", sBotTimeline->GroupCooldownMembers())
        .Bool("healer", IsPartyHealer(bot)).UInt("window_ms", sBotTimeline->HorizonMs()).UInt("order_id", orderId).Emit();
    if (!deadly.empty())
        sBotTimeline->AddWatch("group_cooldown", std::move(deadly), bot->GetName(), info->Id, now, names);
}

void BotRotationMgr::NoteDefensiveSkippedForExternal(Player* bot, BotTimeline::View const& view)
{
    uint32 const now = GameTime::GetGameTimeMS();
    if (!sBotTimeline->Throttle(Trinity::StringFormat("dskip:{}", bot->GetGUID().GetCounter()), now, 2000))
        return;
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    std::string drivers = list && view.Driver >= 0 ? DriverTextOf(list->Entries[uint32(view.Driver)]) : std::string("-");
    BotEvent("Combat", "timeline", "defensive").Bot(bot).UInt("spell", 0).Str("spell_name", "").Real("projection_pct", view.ClaimedLowestPct)
        .Real("raw_projection_pct", view.LowestPct).Str("drivers", drivers).Bool("by_ability", view.ByAbility)
        .Bool("skipped_for_external", true).Real("hp_pct", bot->GetHealthPct()).Emit();
}

Unit* BotRotationMgr::AssignedKickCaster(Player* bot) const
{
    if (!sBotTimeline->KickAssign() || !bot)
        return nullptr;
    ObjectGuid victimGuid;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (kickBoard.Controlled())
        {
            // The accepted, unfired order whose cast is open now (bound to it, or predicted and its bar opened) and ends first.
            struct Held { ObjectGuid Caster; ObjectGuid CastId; uint32 Spell; uint32 EndMs; };
            std::vector<Held> held;
            for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
                if (order.Bot == bot->GetGUID() && order.State == BotKickPlan::OrderState::Accepted)
                    held.push_back({ order.Target, order.Kick.CastId, order.Spell, order.Kick.EndMs });
            std::sort(held.begin(), held.end(), [](Held const& a, Held const& b) { return BotKickPlan::Diff(a.EndMs, b.EndMs) < 0; });
            for (Held const& order : held)
            {
                Unit* const caster = ObjectAccessor::GetUnit(*bot, order.Caster);
                if (!caster || !caster->IsAlive())
                    continue;
                Spell* const cast = KickableCast(caster, order.Spell, bot);
                if (cast && (order.CastId.IsEmpty() || cast->m_castId == order.CastId))
                    return caster;
            }
            return nullptr;
        }
        for (auto const& [guid, claim] : kickBoard->InterruptClaims)
            if (claim.Assigned && claim.Holder == bot->GetGUID() && claim.KickIssuedMs == 0)
            {
                victimGuid = guid;
                break;
            }
    }
    return victimGuid.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, victimGuid);
}

int BotRotationMgr::KickAssignVerdict(Unit* victim, Spell* cast, Unit* asker)
{
    if (!sBotTimeline->KickAssign() || !asker || !asker->IsPlayer() || !victim || !cast || !cast->m_spellInfo)
        return 0;
    BotTimeline::ListPtr const list = AcquireTimeline(asker);
    if (!list)
        return 0;
    bool listed = false;
    for (BotTimeline::Entry const& entry : list->Entries)
        if (IsCastBarSource(entry) && entry.Interruptible && entry.Caster == victim->GetGUID() && entry.SpellId == cast->m_spellInfo->Id)
        {
            listed = true;
            break;
        }

    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(victim);
    if (kickBoard.Controlled())
    {
        // The order board answers: the holder of the cast's accepted order kicks it, nobody else; a fired kick is
        // waited on; a cast the timeline lists and no order holds yet is left for the controller's next plan.
        BotKickPlan::Lane board = kickBoard.Controller()->KickLane();
        BotKickPlan::Order* order = board.LatestForCast(cast->m_castId);
        if (!order)
            if (BotKickPlan::Order* const predicted = board.Predicted(victim->GetGUID(), cast->m_spellInfo->Id))
            {
                if (predicted->Bot != asker->GetGUID() || predicted->State != BotKickPlan::OrderState::Accepted)
                    return 2;
                board.Bind(*predicted, cast->m_castId, getMSTime() + uint32(std::max<int32>(0, cast->GetRemainingCastTime())), KickPlanConfig());
                return 1;
            }
        if (order)
        {
            if (BotKickPlan::IsUnfired(order->State))
                return order->Bot == asker->GetGUID() && order->State == BotKickPlan::OrderState::Accepted ? 1 : 2;
            if (order->State == BotKickPlan::OrderState::Fired || order->State == BotKickPlan::OrderState::Landed
                || order->Bot == asker->GetGUID())
                return 2;
        }
        return listed ? 2 : 0;
    }
    if (!listed)
        return 0;

    auto const itr = kickBoard->InterruptClaims.find(victim->GetGUID());
    if (itr == kickBoard->InterruptClaims.end() || itr->second.CastId != cast->m_castId)
        return 2;
    if (!itr->second.Assigned)
        return 0;
    return itr->second.Holder == asker->GetGUID() && itr->second.KickIssuedMs == 0 ? 1 : 2;
}

void BotRotationMgr::UpdateKickAssignments(Player* bot, BotTimeline::ListPtr const& list)
{
    if (!sBotTimeline->KickAssign() || !bot)
        return;
    uint32 const nowMs = getMSTime();

    // An instance with a controller: the controller plans (`PlanKickOrders`), this bot carries its orders out.
    if (KickOrdersControlled(bot))
    {
        ExecuteKickOrders(bot, nowMs);
        return;
    }

    // ---- This bot's own part: the step-in walk, the way back, the kick outcome. ----
    struct Mine { ObjectGuid Victim; InterruptClaim Claim; };
    std::vector<Mine> mine;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        for (auto const& [guid, claim] : kickBoard->InterruptClaims)
            if (claim.Holder == bot->GetGUID())
                mine.push_back({ guid, claim });
    }
    for (Mine const& m : mine)
    {
        Unit* const caster = ObjectAccessor::GetUnit(*bot, m.Victim);
        if (m.Claim.Assigned && m.Claim.StepIn && m.Claim.KickIssuedMs == 0 && caster && caster->IsAlive())
        {
            StepInState state;
            bool begin = false;
            bool move = false;
            {
                BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
                auto itr = kickBoard->StepIn.find(bot->GetGUID());
                if (itr == kickBoard->StepIn.end())
                {
                    Unit const* const current = bot->GetVictim();
                    StepInState fresh;
                    fresh.Caster = m.Victim;
                    fresh.Previous = current && current != caster ? current->GetGUID() : ObjectGuid::Empty;
                    fresh.StartMs = nowMs;
                    itr = kickBoard->StepIn.emplace(bot->GetGUID(), fresh).first;
                    begin = true;
                }
                if (bot->GetVictim() != caster && (begin || GetMSTimeDiffToNow(itr->second.LastMoveMs) >= 400))
                {
                    itr->second.LastMoveMs = nowMs;
                    move = true;
                }
                state = itr->second;
            }
            if (move)
            {
                if (begin)
                    BotEvent("Combat", "timeline", "kick_step_in").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                        .UInt("spell", m.Claim.SpellId).Real("distance", bot->GetDistance(caster)).UInt("previous_target_guid", state.Previous.GetCounter())
                        .Emit();
                BotAI::EngageTarget(bot, caster, MoveOwner::Kick, "kick_step_in");
            }
        }

        // An assigned kicker with no victim, or out of combat, engages the caster (a player targets it); the rotation's
        // `victim and in_combat` guard then holds. A bot with a victim keeps it and kicks the caster from where it stands.
        if (m.Claim.Assigned && !m.Claim.StepIn && m.Claim.KickIssuedMs == 0 && caster && caster->IsAlive()
            && (!bot->GetVictim() || !bot->IsInCombat()) && bot->IsValidAttackTarget(caster))
        {
            bool engage = false;
            {
                BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
                uint32& last = kickBoard->KickEngageMs[bot->GetGUID()];
                if (GetMSTimeDiffToNow(last) >= 600)
                {
                    last = nowMs;
                    engage = true;
                }
            }
            if (engage)
            {
                BotEvent("Combat", "timeline", "kick_engage").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                    .UInt("spell", m.Claim.SpellId).Bool("had_victim", bot->GetVictim() != nullptr).Bool("in_combat", bot->IsInCombat()).Emit();
                BotAI::EngageTarget(bot, caster, MoveOwner::Kick, "kick_engage");
            }
        }

        if (m.Claim.KickIssuedMs != 0 && !m.Claim.OutcomeLogged)
        {
            Spell* const still = caster ? KickableCast(caster, m.Claim.SpellId, bot) : nullptr;
            bool const sameCast = still && still->m_castId == m.Claim.CastId;
            uint32 const elapsed = nowMs - m.Claim.KickIssuedMs;
            char const* result = nullptr;
            if (!sameCast)
                result = GetMSTimeDiffToNow(m.Claim.ExpireMs - BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS) >= 0x7FFFFFFFu ? "landed" : "finished";
            else if (elapsed >= BOT_INTERRUPT_CLAIM_MISS_GRACE_MS)
                result = "missed";
            if (result)
            {
                bool first = false;
                {
                    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
                    auto const itr = kickBoard->InterruptClaims.find(m.Victim);
                    if (itr != kickBoard->InterruptClaims.end() && itr->second.CastId == m.Claim.CastId && !itr->second.OutcomeLogged)
                    {
                        itr->second.OutcomeLogged = true;
                        first = true;
                    }
                }
                if (first)
                    BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "kick_result").Str("result", result).UInt("victim_entry", m.Claim.VictimEntry)
                        .UInt("victim_guid", m.Claim.VictimGuidCounter).UInt("cast_id", m.Claim.CastId.GetCounter()).UInt("spell", m.Claim.SpellId)
                        .UInt("after_ms", elapsed).Bool("assigned", m.Claim.Assigned).Emit();
            }
        }
    }

    // The way back: the kick is issued, its claim is gone or the caster is, or the step-in outlived its time.
    StepInState back;
    bool returning = false;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        auto const itr = kickBoard->StepIn.find(bot->GetGUID());
        if (itr != kickBoard->StepIn.end())
        {
            auto const claim = kickBoard->InterruptClaims.find(itr->second.Caster);
            bool const open = claim != kickBoard->InterruptClaims.end() && claim->second.Holder == bot->GetGUID() && claim->second.KickIssuedMs == 0;
            Unit const* const casterUnit = ObjectAccessor::GetUnit(*bot, itr->second.Caster);
            if (!open || !casterUnit || !casterUnit->IsAlive() || GetMSTimeDiffToNow(itr->second.StartMs) > 4000)
            {
                back = itr->second;
                returning = true;
                kickBoard->StepIn.erase(itr);
            }
        }
    }
    if (returning)
    {
        Unit* const previous = back.Previous.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, back.Previous);
        bool const returned = previous && previous->IsAlive() && bot->IsValidAttackTarget(previous);
        if (returned)
            BotAI::EngageTarget(bot, previous, MoveOwner::Kick, "kick_way_back");
        BotEvent("Combat", "timeline", "kick_step_in_return").Bot(bot).UInt("caster_guid", back.Caster.GetCounter())
            .UInt("previous_target_guid", back.Previous.GetCounter()).Bool("returned", returned).UInt("away_ms", nowMs - back.StartMs).Emit();
    }

    PartyKickPass(bot, list, nowMs);
}

void BotRotationMgr::PartyKickPass(Player* bot, BotTimeline::ListPtr const& list, uint32 nowMs)
{
    // ---- The party's part: once per list, on the kick board of the bot's instance (`KickBoardOf`). ----
    if (!list)
        return;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        uint32& built = kickBoard->KickPassBuilt[{ list->Key, list->MapKey }];
        if (built == list->BuiltMs)
            return;
        built = list->BuiltMs;
        if (kickBoard->KickPassBuilt.size() > 256)
            kickBoard->KickPassBuilt.clear();
    }

    std::vector<Player*> kickers;
    if (Group* const group = bot->GetGroup())
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource())
                if (member->IsInWorld() && member->IsAlive() && member->GetMap() == bot->GetMap() && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                    kickers.push_back(member);
    }
    else
        kickers.push_back(bot);
    if (kickers.empty())
        return;
    {
        // One consistent rank snapshot under one lock: RefreshInterruptRanks rewrites ranks from other
        // map threads, and a comparator that re-reads them mid-sort is undefined behaviour.
        struct Ranked { Player* Kicker; uint8 Rank; uint64 Guid; };
        std::vector<Ranked> ranked;
        ranked.reserve(kickers.size());
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            for (Player* kicker : kickers)
            {
                auto const itr = kickBoard->InterruptRank.find(kicker->GetGUID());
                ranked.push_back({ kicker, itr == kickBoard->InterruptRank.end() ? uint8(BOT_INTERRUPT_NO_RANK) : itr->second, kicker->GetGUID().GetRawValue(0) });
            }
        }
        std::sort(ranked.begin(), ranked.end(), [](Ranked const& a, Ranked const& b)
        {
            return a.Rank != b.Rank ? a.Rank < b.Rank : a.Guid < b.Guid;
        });
        for (size_t i = 0; i < ranked.size(); ++i)
            kickers[i] = ranked[i].Kicker;
    }

    struct Item
    {
        BotTimeline::Entry const* Entry;
        SpellInfo const* Info;
        int Rank;
        std::string Reason;
        bool CastBar;
    };
    std::vector<Item> items;
    uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.Interruptible || !entry.SpellId || std::string_view(entry.Source) == "melee")
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, bot->GetMap()->GetDifficultyID());
        if (!info)
            continue;
        Item item{ &entry, info, 5, "", IsCastBarSource(entry) };
        item.Rank = EntryKickDanger(entry, info, item.Reason);
        items.push_back(std::move(item));
    }
    std::stable_sort(items.begin(), items.end(), [](Item const& a, Item const& b)
    {
        return a.Rank != b.Rank ? a.Rank < b.Rank : a.Entry->DueMs + a.Entry->LandMs < b.Entry->DueMs + b.Entry->LandMs;
    });

    // The bots that already hold an open assignment, by holder.
    std::map<ObjectGuid, ObjectGuid> busy;   // holder -> the caster it is assigned
    struct BusyInfo { uint8 Rank; uint32 SpellId; std::string CasterName; };
    std::map<ObjectGuid, BusyInfo> busyInfo;   // holder -> the rank and spell of the assignment it holds from an earlier pass
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        for (auto const& [guid, claim] : kickBoard->InterruptClaims)
            if (claim.Assigned && claim.KickIssuedMs == 0)
            {
                busy[claim.Holder] = guid;
                busyInfo[claim.Holder] = { claim.DangerRank, claim.SpellId, "" };
            }
    }
    for (auto& [holder, info] : busyInfo)
    {
        if (Unit const* const held = ObjectAccessor::GetUnit(*bot, busy[holder]))
            info.CasterName = held->GetName();
        for (Item const& item : items)   // the rank the held cast has now, not the one it was assigned at
            if (item.CastBar && item.Entry->Caster == busy[holder] && item.Entry->SpellId == info.SpellId)
                info.Rank = uint8(item.Rank);
    }
    std::map<ObjectGuid, Item const*> busyItem;   // holder -> the item it was assigned in this pass or earlier

    for (Item const& item : items)
    {
        if (!item.CastBar)
            continue;
        BotTimeline::Entry const& entry = *item.Entry;
        Unit* const caster = ObjectAccessor::GetUnit(*bot, entry.Caster);
        if (!caster || !caster->IsAlive())
            continue;
        Spell* const cast = KickableCast(caster, entry.SpellId, bot);
        if (!cast || cast->m_castId.IsEmpty())
            continue;
        int64 const remaining = int64(cast->GetRemainingCastTime());
        if (remaining < BOT_INTERRUPT_MIN_REMAINING_MS)
            continue;

        // An existing claim on this cast instance stays unless an assigned holder can no longer kick.
        bool keep = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            auto const itr = kickBoard->InterruptClaims.find(entry.Caster);
            if (itr != kickBoard->InterruptClaims.end() && itr->second.CastId == cast->m_castId)
            {
                InterruptClaim const& claim = itr->second;
                if (!claim.Assigned || claim.KickIssuedMs != 0)
                    keep = true;
                else
                {
                    Player* const holder = ObjectAccessor::FindConnectedPlayer(claim.Holder);
                    keep = holder && holder->IsAlive() && (claim.StepIn || ReadyKickSpell(holder));
                    if (keep)
                        busyItem[claim.Holder] = &item;
                }
            }
        }
        if (keep)
            continue;
        ReleaseInterruptClaim(caster, "assignee-lost");

        std::string considered;
        std::map<ObjectGuid, bool> preempted;
        Player* chosen = nullptr;
        SpellInfo const* chosenKick = nullptr;
        KickFit chosenFit = KICK_NONE;
        Player* stepCandidate = nullptr;
        SpellInfo const* stepKick = nullptr;
        for (Player* const kicker : kickers)
        {
            std::string why;
            auto note = [&](std::string const& text)
            {
                considered += (considered.empty() ? "" : "; ") + kicker->GetName() + ":" + text;
            };
            // A bot holding an earlier, lower-ranked assignment it has not kicked yet is taken over by this higher-ranked cast.
            bool preempt = false;
            if (busy.count(kicker->GetGUID()) && busy[kicker->GetGUID()] != entry.Caster && !busyItem.count(kicker->GetGUID()))
            {
                auto const held = busyInfo.find(kicker->GetGUID());
                preempt = held != busyInfo.end() && int(held->second.Rank) > item.Rank;
            }
            if (!preempt && busy.count(kicker->GetGUID()) && busy[kicker->GetGUID()] != entry.Caster)
            {
                // Held by an assignment to a higher-ranked cast: the lower cast is left for it.
                note("assigned_to_other_cast");
                auto const higher = busyItem.find(kicker->GetGUID());
                if (higher != busyItem.end() && higher->second->Rank < item.Rank
                    && KickSkipOnce(kicker->GetGUID(), cast->m_castId.GetCounter(), higher->second->Entry->SpellId))
                    BotEvent("Combat", "timeline", "kick_skip").Bot(kicker).Str("caster", entry.CasterName).UInt("caster_guid", entry.Caster.GetCounter())
                        .UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName).UInt("rank", uint32(item.Rank))
                        .Str("saved_for", higher->second->Entry->SpellName).UInt("saved_for_spell", higher->second->Entry->SpellId)
                        .UInt("saved_for_rank", uint32(higher->second->Rank)).Str("saved_for_source", higher->second->Entry->Source).Str("why", "assigned_to_higher").Emit();
                continue;
            }
            SpellInfo const* const kick = ReadyKickSpell(kicker);
            KickFit const fit = EvaluateKicker(kicker, kick, caster, remaining, why);
            if (fit == KICK_NONE)
            {
                note(why);
                continue;
            }

            // Saving the kick: a higher-ranked entry due before this kick is back, that no other ready kicker covers.
            Item const* saved = nullptr;
            int64 const cooldownMs = std::max<int64>(kick->GetRecoveryTime(), 1000);
            for (Item const& higher : items)
            {
                if (&higher == &item || higher.Rank >= item.Rank || higher.CastBar || higher.Entry->Chance < 50)
                    continue;
                int64 const dueMs = int64(higher.Entry->DueMs) - int64(age);
                int64 const endMs = dueMs + int64(higher.Entry->LandMs);
                if (endMs <= BOT_INTERRUPT_MIN_REMAINING_MS || endMs - BOT_INTERRUPT_MIN_REMAINING_MS >= cooldownMs)
                    continue;   // already over, or this kick is back before it can still be interrupted
                Unit* const higherCaster = ObjectAccessor::GetUnit(*bot, higher.Entry->Caster);
                if (!higherCaster || !higherCaster->IsAlive())
                    continue;
                bool covered = false;
                for (Player* const other : kickers)
                {
                    std::string otherWhy;
                    if (other != kicker && (!busy.count(other->GetGUID()))
                        && EvaluateKicker(other, ReadyKickSpell(other), higherCaster, endMs, otherWhy) != KICK_NONE)
                    {
                        covered = true;
                        break;
                    }
                }
                if (!covered)
                {
                    saved = &higher;
                    break;
                }
            }
            if (saved)
            {
                note(Trinity::StringFormat("saving_for({} rank {})", saved->Entry->SpellName, saved->Rank));
                if (KickSkipOnce(kicker->GetGUID(), cast->m_castId.GetCounter(), saved->Entry->SpellId))
                    BotEvent("Combat", "timeline", "kick_skip").Bot(kicker).Str("caster", entry.CasterName).UInt("caster_guid", entry.Caster.GetCounter())
                        .UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName).UInt("rank", uint32(item.Rank))
                        .Str("saved_for", saved->Entry->SpellName).UInt("saved_for_spell", saved->Entry->SpellId)
                        .UInt("saved_for_rank", uint32(saved->Rank)).Str("saved_for_source", saved->Entry->Source)
                        .Int("saved_for_due_ms", int64(saved->Entry->DueMs) - int64(age)).UInt("kick_cooldown_ms", uint32(cooldownMs))
                        .Str("why", "due_before_kick_returns").Emit();
                continue;
            }
            note(preempt ? why + ",preempts_lower_rank_assignment" : why);
            if (preempt)
                preempted[kicker->GetGUID()] = true;
            if (fit == KICK_IN_RANGE && !chosen)
            {
                chosen = kicker;
                chosenKick = kick;
                chosenFit = fit;
            }
            else if (fit == KICK_STEP_IN && !stepCandidate)
            {
                stepCandidate = kicker;
                stepKick = kick;
            }
        }
        if (!chosen && stepCandidate)
        {
            chosen = stepCandidate;
            chosenKick = stepKick;
            chosenFit = KICK_STEP_IN;
        }
        if (!chosen)
            continue;

        (void)chosenKick;
        if (preempted.count(chosen->GetGUID()))
        {
            BusyInfo const lower = busyInfo[chosen->GetGUID()];
            if (Unit* const lowerCaster = ObjectAccessor::GetUnit(*bot, busy[chosen->GetGUID()]))
                ReleaseInterruptClaim(lowerCaster, "reassigned-to-higher-rank");
            SpellInfo const* const lowerInfo = sSpellMgr->GetSpellInfo(lower.SpellId, DIFFICULTY_NONE);
            BotEvent("Combat", "timeline", "kick_skip").Bot(chosen).Str("caster", lower.CasterName).UInt("spell", lower.SpellId)
                .Str("spell_name", lowerInfo ? (*lowerInfo->SpellName)[LOCALE_enUS] : "").UInt("rank", uint32(lower.Rank))
                .Str("saved_for", entry.SpellName).UInt("saved_for_spell", entry.SpellId).UInt("saved_for_rank", uint32(item.Rank))
                .Str("saved_for_source", entry.Source).Str("why", "reassigned_to_higher").Emit();
            busy.erase(chosen->GetGUID());
        }
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            InterruptClaim& claim = kickBoard->InterruptClaims[entry.Caster];
            claim = InterruptClaim();
            claim.CastId = cast->m_castId;
            claim.VictimEntry = caster->GetEntry();
            claim.VictimGuidCounter = caster->GetGUID().GetCounter();
            claim.SpellId = entry.SpellId;
            claim.Holder = chosen->GetGUID();
            claim.HolderName = chosen->GetName();
            claim.ExpireMs = nowMs + uint32(remaining) + BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS;
            claim.Assigned = true;
            claim.StepIn = chosenFit == KICK_STEP_IN;
            claim.DangerRank = uint8(item.Rank);
        }
        busy[chosen->GetGUID()] = entry.Caster;
        busyItem[chosen->GetGUID()] = &item;
        BotEvent("Combat", "timeline", "kick_assign").By("framework").Str("caster", entry.CasterName).UInt("caster_entry", entry.CasterEntry)
            .UInt("caster_guid", entry.Caster.GetCounter()).UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName)
            .UInt("cast_id", cast->m_castId.GetCounter()).UInt("rank", uint32(item.Rank)).Str("rank_reason", item.Reason)
            .Str("assigned", chosen->GetName()).Str("why", chosenFit == KICK_IN_RANGE ? "in_range" : "step_in")
            .UInt("remaining_ms", uint32(remaining)).Real("distance", chosen->GetDistance(caster)).Str("considered", considered).Emit();
    }
}

// ---- Kick orders: the controller plans, the bot executes, the game reports the outcome. ----

namespace
{
    /// How \a bot's interrupt \a kick reaches \a caster from where it stands: in range, by a melee step-in (a melee
    /// damage dealer within Bot.Timeline.KickStepInYards) and the walk's time, or not at all (`EvaluateKicker`'s terms).
    BotKickPlan::Reach KickReachOf(Player* bot, SpellInfo const* kick, Unit* caster)
    {
        BotKickPlan::Reach reach;
        reach.Bot = bot->GetGUID();
        reach.Caster = caster->GetGUID();
        if (KickInRange(bot, kick, caster))
        {
            reach.InRange = true;
            return reach;
        }
        if (kick->GetMaxRange(false, bot) > BOT_KICK_MELEE_KICK_RANGE || sBotLfgMgr->IsPartyTank(bot) || sBotRotationMgr->IsPartyHealer(bot))
            return reach;
        float const distance = bot->GetDistance(caster);
        if (distance > sBotTimeline->KickStepInYards())
            return reach;
        float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
        reach.StepIn = true;
        reach.TravelMs = uint32(std::max(0.0f, distance - 4.0f) / speed * 1000.0f);
        return reach;
    }

    /// The caster unit \a guid on \a map (a creature, else a player).
    Unit* MapUnit(Map* map, ObjectGuid guid)
    {
        if (guid.IsEmpty())
            return nullptr;
        if (Creature* const creature = map->GetCreature(guid))
            return creature;
        return ObjectAccessor::GetPlayer(map, guid);
    }

    /// Why \a bot cannot carry out its kick order on \a casterGuid's cast \a castId (empty: predicted) ending at \a endMs,
    /// or None: the checks it makes before it kicks (alive, not stunned, its interrupt back in time, not silenced or
    /// pacified for that interrupt; for an open cast also the power and the reach).
    BotKickPlan::OrderReason KickOrderRefusal(Player* bot, ObjectGuid casterGuid, ObjectGuid castId, uint32 endMs, uint32 nowMs)
    {
        using Reason = BotKickPlan::OrderReason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        uint32 cooldownLeft = 0;
        uint32 cooldown = 0;
        SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(bot, cooldownLeft, cooldown);
        if (!kick)
            return Reason::Unknown;
        if (bot->IsSilenced(kick->GetSchoolMask()) && (kick->PreventionType & SPELL_PREVENTION_TYPE_SILENCE))
            return Reason::Silenced;
        if (bot->HasUnitFlag(UNIT_FLAG_PACIFIED) && (kick->PreventionType & SPELL_PREVENTION_TYPE_PACIFY))
            return Reason::Pacified;
        if (BotKickPlan::Diff(endMs - uint32(BOT_INTERRUPT_MIN_REMAINING_MS), nowMs) < int64(cooldownLeft))
            return Reason::Cooldown;
        if (castId.IsEmpty())
            return Reason::None;
        for (SpellPowerCost const& cost : kick->CalcPowerCost(bot, kick->GetSchoolMask()))
            if (cost.Amount > 0 && bot->GetPower(cost.Power) < cost.Amount)
                return Reason::Resource;
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell const* const own = bot->GetCurrentSpell(CurrentSpellTypes(i)))
                if (own->m_CastItem)
                    return Reason::Busy;
        Unit* const caster = ObjectAccessor::GetUnit(*bot, casterGuid);
        if (!caster)
            return Reason::Unknown;
        std::string why;
        if (EvaluateKicker(bot, kick, caster, BotKickPlan::Diff(endMs, nowMs), why) == KICK_NONE)
        {
            // A kicker a few yards out of its reach (thrown back, stepping out of a hazard) keeps the order while the cast
            // leaves the planner time to give it to another kicker once it refuses.
            BotKickPlan::Config const config = KickPlanConfig();
            if (why == "caster_immune")
                return Reason::Immune;
            if (bot->GetDistance(caster) <= sBotTimeline->KickStepInYards()
                && BotKickPlan::Diff(endMs - config.MinRemainingMs, nowMs) > int64(config.PlannedWaitMs))
                return Reason::None;
            return Reason::Range;
        }
        return Reason::None;
    }
}

bool BotRotationMgr::KickOrdersControlled(WorldObject const* object) const
{
    return sBotTimeline->KickAssign() && object && static_cast<bool>(BotControllerRef::OfObject(object));
}

void BotRotationMgr::PlanKickOrders(BotInstanceController& controller, Map* map)
{
    BotKickBoard& kickBoard = controller.KickBoard();
    BotKickPlan::Lane board = controller.KickLane();
    if (!sBotTimeline->KickAssign())
    {
        board.Clear();
        return;
    }

    BotKickPlan::Config const config = KickPlanConfig();
    uint32 const now = getMSTime();
    BotKickPlan::Snapshot snapshot;
    snapshot.NowMs = now;

    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group)
            continue;

        std::vector<Player*> members;
        bool engaged = false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource())
                if (member->IsInWorld() && member->GetMap() == map && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                {
                    members.push_back(member);
                    engaged = engaged || member->IsInCombat();
                }

        struct KickerUnit { Player* Bot; SpellInfo const* Kick; };
        std::vector<KickerUnit> kickers;
        for (Player* const member : members)
        {
            BotKickPlan::Kicker kicker;
            SpellInfo const* const kick = KickSpellOf(member, kicker.CooldownLeftMs, kicker.CooldownMs);
            if (!kick)
                continue;
            kicker.Group = groupGuid;
            kicker.Bot = member->GetGUID();
            kicker.Name = member->GetName();
            kicker.KickSpell = kick->Id;
            kicker.Alive = member->IsAlive();
            auto const rank = kickBoard.InterruptRank.find(member->GetGUID());
            kicker.Rank = rank == kickBoard.InterruptRank.end() ? uint8(BOT_INTERRUPT_NO_RANK) : rank->second;
            snapshot.Kickers.push_back(kicker);
            if (kicker.Alive)
                kickers.push_back({ member, kick });
        }

        Player* anchor = nullptr;
        for (Player* const member : members)
            if (member->IsAlive())
            {
                anchor = member;
                break;
            }
        if (!engaged || !anchor || kickers.empty())
            continue;

        BotTimeline::ListPtr const list = AcquireTimeline(anchor);
        if (!list)
            continue;
        uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
        std::vector<Unit*> casters;
        for (BotTimeline::Entry const& entry : list->Entries)
        {
            if (!entry.Interruptible || !entry.SpellId || std::string_view(entry.Source) == "melee")
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, map->GetDifficultyID());
            Unit* const caster = MapUnit(map, entry.Caster);
            if (!info || !caster || !caster->IsAlive())
                continue;
            std::string reason;
            BotKickPlan::Need need;
            need.Group = groupGuid;
            need.Caster = entry.Caster;
            need.CasterEntry = entry.CasterEntry;
            need.Spell = entry.SpellId;
            need.Danger = uint8(EntryKickDanger(entry, info, reason));

            // The cast bar read live (the list may predate it), else the timeline's prediction.
            if (Spell* const open = KickableCast(caster, entry.SpellId, anchor); open && !open->m_castId.IsEmpty())
            {
                need.CastId = open->m_castId;
                need.StartMs = now;
                need.EndMs = now + uint32(std::max<int32>(0, open->GetRemainingCastTime()));
                bool const seen = std::any_of(snapshot.Needs.begin(), snapshot.Needs.end(),
                    [&](BotKickPlan::Need const& other) { return other.CastId == need.CastId; });
                if (seen)
                    continue;
            }
            else if (!IsCastBarSource(entry) && entry.Chance >= 50)
            {
                uint32 const due = entry.DueMs > age ? entry.DueMs - age : 0;
                uint32 const land = entry.LandMs > age ? entry.LandMs - age : 0;
                need.StartMs = now + due;
                need.EndMs = now + std::max<uint32>(land, due + uint32(std::max<int32>(info->CalcCastTime(), 0)));
                need.Timer = std::string_view(entry.Source) == "update_ic" || std::string_view(entry.Source) == "health_pct";
                // A SmartAI caster the party's damage (its last 5 s) kills before the cast is due starts no cast to kick.
                if (need.Timer && sBotHealPredict->IsIncomingEnabled())
                {
                    BotHealPredict::Window const window = sBotHealPredict->Read(caster->GetGUID());
                    uint64 const damage = window.FromFirstEvent ? window.Damage - std::min(window.Damage, window.FirstDamage) : window.Damage;
                    if (window.CoveredMs >= 1000 && damage
                        && double(caster->GetHealth()) * double(window.CoveredMs) < double(damage) * double(due))
                        continue;
                }
                bool const seen = std::any_of(snapshot.Needs.begin(), snapshot.Needs.end(), [&](BotKickPlan::Need const& other)
                {
                    return other.CastId.IsEmpty() && other.Caster == need.Caster && other.Spell == need.Spell;
                });
                if (seen)
                    continue;
            }
            else
                continue;
            need.Planned = BotPullPlanOrders::PlannedBot(controller, groupGuid, BotPullPlan::EntryKind::Kick, need.Spell, need.CasterEntry,
                need.StartMs);
            snapshot.Needs.push_back(need);
            if (std::find(casters.begin(), casters.end(), caster) == casters.end())
                casters.push_back(caster);
        }
        for (KickerUnit const& kicker : kickers)
            for (Unit* const caster : casters)
                if (KickStopsCaster(kicker.Bot, kicker.Kick, caster))
                    snapshot.Reaches.push_back(KickReachOf(kicker.Bot, kicker.Kick, caster));
    }

    // The casters the needs and the board's open orders name: alive, and the cast instances they are casting now.
    std::vector<ObjectGuid> named;
    for (BotKickPlan::Need const& need : snapshot.Needs)
        named.push_back(need.Caster);
    for (BotKickPlan::Order const& order : board.Orders())
        if (BotKickPlan::IsOpen(order.State))
            named.push_back(order.Target);

    std::sort(named.begin(), named.end());
    named.erase(std::unique(named.begin(), named.end()), named.end());
    for (ObjectGuid const& guid : named)
    {
        Unit* const caster = MapUnit(map, guid);
        if (!caster || !caster->IsAlive())
            continue;
        snapshot.AliveCasters.push_back(guid);
        if (caster->HasUnitState(UNIT_STATE_STUNNED))
            snapshot.StunnedCasters.push_back(guid);
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell const* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i)))
                if (!spell->m_castId.IsEmpty() && (spell->getState() == SPELL_STATE_PREPARING || spell->getState() == SPELL_STATE_CHANNELING))
                    snapshot.OpenCasts.push_back(spell->m_castId);
    }

    board.Sweep(snapshot, config);
    std::vector<BotKickPlan::Unassigned> unassigned;
    board.Commit(BotKickPlan::PlanKicks(snapshot, board, config, &unassigned), now);
    // An open cast no kicker can take, once per cast instance: which kickers were passed over and why.
    for (BotKickPlan::Unassigned const& open : unassigned)
        if (KickSkipOnce(ObjectGuid::Empty, open.What->CastId.GetCounter(), open.What->Spell))
            if (Unit* const caster = MapUnit(map, open.What->Caster))
                BotEvent("Group", "controller", "kick_unassigned").By("framework").UInt("caster_entry", open.What->CasterEntry)
                    .UInt("caster_guid", open.What->Caster.GetCounter()).UInt("spell", open.What->Spell)
                    .UInt("cast_id", open.What->CastId.GetCounter()).UInt("end_in_ms", uint32(std::max<int64>(0, BotKickPlan::Diff(open.What->EndMs, now))))
                    .UInt("danger", open.What->Danger).UInt("instance_id", caster->GetInstanceId()).Str("why", open.Why).Emit();
    BotOrder::EmitChanges(controller.OrderBoard(), map);
}

void BotRotationMgr::ExecuteKickOrders(Player* bot, uint32 nowMs)
{
    struct Mine { uint64 Id; BotKickPlan::OrderState State; ObjectGuid Caster; ObjectGuid CastId; uint32 Spell; uint32 EndMs; bool StepIn; };
    std::vector<Mine> mine;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (!kickBoard.Controlled())
            return;
        for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
            if (order.Bot == bot->GetGUID() && BotKickPlan::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Target, order.Kick.CastId, order.Spell, order.Kick.EndMs, order.Kick.StepIn });
    }

    // The acknowledgement: every Issued order is answered; an Accepted one is refused once the bot can no longer carry it out.
    std::vector<std::pair<uint64, BotKickPlan::OrderReason>> answers;
    for (Mine const& order : mine)
    {
        BotKickPlan::OrderReason const refusal = KickOrderRefusal(bot, order.Caster, order.CastId, order.EndMs, nowMs);
        if (order.State == BotKickPlan::OrderState::Issued || refusal != BotKickPlan::OrderReason::None)
            answers.emplace_back(order.Id, refusal);
    }
    if (!answers.empty())
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (kickBoard.Controlled())
        {
            BotOrder::Board& orders = kickBoard.Controller()->OrderBoard();
            for (auto const& [id, refusal] : answers)
                orders.Ack(id, refusal, nowMs);
            BotOrder::EmitChanges(orders, bot->GetMap());
        }
    }

    // The accepted order whose cast is open and ends first: a step-in walks to its caster, a bot with no victim engages it.
    Unit* caster = nullptr;
    Mine const* active = nullptr;
    for (Mine const& order : mine)
    {
        bool refused = false;
        for (auto const& [id, refusal] : answers)
            if (id == order.Id && refusal != BotKickPlan::OrderReason::None)
                refused = true;
        if (refused)
            continue;
        Unit* const unit = ObjectAccessor::GetUnit(*bot, order.Caster);
        if (!unit || !unit->IsAlive())
            continue;
        Spell* const cast = KickableCast(unit, order.Spell, bot);
        if (!cast || (!order.CastId.IsEmpty() && cast->m_castId != order.CastId))
            continue;
        if (!active || BotKickPlan::Diff(order.EndMs, active->EndMs) < 0)
        {
            active = &order;
            caster = unit;
        }
    }

    // An order taken in reach whose melee kicker has since drifted out of it (stepping out of a hazard, taking its spot
    // behind its target) walks back in as a step-in does.
    bool stepIn = active && active->StepIn;
    if (active && !stepIn)
    {
        uint32 left = 0;
        uint32 recovery = 0;
        std::string why;
        SpellInfo const* const kick = KickSpellOf(bot, left, recovery);
        stepIn = kick && EvaluateKicker(bot, kick, caster, BotKickPlan::Diff(active->EndMs, nowMs), why) == KICK_STEP_IN;
    }
    if (active && stepIn)
    {
        StepInState state;
        bool begin = false;
        bool move = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            auto itr = kickBoard->StepIn.find(bot->GetGUID());
            if (itr == kickBoard->StepIn.end())
            {
                Unit const* const current = bot->GetVictim();
                StepInState fresh;
                fresh.Caster = active->Caster;
                fresh.Previous = current && current != caster ? current->GetGUID() : ObjectGuid::Empty;
                fresh.StartMs = nowMs;
                itr = kickBoard->StepIn.emplace(bot->GetGUID(), fresh).first;
                begin = true;
            }
            if (bot->GetVictim() != caster && (begin || GetMSTimeDiffToNow(itr->second.LastMoveMs) >= 400))
            {
                itr->second.LastMoveMs = nowMs;
                move = true;
            }
            state = itr->second;
        }
        if (move)
        {
            if (begin)
                BotEvent("Combat", "timeline", "kick_step_in").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                    .UInt("spell", active->Spell).Real("distance", bot->GetDistance(caster)).UInt("previous_target_guid", state.Previous.GetCounter())
                    .UInt("order_id", active->Id).Emit();
            BotAI::EngageTarget(bot, caster, MoveOwner::Kick, "kick_step_in");
        }
    }
    else if (active && (!bot->GetVictim() || !bot->IsInCombat()) && bot->IsValidAttackTarget(caster))
    {
        bool engage = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            uint32& last = kickBoard->KickEngageMs[bot->GetGUID()];
            if (GetMSTimeDiffToNow(last) >= 600)
            {
                last = nowMs;
                engage = true;
            }
        }
        if (engage)
        {
            BotEvent("Combat", "timeline", "kick_engage").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                .UInt("spell", active->Spell).Bool("had_victim", bot->GetVictim() != nullptr).Bool("in_combat", bot->IsInCombat())
                .UInt("order_id", active->Id).Emit();
            BotAI::EngageTarget(bot, caster, MoveOwner::Kick, "kick_engage");
        }
    }

    // The way back: the step-in's order is fired or closed, its caster is gone, or the walk outlived its time.
    StepInState back;
    bool returning = false;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        auto const itr = kickBoard->StepIn.find(bot->GetGUID());
        if (itr != kickBoard->StepIn.end())
        {
            bool open = false;
            if (kickBoard.Controlled())
                for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
                    if (order.Bot == bot->GetGUID() && order.Target == itr->second.Caster && order.State == BotKickPlan::OrderState::Accepted)
                        open = true;
            Unit const* const casterUnit = ObjectAccessor::GetUnit(*bot, itr->second.Caster);
            if (!open || !casterUnit || !casterUnit->IsAlive() || GetMSTimeDiffToNow(itr->second.StartMs) > 4000)
            {
                back = itr->second;
                returning = true;
                kickBoard->StepIn.erase(itr);
            }
        }
    }
    if (returning)
    {
        Unit* const previous = back.Previous.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, back.Previous);
        bool const returned = previous && previous->IsAlive() && bot->IsValidAttackTarget(previous);
        if (returned)
            BotAI::EngageTarget(bot, previous, MoveOwner::Kick, "kick_way_back");
        BotEvent("Combat", "timeline", "kick_step_in_return").Bot(bot).UInt("caster_guid", back.Caster.GetCounter())
            .UInt("previous_target_guid", back.Previous.GetCounter()).Bool("returned", returned).UInt("away_ms", nowMs - back.StartMs).Emit();
    }
}

void BotRotationMgr::FireKickOrder(Player* bot, Unit* caster, ObjectGuid castId, uint32 spellId, uint32 kickSpellId)
{
    if (!bot || !caster)
        return;
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(caster);
    if (!kickBoard.Controlled())
        return;
    kickBoard.Controller()->KickLane().Fire(bot->GetGUID(), bot->GetName(), caster->GetGUID(), caster->GetEntry(), castId, spellId,
        kickSpellId, getMSTime());
    BotOrder::EmitChanges(kickBoard.Controller()->OrderBoard(), bot->GetMap());
}

void BotRotationMgr::NoteKickOutcome(Unit* kicker, Unit* victim, ObjectGuid castId, uint32 spellId, uint32 kickSpellId, char const* result)
{
    if (!victim || !sBotTimeline->KickAssign())
        return;
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(victim);
    if (!kickBoard.Controlled())
        return;
    std::string_view const outcome(result ? result : "");
    BotKickPlan::OrderReason const reason = outcome == "interrupted" ? BotKickPlan::OrderReason::None
        : outcome == "not-casting" ? BotKickPlan::OrderReason::NotCasting : BotKickPlan::OrderReason::NotInterruptible;
    Player* const player = kicker ? kicker->ToPlayer() : nullptr;
    bool const isBot = player && sBotMgr->IsBotLoggedIn(player->GetGUID());
    // A human's landed kick is recorded as the human's own (the cover that cancels the bots' orders on the cast); its miss
    // changes nothing on the board.
    bool const recorded = isBot || (player && reason == BotKickPlan::OrderReason::None && !castId.IsEmpty());
    kickBoard.Controller()->KickLane().Outcome(recorded ? player->GetGUID() : ObjectGuid::Empty, recorded ? player->GetName() : std::string(),
        victim->GetGUID(), victim->GetEntry(), castId, spellId, kickSpellId, reason, getMSTime());
    BotOrder::EmitChanges(kickBoard.Controller()->OrderBoard(), victim->GetMap());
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
        if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false) &&
            SkipLogOnce(bot, 0xF0000000u | code))
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "idle").Str("why", why).Emit();
    };

    if (!_loaded || !bot || !bot->IsInWorld() || !bot->IsAlive())
        return;

    BotRotationState& state = StateFor(bot);

    // While any party member is in combat each bot's own update refreshes the party's list once it
    // is older than Bot.Timeline.RefreshMs (the readers keep getting the cached one); out of combat nothing builds.
    if (sBotTimeline->IsEnabled() && bot->GetMap())
    {
        bool engaged = bot->IsInCombat();
        if (!engaged)
            if (Group const* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player const* const partyMember = reference.GetSource())
                        if (partyMember->GetMap() == bot->GetMap() && partyMember->IsInCombat())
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
            RunDefensiveOrders(bot);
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

    if (!sConfigMgr->GetBoolDefault("Bot.Rotation.Enabled", true))
        return;
    // The critical vendor trip's yak summon owns the bot out of combat: a rule's cast would dismount the yak
    // before its vendor is seated. A fight ends the summon (BotVendorMgr) and the rotation runs again.
    if (!bot->IsInCombat() && sBotVendorMgr->IsSummoning(bot))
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

    bool const debug = sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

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
    bool const acted = RunDslRotation(bot, *program, debug);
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
        cast = bot->GetSpellHistory()->HasGlobalCooldown(info);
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
