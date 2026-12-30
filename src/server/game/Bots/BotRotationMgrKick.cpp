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
// BotRotationMgr: the party kick pass, kick assignments, kick orders and their outcomes.

#include "AreaTrigger.h"
#include "BotRotationMgr.h"
#include "BotAfterTankOrders.h"
#include "BotKickBoard.h"
#include "BotPickUpRules.h"
#include "BotTankOrders.h"
#include "BotTankRelief.h"
#include "BotTankTools.h"
#include "BotFloor.h"
#include "BotAI.h"
#include "BotBoonOrders.h"
#include "BotBossFloorOrders.h"
#include "BotBurstOrders.h"
#include "BotCasterEscort.h"
#include "BotGateOrders.h"
#include "BotHoldOrders.h"
#include "BotDispelPlanner.h"
#include "BotEncounter.h"
#include "BotPullPlanOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotWakeGate.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPassageOrders.h"
#include "BotShelterOrders.h"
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
#include <array>
#include <cmath>
#include <limits>
#include <mutex>
#include <optional>
#include <map>
#include <unordered_map>
#include <set>
#include "SmartScriptMgr.h"

#include "BotRotationMgrInternal.h"
#include "XalatathBargain.h"

using namespace BotRotationDetail;


namespace
{

    // Whether the victim is in the middle of a cast an interrupt could stop, banded in time on top of that test: a cast with less than
    // one turn (`InterruptLeastMs`) left is let finish (the kick would land after it) and
    // one with more than the rank's window left is another member's. The rank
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

}

// ---------------------------------------------------------------------------------------------------------
// Per-cast kick assignment from the party timeline.
// ---------------------------------------------------------------------------------------------------------

namespace
{
    /// A creature that has not opened an interruptible cast for this long counts as no caster of the fight.
    constexpr uint32 BOT_KICK_CASTER_FORGET_MS = 20000;
    /// The creatures' next update after a stop takes hold: the cast it covers is over by then.
    constexpr uint32 STOP_HOLD_SLACK_MS = 200;
    /// From the press of \a kick to its effect on \a caster: an interrupt that is a missile flies there.
    int64 KickFlightMs(SpellInfo const* kick, Unit const* presser, Unit const* caster)
    {
        return kick->Speed > 0.0f && !kick->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC) ? int64(presser->GetDistance(caster) / kick->Speed * 1000.0f) : 0;
    }
    constexpr float BOT_KICK_AFFIX_STEP_IN_YD = 25.0f;                               // a melee kicker walks this far to a keystone affix caster
    // A tank steps in only this far: a step beside it moves the pack it holds by no more than its own melee reach (the
    // reference Brewmaster kicks the Earthwhisper Tender that closes on it, and drags no pack across the room for a kick).
    constexpr float BOT_KICK_TANK_STEP_IN_YD = 5.0f;
    /// ... and this far to a grave cast (`BOT_KICK_GRAVE_COST`).
    constexpr float BOT_KICK_TANK_GRAVE_STEP_IN_YD = 10.0f;
    /// ... and this far to one no other member takes (`BotKickPlan::Reach::LastResort`): the pack follows the tank for a few seconds.
    constexpr float BOT_KICK_TANK_LAST_STEP_IN_YD = 20.0f;
    /// A kick that charges or reaches up to this far (Skull Bash 13 yd) also steps in, to its own range.
    constexpr float BOT_KICK_SHORT_KICK_RANGE = 15.0f;
    /// The kick plan counts as this old once an order was refused.
    constexpr uint32 BOT_KICK_REPLAN_MS = 1000;
    /// The walk to a grave cast that is only expected begins this long before it is due.
    constexpr uint32 BOT_KICK_GRAVE_WALK_MS = 3000;
    /// The walk to a cast that is only expected ends this long after its order.
    constexpr uint32 BOT_KICK_WALK_AHEAD_MS = 3000;
    /// At a chained gather's stand a melee damage dealer walks this far to a caster standing off the stack (the reference
    /// party interrupts every Earthwhisper Tender cast at its first stand, and the interrupted Tenders walk into the stack).
    constexpr float BOT_KICK_STAND_STEP_IN_YD = 20.0f;

    /// A melee damage dealer walks this far to a caster whose open cast heals its allies: the healing it gives back takes the
    /// party longer to deal again than the walk takes (its time is checked against the cast's end).
    constexpr float BOT_KICK_HEAL_STEP_IN_YD = 25.0f;

    /// ... and this far to a grave heal that the caster's timers announce: the walk begins before the cast.
    constexpr float BOT_KICK_HEAL_AHEAD_YD = 35.0f;
    /// A heal or a control is looked for this long past the longest interrupt cooldown of the party.
    constexpr uint32 BOT_KICK_AHEAD_MARGIN_MS = 3000;

    /// A cast that costs the party this much of a member's health is grave: its kicker walks as far as at a gather's stand and
    /// presses through the gates that spare it a hit.
    constexpr float BOT_KICK_GRAVE_COST = BotKickPlan::GRAVE_COST;
    /// A melee damage dealer walks this far to a grave cast; whether it arrives before the cast ends is checked on top.
    constexpr float BOT_KICK_GRAVE_STEP_IN_YD = 35.0f;

    /// ... and one this dear is worth the way a melee kicker makes in the time of a short cast.
    constexpr float BOT_KICK_DEAR_COST = 0.4f;
    /// An interrupt of a longer range walks at most this far to have the caster in it.
    constexpr float BOT_KICK_RANGED_STEP_YD = 6.0f;
    /// ... and this far to a grave cast.
    constexpr float BOT_KICK_RANGED_GRAVE_STEP_YD = 28.0f;
    /// What a caster's casts cost is read by others this long after the planner's last reading.
    constexpr uint32 BOT_KICK_CASTER_READ_MS = 3000;
    /// A walk longer than this is made only past no creature that waits and to no ground area.
    constexpr float BOT_KICK_LONG_WALK_YD = 8.0f;

    /// Whether \a bot cannot walk to a caster now: rooted, on its way to a shelter, or a higher movement owner holds its feet.
    bool FeetHeld(Player* bot)
    {
        return BotShelterOrders::HoldsMember(bot) || bot->HasUnitState(UNIT_STATE_ROOT) || bot->HasUnitMovementFlag(MOVEMENTFLAG_ROOT) || !BotAI::WouldMoveBot(bot, MoveOwner::Kick);
    }

    /// Whether another order of \a bot (a boon's use, a gate, a hold) keeps its casts back. One that fights and only walks to a gate's use interrupts
    /// what stands in its reach on the way (`KickReachOf`).
    bool CastsHeld(Player* bot)
    {
        return BotBoonOrders::HoldsBot(bot) || BotHoldOrders::HoldsBot(bot) || BotPassageOrders::HoldsBot(bot)
            || (BotGateOrders::HoldsBot(bot) && (!bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_CASTING)));
    }

    /// How long the cast of \a bot still runs that no kick breaks: a resurrection, or an item's, whose use is spent.
    uint32 KeptCastLeftMs(Player const* bot)
    {
        int32 left = 0;
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell const* const own = bot->GetCurrentSpell(CurrentSpellTypes(i)))
                if (own->m_CastItem || (own->m_spellInfo && (own->m_spellInfo->HasEffect(SPELL_EFFECT_RESURRECT)
                    || own->m_spellInfo->HasAttribute(SPELL_ATTR8_ENFORCE_IN_COMBAT_RESSURECTION_LIMIT))))
                    left = std::max(left, own->GetTimer());
        return uint32(left);
    }

    /// How long \a bot is still silenced for its interrupt \a kick, by an enemy's effect or its own (Dispersion).
    uint32 SilencedLeftMs(Player const* bot, SpellInfo const* kick)
    {
        // A lockout of the interrupt's school, whose end is not read here: it is looked at again.
        constexpr int32 LOCKOUT_MS = 1000;
        if (!(kick->PreventionType & SPELL_PREVENTION_TYPE_SILENCE) || !bot->IsSilenced(kick->GetSchoolMask()))
            return 0;
        int32 left = 0;
        for (AuraType const type : { SPELL_AURA_MOD_SILENCE, SPELL_AURA_MOD_PACIFY_SILENCE })
            for (AuraEffect const* const effect : bot->GetAuraEffectsByType(type))
                left = std::max(left, effect->GetBase()->GetDuration());
        return uint32(left ? left : LOCKOUT_MS);
    }

    /// Whether \a caster is casting a spell that heals and that an interrupt of \a kicker stops.
    bool CastsKickableHeal(Unit const* caster, Unit* kicker)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell const* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i)))
            {
                std::string reason;
                if (spell->m_spellInfo && spell->m_spellInfo->CanBeInterrupted(kicker, caster)
                    && OpenCastKickDanger(spell->m_spellInfo, spell->getState() == SPELL_STATE_CHANNELING, reason) == 2)
                    return true;
            }
        return false;
    }

    /// Whether a grave cast is one of \a caster that heals its allies time and again: a kicker of any reach walks to it.
    bool WalkedForHeal(Unit const* caster, float cost)
    {
        return cost >= BOT_KICK_GRAVE_COST && caster->IsCreature() && sBotRotationMgr->RepeatsHeal(caster->ToCreature());
    }

    /// The yards \a bot's ready gap closers take off its walk to a cast of \a cost that kills a member: Shadowstep, Charge, Heroic Leap. Each is
    /// pressed in the fight alone, at a caster that fights (`BotAI::UseKickWalkAbility`).
    float KickGapCloserYd(Unit const* caster, Player const* bot, float cost)
    {
        constexpr std::array<std::pair<uint32, float>, 3> Closers = { { { 36554, 25.0f }, { 100, 25.0f }, { 6544, 30.0f } } };
        if (cost < BOT_KICK_GRAVE_COST || !bot->IsInCombat() || !caster->IsInCombat() || sBotLfgMgr->IsPartyTank(bot))
            return 0.0f;
        float yards = 0.0f;
        for (auto const& [spell, yd] : Closers)
            if (SpellInfo const* const info = bot->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr; info && bot->GetSpellHistory()->IsReady(info))
                yards += yd;
        return yards;
    }

    /// How long the leap or charge \a bot is in still lasts, when it ends within \a standYd of \a caster.
    std::optional<uint32> LeapLeftMs(Unit const* caster, Player const* bot, float standYd)
    {
        constexpr float SLACK_YD = 1.0f;
        if (!bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING) || !bot->movespline->Initialized() || bot->movespline->Finalized())
            return std::nullopt;
        G3D::Vector3 const end = bot->movespline->FinalDestination();
        if (caster->GetExactDist2d(end.x, end.y) > standYd + SLACK_YD)
            return std::nullopt;
        return uint32(std::max<int32>(0, bot->movespline->timeRemaining()));
    }

    /// How long \a bot is under way over \a walkYd to its kick on \a caster, its gap closers pressed on the way. In a leap to the caster it is
    /// there when that ends.
    uint32 KickTravelMs(Unit const* caster, Player const* bot, float walkYd, float cost)
    {
        if (std::optional<uint32> const leapMs = LeapLeftMs(caster, bot, std::max(0.0f, bot->GetExactDist2d(caster) - walkYd)))
            return *leapMs;
        constexpr uint32 PressMs = 500;
        // A shorter walk is made on foot: a gap closer has a least distance.
        constexpr float LeastYd = 10.0f;
        float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
        uint32 const onFootMs = uint32(walkYd / speed * 1000.0f);
        float const closerYd = walkYd >= LeastYd ? KickGapCloserYd(caster, bot, cost) : 0.0f;
        return closerYd > 0.0f ? std::min(onFootMs, PressMs + uint32(std::max(0.0f, walkYd - closerYd) / speed * 1000.0f)) : onFootMs;
    }

    /// How far \a bot's melee kick steps in to \a caster: Bot.Timeline.KickStepInYards, farther to a keystone affix caster
    /// (its cast is long), to an open heal and to a cast of \a cost the party cannot take; the walk's time is still checked
    /// against the cast's end.
    float KickStepInYardsFor(Unit const* caster, Player* bot, float cost)
    {
        float yards = sBotTimeline->KickStepInYards();
        if (WalkedForHeal(caster, cost))
            return BOT_KICK_HEAL_AHEAD_YD;
        if (cost >= BOT_KICK_DEAR_COST)
            yards = std::max(yards, BOT_KICK_STAND_STEP_IN_YD);
        yards = BotKickPlan::StepInYd(cost, yards, BOT_KICK_GRAVE_STEP_IN_YD + KickGapCloserYd(caster, bot, cost));
        if (CastsKickableHeal(caster, bot))
            yards = std::max(yards, BOT_KICK_HEAL_STEP_IN_YD);
        if (caster->IsCreature() && BotRotationMgr::IsAffixCaster(caster->GetEntry()))
            return std::max(yards, BOT_KICK_AFFIX_STEP_IN_YD);
        return BotPullApproachOrders::AtGatherStand(bot) ? std::max(yards, BOT_KICK_STAND_STEP_IN_YD) : yards;
    }

    float TankStepInYards(float cost) { return cost >= BOT_KICK_GRAVE_COST ? BOT_KICK_TANK_LAST_STEP_IN_YD : BOT_KICK_TANK_STEP_IN_YD; }

    /// The farthest place from \a caster, \a fromYd or less from its centre on the straight way to \a bot, that sees it: a corner between them is
    /// passed long before the caster is reached. The caster's own place when none does.
    float SightStandYd(Player const* bot, Unit const* caster, float fromYd)
    {
        constexpr float STEP_YD = 3.0f;
        constexpr float ON_CASTER_YD = 0.5f;
        float const wholeYd = std::max(0.1f, bot->GetExactDist2d(caster));
        float const angle = caster->GetAbsoluteAngle(bot);
        for (float yd = fromYd; yd > STEP_YD; yd -= STEP_YD)
        {
            float const z = caster->GetPositionZ() + (bot->GetPositionZ() - caster->GetPositionZ()) * std::min(1.0f, yd / wholeYd);
            if (caster->IsWithinLOS(caster->GetPositionX() + yd * std::cos(angle), caster->GetPositionY() + yd * std::sin(angle), z, LINEOFSIGHT_ALL_CHECKS,
                VMAP::ModelIgnoreFlags::M2))
                return yd;
        }
        return ON_CASTER_YD;
    }

    /// The farthest place from \a caster, \a fromYd or less from its centre on the straight way to \a bot, on the caster's side of the edge of the
    /// cloud between them; \a fromYd when there is none.
    float CloudStandYd(Player const* bot, SpellInfo const* kick, Unit const* caster, float fromYd)
    {
        constexpr float STEP_YD = 1.0f;
        constexpr float ON_CASTER_YD = 0.5f;
        ObjectGuid const source = CloudBetween(bot, kick, caster);
        if (source.IsEmpty())
            return fromYd;
        for (Unit const* const inside : { static_cast<Unit const*>(bot), caster })
            for (AreaTrigger const* const area : inside->GetInsideAreaTriggers())
            {
                if (area->GetCasterGuid() != source)
                    continue;
                bool const casterInside = inside == caster;
                float const radius = area->GetMaxSearchRadius() + (casterInside ? -STEP_YD : STEP_YD);
                float const angle = caster->GetAbsoluteAngle(bot);
                for (float yd = fromYd; yd > ON_CASTER_YD; yd -= STEP_YD)
                    if ((area->GetExactDist2d(caster->GetPositionX() + yd * std::cos(angle), caster->GetPositionY() + yd * std::sin(angle)) < radius) == casterInside)
                        return yd;
                return ON_CASTER_YD;
            }
        return ON_CASTER_YD;
    }

    /// The distance from \a caster's centre at which a walk that ends in the reach of \a bot's \a kick ends. Within reach already, what is missing
    /// is the line of sight: a ranged kicker walks until it has it, a melee one onto the caster.
    float KickStandYd(Player* bot, SpellInfo const* kick, Unit* caster)
    {
        constexpr float ON_CASTER_YD = 0.5f;
        constexpr float SIGHT_STEP_YD = 1.0f;
        float const reach = KickReachYd(bot, kick, caster);
        bool const ranged = kick->GetMaxRange(false, bot) > 8.0f;
        if (bot->GetDistance(caster) <= reach)
            return ranged ? SightStandYd(bot, caster, CloudStandYd(bot, kick, caster, bot->GetExactDist2d(caster) - SIGHT_STEP_YD)) : ON_CASTER_YD;
        float const centreYd = kick->GetMaxRange(false, bot) <= 8.0f ? bot->GetMeleeRange(caster) - 1.0f
            : bot->GetCombatReach() + caster->GetCombatReach() + reach - 1.0f;
        // The reach runs in three dimensions: to a caster on a slope or a step above it the bot walks closer.
        float const levelYd = BotCasterEscort::StandLevelYd(centreYd, bot->GetPositionZ() - caster->GetPositionZ());
        return ranged ? SightStandYd(bot, caster, CloudStandYd(bot, kick, caster, std::min(levelYd, bot->GetExactDist2d(caster)))) : levelYd;
    }

    /// How far \a bot walks before its \a kick reaches \a caster.
    float KickStepInWalkYd(Player* bot, SpellInfo const* kick, Unit* caster)
    {
        return std::max(0.0f, bot->GetExactDist2d(caster) - KickStandYd(bot, kick, caster));
    }

    /// The reasons of its own that keep a member from a walk to a cast that is not grave.
    constexpr char const* OWN_BURST = "burst_due";
    constexpr char const* OWN_HEALER = "beyond_healer";
    constexpr char const* OWN_DOOR = "boss_door";

    /// Whether \a bot, out of its \a kick's reach of \a caster, walks until it has it: the planner that orders the walk and the bot that makes it
    /// both ask here, with the cost of the caster's dearest cast. \a castCost: what the cast it walks to costs, which a reason of its own is
    /// weighed against (`BotKickPlan::OwnReasonBars`). \a why: what stands against it.
    bool MayStepIn(Player* bot, SpellInfo const* kick, Unit* caster, float cost, float castCost, std::string& why)
    {
        bool const ownReasons = BotKickPlan::OwnReasonBars(castCost);
        why.clear();
        float const range = kick->GetMaxRange(false, bot);
        float const distance = bot->GetDistance(caster);
        if (range > BOT_KICK_SHORT_KICK_RANGE)
        {
            // Out of a cloud between them, or into it, is a short walk (`CloudStandYd`).
            if (distance <= range && !CloudBetween(bot, kick, caster).IsEmpty())
            {
                if (KickStepInWalkYd(bot, kick, caster) > (cost >= BOT_KICK_DEAR_COST ? BOT_KICK_STAND_STEP_IN_YD : BOT_KICK_RANGED_STEP_YD))
                    why = "cloud_between";
            }
            // Within its range it has no line of sight, which a walk to the range's end does not give it: only for a grave cast it walks on
            // towards the caster.
            else if (distance <= range && cost < BOT_KICK_GRAVE_COST)
                why = "no_los";
            else if (distance > range + BotKickPlan::StepInYd(cost, BOT_KICK_RANGED_STEP_YD, BOT_KICK_RANGED_GRAVE_STEP_YD))
                why = "out_of_range";
        }
        else if (sBotRotationMgr->IsPartyHealer(bot))
            why = "healer_no_step_in";
        // On the caster and still without a line of sight to it: no walk gives it one.
        if (why.empty() && distance <= KickReachYd(bot, kick, caster) && KickStepInWalkYd(bot, kick, caster) < 0.5f)
            why = "no_los";
        // Under or above the caster and still out of its reach: another member is asked.
        if (why.empty() && distance > KickReachYd(bot, kick, caster) && KickStepInWalkYd(bot, kick, caster) < 0.1f)
            why = "above_or_below";
        if (why.empty() && sBotLfgMgr->IsPartyTank(bot) && distance > TankStepInYards(cost))
            why = "tank_no_step_in";
        if (why.empty() && range <= BOT_KICK_SHORT_KICK_RANGE && distance > KickStepInYardsFor(caster, bot, cost))
            why = Trinity::StringFormat("beyond_step_in_yards({:.1f})", distance);
        // A member that still rides follows the gather, which is where its kicks are wanted next.
        if (why.empty() && bot->HasAuraType(SPELL_AURA_MOUNTED))
            why = "mounted";
        if (why.empty() && FeetHeld(bot))
            why = "feet_held";
        // Its burst on the pack comes first: another member goes.
        if (why.empty() && ownReasons && BotBurstOrders::StaysAtPack(bot, caster))
            why = OWN_BURST;
        // A damage dealer that walks out of the healer's reach to interrupt is hit there without a heal.
        if (why.empty() && ownReasons && !sBotLfgMgr->IsPartyTank(bot) && !sBotRotationMgr->IsPartyHealer(bot))
        {
            float const walkYd = KickStepInWalkYd(bot, kick, caster);
            float const angle = bot->GetAbsoluteAngle(caster);
            if (BotAI::BeyondHealer(bot, bot->GetPositionX() + std::cos(angle) * walkYd, bot->GetPositionY() + std::sin(angle) * walkYd))
                why = OWN_HEALER;
        }
        // Once the door is shut the way out has no way back, whatever the cast costs.
        if (why.empty() && BotFloor::DoorBetween(bot, caster))
            why = OWN_DOOR;
        // The pull that begins shuts the boss's door behind the party: a member outside it stays there for the whole fight. The puller waits at the
        // door for one that is out for a grave cast until it orders the pull; from then on nobody goes out.
        if (why.empty() && bot->GetMap()->IsDungeon())
        {
            float const walkYd = KickStepInWalkYd(bot, kick, caster);
            float const angle = bot->GetAbsoluteAngle(caster);
            float const x = bot->GetPositionX() + std::cos(angle) * walkYd, y = bot->GetPositionY() + std::sin(angle) * walkYd;
            if ((ownReasons && BotBossFloorOrders::StepsOut(bot, x, y, bot->GetPositionZ())) || BotBossFloorOrders::LeavesPull(bot, x, y, bot->GetPositionZ()))
                why = OWN_DOOR;
        }
        return why.empty();
    }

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
}

namespace BotRotationDetail
{
    bool KickWaitsForOwnCast(Player const* bot, Spell const* enemy, int64 enemyLeftMs)
    {
        Spell const* const own = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        return own && own->getState() == SPELL_STATE_PREPARING && own->GetCastTime() > 0 && !bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
            && BotCastTiming::KickWaits(own->GetTimer(), enemy->GetSpellInfo()->IsChanneled(), enemyLeftMs);
    }

    // Whether \a bot can kick \a caster with \a remainingMs of the cast left: where it stands (in range with line of
    // sight), by stepping in (a melee damage dealer, caster within Bot.Timeline.KickStepInYards, arriving with
    // >= 350 ms left) or not. \a why is the verdict's reason.
    KickFit EvaluateKicker(Player* bot, SpellInfo const* kick, Unit* caster, int64 remainingMs, std::string& why, float cost, float castCost)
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
        Unit* const presser = KickUnit(bot, kick);
        if (KickInRange(presser, kick, caster))
        {
            why = "in_range";
            return KICK_IN_RANGE;
        }
        // The pet fights at its owner's victim and walks to no cast.
        if (presser != bot)
        {
            why = "pet_out_of_range";
            return KICK_NONE;
        }
        if (!MayStepIn(bot, kick, caster, cost, castCost, why))
            return KICK_NONE;
        // The hazard escape turns the walk back where it ends in the reach of a creature that strikes at a touch: the kick never comes.
        float const walkYd = KickStepInWalkYd(bot, kick, caster);
        float const angle = bot->GetAbsoluteAngle(caster);
        if (BotAI::InTouchReach(bot, bot->GetPositionX() + std::cos(angle) * walkYd, bot->GetPositionY() + std::sin(angle) * walkYd))
        {
            why = "touch_at_step_in";
            return KICK_NONE;
        }
        int64 const travelMs = KickTravelMs(caster, bot, walkYd, castCost);
        if (remainingMs - travelMs < InterruptLeastMs())
        {
            why = Trinity::StringFormat("too_late_to_arrive(travel {} ms of {})", travelMs, remainingMs);
            return KICK_NONE;
        }
        why = Trinity::StringFormat("step_in(travel {} ms)", travelMs);
        return KICK_STEP_IN;
    }
} // namespace BotRotationDetail

namespace
{

    /// The kick order board's timing: the interrupt band's last window, the miss grace and the step-in arrival.
    BotKickPlan::Config KickPlanConfig()
    {
        BotKickPlan::Config config;
        config.MinRemainingMs = uint32(InterruptLeastMs());
        config.MissGraceMs = BOT_INTERRUPT_CLAIM_MISS_GRACE_MS;
        config.StepInMinLeftMs = uint32(InterruptLeastMs());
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

Unit* BotRotationMgr::AssignedKickCaster(Player* bot) const
{
    if (!sBotTimeline->KickAssign() || !bot)
        return nullptr;
    ObjectGuid victimGuid;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (kickBoard.Controlled())
        {
            // The accepted, unfired order whose cast is open now (bound to it, or predicted and its bar opened) and goes first (`Before`).
            std::vector<BotKickPlan::Order> held;
            for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
                if (order.Bot == bot->GetGUID() && order.State == BotKickPlan::OrderState::Accepted)
                    held.push_back(order);
            std::sort(held.begin(), held.end(), BotKickPlan::Before);
            for (BotKickPlan::Order const& order : held)
            {
                Unit* const caster = ObjectAccessor::GetUnit(*bot, order.Target);
                if (!caster || !caster->IsAlive())
                    continue;
                Spell* const cast = KickableCast(caster, order.Spell, bot);
                if (cast && (order.Kick.CastId.IsEmpty() || cast->m_castId == order.Kick.CastId))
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

float BotRotationMgr::CasterCost(Player* bot, ObjectGuid caster) const
{
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
    auto const itr = kickBoard->CasterCosts.find(caster);
    return itr != kickBoard->CasterCosts.end() && GetMSTimeDiffToNow(itr->second.ReadMs) <= BOT_KICK_CASTER_READ_MS ? itr->second.Cost : 0.0f;
}

int32 BotRotationMgr::GraveCastDueMs(Player* bot, ObjectGuid caster) const
{
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
    auto const itr = kickBoard->CasterCosts.find(caster);
    if (itr == kickBoard->CasterCosts.end() || !itr->second.Grave || GetMSTimeDiffToNow(itr->second.ReadMs) > BOT_KICK_CASTER_READ_MS)
        return -1;
    return int32(std::max<int64>(0, BotKickPlan::Diff(itr->second.GraveStartMs, getMSTime())));
}

bool BotRotationMgr::InterruptsShort(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return false;
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
    return kickBoard->OfParty(group->GetGUID()).Fight.InterruptsShort;
}

bool BotRotationMgr::OverrunCaster(Player* bot, Unit const* creature) const
{
    Group const* const group = bot->GetGroup();
    if (!group || !creature)
        return false;
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
    BotKickBoard::FightState const& fight = kickBoard->OfParty(group->GetGUID()).Fight;
    return fight.Overrun && fight.Casters.contains(creature->GetGUID());
}

int BotRotationMgr::KickAssignVerdict(Unit* victim, Spell* cast, Unit* asker)
{
    if (!sBotTimeline->KickAssign() || !asker || !asker->IsPlayer() || !victim || !cast || !cast->m_spellInfo)
        return 0;
    if (ReflectorOf(cast))
        return 2;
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
    struct Mine { ObjectGuid Victim; BotKickBoard::InterruptClaim Claim; };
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
            BotKickBoard::StepInState state;
            bool begin = false;
            bool move = false;
            {
                BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
                std::optional<BotKickBoard::StepInState>& stepIn = kickBoard->Members[bot->GetGUID()].StepIn;
                if (!stepIn)
                {
                    Unit const* const current = bot->GetVictim();
                    BotKickBoard::StepInState fresh;
                    fresh.Caster = m.Victim;
                    fresh.Previous = current && current != caster ? current->GetGUID() : ObjectGuid::Empty;
                    fresh.StartMs = nowMs;
                    stepIn = fresh;
                    begin = true;
                }
                if (bot->GetVictim() != caster && (begin || GetMSTimeDiffToNow(stepIn->LastMoveMs) >= 400))
                {
                    stepIn->LastMoveMs = nowMs;
                    move = true;
                }
                state = *stepIn;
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
                uint32& last = kickBoard->Members[bot->GetGUID()].KickEngageMs;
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
    BotKickBoard::StepInState back;
    bool returning = false;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (std::optional<BotKickBoard::StepInState> const& stepIn = kickBoard->OfMember(bot->GetGUID()).StepIn; stepIn)
        {
            auto const claim = kickBoard->InterruptClaims.find(stepIn->Caster);
            bool const open = claim != kickBoard->InterruptClaims.end() && claim->second.Holder == bot->GetGUID() && claim->second.KickIssuedMs == 0;
            Unit const* const casterUnit = ObjectAccessor::GetUnit(*bot, stepIn->Caster);
            if (!open || !casterUnit || !casterUnit->IsAlive() || GetMSTimeDiffToNow(stepIn->StartMs) > 4000)
            {
                back = *stepIn;
                returning = true;
                kickBoard->Members[bot->GetGUID()].StepIn.reset();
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
                ranked.push_back({ kicker, kickBoard->OfMember(kicker->GetGUID()).InterruptRank.value_or(BOT_INTERRUPT_NO_RANK), kicker->GetGUID().GetRawValue(0) });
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
        if (remaining < InterruptLeastMs())
            continue;

        // An existing claim on this cast instance stays unless an assigned holder can no longer kick.
        bool keep = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            auto const itr = kickBoard->InterruptClaims.find(entry.Caster);
            if (itr != kickBoard->InterruptClaims.end() && itr->second.CastId == cast->m_castId)
            {
                BotKickBoard::InterruptClaim const& claim = itr->second;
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
                if (endMs <= InterruptLeastMs() || endMs - InterruptLeastMs() >= cooldownMs)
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
            BotKickBoard::InterruptClaim& claim = kickBoard->InterruptClaims[entry.Caster];
            claim = BotKickBoard::InterruptClaim();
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
    /// Whether the first \a walkYd of \a bot's straight way to \a caster lead within the reach of a creature the party has not pulled.
    bool WalkWakes(Player* bot, Unit const* caster, float walkYd)
    {
        constexpr float SAMPLE_YD = 5.0f;
        float const wholeYd = std::max(0.1f, bot->GetExactDist2d(caster));
        for (float yd = std::min(SAMPLE_YD, walkYd);; yd = std::min(yd + SAMPLE_YD, walkYd))
        {
            float const part = std::min(1.0f, yd / wholeYd);
            if (!BotWakeGate::MemberMoveAllowed(bot, bot->GetPositionX() + (caster->GetPositionX() - bot->GetPositionX()) * part,
                bot->GetPositionY() + (caster->GetPositionY() - bot->GetPositionY()) * part,
                bot->GetPositionZ() + (caster->GetPositionZ() - bot->GetPositionZ()) * part, "kick_way", 0.0f, false))
                return true;
            if (yd >= walkYd)
                return false;
        }
    }

    /// How \a bot's interrupt \a kick reaches \a caster from where it stands: in range, by a melee step-in (a melee
    /// damage dealer within Bot.Timeline.KickStepInYards, a tank within `BOT_KICK_TANK_STEP_IN_YD`) and the walk's time, or
    /// not at all (`EvaluateKicker`'s terms).
    BotKickPlan::Reach KickReachOf(Player* bot, SpellInfo const* kick, Unit* caster, float cost)
    {
        BotKickPlan::Reach reach;
        reach.Bot = bot->GetGUID();
        reach.Caster = caster->GetGUID();
        reach.DistanceYd = bot->GetDistance(caster);
        reach.Cost = cost;
        if (KickInRange(bot, kick, caster))
        {
            reach.InRange = true;
            return reach;
        }
        if (!MayStepIn(bot, kick, caster, cost, 0.0f, reach.Why))
        {
            if (reach.Why != OWN_BURST && reach.Why != OWN_HEALER && reach.Why != OWN_DOOR)
                return reach;
            reach.GraveOnly = true;
            if (std::string why; !MayStepIn(bot, kick, caster, cost, BOT_KICK_GRAVE_COST, why))
            {
                reach.Why = why;
                return reach;
            }
        }
        // A member at a gate's spawn or on its way there does not walk off for a cast: another member kicks it.
        if (BotGateOrders::HoldsBot(bot))
        {
            reach.Why = "gate_use";
            return reach;
        }
        // Nor does the tagger of a gather with creatures left to tag: what it does not tag is fetched after the whole gather.
        if (BotPullChainOrders::Tags(bot))
        {
            reach.Why = "tags";
            return reach;
        }
        float const distance = reach.DistanceYd;
        float const walkYd = KickStepInWalkYd(bot, kick, caster);
        // A long walk, or one of a member that is not in the fight yet, that would wake a pack the party has not pulled is not made.
        if ((distance > sBotTimeline->KickStepInYards() || !bot->GetVictim()) && bot->GetMap()->IsDungeon()
            && !BotWakeGate::MemberMoveAllowed(bot, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ(), "kick_step_in"))
        {
            reach.Why = "wakes";
            return reach;
        }
        float const angle = bot->GetAbsoluteAngle(caster);
        float const toX = bot->GetPositionX() + std::cos(angle) * walkYd;
        float const toY = bot->GetPositionY() + std::sin(angle) * walkYd;
        if (walkYd > BOT_KICK_LONG_WALK_YD && bot->GetMap()->IsDungeon()
            && !BotKickPlan::LongWalkMade(WalkWakes(bot, caster, walkYd), BotAI::EndsInGround(bot, toX, toY)))
        {
            reach.Why = "wakes_or_ground";
            return reach;
        }
        reach.StepIn = true;
        reach.LastResort = sBotLfgMgr->IsPartyTank(bot) && distance > BOT_KICK_TANK_GRAVE_STEP_IN_YD;
        reach.GraveOnly = reach.GraveOnly || reach.LastResort;
        reach.TravelMs = KickTravelMs(caster, bot, walkYd, cost);
        reach.Ground = BotAI::WalkMeetsGround(bot, toX, toY)
            || (bot->IsInCombat() && bot->GetMap()->IsDungeon() && BotHazard::WalkMeetsWanderer(bot, BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE), toX, toY));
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
    BotKickPlan::OrderReason KickOrderRefusal(Player* bot, ObjectGuid casterGuid, ObjectGuid castId, uint32 endMs, float cost, float castCost, uint32 nowMs,
        std::string& why)
    {
        using Reason = BotKickPlan::OrderReason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        if (CastsHeld(bot))
            return Reason::Busy;
        uint32 cooldownLeft = 0;
        uint32 cooldown = 0;
        SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(bot, cooldownLeft, cooldown);
        if (!kick)
            return Reason::Unknown;
        bool const own = KickUnit(bot, kick) == bot;
        if (own && bot->IsSilenced(kick->GetSchoolMask()) && (kick->PreventionType & SPELL_PREVENTION_TYPE_SILENCE))
            return Reason::Silenced;
        if (own && bot->HasUnitFlag(UNIT_FLAG_PACIFIED) && (kick->PreventionType & SPELL_PREVENTION_TYPE_PACIFY))
            return Reason::Pacified;
        int64 const windowLeft = BotKickPlan::Diff(endMs - uint32(InterruptLeastMs()), nowMs);
        if (windowLeft < 0)
            return Reason::Deadline;
        if (windowLeft < int64(cooldownLeft))
            return Reason::Cooldown;
        if (castId.IsEmpty())
            return Reason::None;
        Unit* const presser = KickUnit(bot, kick);
        for (SpellPowerCost const& price : kick->CalcPowerCost(presser, kick->GetSchoolMask()))
            if (price.Amount > 0 && presser->GetPower(price.Power) < price.Amount)
                return Reason::Resource;
        if (own && windowLeft < int64(KeptCastLeftMs(bot)))
            return Reason::Busy;
        Unit* const caster = ObjectAccessor::GetUnit(*bot, casterGuid);
        if (!caster)
            return Reason::Unknown;
        if (windowLeft < KickFlightMs(kick, presser, caster))
            return Reason::Deadline;
        if (EvaluateKicker(bot, kick, caster, BotKickPlan::Diff(endMs, nowMs), why, cost, castCost) == KICK_NONE)
        {
            // A kicker a few yards out of its reach (thrown back, stepping out of a hazard) keeps the order while the cast
            // leaves the planner time to give it to another kicker once it refuses.
            BotKickPlan::Config const config = KickPlanConfig();
            if (why == "caster_immune")
                return Reason::Immune;
            // The boss's door is a reason that stays: another kicker is asked at once.
            if (why == OWN_DOOR)
                return Reason::Range;
            float const range = kick->GetMaxRange(false, bot);
            if (bot->GetDistance(caster) <= (range > BOT_KICK_SHORT_KICK_RANGE
                    ? range + BotKickPlan::StepInYd(cost, BOT_KICK_RANGED_STEP_YD, BOT_KICK_RANGED_GRAVE_STEP_YD) : KickStepInYardsFor(caster, bot, cost))
                && BotKickPlan::Diff(endMs - config.MinRemainingMs, nowMs) > int64(config.PlannedWaitMs))
                return Reason::None;
            return Reason::Range;
        }
        return Reason::None;
    }
}

namespace
{
    /// The fight's rates and enemies a cast's cost is read against (`BotKickPlan::CastCost`).
    struct KickFight
    {
        std::vector<Player*> Members;
        std::vector<Creature*> Enemies;     // in combat with a member
        std::map<ObjectGuid, double> Rates; // the damage a second each of them takes; bot-state: owner KickFight
        double PartyDps = 0.0;
        double LossPerSec = 0.0;            // in members' full healths
    };

    KickFight ReadKickFight(std::vector<Player*> const& members)
    {
        KickFight fight;
        auto const rate = [](Unit const* unit)
        {
            BotHealPredict::Window const window = sBotHealPredict->Read(unit);
            uint64 const damage = window.FromFirstEvent ? window.Damage - std::min(window.Damage, window.FirstDamage) : window.Damage;
            return window.CoveredMs >= 1000 ? double(damage) * 1000.0 / double(window.CoveredMs) : 0.0;
        };
        std::set<ObjectGuid> seen;
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            fight.Members.push_back(member);
            if (sBotHealPredict->IsIncomingEnabled())
                fight.LossPerSec += rate(member) / double(std::max<uint64>(1, member->GetMaxHealth()));
            for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                if (Creature* const enemy = reference->GetOther(member)->ToCreature(); enemy && enemy->IsAlive()
                    && !enemy->IsControlledByPlayer() && seen.insert(guid).second)
                {
                    fight.Enemies.push_back(enemy);
                    if (sBotHealPredict->IsIncomingEnabled())
                        fight.PartyDps += fight.Rates[guid] = rate(enemy);
                }
        }
        return fight;
    }

    /// The health \a info gives back to \a caster's side when it lands \a landMs from now: each of its heals on the caster or on the
    /// enemies in its radius (`BotKickPlan::HealGain`).
    double EnemyHealing(KickFight const& fight, Unit* caster, SpellInfo const* info, uint32 landMs, bool triggered = false)
    {
        double healed = 0.0;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!triggered && effect.TriggerSpell && effect.TriggerSpell != info->Id)
                if (SpellInfo const* const trigger = sSpellMgr->GetSpellInfo(effect.TriggerSpell, caster->GetMap()->GetDifficultyID()))
                    healed += EnemyHealing(fight, caster, trigger, landMs, true);
            bool const percent = effect.IsEffect(SPELL_EFFECT_HEAL_PCT) || effect.IsAura(SPELL_AURA_OBS_MOD_HEALTH);
            bool const periodic = effect.IsAura(SPELL_AURA_OBS_MOD_HEALTH) || effect.IsAura(SPELL_AURA_PERIODIC_HEAL);
            if (!percent && !periodic && !effect.IsEffect(SPELL_EFFECT_HEAL))
                continue;
            double const ticks = periodic && effect.ApplyAuraPeriod ? std::max(1, info->GetMaxDuration() / int32(effect.ApplyAuraPeriod))
                + (info->HasAttribute(SPELL_ATTR5_EXTRA_INITIAL_PERIOD) ? 1 : 0) : 1.0;
            double const amount = std::max(0.0, double(effect.CalcValue(caster))) * ticks;
            double const lastsSec = periodic ? double(std::max(0, info->GetMaxDuration())) / 1000.0 : 0.0;
            auto const gain = [&](Unit const* unit)
            {
                double const full = percent ? double(unit->GetMaxHealth()) * amount / 100.0 : amount;
                auto const rate = fight.Rates.find(unit->GetGUID());
                return BotKickPlan::HealGain(double(unit->GetHealth()), double(unit->GetMaxHealth()), full,
                    rate == fight.Rates.end() ? 0.0 : rate->second, double(landMs) / 1000.0, lastsSec);
            };
            float const radius = effect.IsTargetingArea() ? std::max(effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max,
                effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max) : 0.0f;
            double best = gain(caster);
            double all = 0.0;
            for (Creature const* const enemy : fight.Enemies)
            {
                if (radius > 0.0f && enemy->GetDistance(caster) <= radius)
                    all += gain(enemy);
                else if (radius <= 0.0f && effect.TargetA.GetTarget() != TARGET_UNIT_CASTER)
                    best = std::max(best, gain(enemy));
            }
            healed += radius > 0.0f ? all : best;
        }
        return healed;
    }

    /// Whom a cast that has not begun is thrown at (`PredictTarget`), how many of them, and the share of the hit its script deals.
    struct ExpectedAim
    {
        int32 Target = PT_AREA;
        uint32 Targets = 1;
        float DamageShare = 1.0f;
        ObjectGuid Unit;            // the one member it is thrown at (PT_CAST_BAR)
    };

    /// The damage of \a caster's cast of \a info that begins later and strikes no area, in members' full healths: its hit on the member it is
    /// thrown at - the caster's victim, the named one, else the mean over those it picks from - and on the members it jumps to. Where the
    /// members stand now does not say how many it reaches when it ends: they count as one group.
    double ExpectedHealths(KickFight const& fight, Unit* caster, SpellInfo const* info, ExpectedAim const& aim, uint32 landMs)
    {
        std::vector<double> hits;
        double first = 0.0;
        uint32 picked = 0;
        for (Player* const member : fight.Members)
        {
            bool learned = false;
            double const hit = double(EstimateHitDamage(caster, info, member, nullptr, learned, landMs)) * aim.DamageShare
                / double(std::max<uint64>(1, member->GetMaxHealth()));
            hits.push_back(hit);
            bool const victim = caster->GetVictim() == member;
            if (aim.Target == PT_CAST_BAR ? member->GetGUID() == aim.Unit : aim.Target == PT_VICTIM ? victim
                : aim.Target != PT_RANDOM_NOT_TOP || !victim || fight.Members.size() < 2)
            {
                first += hit;
                ++picked;
            }
        }
        first = picked ? first / double(picked) : 0.0;
        uint32 chain = 1;
        float amplitude = 1.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (CarriesDamage(effect) && effect.ChainTargets > int32(chain))
            {
                chain = uint32(effect.ChainTargets);
                amplitude = effect.ChainAmplitude > 0.0f ? effect.ChainAmplitude : 1.0f;
            }
        return chain > 1 ? BotKickPlan::ChainHealths(first, hits, chain, amplitude) : first * double(std::min(std::max(aim.Targets, 1u), std::max(picked, 1u)));
    }

    /// What \a caster's cast of \a info costs the party when it completes. \a entry: the timeline's projection of it, or null: then
    /// the hit expected of the spell, on its unit target and the members it jumps to or, with an area, on every member.
    /// \a aim: the cast has not begun, whom it is thrown at; null for one that runs. \a landMs: to its end.
    float KickNeedCost(KickFight const& fight, Unit* caster, SpellInfo const* info, uint8 danger, BotTimeline::Entry const* entry, uint32 landMs,
        ExpectedAim const* aim = nullptr)
    {
        bool const area = info->IsTargetingArea();
        BotKickPlan::CastCostTerms terms;
        terms.PartyDps = fight.PartyDps;
        terms.LossPerSec = fight.LossPerSec;
        if (entry)
            for (BotTimeline::Target const& target : entry->Targets)
            {
                auto const member = std::find_if(fight.Members.begin(), fight.Members.end(),
                    [&target](Player const* player) { return player->GetGUID() == target.Member; });
                if (member == fight.Members.end())
                    continue;
                // A hit a ready interrupt halves in the projection costs its whole damage when no one takes it.
                double const damage = double(std::max(target.HitDamage, target.Total)) * (target.Halved ? 2.0 : 1.0);
                terms.DamageHealths += damage / double(std::max<uint64>(1, (*member)->GetMaxHealth()));
                terms.Deaths += target.DeadlyIfUnkicked ? 1 : 0;
            }
        // The projection spreads a cast at a random member over them and names no jump of it.
        if (aim && !area && (!entry || std::any_of(info->GetEffects().begin(), info->GetEffects().end(),
            [](SpellEffectInfo const& effect) { return CarriesDamage(effect) && effect.ChainTargets > 1; })))
            terms.DamageHealths = std::max(terms.DamageHealths, ExpectedHealths(fight, caster, info, *aim, landMs));
        else if (!entry)
        {
            Unit const* target = nullptr;
            // The hit is taken as the cast ends: the member's passing reductions standing then count.
            uint32 inMs = info->CalcCastTime();
            for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
                if (Spell const* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i)); spell && spell->m_spellInfo == info)
                {
                    target = spell->m_targets.GetUnitTarget();
                    inMs = uint32(std::max<int32>(0, spell->GetTimer()));
                }
            Group const* const group = fight.Members.empty() ? nullptr : fight.Members.front()->GetGroup();
            for (Player* const member : fight.Members)
            {
                bool learned = false;
                uint32 splitOver = 1, damageSplit = 1;
                float const share = area ? 1.0f : target ? IncomingShare(caster, info, member, group, target->GetGUID(), nullptr, PT_CAST_BAR, 0.0f,
                    splitOver, damageSplit) : 0.0f;
                float const damage = share > 0.0f ? EstimateHitDamage(caster, info, member, nullptr, learned, inMs) * share : 0.0f;
                if (learned)
                    terms.DamageHealths += damage / double(std::max<uint64>(1, member->GetMaxHealth()));
            }
        }
        terms.UnknownDamage = danger == 4;
        terms.Controls = danger == 3;
        terms.Healed = EnemyHealing(fight, caster, info, landMs);
        return BotKickPlan::CastCost(terms);
    }
}

namespace
{
    /// The one-rule program that presses the ordered interrupt \a spellId at the cast the bot is assigned.
    BotRotationDsl::Program const* KickProgram(uint32 spellId)
    {
        static std::mutex mutex;
        static std::map<uint32, std::unique_ptr<BotRotationDsl::Program>> programs;
        std::lock_guard<std::mutex> lock(mutex);
        std::unique_ptr<BotRotationDsl::Program>& slot = programs[spellId];
        if (!slot)
        {
            slot = std::make_unique<BotRotationDsl::Program>();
            std::string const text = Trinity::StringFormat("when knows({0}) and ready({0}) and interruptible_caster -> cast {0} victim", spellId);
            std::string error;
            if (!BotRotationDsl::Parse(text, *slot, error))
            {
                TC_LOG_ERROR("misc", "BotRotationMgr: kick program '{}' does not parse: {}", text, error);
                slot = std::make_unique<BotRotationDsl::Program>();
            }
        }
        return slot->Empty() ? nullptr : slot.get();
    }
}

bool BotRotationMgr::PressOrderedKick(Player* bot, Unit* caster, SpellInfo const* kick, float cost, std::string& blocked)
{
    uint8 rank = BOT_INTERRUPT_NO_RANK;
    bool scheduled = false;
    int64 remaining = 0;
    // The pet's interrupt leaves the owner's own cast alone.
    if (Unit* const presser = KickUnit(bot, kick); presser != bot)
    {
        Spell const* const cast = presser->GetSpellHistory()->IsReady(kick)
            ? FindInterruptibleCast(caster, bot, KickWindowFor(bot, caster, rank, scheduled), remaining) : nullptr;
        if (!cast)
            return false;
        // The interrupt frees the enemy's `Spell` inside CastSpell.
        ObjectGuid const castId = cast->m_castId;
        uint32 const spellId = cast->m_spellInfo->Id;
        SpellCastResult const result = presser->CastSpell(caster, kick->Id);
        if (result != SPELL_CAST_OK)
        {
            char const* const refused = SpellCastResultName(result);
            blocked = refused ? refused : std::to_string(uint32(result));
            return false;
        }
        BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "kick").UInt("victim_entry", caster->GetEntry())
            .UInt("victim_guid", caster->GetGUID().GetCounter()).UInt("cast_id", castId.GetCounter()).UInt("spell", spellId)
            .UInt("rank", uint32(rank)).UInt("remaining_ms", remaining).Str("claim", "pet").Bool("assigned", true)
            .Bool("own_victim", caster == bot->GetVictim()).Emit();
        FireKickOrder(bot, caster, castId, spellId, kick->Id);
        return true;
    }
    if (!bot->GetSpellHistory()->IsReady(kick) || KeptCastLeftMs(bot))
        return false;
    Spell const* const running = FindInterruptibleCast(caster, bot, KickWindowFor(bot, caster, rank, scheduled), remaining);
    if (!running)
        return false;
    BotRotationDsl::Program const* const program = KickProgram(kick->Id);
    if (!program)
        return false;
    if (KickWaitsForOwnCast(bot, running, remaining))
        return false;
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "casting_cancel").Emit();
        bot->InterruptNonMeleeSpells(false);
    }
    BotRotationState& state = StateFor(bot);
    state.OrderedCast = kick->Id;
    state.OrderedGrave = cost >= BOT_KICK_GRAVE_COST;
    bool const pressed = RunDslRotation(bot, *program, false);
    state.OrderedCast = 0;
    if (!pressed)
        blocked = state.IdleWhy.empty() ? "no_rule" : state.IdleWhy;
    return pressed;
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
    std::erase_if(kickBoard.CasterCosts, [now](auto const& entry) { return BotKickPlan::Diff(now, entry.second.ReadMs) > int64(BOT_KICK_CASTER_FORGET_MS); });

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
            kicker.CooldownLeftMs = std::max({ kicker.CooldownLeftMs, KeptCastLeftMs(member), KickUnit(member, kick) == member ? SilencedLeftMs(member, kick) : 0 });
            kicker.Group = groupGuid;
            kicker.Bot = member->GetGUID();
            kicker.Name = member->GetName();
            kicker.KickSpell = kick->Id;
            kicker.Alive = member->IsAlive();
            kicker.Healer = IsPartyHealer(member);
            kicker.RangeYd = kick->GetMaxRange(false, member);
            kicker.Rank = kickBoard.OfMember(member->GetGUID()).InterruptRank.value_or(BOT_INTERRUPT_NO_RANK);
            snapshot.Kickers.push_back(kicker);
            if (kicker.Alive && !CastsHeld(member))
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
        {
            kickBoard.Parties[groupGuid].Fight = { };
            continue;
        }
        std::size_t const firstNeed = snapshot.Needs.size();

        BotTimeline::ListPtr const list = AcquireTimeline(anchor);
        if (!list)
            continue;
        uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
        std::vector<Unit*> casters;
        KickFight const fight = ReadKickFight(members);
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
                need.Channel = open->getState() == SPELL_STATE_CHANNELING;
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
                    BotHealPredict::Window const window = sBotHealPredict->Read(caster);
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
            ExpectedAim const aim{ .Target = entry.TargetKind };
            need.Cost = KickNeedCost(fight, caster, info, need.Danger, &entry, need.EndMs - now, need.CastId.IsEmpty() && entry.TargetKind != PT_CAST_BAR ? &aim : nullptr);
            need.Planned = BotPullPlanOrders::PlannedBot(controller, groupGuid, BotPullPlan::EntryKind::Kick, need.Spell, need.CasterEntry,
                need.StartMs);
            snapshot.Needs.push_back(need);
            if (std::find(casters.begin(), casters.end(), caster) == casters.end())
                casters.push_back(caster);
        }
        // The heals, controls and grave casts of scripts due after the list's horizon, as far ahead as an interrupt used now is still away.
        uint32 aheadMs = 0;
        for (BotKickPlan::Kicker const& kicker : snapshot.Kickers)
            if (kicker.Group == groupGuid && kicker.Alive)
                aheadMs = std::max(aheadMs, kicker.CooldownMs + BOT_KICK_AHEAD_MARGIN_MS);
        for (Creature* const enemy : fight.Enemies)
        {
            std::vector<PredictedCast> coming;
            CollectPredictedCasts(enemy, aheadMs, coming, true);
            for (PredictedCast const& cast : coming)
            {
                bool const scripted = std::string_view(cast.Source) == "script_timeline";
                if ((!scripted && std::string_view(cast.Source) != "update_ic") || cast.Chance < 50 || !cast.Info->CanBeInterrupted(anchor, enemy))
                    continue;
                std::string reason;
                int const danger = OpenCastKickDanger(cast.Info, cast.Info->IsChanneled(), reason);
                Spell const* const open = KickableCast(enemy, cast.Info->Id, anchor);
                if ((!scripted && open)
                    || std::any_of(snapshot.Needs.begin() + firstNeed, snapshot.Needs.end(), [&](BotKickPlan::Need const& other)
                        { return other.Caster == enemy->GetGUID() && other.Spell == cast.Info->Id && (!open || other.CastId.IsEmpty()); }))
                    continue;
                // A script's caster begins the same cast again soon after the one that runs now is over.
                uint32 const waitMs = open ? BotKickPlan::NextRepeatWaitMs(cast.DueMs, uint32(std::max<int32>(0, open->GetRemainingCastTime()))) : 0;
                auto const rate = fight.Rates.find(enemy->GetGUID());
                if (rate != fight.Rates.end() && double(enemy->GetHealth()) < rate->second * double(cast.DueMs + waitMs) / 1000.0)
                    continue;
                BotKickPlan::Need need;
                need.Group = groupGuid;
                need.Caster = enemy->GetGUID();
                need.CasterEntry = enemy->GetEntry();
                need.Spell = cast.Info->Id;
                need.Danger = uint8(danger);
                need.StartMs = now + cast.DueMs + waitMs;
                need.EndMs = now + cast.LandMs + waitMs;
                need.Timer = true;
                need.Ahead = true;
                ExpectedAim const aim{ cast.Target, cast.Targets, cast.DamageShare, cast.Unit };
                need.Cost = KickNeedCost(fight, enemy, cast.Info, need.Danger, nullptr, cast.LandMs + waitMs, &aim);
                if (!BotKickPlan::KeptAhead(scripted, danger, need.Cost, open != nullptr))
                    continue;
                need.Planned = BotPullPlanOrders::PlannedBot(controller, groupGuid, BotPullPlan::EntryKind::Kick, need.Spell, need.CasterEntry,
                    need.StartMs);
                snapshot.Needs.push_back(need);
                if (std::find(casters.begin(), casters.end(), enemy) == casters.end())
                    casters.push_back(enemy);
            }
        }
        AddAffixKickNeeds(map, groupGuid, anchor, snapshot.Needs, casters);
        std::size_t const priced = snapshot.Needs.size();
        AddOpenCastKickNeeds(controller, map, groupGuid, members, anchor, snapshot.Needs, casters);
        for (std::size_t i = priced; i < snapshot.Needs.size(); ++i)
        {
            BotKickPlan::Need& need = snapshot.Needs[i];
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(need.Spell, map->GetDifficultyID());
            if (Unit* const caster = MapUnit(map, need.Caster); caster && info)
                need.Cost = KickNeedCost(fight, caster, info, need.Danger, nullptr, uint32(std::max<int64>(0, BotKickPlan::Diff(need.EndMs, now))));
        }
        // The living casters against the interrupts of the members that are asked for every cast.
        {
            BotKickBoard::FightState& state = kickBoard.Parties[groupGuid].Fight;
            std::map<ObjectGuid, uint32>& seen = state.Casters;
            for (std::size_t i = firstNeed; i < snapshot.Needs.size(); ++i)
                if (!snapshot.Needs[i].CastId.IsEmpty() && !IsAffixCaster(snapshot.Needs[i].CasterEntry))
                    seen[snapshot.Needs[i].Caster] = now;
            std::erase_if(seen, [&](auto const& entry)
            {
                Unit const* const caster = MapUnit(map, entry.first);
                return !caster || !caster->IsAlive() || BotKickPlan::Diff(now, entry.second) > int64(BOT_KICK_CASTER_FORGET_MS);
            });
            std::vector<uint32> cooldowns;
            for (BotKickPlan::Kicker const& kicker : snapshot.Kickers)
                if (kicker.Group == groupGuid && kicker.Alive && !kicker.Healer)
                    cooldowns.push_back(kicker.CooldownMs);
            bool const isShort = BotKickPlan::InterruptsShort(uint32(seen.size()), cooldowns);
            if (isShort != state.InterruptsShort)
            {
                state.InterruptsShort = isShort;
                BotEvent("Group", "controller", "interrupts_short").By("framework").Bool("short", isShort).UInt("casters", uint32(seen.size()))
                    .UInt("interrupts", uint32(cooldowns.size())).UInt("instance_id", map->GetInstanceId()).Emit();
            }
            bool const overrun = seen.size() >= 2 && BotGatherProjection::Overruns(seen.size(), PartyCastAnswer(members, nullptr));
            if (overrun != state.Overrun)
            {
                state.Overrun = overrun;
                BotEvent("Group", "controller", "casters_overrun").By("framework").Bool("overrun", overrun).UInt("casters", uint32(seen.size()))
                    .UInt("instance_id", map->GetInstanceId()).Emit();
            }
        }
        for (Unit* const caster : casters)
        {
            BotKickBoard::CasterRead read;
            read.ReadMs = now;
            for (std::size_t i = firstNeed; i < snapshot.Needs.size(); ++i)
            {
                BotKickPlan::Need const& need = snapshot.Needs[i];
                if (need.Caster != caster->GetGUID())
                    continue;
                read.Cost = std::max(read.Cost, need.Cost);
                if (need.Danger > config.HealerMaxDanger && need.Cost >= BOT_KICK_GRAVE_COST
                    && (!read.Grave || BotKickPlan::Diff(need.StartMs, read.GraveStartMs) < 0))
                {
                    read.Grave = true;
                    read.GraveStartMs = need.StartMs;
                }
            }
            float cost = read.Cost;
            kickBoard.CasterCosts[caster->GetGUID()] = read;
            // Its interrupt brings the caster to the pack: the kicker walks to it as to a grave cast, whatever the cast costs.
            if (BotPullApproachOrders::BroughtIn(anchor, caster))
                cost = std::max(cost, BOT_KICK_GRAVE_COST);
            for (KickerUnit const& kicker : kickers)
                if (KickStopsCaster(kicker.Bot, kicker.Kick, caster))
                    snapshot.Reaches.push_back(KickReachOf(kicker.Bot, kicker.Kick, caster, cost));
        }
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

    // A cast a slow stop takes hold of is left to it, where its failure leaves the time for an interrupt.
    std::erase_if(kickBoard.StopsUnderWay, [now](auto const& stop) { return BotKickPlan::After(now, stop.second + STOP_HOLD_SLACK_MS); });
    std::erase_if(snapshot.Needs, [&](BotKickPlan::Need const& need)
    {
        auto const stop = kickBoard.StopsUnderWay.find(need.CastId);
        return !need.CastId.IsEmpty() && stop != kickBoard.StopsUnderWay.end()
            && BotKickPlan::LeftToStop(need.EndMs, stop->second + STOP_HOLD_SLACK_MS, config);
    });

    // A cast its target turns back with Spell Reflection is left to finish.
    std::erase_if(snapshot.Needs, [&](BotKickPlan::Need const& need)
    {
        if (need.CastId.IsEmpty())
            return false;
        Unit* const caster = MapUnit(map, need.Caster);
        Spell const* const cast = caster ? caster->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
        Player* const reflector = cast && cast->m_castId == need.CastId ? ReflectorOf(cast) : nullptr;
        if (!reflector)
            return false;
        if (KickSkipOnce(reflector->GetGUID(), need.CastId.GetCounter(), need.Spell))
            BotEvent("Group", "controller", "kick_left_to_reflect").Bot(reflector).By("framework").UInt("caster_entry", need.CasterEntry)
                .UInt("caster_guid", need.Caster.GetCounter()).UInt("spell", need.Spell).UInt("cast_id", need.CastId.GetCounter())
                .UInt("end_in_ms", uint32(std::max<int64>(0, BotKickPlan::Diff(need.EndMs, now)))).UInt("instance_id", map->GetInstanceId()).Emit();
        return true;
    });

    board.Sweep(snapshot, config);
    std::vector<BotKickPlan::Unassigned> unassigned;
    std::vector<BotKickPlan::Need const*> unheld;
    std::vector<BotKickPlan::Keep> keeps;
    board.Commit(BotKickPlan::PlanKicks(snapshot, board, config, &unassigned, &unheld, &keeps), now);
    NoteKickKeeps(controller, map, keeps, unheld, now);
    PlanStopOrders(controller, map, snapshot, unheld);
    controller.KickBoard().UnkickedCasts.clear();
    for (BotKickPlan::Unassigned const& open : unassigned)
        controller.KickBoard().UnkickedCasts.insert(open.What->CastId);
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

void BotRotationMgr::NoteKickKeeps(BotInstanceController& controller, Map* map, std::vector<BotKickPlan::Keep> const& keeps,
    std::vector<BotKickPlan::Need const*> const& unheld, uint32 nowMs) const
{
    std::map<std::pair<ObjectGuid, uint32>, ObjectGuid> kept;
    auto& last = controller.KickBoard().Keeps;
    auto const note = [&](BotKickPlan::Need const& need, ObjectGuid bot, std::string const& name, bool near)
    {
        auto const key = std::make_pair(need.Caster, need.Spell);
        if (!kept.emplace(key, bot).second)
            return;
        if (auto const known = last.find(key); known != last.end() && known->second == bot)
            return;
        BotEvent("Group", "controller", "kick_keep").By("framework").Str("keeper", name).Bool("near", near).UInt("caster_entry", need.CasterEntry)
            .UInt("caster_guid", need.Caster.GetCounter()).UInt("spell", need.Spell).Real("cost", need.Cost)
            .UInt("due_in_ms", uint32(std::max<int64>(0, BotKickPlan::Diff(need.StartMs, nowMs)))).UInt("instance_id", map->GetInstanceId()).Emit();
    };
    for (BotKickPlan::Keep const& keep : keeps)
        note(*keep.What, keep.Bot, keep.Name, keep.Near);
    for (BotKickPlan::Need const* const need : unheld)
        if (need->Cost >= BOT_KICK_GRAVE_COST)
            note(*need, ObjectGuid::Empty, "", false);
    last = std::move(kept);
}

void BotRotationMgr::ExecuteKickOrders(Player* bot, uint32 nowMs)
{
    ExecuteStopOrder(bot, nowMs);
    std::vector<BotKickPlan::Order> mine;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (!kickBoard.Controlled())
            return;
        for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
            if (order.Bot == bot->GetGUID() && BotKickPlan::IsUnfired(order.State))
                mine.push_back(order);
    }
    std::sort(mine.begin(), mine.end(), BotKickPlan::Before);

    // The acknowledgement: every Issued order is answered; an Accepted one is refused once the bot can no longer carry it out.
    std::vector<std::pair<uint64, BotKickPlan::OrderReason>> answers;
    for (BotKickPlan::Order const& order : mine)
    {
        std::string why;
        BotKickPlan::OrderReason const refusal = KickOrderRefusal(bot, order.Target, order.Kick.CastId, order.Kick.EndMs, order.Kick.ReachCost,
            order.Kick.Cost, nowMs, why);
        if (refusal == BotKickPlan::OrderReason::Range)
            BotEvent("Combat", "timeline", "kick_refused").Bot(bot).Str("why", why).UInt("caster_guid", order.Target.GetCounter()).UInt("spell", order.Spell)
                .UInt("cast_id", order.Kick.CastId.GetCounter()).UInt("order_id", order.Id).UInt("after_ms", nowMs - order.IssuedMs)
                .Int("left_ms", BotKickPlan::Diff(order.Kick.EndMs, nowMs)).Bool("had_victim", bot->GetVictim() != nullptr).Emit();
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
            // A cast that lost its kicker is planned anew at the controller's next update.
            if (std::any_of(answers.begin(), answers.end(), [](auto const& answer) { return answer.second != BotKickPlan::OrderReason::None; }))
                kickBoard->LastPlanMs = nowMs - BOT_KICK_REPLAN_MS;
            BotOrder::EmitChanges(orders, bot->GetMap());
        }
    }

    // The first accepted order whose cast is open: it is pressed in reach, a step-in walks to its caster, a bot with no victim engages it.
    Unit* caster = nullptr;
    BotKickPlan::Order const* active = nullptr;
    for (BotKickPlan::Order const& order : mine)
    {
        bool refused = false;
        for (auto const& [id, refusal] : answers)
            if (id == order.Id && refusal != BotKickPlan::OrderReason::None)
                refused = true;
        if (refused)
            continue;
        Unit* const unit = ObjectAccessor::GetUnit(*bot, order.Target);
        if (!unit || !unit->IsAlive())
            continue;
        Spell* const cast = KickableCast(unit, order.Spell, bot);
        if (!cast || (!order.Kick.CastId.IsEmpty() && cast->m_castId != order.Kick.CastId))
            continue;
        active = &order;
        caster = unit;
        break;
    }

    // No cast to kick yet: the walk to a heal that comes begins in time for it, a step in to any other cast as long as it is not overdue.
    if (!active)
        for (BotKickPlan::Order const& order : mine)
            if (Unit* const unit = order.Kick.CastId.IsEmpty() && order.State == BotKickPlan::OrderState::Accepted ? ObjectAccessor::GetUnit(*bot, order.Target) : nullptr;
                unit && unit->IsAlive() && (WalkedForHeal(unit, order.Kick.ReachCost)
                    || (order.Kick.Cost >= BOT_KICK_GRAVE_COST && BotKickPlan::Diff(order.Kick.DueMs, nowMs) < int64(BOT_KICK_GRAVE_WALK_MS))
                    || (order.Kick.StepIn && BotKickPlan::Diff(nowMs, order.IssuedMs) < int64(BOT_KICK_WALK_AHEAD_MS))))
            {
                active = &order;
                caster = unit;
                break;
            }

    // Out of its kick's reach (a step-in order, or a kicker that drifted out of an order taken in reach): the bot walks to the
    // caster under its own movement claim and keeps its victim, so its targeting does not turn it back on the way. In reach
    // the claim holds it there until the kick is out.
    KickFit fit = KICK_NONE;
    SpellInfo const* kick = nullptr;
    if (active)
    {
        uint32 left = 0;
        uint32 recovery = 0;
        std::string why;
        kick = KickSpellOf(bot, left, recovery);
        if (kick)
            fit = EvaluateKicker(bot, kick, caster, BotKickPlan::Diff(active->Kick.EndMs, nowMs), why, active->Kick.ReachCost, active->Kick.Cost);
    }
    // Pressed here, before the rotation: no rule of it and no cast of the bot's own comes first. What holds the press or the
    // walk is noted on the order, and the planner asks another member (`CanKickNow`, `KicksInTime`).
    std::string blocked;
    if (active && fit == KICK_IN_RANGE && PressOrderedKick(bot, caster, kick, active->Kick.Cost, blocked))
        active = nullptr;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    // A member with no victim (it follows a gather, it runs back) walks all the same: an engage alone is undone by its next target choice.
    if (active && fit == KICK_STEP_IN && bot->IsValidAttackTarget(caster))
    {
        BotKickBoard::StepInState state;
        bool begin = false;
        bool move = false;
        bool stuck = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            std::optional<BotKickBoard::StepInState>& stepIn = kickBoard->Members[bot->GetGUID()].StepIn;
            if (!stepIn || stepIn->Caster != active->Target)
            {
                BotKickBoard::StepInState fresh;
                fresh.Caster = active->Target;
                fresh.Previous = bot->GetVictim() ? bot->GetVictim()->GetGUID() : ObjectGuid::Empty;
                fresh.StartMs = nowMs;
                stepIn = fresh;
                begin = true;
            }
            // A leap to the caster carries the bot there: no walk is laid over it.
            if (!LeapLeftMs(caster, bot, KickStandYd(bot, kick, caster)) && (begin || GetMSTimeDiffToNow(stepIn->LastMoveMs) >= 300))
            {
                stepIn->LastMoveMs = nowMs;
                move = true;
            }
            stuck = stepIn->Step.Stuck(bot->GetExactDist(caster), bot->isMoving(), nowMs);
            state = *stepIn;
        }
        if (begin)
            BotEvent("Combat", "timeline", "kick_step_in").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                .UInt("spell", active->Spell).Real("distance", bot->GetDistance(caster)).UInt("previous_target_guid", state.Previous.GetCounter())
                .UInt("order_id", active->Id).Emit();
        float const stand = KickStandYd(bot, kick, caster);
        float const angle = caster->GetAbsoluteAngle(bot);
        float const x = caster->GetPositionX() + stand * std::cos(angle);
        float const y = caster->GetPositionY() + stand * std::sin(angle);
        // The step in waits for an announced strike it would walk into; the claim is left to whoever keeps the bot out of it. A tank that runs
        // out of its pack does not turn round for a cast: another member kicks it.
        if (BotPullApproachOrders::OnReliefRun(bot))
            blocked = "relief_run";
        // The pull of a boss may have begun since the order: its door shuts the member out.
        else if (BotFloor::DoorBetween(bot, caster) || BotBossFloorOrders::LeavesPull(bot, x, y, bot->GetPositionZ()))
            blocked = OWN_DOOR;
        else if (BotHazard::StepMeetsStrike(bot, x, y))
            blocked = "strike_on_the_way";
        else if (BotAI::MayMoveBot(bot, MoveOwner::Kick, "kick_step_in") && (!ai || ai->ClaimMove(MoveOwner::Kick, "kick_step_in", nowMs + 600)) && move)
        {
            float toX = x, toY = y, toZ = caster->GetPositionZ();
            if (char const* const refused = BotFloor::StepBeside(bot, caster, stand, toX, toY, toZ))
            {
                blocked = refused;
                BotEvent("Combat", "timeline", "kick_step_refused").Bot(bot).Str("why", refused).UInt("caster_guid", caster->GetGUID().GetCounter())
                    .Real("x", toX).Real("y", toY).Real("z", toZ).Emit();
            }
            else if (BotHazard::StepMeetsStrike(bot, toX, toY))
                blocked = "strike_on_the_way";
            else
            {
                // Past a creature that wanders and hurts by touch: the first leg of a way round it, or another member kicks.
                BotAI::WandererWay const way = ai && bot->GetMap()->IsDungeon() ? ai->WalkPastWanderers(toX, toY) : BotAI::WandererWay::Clear;
                if (way == BotAI::WandererWay::Blocked)
                {
                    blocked = "wanderer_on_the_way";
                    bot->StopMoving();
                }
                else
                {
                    if (way == BotAI::WandererWay::Round)
                        bot->UpdateAllowedPositionZ(toX, toY, toZ);
                    if (way == BotAI::WandererWay::Round || active->Kick.Cost < BOT_KICK_GRAVE_COST || !BotAI::UseKickWalkAbility(bot, caster))
                        bot->GetMotionMaster()->MovePoint(0, toX, toY, toZ);
                }
            }
        }
        if (stuck && blocked.empty())
            blocked = "no_nearer";
    }
    else if (active && fit == KICK_IN_RANGE && ai && ai->MoveOwnerLive() == MoveOwner::Kick
        && (!BotKickPlan::OwnReasonBars(active->Kick.Cost) || !BotBurstOrders::StaysAtPack(bot, caster)))
        ai->ClaimMove(MoveOwner::Kick, "kick_step_in", nowMs + 600);
    else if (active && (!bot->GetVictim() || !bot->IsInCombat()) && bot->IsValidAttackTarget(caster))
    {
        bool engage = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            uint32& last = kickBoard->Members[bot->GetGUID()].KickEngageMs;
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

    // Between two walk orders of a step-in the last answer stands.
    if (active && (!blocked.empty() || fit == KICK_IN_RANGE || (fit == KICK_STEP_IN && bot->isMoving())))
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (kickBoard.Controlled())
            if (BotKickPlan::Order* const order = kickBoard.Controller()->KickLane().Find(active->Id))
            {
                if (!blocked.empty() && !order->Kick.Blocked)
                    BotEvent("Combat", "timeline", "kick_blocked").Bot(bot).Str("why", blocked).UInt("caster_guid", active->Target.GetCounter())
                        .UInt("spell", active->Spell).UInt("cast_id", active->Kick.CastId.GetCounter()).UInt("order_id", active->Id)
                        .Real("distance", bot->GetDistance(caster)).Int("left_ms", BotKickPlan::Diff(active->Kick.EndMs, nowMs)).Emit();
                order->Kick.Blocked = !blocked.empty();
            }
    }

    constexpr uint32 STEP_IN_MAX_MS = 8000;     // the longest walk ahead and the cast after it
    // The way back: the step-in's order is fired or closed, its caster is gone, or the walk outlived its time.
    BotKickBoard::StepInState back;
    bool returning = false;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (std::optional<BotKickBoard::StepInState> const& stepIn = kickBoard->OfMember(bot->GetGUID()).StepIn; stepIn)
        {
            bool open = false;
            if (kickBoard.Controlled())
                for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
                    if (order.Bot == bot->GetGUID() && order.Target == stepIn->Caster && order.State == BotKickPlan::OrderState::Accepted)
                        open = true;
            Unit const* const casterUnit = ObjectAccessor::GetUnit(*bot, stepIn->Caster);
            if (!open || !casterUnit || !casterUnit->IsAlive() || GetMSTimeDiffToNow(stepIn->StartMs) > STEP_IN_MAX_MS)
            {
                back = *stepIn;
                returning = true;
                kickBoard->Members[bot->GetGUID()].StepIn.reset();
            }
        }
    }
    if (returning)
    {
        // The walk took the place of the chase on the victim: it is put back.
        if (ai)
            ai->ReleaseMove(MoveOwner::Kick, "kick_way_back");
        Unit* const previous = bot->GetVictim() ? bot->GetVictim() : ObjectAccessor::GetUnit(*bot, back.Previous);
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
    // A pet's interrupt is its owner's.
    Player* const player = !kicker ? nullptr : kicker->IsPet() ? kicker->GetCharmerOrOwnerPlayerOrPlayerItself() : kicker->ToPlayer();
    bool const isBot = player && sBotMgr->IsBotLoggedIn(player->GetGUID());
    // A human's landed kick is recorded as the human's own (the cover that cancels the bots' orders on the cast); its miss
    // changes nothing on the board.
    bool const recorded = isBot || (player && reason == BotKickPlan::OrderReason::None && !castId.IsEmpty());
    kickBoard.Controller()->KickLane().Outcome(recorded ? player->GetGUID() : ObjectGuid::Empty, recorded ? player->GetName() : std::string(),
        victim->GetGUID(), victim->GetEntry(), castId, spellId, kickSpellId, reason, getMSTime());
    BotOrder::EmitChanges(kickBoard.Controller()->OrderBoard(), victim->GetMap());
}

// ---------------------------------------------------------------------------------------------------------
// Crowd-control stops: the open enemy casts no kick covers (kicks on cooldown, no kicker in reach, more casts than
// kickers) and the keystone affix casts a party must stop, taken by a stun, incapacitate or fear.
// ---------------------------------------------------------------------------------------------------------

namespace
{
    /// The keystone affix casts a party stops, by caster entry and spell: the Orbs of Ascendance of Xal'atath's Bargain:
    /// Ascendant cast Cosmic Ascension, which a kick, a stun, an incapacitate or a fear interrupts.
    struct AffixCast { uint32 Entry; uint32 Spell; };
    constexpr AffixCast AFFIX_CASTS[] =
    {
        { NPC_ORB_OF_ASCENDANCE, SPELL_COSMIC_ASCENSION_CAST },
    };
    /// How far round the party's anchor the affix casters are looked for.
    constexpr float AFFIX_CASTER_SEARCH_YD = 40.0f;
    /// The kick danger of an affix cast: after a deadly cast, before every other.
    constexpr uint8 AFFIX_CAST_DANGER = 2;
    /// An affix cast's cost in members' full healths: it empowers every enemy of the party for the rest of its fight.
    constexpr float AFFIX_CAST_COST = 5.0f;
    /// The highest kick danger a stop is spent on (4: a cast that hits a member).
    constexpr uint8 STOP_MAX_DANGER = 4;
    /// The longest walk to an area stop's spot (affix casts only; a stop on other casts is cast where the bot stands); the
    /// walk's time is checked against the casts' ends.
    constexpr float STOP_WALK_MAX_YD = 25.0f;
    /// The spot an area stop is cast from is reached within this.
    constexpr float STOP_SPOT_REACHED_YD = 1.5f;
    /// An area stop's radius is shortened by this (the walk's last step, the caster's drift).
    constexpr float STOP_RADIUS_MARGIN_YD = 0.75f;
    /// A stop on a cast is ordered only this long before the stop's own last moment (the member's running global cooldown, the
    /// stop's cast and hold delay, the kick band's last window): a global cooldown started meanwhile fits in it, a kicker may
    /// still take the cast, and the stopped caster has spent a part of a cast. A channel acts from its start and is stopped at once when no kicker can take it.
    constexpr uint32 STOP_LAST_WINDOW_MS = 1500;
    /// A stop on affix casts waits until the first of the casts it covers has this long left past the stop's own last moment:
    /// a wave's casters appear over a few seconds, and the stop cast then covers the whole wave.
    constexpr uint32 STOP_AFFIX_WINDOW_MS = 2000;
    /// At most this many stops are ordered per party per pass.
    constexpr uint32 STOP_ORDERS_PER_PASS = 3;
    /// A stop that takes hold this long after its cast or later is a slow one: it cannot wait for the interrupt it stands in for.
    constexpr uint32 STOP_SLOW_MS = 1000;
    /// A stop of a creature that comes at a member is cast within this, and a member whose stop of it failed is not asked again for this long.
    constexpr uint32 LOOSE_STOP_MS = 1500;
    constexpr uint32 LOOSE_REFUSED_MS = 4000;

    /// One crowd-control ability that stops a cast. \a Area: its effect is round the bot (\a Radius from the spell data
    /// when 0); \a NeedsTarget: it is cast at a unit (its area, if any, is still round the bot). A single-target stop whose
    /// spell has no range of its own (a cone from the bot) reaches \a Radius. \a HoldSpell: the spell
    /// that carries the hold when it is not \a Spell (a totem's or a missile's). \a DelayMs: from the cast to the hold. \a Pull: it draws its
    /// target to the bot, which ends a cast that needs a stand; only a grave cast is worth it.
    struct StopAbility
    {
        uint8 Class;
        uint32 Spell;
        bool Area;
        bool NeedsTarget;
        uint32 HoldSpell = 0;
        float Radius = 0.0f;
        uint32 DelayMs = 0;
        bool Pull = false;
    };
    /// A pull moves a caster that stands at least this far off.
    constexpr float STOP_PULL_LEAST_YD = 8.0f;

    /// Whether \a unit fights from the place it stands at: it follows nobody, or it is a kill-first creature that never swings.
    bool FightsFromItsPlace(Unit* unit)
    {
        Creature* const creature = unit->ToCreature();
        if (!creature)
            return false;
        ScriptedAI const* const ai = dynamic_cast<ScriptedAI const*>(creature->AI());
        return creature->IsSessile() || (ai && !ai->IsCombatMovementAllowed())
            || (!creature->CanMelee() && BotInstanceController::IsKillFirst(creature->GetMapId(), creature->GetEntry()));
    }

    /// Whether the stop of \a hold is one for \a unit (`BotPickUpRules::StopFits`).
    bool StopFitsOn(SpellInfo const* hold, Unit* unit)
    {
        return BotPickUpRules::StopFits(hold->HasAura(SPELL_AURA_MOD_FEAR) || hold->HasAura(SPELL_AURA_MOD_FEAR_2), FightsFromItsPlace(unit));
    }

    bool AppliesCastStop(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_MOD_STUN || effect.ApplyAuraName == SPELL_AURA_MOD_STUN_DISABLE_GRAVITY
                || effect.ApplyAuraName == SPELL_AURA_MOD_CONFUSE || effect.ApplyAuraName == SPELL_AURA_MOD_FEAR))
                return true;
        return false;
    }

    float SpellAreaRadius(SpellInfo const* info)
    {
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect() && effect.IsTargetingArea())
                radius = std::max({ radius, effect.CalcRadius(nullptr, SpellTargetIndex::TargetA).Max,
                    effect.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max });
        return radius;
    }

    /// The stops, checked against the spell data once: the hold spell applies a stun, incapacitate (confuse) or fear,
    /// each of which stops the unit's cast (`Unit::SetControlled`).
    std::vector<StopAbility> const& StopTable()
    {
        static std::vector<StopAbility> const table = []
        {
            std::vector<StopAbility> const listed =
            {
                { CLASS_MONK, 119381, true, false },                        // Leg Sweep
                { CLASS_MONK, 115078, false, true },                        // Paralysis
                { CLASS_DRUID, 99, true, false },                           // Incapacitating Roar
                { CLASS_DRUID, 5211, false, true },                         // Mighty Bash
                { CLASS_WARRIOR, 5246, true, true },                        // Intimidating Shout (its target and the enemies round the warrior)
                { CLASS_WARRIOR, 107570, false, true, 132169, 0.0f, 300 },  // Storm Bolt (the stun is its missile's)
                { CLASS_SHAMAN, 192058, true, false, 118905, 0.0f, 2100 },  // Capacitor Totem (the totem casts Static Charge for two seconds)
                { CLASS_PALADIN, 853, false, true },                        // Hammer of Justice
                { CLASS_DEATH_KNIGHT, 221562, false, true },                // Asphyxiate
                { CLASS_DEMON_HUNTER, 179057, true, false },                // Chaos Nova
                { CLASS_PRIEST, 8122, true, false },                        // Psychic Scream
                { CLASS_WARLOCK, 5484, true, false },                       // Howl of Terror
                { CLASS_WARLOCK, 6789, false, true },                       // Mortal Coil
                { CLASS_ROGUE, 2094, false, true },                         // Blind
                { CLASS_ROGUE, 408, false, true },                          // Kidney Shot
                { CLASS_DRUID, 22570, false, true, 203123 },                // Maim (the stun is its script's)
                { CLASS_WARRIOR, 46968, false, true, 132168, 10.0f },       // Shockwave (a cone in front: its stun is its script's)
                { CLASS_DEATH_KNIGHT, 49576, false, true, 49575, 0.0f, 0, true }, // Death Grip (the leap of its target is its script's)
            };
            std::vector<StopAbility> kept;
            for (StopAbility ability : listed)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
                SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
                if (!info || !hold || (!ability.Pull && !AppliesCastStop(hold)))
                {
                    TC_LOG_ERROR("misc", "BotRotationMgr: stop spell {} (hold {}) applies no stun, incapacitate or fear in the spell data; dropped",
                        ability.Spell, ability.HoldSpell);
                    continue;
                }
                if (ability.Area && ability.Radius <= 0.0f)
                    ability.Radius = SpellAreaRadius(hold);
                if (ability.Area && ability.Radius <= 0.0f)
                {
                    TC_LOG_ERROR("misc", "BotRotationMgr: area stop spell {} has no area radius in the spell data; dropped", ability.Spell);
                    continue;
                }
                kept.push_back(ability);
            }
            TC_LOG_INFO("server.loading", ">> Loaded {} of {} bot stop abilities", kept.size(), listed.size());
            return kept;
        }();
        return table;
    }

    /// The one-rule program that casts a stop: at the bot itself, or at its tactic target.
    BotRotationDsl::Program const* StopProgram(uint32 spellId, bool atTarget)
    {
        static std::mutex mutex;
        static std::map<std::pair<uint32, bool>, std::unique_ptr<BotRotationDsl::Program>> programs;
        std::lock_guard<std::mutex> lock(mutex);
        std::unique_ptr<BotRotationDsl::Program>& slot = programs[{ spellId, atTarget }];
        if (!slot)
        {
            slot = std::make_unique<BotRotationDsl::Program>();
            std::string const text = Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) -> cast {0} {1}",
                spellId, atTarget ? "tactic_target" : "self");
            std::string error;
            if (!BotRotationDsl::Parse(text, *slot, error))
            {
                TC_LOG_ERROR("misc", "BotRotationMgr: stop program '{}' does not parse: {}", text, error);
                slot = std::make_unique<BotRotationDsl::Program>();
            }
        }
        return slot->Empty() ? nullptr : slot.get();
    }

    bool CastStillOpen(Unit const* caster, ObjectGuid castId)
    {
        if (!caster || !caster->IsAlive())
            return false;
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell const* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i)))
                if (spell->m_castId == castId && (spell->getState() == SPELL_STATE_PREPARING || spell->getState() == SPELL_STATE_CHANNELING))
                    return true;
        return false;
    }
}

namespace
{
    /// One cast bar a creature's SmartAI timer repeats and an interrupt stops.
    struct RepeatedCast { SpellInfo const* Info = nullptr; float FirstSec = 0.0f; float RepeatSec = 0.0f; uint32 Target = 0; };

    /// \a creature's repeated interruptible casts, read once per entry and difficulty.
    std::vector<RepeatedCast> const& RepeatedCastsOf(Creature const* creature)
    {
        static std::mutex lock;
        static std::map<std::pair<uint32, uint32>, std::vector<RepeatedCast>> byEntry;
        std::lock_guard<std::mutex> guard(lock);
        auto const [known, fresh] = byEntry.try_emplace({ creature->GetEntry(), uint32(creature->GetMap()->GetDifficultyID()) });
        if (!fresh)
            return known->second;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type != SMART_EVENT_UPDATE_IC || holder.action.type != SMART_ACTION_CAST || !holder.action.cast.spell
                || (holder.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, creature->GetMap()->GetDifficultyID());
            if (!info || info->CalcCastTime() <= 0 || !info->CanBeInterrupted(nullptr, creature))
                continue;
            auto const& timer = holder.event.minMaxRepeat;
            known->second.push_back({ info, float(timer.min + timer.max) / 2000.0f,
                std::max(float(timer.repeatMin + timer.repeatMax) / 2.0f, float(info->CalcCastTime())) / 1000.0f, uint32(holder.target.type) });
        }
        return known->second;
    }

    /// The share of its maximum health \a info gives back to each ally it reaches: a flat amount over \a caster's.
    double HealShareOf(Unit* caster, SpellInfo const* info, bool triggered = false)
    {
        double share = 0.0;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!triggered && effect.TriggerSpell && effect.TriggerSpell != info->Id)
                if (SpellInfo const* const trigger = sSpellMgr->GetSpellInfo(effect.TriggerSpell, caster->GetMap()->GetDifficultyID()))
                    share += HealShareOf(caster, trigger, true);
            bool const percent = effect.IsEffect(SPELL_EFFECT_HEAL_PCT) || effect.IsAura(SPELL_AURA_OBS_MOD_HEALTH);
            bool const periodic = effect.IsAura(SPELL_AURA_OBS_MOD_HEALTH) || effect.IsAura(SPELL_AURA_PERIODIC_HEAL);
            if (!percent && !periodic && !effect.IsEffect(SPELL_EFFECT_HEAL))
                continue;
            double const ticks = periodic && effect.ApplyAuraPeriod ? std::max(1, info->GetMaxDuration() / int32(effect.ApplyAuraPeriod))
                + (info->HasAttribute(SPELL_ATTR5_EXTRA_INITIAL_PERIOD) ? 1 : 0) : 1.0;
            double const amount = std::max(0.0, double(effect.CalcValue(caster))) * ticks;
            share += percent ? amount / 100.0 : amount / double(std::max<uint64>(1, caster->GetMaxHealth()));
        }
        return std::min(share, 1.0);
    }
}

bool BotRotationMgr::RepeatsHeal(Creature const* creature) const
{
    std::vector<RepeatedCast> const& casts = RepeatedCastsOf(creature);
    return std::any_of(casts.begin(), casts.end(), [](RepeatedCast const& cast)
    {
        std::string reason;
        return OpenCastKickDanger(cast.Info, cast.Info->IsChanneled(), reason) == 2;
    });
}

bool BotRotationMgr::IsInterruptibleCast(Creature const* creature, uint32 spell)
{
    if (!spell)
        return false;
    std::vector<RepeatedCast> const& casts = RepeatedCastsOf(creature);
    return std::any_of(casts.begin(), casts.end(), [spell](RepeatedCast const& cast) { return cast.Info->Id == spell; });
}

std::vector<BotGatherProjection::EnemyCast> BotRotationMgr::InterruptibleCasts(Creature const* creature, std::vector<Player*> const& members,
    Player const* tank) const
{
    std::vector<BotGatherProjection::EnemyCast> casts;
    std::size_t const living = std::count_if(members.begin(), members.end(), [](Player const* member) { return member->IsAlive(); });
    if (!living)
        return casts;
    // The damage estimate and the effect values take the caster as it is; nothing of it changes.
    Creature* const caster = const_cast<Creature*>(creature);
    for (RepeatedCast const& repeated : RepeatedCastsOf(creature))
    {
        BotGatherProjection::EnemyCast cast;
        cast.FirstSec = repeated.FirstSec;
        cast.RepeatSec = repeated.RepeatSec;
        cast.CastSec = float(repeated.Info->CalcCastTime()) / 1000.0f;
        cast.HealShare = HealShareOf(caster, repeated.Info);
        // The share of the casts that lands on the tank and on one other member.
        double const others = double(living > 1 ? living - 1 : 1);
        double onTank = 1.0, onOther = 1.0;
        if (!repeated.Info->IsTargetingArea())
            switch (repeated.Target)
            {
                case SMART_TARGET_VICTIM: onOther = 0.0; break;
                case SMART_TARGET_HOSTILE_RANDOM: onTank = onOther = 1.0 / double(living); break;
                case SMART_TARGET_HOSTILE_RANDOM_NOT_TOP: onTank = 0.0; onOther = 1.0 / others; break;
                default: onTank = onOther = 0.0; break;
            }
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            bool learned = false;
            // The casts are those of the coming fight: of the member's passing reductions, only the ones without an end count.
            double const damage = EstimateHitDamage(caster, repeated.Info, member, nullptr, learned, std::numeric_limits<uint32>::max());
            if (member == tank)
                cast.TankDamage = damage * onTank;
            else
                cast.OtherDamage += damage * onOther / others;
        }
        if (AppliesCastStop(repeated.Info))
            cast.ControlSec = double(std::max(0, repeated.Info->GetMaxDuration())) / 1000.0 * (onTank + onOther * double(living - 1)) / double(living);
        casts.push_back(cast);
    }
    return casts;
}

BotGatherProjection::CastAnswer BotRotationMgr::PartyCastAnswer(std::vector<Player*> const& members, Player const* tank) const
{
    BotGatherProjection::CastAnswer answer;
    for (Player* const member : members)
    {
        if (!member->IsAlive())
            continue;
        uint32 leftMs = 0, cooldownMs = 0;
        if (KickSpellOf(member, leftMs, cooldownMs))
            answer.Interrupts.push_back({ std::max(1.0, cooldownMs / 1000.0), leftMs / 1000.0, IsPartyHealer(member) });
        for (StopAbility const& ability : StopTable())
        {
            if (ability.Class != member->GetClass() || !member->HasSpell(ability.Spell))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
            SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
            BotGatherProjection::CastStop stop;
            // The talents that shorten a recovery are not read: the spell's own (a charge's, when it has them).
            stop.CooldownSec = std::max(1.0, double(std::max({ info->RecoveryTime, info->CategoryRecoveryTime,
                info->ChargeCategoryId ? uint32(std::max(0, member->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId))) : 0 })) / 1000.0);
            stop.ReadySec = std::max(0.0, std::chrono::duration<double>(member->GetSpellHistory()->GetRemainingCooldown(info)).count());
            stop.HoldSec = double(std::clamp(hold->GetMaxDuration(), 1000, 8000)) / 1000.0;
            stop.Area = ability.Area;
            stop.Stun = std::any_of(hold->GetEffects().begin(), hold->GetEffects().end(), [](SpellEffectInfo const& effect) { return effect.IsAura(SPELL_AURA_MOD_STUN); });
            stop.FromStand = member == tank;
            answer.Stops.push_back(stop);
        }
    }
    return answer;
}

void BotRotationMgr::AddAffixKickNeeds(Map* map, ObjectGuid group, Player* anchor, std::vector<BotKickPlan::Need>& needs,
    std::vector<Unit*>& casters) const
{
    uint32 const now = getMSTime();
    for (AffixCast const& affix : AFFIX_CASTS)
    {
        std::list<Creature*> found;
        anchor->GetCreatureListWithEntryInGrid(found, affix.Entry, AFFIX_CASTER_SEARCH_YD);
        for (Creature* const caster : found)
        {
            if (!caster->IsAlive() || caster->GetMap() != map || !anchor->IsValidAttackTarget(caster))
                continue;
            Spell* const open = KickableCast(caster, affix.Spell, anchor);
            if (!open || open->m_castId.IsEmpty())
                continue;
            if (std::any_of(needs.begin(), needs.end(), [&](BotKickPlan::Need const& other) { return other.CastId == open->m_castId; }))
                continue;
            BotKickPlan::Need need;
            need.Group = group;
            need.Caster = caster->GetGUID();
            need.CasterEntry = caster->GetEntry();
            need.Spell = affix.Spell;
            need.CastId = open->m_castId;
            need.StartMs = now;
            need.EndMs = now + uint32(std::max<int32>(0, open->GetRemainingCastTime()));
            need.Danger = AFFIX_CAST_DANGER;
            need.Cost = AFFIX_CAST_COST;
            needs.push_back(need);
            if (std::find(casters.begin(), casters.end(), caster) == casters.end())
                casters.push_back(caster);
        }
    }
}

void BotRotationMgr::AddOpenCastKickNeeds(BotInstanceController& controller, Map* map, ObjectGuid group, std::vector<Player*> const& members,
    Player* anchor, std::vector<BotKickPlan::Need>& needs, std::vector<Unit*>& casters) const
{
    uint32 const now = getMSTime();
    std::vector<Creature*> seen;
    for (Player* const member : members)
    {
        if (!member->IsAlive())
            continue;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        {
            Creature* const caster = reference->GetOther(member)->ToCreature();
            if (!caster || !caster->IsAlive() || caster->GetMap() != map || caster->IsControlledByPlayer() || IsAffixCaster(caster->GetEntry())
                || std::find(seen.begin(), seen.end(), caster) != seen.end())
                continue;
            seen.push_back(caster);
            if (std::ranges::none_of(members, [caster](Player const* near) { return near->IsAlive() && near->GetExactDist(caster) <= AFFIX_CASTER_SEARCH_YD; }))
                continue;
            for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            {
                Spell* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i));
                if (!spell || !spell->m_spellInfo || spell->m_castId.IsEmpty() || spell->IsTriggered())
                    continue;
                bool const channel = spell->getState() == SPELL_STATE_CHANNELING;
                if (!channel && !(spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0))
                    continue;
                if (!spell->m_spellInfo->CanBeInterrupted(anchor, caster))
                    continue;
                if (std::any_of(needs.begin(), needs.end(), [&](BotKickPlan::Need const& other)
                    {
                        return other.CastId == spell->m_castId || (other.CastId.IsEmpty() && other.Caster == caster->GetGUID() && other.Spell == spell->m_spellInfo->Id);
                    }))
                    continue;
                int32 const left = channel ? spell->GetTimer() : spell->GetRemainingCastTime();
                if (left <= 0)
                    continue;
                std::string reason;
                BotKickPlan::Need need;
                need.Group = group;
                need.Caster = caster->GetGUID();
                need.CasterEntry = caster->GetEntry();
                need.Spell = spell->m_spellInfo->Id;
                need.CastId = spell->m_castId;
                need.StartMs = now;
                need.EndMs = now + uint32(left);
                need.Channel = channel;
                need.Danger = uint8(OpenCastKickDanger(spell->m_spellInfo, channel, reason));
                need.Planned = BotPullPlanOrders::PlannedBot(controller, group, BotPullPlan::EntryKind::Kick, need.Spell, need.CasterEntry, need.StartMs);
                needs.push_back(need);
                if (std::find(casters.begin(), casters.end(), caster) == casters.end())
                    casters.push_back(caster);
                if (KickSkipOnce(ObjectGuid::Empty, spell->m_castId.GetCounter(), 0))
                    BotEvent("Group", "controller", "kick_open_need").By("framework").UInt("caster_entry", need.CasterEntry)
                        .UInt("caster_guid", caster->GetGUID().GetCounter()).UInt("spell", need.Spell).UInt("cast_id", spell->m_castId.GetCounter())
                        .Bool("channel", channel).UInt("end_in_ms", uint32(left)).UInt("danger", need.Danger).Str("why", reason)
                        .UInt("instance_id", map->GetInstanceId()).Emit();
            }
        }
    }
}

bool BotRotationMgr::IsAffixCaster(uint32 entry)
{
    for (AffixCast const& affix : AFFIX_CASTS)
        if (affix.Entry == entry)
            return true;
    return false;
}

std::vector<uint32> BotRotationMgr::GuardCasts(Creature const* creature)
{
    static std::mutex lock;
    static std::unordered_map<uint32, std::vector<uint32>> byEntry;
    uint32 const entry = creature->GetEntry();
    {
        std::lock_guard<std::mutex> guard(lock);
        if (auto const found = byEntry.find(entry); found != byEntry.end())
            return found->second;
    }
    std::set<uint32> spells;
    for (uint32 const spell : creature->m_spells)
        if (spell)
            spells.insert(spell);
    for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
        if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell)
            spells.insert(holder.action.cast.spell);
    std::vector<uint32> casts;
    for (uint32 const spell : spells)
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
        {
            if (info->CalcCastTime() <= 0 && !info->IsChanneled())
                continue;
            std::string reason;
            if (OpenCastKickDanger(info, info->IsChanneled(), reason) <= 3)
                casts.push_back(spell);
        }
    std::string list;
    for (uint32 const spell : spells)
        list += (list.empty() ? "" : ",") + std::to_string(spell) + (std::find(casts.begin(), casts.end(), spell) != casts.end() ? "*" : "");
    TC_LOG_INFO("bots", "Guard casts of creature {} '{}': {} (spells {}; * = guard cast)", entry, creature->GetName(), casts.size(), list);
    std::lock_guard<std::mutex> guard(lock);
    byEntry[entry] = casts;
    return casts;
}

bool BotRotationMgr::IsAffixCast(uint32 casterEntry, uint32 spell)
{
    for (AffixCast const& affix : AFFIX_CASTS)
        if (affix.Entry == casterEntry && affix.Spell == spell)
            return true;
    return false;
}

void BotRotationMgr::PlanStopOrders(BotInstanceController& controller, Map* map, BotKickPlan::Snapshot const& snapshot,
    std::vector<BotKickPlan::Need const*> const& unheld)
{
    std::vector<BotKickPlan::Need> const& needs = snapshot.Needs;
    std::vector<BotKickPlan::Kicker> const& kickers = snapshot.Kickers;
    BotKickBoard& kickBoard = controller.KickBoard();
    BotKickPlan::Lane lane = controller.KickLane();
    BotKickPlan::Config const config = KickPlanConfig();
    uint32 const now = getMSTime();
    kickBoard.UnheldCasts.clear();

    // A stop past its time is dropped (its executor drops the ones it cast or can no longer cast).
    std::set<ObjectGuid> covered;
    for (auto& [bot, state] : kickBoard.Members)
    {
        if (state.Stop && BotKickPlan::After(now, state.Stop->ExpireMs))
        {
            BotEvent("Group", "controller", "stop_dropped").By("framework").UInt("bot_guid", bot.GetCounter())
                .UInt("spell", state.Stop->Spell).Str("why", "expired").UInt("casts", uint32(state.Stop->Casts.size()))
                .UInt("instance_id", map->GetInstanceId()).Emit();
            state.Stop.reset();
        }
        if (state.Stop)
            covered.insert(state.Stop->Casts.begin(), state.Stop->Casts.end());
        std::erase_if(state.StopsRefused, [&snapshot](ObjectGuid cast) { return !snapshot.CastOpen(cast); });
    }

    std::vector<StopAbility> const& table = StopTable();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group)
            continue;

        struct Open { BotKickPlan::Need const* Need; Unit* Caster; bool Affix; bool Waits; bool Held; uint32 AbleMs; };
        std::vector<Open> open;
        for (BotKickPlan::Need const& need : needs)
        {
            if (need.Group != groupGuid || need.CastId.IsEmpty() || need.Danger > STOP_MAX_DANGER || covered.count(need.CastId))
                continue;
            if (BotKickPlan::Diff(need.EndMs, now) < int64(config.MinRemainingMs) + 250)
                continue;
            BotKickPlan::Order const* const latest = lane.LatestForCast(need.CastId);
            if (latest && (latest->State == BotKickPlan::OrderState::Fired || latest->State == BotKickPlan::OrderState::Landed))
                continue;
            bool const held = latest && BotKickPlan::IsUnfired(latest->State) && BotKickPlan::KicksInTime(snapshot, *latest, config);
            Unit* const caster = MapUnit(map, need.Caster);
            if (!caster || !caster->IsAlive() || caster->HasUnitState(UNIT_STATE_CONTROLLED))
                continue;
            // A channel no kicker of the party has its interrupt back for is stopped at once; every other cast's stop waits for
            // its own last window.
            uint32 const lastWindow = need.EndMs - config.MinRemainingMs;
            bool const kickLater = std::any_of(kickers.begin(), kickers.end(), [&](BotKickPlan::Kicker const& kicker)
            {
                return kicker.Group == groupGuid && kicker.Alive && kicker.KickSpell && !BotKickPlan::After(now + kicker.CooldownLeftMs, lastWindow);
            });
            open.push_back({ &need, caster, IsAffixCast(need.CasterEntry, need.Spell), kickLater || !need.Channel, held, held ? BotKickPlan::KickerAbleMs(snapshot, *latest, config) : 0 });
        }
        bool const allHeld = std::all_of(open.begin(), open.end(), [](Open const& o) { return o.Held && (!o.AbleMs || o.Need->Cost < BOT_KICK_GRAVE_COST); });
        if (allHeld && unheld.empty())
            continue;
        // By cost, then by end: a single-target stop takes the first open cast it reaches.
        std::stable_sort(open.begin(), open.end(), [](Open const& a, Open const& b)
        {
            return a.Need->Cost != b.Need->Cost ? a.Need->Cost > b.Need->Cost : BotKickPlan::Diff(a.Need->EndMs, b.Need->EndMs) < 0;
        });

        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource())
                if (member->IsInWorld() && member->GetMap() == map && sBotMgr->IsBotLoggedIn(member->GetGUID()) && member->IsAlive()
                    && member->IsInCombat() && !member->HasUnitState(UNIT_STATE_CONTROLLED) && !kickBoard.OfMember(member->GetGUID()).Stop
                    && !BotGateOrders::UsesSpawn(member)
                    // The tank drawing a chained gather keeps ahead of its creatures: the reference Brewmaster stuns or
                    // incapacitates none of them on the walk (`PullGatherPhase` 1).
                    && !(sBotLfgMgr->IsPartyTank(member) && BotPullChainOrders::PullGatherPhase(member) == 1))
                    members.push_back(member);

        auto const readyStop = [&](Player* member, StopAbility const& ability)
        {
            if (ability.Class != member->GetClass() || !member->HasSpell(ability.Spell))
                return false;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
            SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
            if (!info || !hold || !member->GetSpellHistory()->IsReady(info) || member->IsCastingDisabledFor(info))
                return false;
            for (SpellPowerCost const& price : info->CalcPowerCost(member, info->GetSchoolMask()))
                if (price.Amount > 0 && member->GetPower(price.Power) < price.Amount)
                    return false;
            return !KeptForEnrage(member, ability.Spell);
        };
        // Whether \a ability of \a member takes hold of \a caster at all; a pull is made for a grave cast of one that stands off.
        auto const holds = [&](Player* member, StopAbility const& ability, SpellInfo const* hold, Unit* caster, float cost)
        {
            if (caster->IsImmunedToSpell(hold, MAX_EFFECT_MASK, member) || !StopFitsOn(hold, caster))
                return false;
            return !ability.Pull || (cost >= BOT_KICK_GRAVE_COST && !FightsFromItsPlace(caster) && member->GetDistance(caster) >= STOP_PULL_LEAST_YD);
        };
        // A grave cast that is expected, has no interrupt and stands in no ready stop's reach is counted on to land.
        for (BotKickPlan::Need const* const need : unheld)
        {
            Unit* const caster = need->Group == groupGuid && need->Cost >= BOT_KICK_GRAVE_COST ? MapUnit(map, need->Caster) : nullptr;
            if (!caster || !caster->IsAlive())
                continue;
            bool const stopped = std::any_of(members.begin(), members.end(), [&](Player* member)
            {
                return std::any_of(table.begin(), table.end(), [&](StopAbility const& ability)
                {
                    if (!readyStop(member, ability))
                        return false;
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
                    SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
                    return member->GetDistance(caster) <= (ability.Area ? ability.Radius : std::max(info->GetMaxRange(false, member), ability.Radius))
                        && holds(member, ability, hold, caster, need->Cost);
                });
            });
            if (!stopped)
                kickBoard.UnheldCasts.emplace(need->Caster, need->Spell);
        }
        if (allHeld)
            continue;
        auto const stopMsOf = [](Player* member, StopAbility const& ability, SpellInfo const* info)
        {
            return uint32(std::max<int32>(0, info->CalcCastTime())) + ability.DelayMs
                + uint32(std::max<int64>(0, member->GetSpellHistory()->GetRemainingGlobalCooldown(info).count()));
        };
        // Whether the slow stop \a slow goes on a cast an interrupt is ordered on: that interrupt is not able in time, and no quick stop that
        // could still come later stands ready.
        auto const beforeKick = [&](Open const& o, StopAbility const& slow, uint32 stopMs)
        {
            if (!o.Held || slow.DelayMs < STOP_SLOW_MS
                || !BotKickPlan::StopBeforeKick(o.Need->Cost, uint32(std::max<int64>(0, BotKickPlan::Diff(o.Need->EndMs, now))), stopMs, o.AbleMs, config))
                return false;
            return std::none_of(members.begin(), members.end(), [&](Player* member)
            {
                return std::any_of(table.begin(), table.end(), [&](StopAbility const& quick)
                {
                    if (quick.DelayMs >= STOP_SLOW_MS || !readyStop(member, quick) || kickBoard.OfMember(member->GetGUID()).StopsRefused.contains(o.Need->CastId))
                        return false;
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(quick.Spell, DIFFICULTY_NONE);
                    SpellInfo const* const hold = sSpellMgr->GetSpellInfo(quick.HoldSpell ? quick.HoldSpell : quick.Spell, DIFFICULTY_NONE);
                    return member->GetDistance(o.Caster) <= (quick.Area ? quick.Radius - STOP_RADIUS_MARGIN_YD : std::max(info->GetMaxRange(false, member), quick.Radius))
                        && member->IsWithinLOSInMap(o.Caster) && holds(member, quick, hold, o.Caster, o.Need->Cost);
                });
            });
        };
        std::vector<float> dearer;
        for (BotKickPlan::Need const* const need : unheld)
            if (need->Group == groupGuid)
                dearer.push_back(need->Cost);

        for (uint32 pass = 0; pass < STOP_ORDERS_PER_PASS && !open.empty(); ++pass)
        {
            uint32 readyStops = 0;
            if (!dearer.empty())
                for (Player* const member : members)
                    readyStops += uint32(std::count_if(table.begin(), table.end(), [&](StopAbility const& ability) { return readyStop(member, ability); }));
            struct Pick
            {
                Player* Bot = nullptr;
                StopAbility const* Ability = nullptr;
                Position Spot;
                float WalkYd = 0.0f;
                Unit* Target = nullptr;
                std::vector<std::size_t> Covers;
                std::set<std::size_t> Early;    // of Covers, those it goes on although an interrupt is ordered on them
                bool Healer = false;
            };
            Pick best;
            auto const worth = [&open](Pick const& pick)
            {
                std::vector<BotKickPlan::StopCast> casts;
                for (std::size_t i : pick.Covers)
                    casts.push_back({ open[i].Need->Cost, open[i].Held && !pick.Early.count(i) });
                return BotKickPlan::StopWorth(casts, pick.Ability->Area);
            };
            auto const cost = [&worth](Pick const& pick) { return std::lround(worth(pick) * 10.0f); };
            // Whether a stop \a stopMs away on \a o is due: the cast has reached the stop's last window.
            auto const due = [now, &config](Open const& o, uint32 stopMs)
            {
                return !o.Waits || BotKickPlan::Diff(o.Need->EndMs, now) <= int64(stopMs + config.MinRemainingMs + STOP_LAST_WINDOW_MS);
            };
            auto const better = [&best, &cost](Pick const& pick)
            {
                if (cost(pick) != cost(best))
                    return cost(pick) > cost(best);
                if (pick.Covers.size() != best.Covers.size())
                    return pick.Covers.size() > best.Covers.size();
                if (pick.Ability->Area != best.Ability->Area)
                    return !pick.Ability->Area;
                if (pick.Healer != best.Healer)
                    return !pick.Healer;
                return pick.WalkYd < best.WalkYd;
            };

            for (Player* const member : members)
            {
                bool const healer = IsPartyHealer(member);
                float const speed = std::max(1.0f, member->GetSpeed(MOVE_RUN));
                for (StopAbility const& ability : table)
                {
                    if (!readyStop(member, ability))
                        continue;
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
                    SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
                    uint32 const castMs = stopMsOf(member, ability, info);
                    auto const refused = [&](Open const& o)
                    {
                        return kickBoard.OfMember(member->GetGUID()).StopsRefused.contains(o.Need->CastId)
                            || (!dearer.empty() && !o.Affix && !BotKickPlan::StopSpared(o.Need->Cost, readyStops, dearer));
                    };

                    if (ability.Area)
                    {
                        std::vector<Position> spots = { member->GetPosition() };
                        Position centroid;
                        uint32 affixCount = 0;
                        for (Open const& o : open)
                            if (o.Affix)
                            {
                                spots.push_back(o.Caster->GetPosition());
                                centroid.Relocate(centroid.GetPositionX() + o.Caster->GetPositionX(), centroid.GetPositionY() + o.Caster->GetPositionY(),
                                    centroid.GetPositionZ() + o.Caster->GetPositionZ());
                                ++affixCount;
                            }
                        if (affixCount > 1)
                            spots.emplace_back(centroid.GetPositionX() / affixCount, centroid.GetPositionY() / affixCount, centroid.GetPositionZ() / affixCount);
                        for (std::size_t s = 0; s < spots.size(); ++s)
                        {
                            Position const& spot = spots[s];
                            float const walkYd = s == 0 ? 0.0f : member->GetExactDist2d(spot);
                            if (walkYd > STOP_WALK_MAX_YD)
                                continue;
                            uint32 const walkMs = uint32(walkYd / speed * 1000.0f);
                            Pick pick;
                            pick.Bot = member;
                            pick.Ability = &ability;
                            pick.Spot = spot;
                            pick.WalkYd = walkYd;
                            pick.Healer = healer;
                            for (std::size_t i = 0; i < open.size(); ++i)
                            {
                                Open const& o = open[i];
                                if ((walkYd > 0.0f && !o.Affix) || refused(o))
                                    continue;
                                if (o.Caster->GetExactDist(spot) > ability.Radius + o.Caster->GetCombatReach() - STOP_RADIUS_MARGIN_YD)
                                    continue;
                                if (!holds(member, ability, hold, o.Caster, o.Need->Cost))
                                    continue;
                                if (BotKickPlan::Diff(o.Need->EndMs, now) < int64(walkMs + castMs + config.MinRemainingMs))
                                    continue;
                                if (s == 0 && !member->IsWithinLOSInMap(o.Caster))
                                    continue;
                                pick.Covers.push_back(i);
                                if (beforeKick(o, ability, walkMs + castMs))
                                    pick.Early.insert(i);
                            }
                            if (pick.Covers.empty() || worth(pick) <= 0.0f)
                                continue;
                            // Other casts: once one that no kick takes is due, and every cast open round the bot goes with it.
                            if (std::none_of(pick.Covers.begin(), pick.Covers.end(), [&](std::size_t i)
                                { return open[i].Affix || ((!open[i].Held || pick.Early.count(i)) && due(open[i], walkMs + castMs)); }))
                                continue;
                            // Affix casts: only once the first of them is in the stop's window.
                            bool affixOnly = true;
                            bool affixDue = false;
                            for (std::size_t i : pick.Covers)
                            {
                                affixOnly = affixOnly && open[i].Affix;
                                affixDue = affixDue || (open[i].Affix && BotKickPlan::Diff(open[i].Need->EndMs, now)
                                    <= int64(walkMs + castMs + config.MinRemainingMs + STOP_AFFIX_WINDOW_MS));
                            }
                            if (affixOnly && !affixDue)
                                continue;
                            if (ability.NeedsTarget)
                                pick.Target = open[pick.Covers.front()].Caster;
                            if (!best.Bot || better(pick))
                                best = pick;
                        }
                    }
                    else
                    {
                        float const range = std::max(info->GetMaxRange(false, member), ability.Radius);
                        for (std::size_t i = 0; i < open.size(); ++i)
                        {
                            Open const& o = open[i];
                            if (o.Held || refused(o))
                                continue;
                            float maxYd = 0.0f, atYd = 0.0f;
                            if (member->GetDistance(o.Caster) > range || (ability.Radius <= 0.0f && CastOutOfRange(member, o.Caster, info, maxYd, atYd))
                                || !member->IsWithinLOSInMap(o.Caster) || !member->IsValidAttackTarget(o.Caster))
                                continue;
                            if (!holds(member, ability, hold, o.Caster, o.Need->Cost))
                                continue;
                            if (BotKickPlan::Diff(o.Need->EndMs, now) < int64(castMs + config.MinRemainingMs))
                                continue;
                            if (!o.Affix && !due(o, castMs))
                                continue;
                            if (o.Affix && BotKickPlan::Diff(o.Need->EndMs, now) > int64(castMs + config.MinRemainingMs + STOP_AFFIX_WINDOW_MS))
                                continue;
                            Pick pick;
                            pick.Bot = member;
                            pick.Ability = &ability;
                            pick.Spot = member->GetPosition();
                            pick.Target = o.Caster;
                            pick.Healer = healer;
                            pick.Covers.push_back(i);
                            if (!best.Bot || better(pick))
                                best = pick;
                            break;
                        }
                    }
                }
            }
            if (!best.Bot)
                break;

            BotKickBoard::StopOrder stop;
            stop.Spell = best.Ability->Spell;
            stop.Party = groupGuid;
            stop.Target = best.Target ? best.Target->GetGUID() : ObjectGuid::Empty;
            stop.SpotX = best.Spot.GetPositionX();
            stop.SpotY = best.Spot.GetPositionY();
            stop.SpotZ = best.Spot.GetPositionZ();
            stop.Area = best.Ability->Area;
            stop.Walk = best.WalkYd > 0.0f;
            stop.IssuedMs = now;
            uint32 lastEnd = now;
            std::string casts;
            uint32 affix = 0;
            for (std::size_t i : best.Covers)
            {
                Open const& o = open[i];
                stop.Casts.push_back(o.Need->CastId);
                stop.Casters.push_back(o.Need->Caster);
                covered.insert(o.Need->CastId);
                if (BotKickPlan::Diff(o.Need->EndMs, lastEnd) > 0)
                    lastEnd = o.Need->EndMs;
                casts += (casts.empty() ? "" : ",") + Trinity::StringFormat("{}:{}", o.Need->CasterEntry, o.Need->Spell);
                affix += o.Affix ? 1 : 0;
            }
            stop.ExpireMs = lastEnd;
            kickBoard.Members[best.Bot->GetGUID()].Stop = stop;
            BotEvent("Group", "controller", "stop_order").By("framework").Str("bot", best.Bot->GetName()).UInt("spell", stop.Spell)
                .Bool("area", stop.Area).UInt("covers", uint32(best.Covers.size())).UInt("affix_casts", affix).Real("walk_yd", best.WalkYd)
                .Str("casts", casts).UInt("end_in_ms", uint32(std::max<int64>(0, BotKickPlan::Diff(lastEnd, now))))
                .UInt("before_kick", uint32(best.Early.size())).UInt("instance_id", map->GetInstanceId()).Emit();

            members.erase(std::remove(members.begin(), members.end(), best.Bot), members.end());
            std::vector<Open> rest;
            for (std::size_t i = 0; i < open.size(); ++i)
                if (std::find(best.Covers.begin(), best.Covers.end(), i) == best.Covers.end())
                    rest.push_back(open[i]);
            open = std::move(rest);
        }
    }
}

void BotRotationMgr::PlanLooseStops(BotInstanceController& controller, Map* map)
{
    BotKickBoard& kickBoard = controller.KickBoard();
    uint32 const now = getMSTime();
    std::erase_if(kickBoard.LooseUntil, [now](auto const& entry) { return BotKickPlan::After(now, entry.second); });
    for (auto& [bot, state] : kickBoard.Members)
    {
        std::erase_if(state.LooseRefused, [now](auto const& entry) { return BotKickPlan::After(now, entry.second); });
        if (state.Stop && state.Stop->Loose && BotKickPlan::After(now, state.Stop->ExpireMs))
            state.Stop.reset();
    }

    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group || std::ranges::any_of(kickBoard.Members, [&](auto const& entry) { return entry.second.Stop && entry.second.Stop->Loose && entry.second.Stop->Party == groupGuid; }))
            continue;
        Player* tank = nullptr;
        Player* any = nullptr;
        bool tankOnMap = false;
        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != map)
                continue;
            any = member;
            bool const isTank = sBotLfgMgr->IsPartyTank(member);
            tankOnMap = tankOnMap || isTank;
            if (!member->IsAlive())
                continue;
            if (isTank)
                tank = member;
            if (sBotMgr->IsBotLoggedIn(member->GetGUID()) && member->IsInCombat() && !member->HasUnitState(UNIT_STATE_CONTROLLED)
                && !member->IsNonMeleeSpellCast(false) && !kickBoard.OfMember(member->GetGUID()).Stop)
                members.push_back(member);
        }
        // On a gather's walk a member a creature goes for walks to the puller (`BotPullChainOrders::ToPuller`).
        if (!any || !tankOnMap || (tank && BotPullChainOrders::PullGatherPhase(tank) == 1))
            continue;

        struct Coming { Creature* Who; BotPickUpRules::Loose Facts; Player* Victim; };
        std::vector<Coming> coming;
        for (Unit* const unit : BotAI::PartyFightEnemies(any))
        {
            Creature* const creature = unit->ToCreature();
            Unit* const victim = creature && !creature->IsControlledByPlayer() ? creature->GetVictim() : nullptr;
            Player* const member = victim ? victim->ToPlayer() : nullptr;
            if (!member || member == tank || member->GetGroup() != group)
                continue;
            coming.push_back({ creature, LooseFactsOf(tank, creature, member), member });
        }
        if (coming.empty())
            continue;
        std::sort(coming.begin(), coming.end(), [](Coming const& a, Coming const& b) { return BotPickUpRules::Before(a.Facts, b.Facts); });

        // The tank's taunt takes the first of them in its reach.
        Creature const* taunted = nullptr;
        if (uint32 const taunt = tank ? ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt) : 0)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(taunt, DIFFICULTY_NONE); info && tank->GetSpellHistory()->IsReady(info)
                && !tank->HasUnitState(UNIT_STATE_CONTROLLED))
                for (Coming const& c : coming)
                    if (!c.Who->IsSessile() && c.Facts.TankYd <= info->GetMaxRange(false, tank))
                    {
                        taunted = c.Who;
                        break;
                    }
        std::vector<Coming const*> needs;
        for (Coming const& c : coming)
        {
            BotPickUpRules::Answer answer;
            answer.TankLives = tank != nullptr;
            answer.Taunted = c.Who == taunted || c.Who->HasAuraType(SPELL_AURA_MOD_TAUNT);
            answer.Moves = !FightsFromItsPlace(c.Who);
            answer.Held = c.Who->HasUnitState(UNIT_STATE_CONTROLLED | UNIT_STATE_ROOT);
            answer.Ordered = kickBoard.LooseUntil.count(c.Who->GetGUID()) != 0 || BotHoldOrders::IsOrderedHeld(controller, c.Who);
            if (BotPickUpRules::NeedsStop(c.Facts, answer))
                needs.push_back(&c);
        }
        if (needs.empty())
            continue;

        struct Pick
        {
            Player* Bot = nullptr;
            uint32 Spell = 0;
            BotPickUpRules::Stop Facts;
            uint32 HoldMs = 0;
            std::vector<Creature*> Takes;
        };
        Pick best;
        auto const consider = [&](Player* member, StopAbility const& ability)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
            SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
            if (!info || !hold || !member->HasSpell(ability.Spell) || !member->GetSpellHistory()->IsReady(info)
                || member->GetSpellHistory()->HasGlobalCooldown(info) || member->IsCastingDisabledFor(info) || KeptForEnrage(member, ability.Spell))
                return;
            for (SpellPowerCost const& price : info->CalcPowerCost(member, info->GetSchoolMask()))
                if (price.Amount > 0 && member->GetPower(price.Power) < price.Amount)
                    return;
            Pick pick;
            pick.Bot = member;
            pick.Spell = ability.Spell;
            float const range = std::max({ info->GetMaxRange(false, member), ability.Radius, 0.0f });
            for (Coming const* const c : needs)
            {
                if (kickBoard.OfMember(member->GetGUID()).LooseRefused.contains(c->Who->GetGUID()) || c->Who->IsImmunedToSpell(hold, MAX_EFFECT_MASK, member)
                    || !member->IsValidAttackTarget(c->Who) || !member->IsWithinLOSInMap(c->Who))
                    continue;
                float const yd = member->GetDistance(c->Who);
                if (ability.Area ? yd > ability.Radius - STOP_RADIUS_MARGIN_YD : yd > std::max(range, ability.Radius > 0.0f ? 0.0f : 3.0f))
                    continue;
                pick.Takes.push_back(c->Who);
                if (!ability.Area)
                    break;
            }
            if (pick.Takes.empty())
                return;
            pick.Facts.Covers = uint32(pick.Takes.size());
            pick.Facts.Area = ability.Area;
            pick.Facts.Healer = IsPartyHealer(member);
            pick.Facts.RecoveryMs = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
            pick.Facts.DelayMs = ability.DelayMs + uint32(std::max<int32>(0, info->CalcCastTime()));
            pick.HoldMs = uint32(std::max<int32>(0, hold->GetDuration()));
            if (!best.Bot || BotPickUpRules::StopBefore(pick.Facts, best.Facts))
                best = pick;
        };
        for (Player* const member : members)
        {
            if (!BotPickUpRules::FreeForStop(member == tank, controller.BattleResLane().AcceptedOrderOf(member->GetGUID()) != nullptr,
                BotHoldOrders::HoldsBot(member)))
                continue;
            for (StopAbility const& ability : StopTable())
                if (ability.Class == member->GetClass())
                    consider(member, ability);
            for (uint32 const spell : BotAfterTankOrders::PushSpells())
                if (SpellInfo const* const info = member->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr)
                    if (float const radius = SpellAreaRadius(info); radius > 0.0f)
                        consider(member, { member->GetClass(), spell, true, false, 0, radius });
        }
        if (!best.Bot)
            continue;

        BotKickBoard::StopOrder stop;
        stop.Spell = best.Spell;
        stop.Party = groupGuid;
        stop.Target = best.Takes.front()->GetGUID();
        stop.Area = best.Facts.Area;
        stop.Loose = true;
        stop.IssuedMs = now;
        stop.ExpireMs = now + LOOSE_STOP_MS;
        std::string entries;
        for (Creature const* const creature : best.Takes)
        {
            stop.Casters.push_back(creature->GetGUID());
            kickBoard.LooseUntil[creature->GetGUID()] = now + LOOSE_STOP_MS + best.Facts.DelayMs + best.HoldMs;
            entries += (entries.empty() ? "" : ",") + std::to_string(creature->GetEntry());
        }
        kickBoard.Members[best.Bot->GetGUID()].Stop = stop;
        BotEvent("Group", "controller", "loose_stop").Bot(best.Bot).By("framework").UInt("spell", stop.Spell).Bool("area", stop.Area)
            .UInt("covers", best.Facts.Covers).UInt("coming", uint32(coming.size())).UInt("needs", uint32(needs.size())).Bool("tank_lives", tank != nullptr)
            .Str("entries", entries).Str("victim", needs.front()->Victim->GetName()).Real("gap_yd", needs.front()->Facts.VictimGapYd)
            .Real("tank_yd", needs.front()->Facts.TankYd).Real("swing_share", needs.front()->Facts.SwingShare).UInt("instance_id", map->GetInstanceId()).Emit();
    }
}

void BotRotationMgr::PlanTankRelief(BotInstanceController& controller, Map* map)
{
    constexpr uint32 RELIEF_STOP_MS = 2500;
    BotKickBoard& kickBoard = controller.KickBoard();
    uint32 const now = getMSTime();
    for (auto& [bot, state] : kickBoard.Members)
        if (state.Stop && state.Stop->Relief && BotKickPlan::After(now, state.Stop->ExpireMs))
            state.Stop.reset();

    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group)
            continue;
        std::vector<Player*> members;
        Player* tank = nullptr;
        uint32 tanks = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive()
                && sBotMgr->IsBotLoggedIn(member->GetGUID()))
            {
                members.push_back(member);
                if (sBotLfgMgr->IsPartyTank(member))
                {
                    tank = member;
                    ++tanks;
                }
            }
        // Two tanks share a pack by their own lanes; a boss's tank stands where the encounter says; a drawing tank already runs.
        if (tanks != 1 || !tank->IsInCombat() || BotEncounter::ActivePolicy(tank) || BotPullApproachOrders::DrawsGather(tank))
            continue;

        std::vector<Creature*> pack;
        for (Unit* const attacker : tank->getAttackers())
            if (Creature* const creature = attacker ? attacker->ToCreature() : nullptr; creature && creature->IsAlive() && creature->GetVictim() == tank
                && !creature->HasUnitState(UNIT_STATE_CONTROLLED) && creature->IsWithinMeleeRange(tank))
                pack.push_back(creature);
        if (pack.size() < BotTankRelief::MIN_ATTACKERS)
            continue;
        HealProjection projection;
        ProjectedHealthPct(tank, tank, &projection, BotTankRelief::AHEAD_MS, false);
        BotTankRelief::Facts const facts{ projection.NowPct, projection.RateLossPct, projection.EventsLossPct, projection.StaggerPct,
            projection.HealRatePctPerSec, uint32(pack.size()) };
        if (!BotTankRelief::Needs(facts))
            continue;

        BotTankOrders::ReliefState& relief = controller.TankState().Relief[tank->GetGUID()];
        relief.AheadPct = BotTankRelief::AheadPct(facts);
        relief.Defers = BotTankTools::DefersDamage(tank);
        if (!relief.NeedSeenMs || getMSTimeDiff(relief.NeedSeenMs, now) > BotTankRelief::NEED_HOLD_MS)
            relief.NeedMs = now ? now : 1;
        relief.NeedSeenMs = now ? now : 1;
        bool const ordered = std::ranges::any_of(kickBoard.Members,
            [&](auto const& entry) { return entry.second.Stop && entry.second.Stop->Relief && entry.second.Stop->Party == groupGuid; });
        uint32 const sinceStun = relief.StunMs ? getMSTimeDiff(relief.StunMs, now) : UINT32_MAX;
        // A run the stand lane no longer looks at (its fight ended) is over by its bound.
        if (relief.Running && getMSTimeDiff(relief.RunMs, now) > BotTankRelief::RUN_MAX_MS)
            relief.Running = false;
        if (ordered || relief.Running || sinceStun < BotTankRelief::AFTER_STUN_MS)
            continue;

        // Whether an own defensive of the tank or a member's external is ready and none stands.
        auto const answersLeft = [&]()
        {
            if (BotRotationDsl::Program const* const program = RotationProgramOf(tank))
                for (BotDefensivePlan::Defensive const& own : BotRotationDetail::OwnDefensivesOf(tank, BotRotationDetail::SelfDeadlySpellsOf(*program), GameTime::GetGameTimeMS()))
                    if (!own.ReadyInMs && !own.StandsUntilMs)
                        return true;
            for (Player* const member : members)
            {
                std::vector<std::tuple<uint32, uint32, uint32>> externals;
                if (member != tank)
                    ExternalsOf(member, externals);
                for (auto const& [spell, recoveryMs, readyInMs] : externals)
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE); info && !readyInMs && !info->HasAura(SPELL_AURA_SCHOOL_IMMUNITY)
                        && !tank->HasAura(spell))
                        return true;
            }
            return false;
        };

        // A tank in its shelter or held by a root has no place to run to.
        float shelterX = 0.0f, shelterY = 0.0f, shelterZ = 0.0f;
        bool const runs = !tank->HasUnitState(UNIT_STATE_ROOT) && !BotShelterOrders::TankSpot(tank, shelterX, shelterY, shelterZ);
        struct Pick { Player* Bot = nullptr; StopAbility const* Ability = nullptr; Creature* At = nullptr; std::vector<Creature*> Takes; };
        Pick best;
        for (Player* const member : members)
        {
            if (!BotTankRelief::StunDue(relief.Defers, facts.NowPct))
                break;
            if (!member->IsInCombat() || member->HasUnitState(UNIT_STATE_CONTROLLED) || kickBoard.OfMember(member->GetGUID()).Stop || BotGateOrders::UsesSpawn(member)
                || controller.BattleResLane().AcceptedOrderOf(member->GetGUID()))
                continue;
            bool const healer = IsPartyHealer(member);
            float lowest = 100.0f;
            for (Player const* const other : members)
                if (other != tank)
                    lowest = std::min(lowest, other->GetHealthPct());
            for (StopAbility const& ability : StopTable())
            {
                if (ability.Class != member->GetClass() || ability.Radius <= 0.0f || !BotTankRelief::TakesStun(ability.Spell, runs) || !member->HasSpell(ability.Spell)
                    || (healer && !BotTankRelief::HealerStuns(lowest, facts, ability.DelayMs)))
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE);
                SpellInfo const* const hold = sSpellMgr->GetSpellInfo(ability.HoldSpell ? ability.HoldSpell : ability.Spell, DIFFICULTY_NONE);
                // A stun alone: fear scatters the pack, and an incapacitate ends with the next strike of the party.
                if (!info || !hold || !hold->HasAura(SPELL_AURA_MOD_STUN) || !member->GetSpellHistory()->IsReady(info) || member->IsCastingDisabledFor(info))
                    continue;
                bool paid = true;
                for (SpellPowerCost const& price : info->CalcPowerCost(member, info->GetSchoolMask()))
                    paid = paid && (price.Amount <= 0 || member->GetPower(price.Power) >= price.Amount);
                if (!paid)
                    continue;
                Creature* const middle = *std::min_element(pack.begin(), pack.end(), [&](Creature const* a, Creature const* b)
                {
                    auto const spread = [&](Creature const* from)
                    {
                        float yards = 0.0f;
                        for (Creature const* const other : pack)
                            yards += from->GetExactDist2d(other);
                        return yards;
                    };
                    return spread(a) < spread(b);
                });
                if (!ability.Area && !member->IsWithinLOSInMap(middle))
                    continue;
                Pick pick{ member, &ability, middle, {} };
                for (Creature* const creature : pack)
                {
                    if (creature->GetDistance(member) > ability.Radius - STOP_RADIUS_MARGIN_YD || creature->IsImmunedToSpell(hold, MAX_EFFECT_MASK, member))
                        continue;
                    if (!ability.Area && std::cos(member->GetAbsoluteAngle(creature) - member->GetAbsoluteAngle(middle)) < 0.7f)
                        continue;
                    pick.Takes.push_back(creature);
                }
                if (BotTankRelief::StunRelieves(uint32(pick.Takes.size()), uint32(pack.size()))
                    && (!best.Bot || pick.Takes.size() > best.Takes.size() || (pick.Takes.size() == best.Takes.size() && ability.DelayMs < best.Ability->DelayMs)))
                    best = std::move(pick);
            }
        }
        if (best.Bot)
        {
            BotKickBoard::StopOrder stop;
            stop.Spell = best.Ability->Spell;
            stop.Party = groupGuid;
            stop.Target = best.At->GetGUID();
            stop.Area = best.Ability->Area;
            stop.Relief = true;
            stop.IssuedMs = now;
            stop.ExpireMs = now + RELIEF_STOP_MS;
            for (Creature const* const creature : best.Takes)
                stop.Casters.push_back(creature->GetGUID());
            kickBoard.Members[best.Bot->GetGUID()].Stop = std::move(stop);
            relief.StunMs = now ? now : 1;
        }
        else if (runs && BotTankRelief::Runs(relief.Defers, answersLeft(), getMSTimeDiff(relief.NeedMs, now), false, sinceStun,
            relief.RunMs ? getMSTimeDiff(relief.RunMs, now) : UINT32_MAX))
        {
            // Asked again with each look until the stand lane has carried it out.
            bool const fresh = !relief.AskedMs || getMSTimeDiff(relief.AskedMs, now) > 1500;
            relief.AskedMs = now ? now : 1;
            if (!fresh)
                continue;
        }
        else
            continue;
        BotEvent("Group", "controller", "tank_relief").Bot(tank).By("framework").Str("answer", best.Bot ? "stun" : "run")
            .UInt("spell", best.Bot ? best.Ability->Spell : 0).Str("by", best.Bot ? best.Bot->GetName() : tank->GetName())
            .UInt("covers", uint32(best.Takes.size())).UInt("attackers", facts.Attackers).Real("now_pct", facts.NowPct).Real("loss_pct", BotTankRelief::LossPct(facts))
            .Real("rate_loss_pct", facts.RateLossPct).Real("due_loss_pct", facts.DueLossPct).UInt("need_ms", getMSTimeDiff(relief.NeedMs, now))
            .Real("stagger_pct", projection.StaggerPct).Real("heal_pct_sec", facts.HealPctPerSec).Real("ahead_pct", relief.AheadPct)
            .UInt("instance_id", map->GetInstanceId()).Emit();
    }
}

bool BotRotationMgr::ExecuteStopOrder(Player* bot, uint32 nowMs)
{
    BotKickBoard::StopOrder stop;
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        if (!kickBoard.Controlled())
            return false;
        std::optional<BotKickBoard::StopOrder> const& ordered = kickBoard->OfMember(bot->GetGUID()).Stop;
        if (!ordered)
            return false;
        stop = *ordered;
    }
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    auto const drop = [&](char const* why, bool cast)
    {
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            kickBoard->Members[bot->GetGUID()].Stop.reset();
        }
        if (ai && stop.Walk)
            ai->ReleaseMove(MoveOwner::Kick, why);
        BotEvent("Combat", "rotation", cast ? "stop_cast" : "stop_dropped").Bot(bot).UInt("spell", stop.Spell).Str("why", why)
            .UInt("casts", uint32(stop.Casts.size())).Bool("area", stop.Area).Bool("loose", stop.Loose).Bool("relief", stop.Relief).UInt("after_ms", nowMs - stop.IssuedMs).Emit();
        // The tank's relief does not wait for a stun that did not go out.
        if (stop.Relief && !cast)
            if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
                for (auto& [tank, relief] : controller->TankState().Relief)
                    if (Player const* const member = ObjectAccessor::GetPlayer(*bot, tank); member && member->GetGroup() && member->GetGroup()->GetGUID() == stop.Party)
                        relief.StunMs = 0;
        // Not cast: the creatures are free for another member's stop, not for this one's.
        if (stop.Loose && !cast)
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            BotKickBoard::MemberState& own = kickBoard->Members[bot->GetGUID()];
            for (ObjectGuid const& guid : stop.Casters)
            {
                kickBoard->LooseUntil.erase(guid);
                own.LooseRefused[guid] = nowMs + LOOSE_REFUSED_MS;
            }
        }
    };
    if ((stop.Loose || stop.Relief) && BotKickPlan::After(nowMs, stop.ExpireMs))
    {
        drop("expired", false);
        return false;
    }

    // The casts it was ordered for: every one still open on its caster, else nothing is left to stop.
    uint32 openCasts = 0;
    Unit* target = stop.Target.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, stop.Target);
    // A creature that came at a member: until it dies, a tank has it or something holds it.
    if (stop.Loose)
        for (ObjectGuid const& guid : stop.Casters)
        {
            Unit* const unit = ObjectAccessor::GetUnit(*bot, guid);
            Player* const victim = unit && unit->IsAlive() && !unit->HasUnitState(UNIT_STATE_CONTROLLED) && unit->GetVictim() ? unit->GetVictim()->ToPlayer() : nullptr;
            openCasts += victim && !sBotLfgMgr->IsPartyTank(victim) ? 1 : 0;
        }
    // The pack that swings at the tank: while enough of it is there and nothing else holds it.
    if (stop.Relief)
    {
        uint32 free = 0;
        for (ObjectGuid const& guid : stop.Casters)
            if (Unit* const unit = ObjectAccessor::GetUnit(*bot, guid); unit && unit->IsAlive() && !unit->HasUnitState(UNIT_STATE_CONTROLLED))
            {
                ++free;
                if (target && !target->IsAlive())
                    target = unit;
            }
        openCasts += BotTankRelief::StunRelieves(free, uint32(stop.Casters.size())) ? free : 0;
    }
    for (std::size_t i = 0; i < stop.Casts.size() && i < stop.Casters.size(); ++i)
    {
        Unit* const unit = ObjectAccessor::GetUnit(*bot, stop.Casters[i]);
        if (!CastStillOpen(unit, stop.Casts[i]))
            continue;
        ++openCasts;
        // An area stop cast at a unit takes a caster whose cast is still open.
        if (stop.Area && !stop.Relief && target && !std::any_of(stop.Casts.begin(), stop.Casts.end(),
            [target](ObjectGuid const& castId) { return CastStillOpen(target, castId); }))
            target = unit;
    }
    if (!openCasts)
    {
        drop(stop.Loose || stop.Relief ? "answered" : "casts_ended", false);
        return false;
    }
    if (!bot->IsAlive() || bot->HasUnitState(UNIT_STATE_CONTROLLED))
    {
        drop("cannot_act", false);
        return false;
    }
    // The use began after the stop was ordered: another member's stop is asked for the cast.
    if (BotGateOrders::UsesSpawn(bot))
    {
        drop("uses_gate", false);
        return false;
    }
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(stop.Spell, DIFFICULTY_NONE);
    if (!info || !bot->GetSpellHistory()->IsReady(info))
    {
        drop("cooldown", false);
        return false;
    }

    Position const spot(stop.SpotX, stop.SpotY, stop.SpotZ);
    if (stop.Area && stop.Walk && bot->GetExactDist2d(spot) > STOP_SPOT_REACHED_YD)
    {
        if (!BotAI::MayMoveBot(bot, MoveOwner::Kick, "stop_walk"))
            return true;
        if (ai)
            ai->ClaimMove(MoveOwner::Kick, "stop_walk", nowMs + 600);
        bool move = false;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
            std::optional<BotKickBoard::StopOrder>& ordered = kickBoard->Members[bot->GetGUID()].Stop;
            if (ordered && (!ordered->LastMoveMs || getMSTimeDiff(ordered->LastMoveMs, nowMs) >= 300))
            {
                ordered->LastMoveMs = nowMs ? nowMs : 1;
                move = true;
            }
        }
        if (move)
        {
            if (stop.LastMoveMs == 0)
                BotEvent("Combat", "rotation", "stop_walk").Bot(bot).UInt("spell", stop.Spell).Real("distance", bot->GetExactDist2d(spot)).Emit();
            if (!BotFloor::StepRefused(bot, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ()))
                bot->GetMotionMaster()->MovePoint(0, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ());
        }
        return true;
    }

    bool const atTarget = target != nullptr && (!stop.Area || std::any_of(StopTable().begin(), StopTable().end(),
        [&](StopAbility const& a) { return a.Spell == stop.Spell && a.NeedsTarget; }));
    if (atTarget && !target)
    {
        drop("no_target", false);
        return false;
    }
    // Out of its reach or sight by now: another member's stop is asked for the cast.
    if (atTarget)
    {
        float reach = info->GetMaxRange(false, bot);
        for (StopAbility const& ability : StopTable())
            if (ability.Spell == stop.Spell && !ability.Area)
                reach = std::max(reach, ability.Radius);
        if (bot->GetDistance(target) > std::max(reach, bot->GetMeleeRange(target)) || !target->IsWithinLOSInMap(bot))
        {
            drop("out_of_reach", false);
            return false;
        }
    }
    BotRotationDsl::Program const* const program = StopProgram(stop.Spell, atTarget);
    if (!program)
    {
        drop("no_program", false);
        return false;
    }
    if (Spell const* const current = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL); current && stop.Relief && SpellHealsOrShields(current->GetSpellInfo())
        && BotTankRelief::HealEndsFirst(uint32(std::max<int32>(0, current->GetTimer()))))
        return true;
    if (bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
        bot->InterruptSpell(CURRENT_GENERIC_SPELL, false);
    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
        bot->InterruptSpell(CURRENT_CHANNELED_SPELL, true);
    // The rotation starts nothing meanwhile (`StopHoldsRotation`).
    if (BotAI::GlobalCooldownBars(bot, info))
        return true;
    if (atTarget)
    {
        BotEncounter::SetTacticTarget(bot, target);
        // Storm Bolt, Hammer of Justice, Mortal Coil...: a stop that must face its target turns to it first.
        if (info->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT)
            BotAI::FaceForAction(bot, target);
    }
    BotRotationState& state = StateFor(bot);
    state.OrderedCast = stop.Spell;
    state.OrderedGrave = false;
    bool const fired = RunDslRotation(bot, *program, false);
    state.OrderedCast = 0;
    if (atTarget)
        BotEncounter::SetTacticTarget(bot, nullptr);
    if (fired)
    {
        for (StopAbility const& ability : StopTable())
            if (ability.Spell == stop.Spell && ability.DelayMs >= STOP_SLOW_MS)
            {
                BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
                for (ObjectGuid const& cast : stop.Casts)
                    kickBoard->StopsUnderWay[cast] = nowMs + ability.DelayMs;
            }
        drop("cast", true);
        return true;
    }
    {
        BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
        for (ObjectGuid const& cast : stop.Casts)
            kickBoard->Members[bot->GetGUID()].StopsRefused.insert(cast);
    }
    std::string const why = state.IdleWhy.empty() ? "no_rule" : state.IdleWhy;
    drop(why.c_str(), false);
    return false;
}

bool BotRotationMgr::StopHoldsRotation(Player* bot) const
{
    BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(bot);
    if (!kickBoard.Controlled())
        return false;
    std::optional<BotKickBoard::StopOrder> const& stop = kickBoard->OfMember(bot->GetGUID()).Stop;
    if (!stop)
        return false;
    // A walk longer than a global cooldown leaves the time for a cast.
    constexpr float GLOBAL_COOLDOWN_S = 1.5f;
    return !stop->Walk || bot->GetExactDist2d(stop->SpotX, stop->SpotY) < bot->GetSpeed(MOVE_RUN) * GLOBAL_COOLDOWN_S;
}

namespace
{
    /// Whether \a info takes a magic effect off the enemy it is cast at.
    bool DispelsEnemyMagic(SpellInfo const* info)
    {
        return std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [](SpellEffectInfo const& effect)
        {
            if (!effect.IsEffect(SPELL_EFFECT_DISPEL) && !effect.IsEffect(SPELL_EFFECT_STEAL_BENEFICIAL_BUFF))
                return false;
            Targets const target = effect.TargetA.GetTarget();
            return (target == TARGET_UNIT_TARGET_ENEMY || target == TARGET_UNIT_TARGET_ANY)
                && (SpellInfo::GetDispelMask(DispelType(effect.MiscValue)) & (1u << DISPEL_MAGIC)) != 0;
        });
    }

    /// What the magic heals over time on \a creature give it back until they end, at most what it will lack.
    double PurgeableHeal(Creature const* creature, double& lastsSec)
    {
        double left = 0.0;
        for (auto const& [spell, application] : creature->GetAppliedAuras())
        {
            Aura const* const aura = application->GetBase();
            if (!application->IsPositive() || aura->GetSpellInfo()->Dispel != DISPEL_MAGIC
                || !BotDispelPlan::DispelOffers(true, aura->GetSpellInfo()->IsPassive(), false))
                continue;
            for (AuraEffect const* const effect : aura->GetAuraEffects())
            {
                if (!effect || !effect->GetPeriod() || aura->GetDuration() <= 0
                    || (effect->GetAuraType() != SPELL_AURA_OBS_MOD_HEALTH && effect->GetAuraType() != SPELL_AURA_PERIODIC_HEAL))
                    continue;
                double const tick = effect->GetAuraType() == SPELL_AURA_OBS_MOD_HEALTH
                    ? double(creature->GetMaxHealth()) * effect->GetAmount() / 100.0 : double(effect->GetAmount());
                left += std::max(0.0, tick) * std::ceil(double(aura->GetDuration()) / double(effect->GetPeriod()));
                lastsSec = std::max(lastsSec, double(aura->GetDuration()) / 1000.0);
            }
        }
        return left;
    }
}

bool BotRotationMgr::PressPurge(Player* bot, uint32 /*nowMs*/)
{
    if (!bot->IsInCombat() || !bot->IsAlive() || bot->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_CONTROLLED) || !bot->GetMap()->IsDungeon()
        || IsPartyHealer(bot) || CastsHeld(bot))
        return false;
    struct Bearer { Creature* Unit = nullptr; double Healing = 0.0; };
    std::vector<Bearer> bearers;
    for (auto const& [guid, reference] : bot->GetCombatManager().GetPvECombatRefs())
        if (Creature* const enemy = reference->GetOther(bot)->ToCreature(); enemy && enemy->IsAlive() && !enemy->IsControlledByPlayer())
        {
            // Few enemies carry such an aura: the rest is read only of one that does.
            double lastsSec = 0.0;
            double const left = PurgeableHeal(enemy, lastsSec);
            if (left <= 0.0 || BotRotationDsl::DoNotDispelAuraOn(enemy, DISPEL_MAGIC))
                continue;
            BotHealPredict::Window const window = sBotHealPredict->Read(enemy);
            double const rate = window.CoveredMs >= 1000 ? double(window.Damage) * 1000.0 / double(window.CoveredMs) : 0.0;
            if (double const healing = BotKickPlan::HealGain(double(enemy->GetHealth()), double(enemy->GetMaxHealth()), left, rate, 0.0, lastsSec); healing > 0.0)
                bearers.push_back({ enemy, healing });
        }
    if (bearers.empty())
        return false;
    std::sort(bearers.begin(), bearers.end(), [](Bearer const& a, Bearer const& b) { return a.Healing > b.Healing; });

    std::vector<Player*> members;
    uint32 dealers = 0;
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == bot->GetMap() && member->IsAlive())
            {
                members.push_back(member);
                dealers += IsPartyHealer(member) ? 0 : 1;
            }
    // What the purge costs: a global cooldown of the member's own damage.
    double const perGcd = ReadKickFight(members).PartyDps / std::max(1u, dealers) * 1.5;
    if (!BotKickPlan::PurgeWorth(bearers.front().Healing, perGcd))
        return false;
    for (auto const& [spellId, known] : bot->GetSpellMap())
    {
        if (known.state == PLAYERSPELL_REMOVED || !known.active || known.disabled)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID());
        if (!info || info->IsPassive() || info->CalcCastTime() > 0 || !DispelsEnemyMagic(info) || !bot->GetSpellHistory()->IsReady(info)
            || BotAI::GlobalCooldownBars(bot, info)
            || ((info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE) && bot->IsSilenced(info->GetSchoolMask())))
            continue;
        for (Bearer const& bearer : bearers)
        {
            if (!BotKickPlan::PurgeWorth(bearer.Healing, perGcd))
                break;
            if (!bot->IsWithinCombatRange(bearer.Unit, info->GetMaxRange(false, bot)) || !bot->IsWithinLOSInMap(bearer.Unit)
                || !bot->IsValidAttackTarget(bearer.Unit, info))
                continue;
            SpellCastResult const result = bot->CastSpell(bearer.Unit, spellId, CastSpellExtraArgs(TRIGGERED_NONE));
            BotEvent("Combat", "dispel", "purge").Bot(bot).UInt("spell", spellId).UInt("target_entry", bearer.Unit->GetEntry())
                .Str("target_guid", bearer.Unit->GetGUID().ToString()).Real("healing", bearer.Healing).Real("per_gcd", perGcd)
                .UInt("cast_result", uint32(result)).Emit();
            if (result == SPELL_CAST_OK)
                return true;
            break;
        }
    }
    return false;
}
