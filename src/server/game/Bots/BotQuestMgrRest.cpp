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

// BotQuestMgr: the rest window - the rest gate, the forced rest, Recuperate, food and drink, the move to a safe rest
// spot.

#include "GitRevision.h"
#include "BotConfig.h"
#include "BotQuestMgr.h"
#include "BotAI.h"
#include "BotPoolMgr.h"
#include "BotConsumables.h"
#include "BotGuideCondition.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotRouter.h"
#include "BotVendorMgr.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectPackets.h"
#include "Group.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SceneMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "WorldPacket.h"
#include <algorithm>
#include <map>
#include <sstream>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

namespace
{
    /// The environmental harm at a rest spot and the point a rest moves to off it (BotHazard::SpotHarmAt, FindSafePoint).
    using RestHarm = BotHazard::SpotHarm;
    using RestSafePoint = BotHazard::SafePoint;

    char const* RestHarmName(RestHarm harm) { return BotHazard::SpotHarmName(harm); }

    RestHarm RestSpotHarm(Player* bot)
    {
        return BotHazard::SpotHarmAt(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    }

    RestSafePoint FindRestSafePoint(Player* bot, RestHarm harm) { return BotHazard::FindSafePoint(bot, harm); }
}

bool BotQuestMgr::IsResting(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && stp->RestActive && getMSTime() - stp->RestHeldMs < 3 * ACTION_INTERVAL_MS;
}

bool BotQuestMgr::IsReadyRestOpen(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && stp->RestActive && stp->RestReady && getMSTime() - stp->RestHeldMs < 3 * ACTION_INTERVAL_MS;
}

bool BotQuestMgr::RestAuraUp(Player const* bot) const
{
    if (!bot || !bot->IsAlive())
        return false;
    return bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) || bot->HasAura(BotConsumables::RecuperateHealSpell())
        || IsEating(bot) || IsDrinking(bot);
}

bool BotQuestMgr::ForceRest(Player* bot, uint32 seconds, std::string* refused)
{
    if (!bot || !bot->IsInWorld())
        return false;
    State& state = StateFor(bot->GetGUID());
    uint32 const now = getMSTime();
    state.ForcedRestLine = bot->GetHealthPct();
    state.ForcedRestUntilMs = now + std::max<uint32>(seconds, 1) * IN_MILLISECONDS;
    if (!state.ForcedRestUntilMs)
        state.ForcedRestUntilMs = 1;
    if (!RestInPlace(bot, state, uint8(std::clamp(state.ForcedRestLine, 1.0f, 100.0f)), false))
    {
        state.ForcedRestUntilMs = 0;
        if (refused)
            *refused = state.RestRefuseHarm;
        return false;
    }
    return true;
}

void BotQuestMgr::NoteConsumable(Player* bot, BotConsumables::Category category, uint32 /*spellId*/)
{
    State* const stp = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!stp)
        return;
    if (category == BotConsumables::Category::Food)
    {
        if (stp->RestActive)
            stp->RestUsedFood = true;
    }
    else if (category == BotConsumables::Category::Drink)
    {
        if (stp->RestActive)
            stp->RestUsedDrink = true;
    }
}

// A food / drink aura is one standing up ends (AuraInterruptFlags Standing); a regen aura that
// is not, such as Second Wind 202147 / 458245, is never a seat to stand up from.
bool BotQuestMgr::IsSitAura(AuraEffect const* eff)
{
    return eff && eff->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Standing);
}

// Any food aura (OBS_MOD_HEALTH) counts, whatever item, rule or table put it up - except
// Recuperate's heal, which food stacks with.
bool BotQuestMgr::IsEating(Player const* bot) const
{
    if (!bot)
        return false;
    uint32 const recuperate = BotConsumables::RecuperateHealSpell();
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_HEALTH))
        if (eff->GetId() != recuperate && IsSitAura(eff))
            return true;
    return false;
}

// Any mana drink aura (OBS_MOD_POWER, MiscValue POWER_MANA), including a combined food+drink item's.
bool BotQuestMgr::IsDrinking(Player const* bot) const
{
    if (!bot)
        return false;
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_POWER))
        if (eff->GetMiscValue() == POWER_MANA && IsSitAura(eff))
            return true;
    return false;
}

void BotQuestMgr::CheckRestEnd(Player* bot, State& state, uint32 now)
{
    // How the last Recuperate (aura 1231418) ended, tracked every tick.
    {
        bool const has = bot->IsAlive() && bot->HasAura(1231418);
        float const hp = bot->GetHealthPct();
        if (state.RecupSeen && !has)
        {
            state.RecupEnd = (bot->IsInCombat() || hp < state.RecupPrevHp - 0.01f) ? "hit"
                : (bot->GetExactDist2d(state.RecupPrevX, state.RecupPrevY) > 0.5f ? "moved" : "expired");
        }
        else if (has && !state.RecupSeen)
            state.RecupEnd = "up";
        state.RecupSeen = has;
        state.RecupPrevHp = hp;
        state.RecupPrevX = bot->GetPositionX();
        state.RecupPrevY = bot->GetPositionY();
    }
    if (!state.RestActive)
        return;
    if (bot->IsAlive() && bot->HasAura(1231418))
        state.RestRecuperate = true;
    bool const alive = bot->IsAlive();
    bool const stale = now - state.RestHeldMs >= 3 * ACTION_INTERVAL_MS;
    // A `rest ready` window closes the tick the bot is ready and has nothing left to sit out
    // (the channel / food / drink is gone - cancelled or ended), not three ticks later.
    bool const ready = alive && state.RestReady && !bot->IsInCombat() && sBotRotationMgr->IsReadyForCombat(bot);
    bool const readyNow = ready && !RestAuraUp(bot);
    if (alive && !stale && !readyNow && state.Step == state.RestStep)
        return;
    bool const combat = alive && bot->IsInCombat();
    char const* reason = !alive ? "died" : combat ? "combat"
        : state.Step != state.RestStep ? "step changed"
        : ready ? "ready"
        : state.RestReady ? "gate released"
        : (state.RestLastMana ? (bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f) : bot->GetHealthPct()) >= state.RestLine
            ? (state.RestLastMana ? "mana reached the line" : "health reached the line") : "gate released";
    bool const released = !strcmp(reason, "gate released");
    // `combat_by`: who opened the fight that ended the window (combat only).
    std::string opened = "-";
    if (combat)
    {
        if (bot->GetVictim())
            opened = "bot";
        else
        {
            opened = "unknown";
            for (Unit* attacker : bot->getAttackers())
                if (attacker)
                {
                    opened = Trinity::StringFormat("'{}' (entry {}, {} yd)", attacker->GetName(), attacker->GetEntry(), uint32(bot->GetDistance(attacker)));
                    break;
                }
        }
    }
    char const* auraEnd = (bot->IsAlive() && bot->HasAura(1231418)) ? "up" : state.RecupEnd ? state.RecupEnd : "none";
    // The mana of the window, which resource held it, and the consumables used inside it.
    bool const usedFood = state.RestUsedFood, usedDrink = state.RestUsedDrink;
    BotEvent("Combat", "rest", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .UInt("rest_id", state.RestId).UInt("seg", state.RestSeg).UInt("ms", now - state.RestStartMs)
        .Real("hp_from", state.RestStartPct).Real("hp_to", bot->GetHealthPct())
        .Real("mana_from", state.RestStartMana).Real("mana_to", bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f)
        .Real("line_pct", state.RestLine).Bool("recuperate", state.RestRecuperate)
        .Str("exit", released ? (state.RestExit ? state.RestExit : "-") : "-").Str("reason", reason).Str("aura_end", auraEnd)
        .Str("opened_by", state.RestOpenedBy).Str("combat_by", opened).Str("held_for", state.RestHeldHealth && state.RestHeldMana ? "both" : state.RestHeldMana ? "mana" : "health")
        .Bool("food", usedFood).Bool("drink", usedDrink).Emit();
    state.RestActive = false;
    state.RestMoveActive = false;   // a move to a safe point belongs to the window it served
    state.RestReleaseMs = released ? now : 0;
    state.RestReleaseStep = state.RestStep;
}
bool BotQuestMgr::RestInPlace(Player* bot, State& state, uint8 restPct, bool mana, bool ready)
{
    // A target block's `rest <pct>`. The framework has no healer behind a solo bot, so
    // out-of-combat regeneration (Recuperate, food - the rotation's recovery rules) is what restores
    // it: the bot stands where it is until the block stops asking, and the step's own watchdog
    // still bounds the wait.
    float const line = float(restPct);
    uint32 const now = getMSTime();

    // Where the core deals the bot environmental damage (drowning breath, lava, dark-water fatigue) the
    // rest is not held on the spot: the bot first moves to a safe point and holds there, or - with no safe point in
    // reach - the rest is refused and the caller carries on. Arrival is the core's own state (no harm here), never a
    // 2D range.
    RestHarm const harm = RestSpotHarm(bot);
    auto const refuse = [&](char const* harmName, char const* reason, RestSafePoint const* search)
    {
        BotEvent ev("Combat", "rest", "refused");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId);
        ev.Str("harm", harmName).Str("reason", reason).UInt("rest_id", state.RestActive ? state.RestId : 0)
            .UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .UInt("tried", search ? search->Tried : 0).UInt("no_floor", search ? search->NoFloor : 0)
            .UInt("harmful", search ? search->Harmful : 0).UInt("no_walk", search ? search->NoWalk : 0)
            .Bool("immune", bot->IsImmuneToEnvironmentalDamage()).Bool("breath_timer", bot->IsMirrorTimerActive(MIRROR_TIMER_BREATH)).Emit();
        state.RestRefuseMap = bot->GetMapId();
        state.RestRefuseX = bot->GetPositionX();
        state.RestRefuseY = bot->GetPositionY();
        state.RestRefuseUntilMs = (now + 30 * IN_MILLISECONDS) ? now + 30 * IN_MILLISECONDS : 1;
        state.RestRefuseHarm = harmName;
        if (state.RestMoveActive && bot->isMoving())
            bot->StopMoving();
        state.RestMoveActive = false;
    };
    auto const progressed = [&]()
    {
        float const dist = bot->GetExactDist(state.RestMoveX, state.RestMoveY, state.RestMoveZ);
        if (dist < state.RestMoveBestDist - 0.5f)
        {
            state.RestMoveBestDist = dist;
            state.RestMoveProgressMs = now;
        }
        return now - state.RestMoveProgressMs < 5 * IN_MILLISECONDS;
    };
    Optional<RestSafePoint> moveTo;     // a new move to issue once the window is open
    if (harm != RestHarm::None)
    {
        if (!state.RestMoveActive)
        {
            if (state.RestRefuseUntilMs && int32(state.RestRefuseUntilMs - now) > 0 && bot->GetMapId() == state.RestRefuseMap
                && bot->GetExactDist2d(state.RestRefuseX, state.RestRefuseY) < 10.0f)
                return false;
            RestSafePoint const point = FindRestSafePoint(bot, harm);
            if (!point.Found)
            {
                refuse(RestHarmName(harm), "no_point", &point);
                return false;
            }
            moveTo = point;
        }
        else if (!progressed())
        {
            refuse(state.RestMoveHarm, "no_progress", nullptr);
            return false;
        }
    }
    else if (state.RestMoveActive && !(bot->isMoving() && progressed()))
        state.RestMoveActive = false;   // on safe ground and the move to the point is over: the hold starts here

    if (!state.RestActive)
    {
        if (state.RestReleaseMs && now - state.RestReleaseMs < 3000 && state.RestReleaseStep == state.Step)
            ++state.RestSeg;
        else
        {
            ++state.RestCounter;
            state.RestId = state.RestCounter;
            state.RestSeg = 1;
            state.RecupEnd = nullptr;
        }
        state.RestActive = true;
        state.RestStartMs = now;
        state.RestStep = state.Step;
        state.RestStartPct = bot->GetHealthPct();
        state.RestRecuperate = false;
        // The window's mana side and its consumables.
        state.RestStartMana = bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f;
        state.RestHeldHealth = false;
        state.RestHeldMana = false;
        state.RestUsedFood = false;
        state.RestUsedDrink = false;
        // The window opens.
        bool const gm = state.ForcedRestUntilMs && int32(state.ForcedRestUntilMs - now) > 0;
        BotEvent ev("Combat", "rest", "start");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId);
        if (gm)
            ev.By("gm");
        ev.UInt("rest_id", state.RestId).UInt("seg", state.RestSeg).Int("step", state.Route ? int64(state.Step) : -1)
            .Real("hp", bot->GetHealthPct()).Real("mana", state.RestStartMana).Real("line_pct", line)
            .Str("opened_by", gm ? "gm" : ready ? "ready_gate" : mana ? "mana_line" : "health_line").Emit();
        state.RestOpenedBy = gm ? "gm" : ready ? "ready_gate" : mana ? "mana_line" : "health_line";
        // The spot the window opens on, as the core sees it.
        LiquidData liquid;
        ZLiquidStatus const liquidStatus = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ(), {}, &liquid, bot->GetCollisionHeight());
        BotEvent("Combat", "rest", "spot").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("harm", RestHarmName(harm))
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("map", bot->GetMapId())
            .UInt("liquid_status", uint32(liquidStatus)).Real("liquid_level", liquidStatus != LIQUID_MAP_NO_WATER ? liquid.level : 0.0f)
            .UInt("liquid_entry", liquidStatus != LIQUID_MAP_NO_WATER ? liquid.entry : 0u)
            .UInt("liquid_flags", liquidStatus != LIQUID_MAP_NO_WATER ? uint32(liquid.type_flags.AsUnderlyingType()) : 0u)
            .Bool("in_water", bot->IsInWater()).Bool("under_water", bot->IsUnderWater())
            .Bool("immune", bot->IsImmuneToEnvironmentalDamage()).Bool("breath_timer", bot->IsMirrorTimerActive(MIRROR_TIMER_BREATH))
            .Real("collision", bot->GetCollisionHeight()).Emit();
    }
    // A victim the bot is not in combat with (a pull refused for line of sight, a target picked but never
    // hit) keeps the rotation's `in_combat` gate true, so every `not in_combat` recovery rung (food, drink,
    // Recuperate) stays false for the whole window. The rest drops it; a real fight ends the rest anyway.
    if (!bot->IsInCombat())
        if (Unit* const victim = bot->GetVictim())
        {
            std::string const victimName = victim->GetName();
            uint32 const victimEntry = victim->GetEntry();
            std::string const victimGuid = victim->GetGUID().ToString();
            float const victimDist = bot->GetDistance(victim);
            bot->AttackStop();
            BotEvent("Combat", "rest", "drops_victim").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("victim", victimName)
                .UInt("entry", victimEntry).Str("guid", victimGuid).Real("distance", victimDist)
                .UInt("rest_id", state.RestId).UInt("seg", state.RestSeg).Emit();
        }
    state.RestHeldMs = now;
    state.RestLine = line;
    state.RestLastMana = mana;
    state.RestReady = ready;
    // A `rest ready` window is held by whichever resource is still short.
    if (ready)
    {
        if (bot->GetHealthPct() < 80.0f)
            state.RestHeldHealth = true;
        if (bot->GetMaxPower(POWER_MANA) > 0 && bot->GetPowerPct(POWER_MANA) < 95.0f)
            state.RestHeldMana = true;
    }
    else
        (mana ? state.RestHeldMana : state.RestHeldHealth) = true;
    if (bot->HasAura(1231418))
        state.RestRecuperate = true;
    state.RestExit = nullptr;

    if (moveTo)
    {
        float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
        float const distance = bot->GetExactDist(moveTo->X, moveTo->Y, moveTo->Z);
        bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
        if (!moveTo->Straight)
            bot->GetMotionMaster()->MovePoint(0, moveTo->X, moveTo->Y, moveTo->Z, true);
        else
        {
            // The straight move ends before a closed door it would cross.
            float mx = moveTo->X, my = moveTo->Y, mz = moveTo->Z;
            if (BotDoorRows::CutBotPoint(bot, mx, my, mz, "rest_move") != 2)
                bot->GetMotionMaster()->MovePoint(0, mx, my, mz, false);
        }
        BotSteer::Forget(bot->GetGUID());
        state.RestMoveActive = true;
        state.RestMoveHarm = RestHarmName(harm);
        state.RestMoveX = moveTo->X;
        state.RestMoveY = moveTo->Y;
        state.RestMoveZ = moveTo->Z;
        state.RestMoveBestDist = distance;
        state.RestMoveProgressMs = now;
        BotEvent ev("Combat", "rest", "moved");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId);
        ev.Str("harm", state.RestMoveHarm).UInt("rest_id", state.RestId).UInt("map", bot->GetMapId())
            .Real("from_x", fromX).Real("from_y", fromY).Real("from_z", fromZ)
            .Real("to_x", moveTo->X).Real("to_y", moveTo->Y).Real("to_z", moveTo->Z).Real("distance", distance)
            .Str("how", moveTo->Kind).UInt("tried", moveTo->Tried)
            .Bool("immune", bot->IsImmuneToEnvironmentalDamage()).Bool("breath_timer", bot->IsMirrorTimerActive(MIRROR_TIMER_BREATH)).Emit();
    }
    if (state.RestMoveActive)
    {
        state.HasMoveTarget = false;
        state.ApproachTarget.Clear();
        BOT_QUEST_DIAG(bot, state, "resting before the next fight",
            Trinity::StringFormat("moving off {} to ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd left", state.RestMoveHarm, state.RestMoveX,
                state.RestMoveY, state.RestMoveZ, bot->GetExactDist(state.RestMoveX, state.RestMoveY, state.RestMoveZ)));
        return true;
    }

    // Stand still; a walk would cancel the Recuperate aura.
    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;
    state.ApproachTarget.Clear();
    BOT_QUEST_DIAG(bot, state, "resting before the next fight",
        ready ? Trinity::StringFormat("health {:.1f}%, mana {:.1f}%, until ready_for_combat, out of combat", bot->GetHealthPct(),
                    bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f)
        : mana ? Trinity::StringFormat("mana {:.1f}% (line {:.0f}%), out of combat", bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f, line)
             : Trinity::StringFormat("health {:.1f}% (line {:.0f}%), out of combat", bot->GetHealthPct(), line));
    return true;
}

bool BotQuestMgr::GoalRest(Player* bot, uint8 healthPct)
{
    State& state = StateFor(bot->GetGUID());
    if (bot->GetHealthPct() >= float(healthPct) && sBotRotationMgr->IsReadyForCombat(bot) && !RestAuraUp(bot))
        return false;

    return RestInPlace(bot, state, healthPct, /*mana*/ false, /*ready*/ bot->GetHealthPct() >= float(healthPct));
}
