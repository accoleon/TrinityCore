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

#include "BotArchaeologyMgr.h"
#include "ArchaeologyMgr.h"
#include "BotLootMgr.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "Timer.h"
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_map>

namespace
{
    constexpr uint32 TICK_MS = 1000;
    constexpr uint32 CAST_WAIT_MS = 2500;
    // Survey's reveal radius is 8 yd; the loot gate is the find GameObject's own interaction range.
    constexpr float FIND_LOOT_RANGE = 3.0f;
    // How far one re-survey step walks toward the hidden find.
    constexpr float SURVEY_STEP_YD = 25.0f;
    constexpr float REVEAL_MARGIN_YD = 6.0f;

    bool SitePoint(Player* bot, uint32 siteId, float& x, float& y)
    {
        ArchaeologyDigSiteInfo const* info = sArchaeologyMgr->GetDigSiteInfo(siteId);
        if (!info || info->Polygon.empty())
            return false;

        x = 0.0f;
        y = 0.0f;
        for (auto const& [vx, vy] : info->Polygon)
        {
            x += vx;
            y += vy;
        }
        x /= info->Polygon.size();
        y /= info->Polygon.size();
        if (sArchaeologyMgr->IsInsideDigSite(siteId, x, y))
            return true;

        // A concave outline: the retained hidden-find point is always inside it.
        return bot->GetResearchSiteFindLocation(siteId, x, y);
    }

    void WalkTo(Player* bot, float x, float y)
    {
        float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT, true, MAX_FALL_DISTANCE);
        bot->GetMotionMaster()->MovePoint(0, x, y, z > INVALID_HEIGHT ? z : bot->GetPositionZ());
    }
}

BotArchaeologyMgr* BotArchaeologyMgr::instance()
{
    static BotArchaeologyMgr instance;
    return &instance;
}

void BotArchaeologyMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_stateMutex);
    _states.erase(guid);
}

bool BotArchaeologyMgr::TrySolve(Player* bot)
{
    // Save keystones: only the plan that spends fragments alone (45) is taken, so a keystone is
    // never burnt while the fragments are still short.
    for (ResearchProjectEntry const* project : sResearchProjectStore)
    {
        if (!project || !project->SpellID || int32(bot->GetCurrentResearchProject(project->ResearchBranchID)) != int32(project->ID))
            continue;

        for (ArchaeologySolvePlan const& plan : sArchaeologyMgr->BuildDefaultSolvePlans(project->SpellID))
        {
            if (plan.KeystoneCount || !bot->CanSolveResearchProject(plan))
                continue;

            uint32 const before = bot->GetCurrencyQuantity(plan.FragmentCurrencyID);
            SpellCastResult const result = bot->CastSpell(bot, project->SpellID);
            TC_LOG_INFO("bots", "Bot '{}' archaeology: solving project {} (spell {}), fragments {} {} -> cast result {}",
                bot->GetName(), project->ID, project->SpellID, plan.FragmentCurrencyID, before, uint32(result));
            return result == SPELL_CAST_OK;
        }
    }
    return false;
}

void BotArchaeologyMgr::UpdateBot(Player* bot, uint32 diff)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->HasSkill(SKILL_ARCHAEOLOGY))
        return;

    // The lock covers only the map access, never the body: the body casts spells and loots, which
    // run arbitrary code and must not hold a mutex shared by every map thread. The bot's State is
    // worked on as a local copy (a bot is only ever updated by its own map thread) and written back.
    ObjectGuid const guid = bot->GetGUID();
    State state;
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        state = _states[guid];
    }
    UpdateBotImpl(bot, diff, state);
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        _states[guid] = state;
    }
}

void BotArchaeologyMgr::UpdateBotImpl(Player* bot, uint32 /*diff*/, State& state)
{
    uint32 const now = getMSTime();
    if (now < state.NextTickMs || now < state.CastWaitUntilMs)
        return;
    state.NextTickMs = now + TICK_MS;

    if (bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsMounted() || bot->IsInFlight())
        return;

    // 1. A revealed find: walk to it and loot it through the normal chest path.
    if (GameObject* find = bot->GetPendingArchaeologyFindObject())
    {
        if (bot->GetExactDist2d(find) > FIND_LOOT_RANGE)
        {
            WalkTo(bot, find->GetPositionX(), find->GetPositionY());
            return;
        }

        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
        // The branch decides which fragment currency the chest pays, so log every branch currency delta.
        std::unordered_map<uint32, uint32> before;
        for (ResearchBranchEntry const* branch : sResearchBranchStore)
            if (branch && branch->CurrencyID)
                before[branch->CurrencyID] = bot->GetCurrencyQuantity(branch->CurrencyID);
        bool const looted = sBotLootMgr->LootGameObject(bot, find);
        if (looted)
            ++state.Finds;
        for (auto const& [currencyId, was] : before)
            if (uint32 const after = bot->GetCurrencyQuantity(currencyId); after != was)
                TC_LOG_INFO("bots", "Bot '{}' archaeology: find looted (#{}), currency {} {} -> {}",
                    bot->GetName(), state.Finds, currencyId, was, after);
        if (!looted)
            TC_LOG_INFO("bots", "Bot '{}' archaeology: find loot attempt returned nothing", bot->GetName());
        return;
    }

    // 2. A project the fragments can pay for.
    if (TrySolve(bot))
    {
        ++state.Solves;
        state.CastWaitUntilMs = now + CAST_WAIT_MS;
        return;
    }

    // 3. The nearest of the bot's own sites on this map that still has finds left.
    uint32 bestSite = 0;
    float bestX = 0.0f, bestY = 0.0f;
    float bestDist = std::numeric_limits<float>::max();
    for (auto const& [siteId, progress] : bot->GetActiveResearchSitesOnMap(bot->GetMapId()))
    {
        ArchaeologyDigSiteInfo const* info = sArchaeologyMgr->GetDigSiteInfo(siteId);
        float x, y;
        if (!info || progress >= info->FindCount || !SitePoint(bot, siteId, x, y))
            continue;

        float const dist = bot->GetExactDist2d(x, y);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestSite = siteId;
            bestX = x;
            bestY = y;
        }
    }

    if (!bestSite)
    {
        if (!state.NoSiteLogMs || now - state.NoSiteLogMs > 60000)
        {
            state.NoSiteLogMs = now ? now : 1;
            TC_LOG_INFO("bots", "Bot '{}' archaeology: no active dig site with finds left on map {} (cross-map travel to a site on another continent is not built)",
                bot->GetName(), bot->GetMapId());
        }
        return;
    }

    if (state.LogSiteId != bestSite)
    {
        state.LogSiteId = bestSite;
        TC_LOG_INFO("bots", "Bot '{}' archaeology: heading to dig site {} (nearest of its own, {:.0f} yd away)",
            bot->GetName(), bestSite, bestDist);
    }

    // 4. Not inside the site yet: travel.
    if (!sArchaeologyMgr->IsInsideDigSite(bestSite, bot->GetPositionX(), bot->GetPositionY()))
    {
        WalkTo(bot, bestX, bestY);
        return;
    }

    // 5. Inside the site: Survey. A miss leaves the tool, and the bot closes on the hidden point
    // (a step toward it per miss) before surveying again.
    float fx, fy;
    if (state.Surveys && bot->GetResearchSiteFindLocation(bestSite, fx, fy))
    {
        float const dist = bot->GetExactDist2d(fx, fy);
        if (dist > REVEAL_MARGIN_YD && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
        {
            float const step = std::min(dist - REVEAL_MARGIN_YD, SURVEY_STEP_YD);
            float const angle = bot->GetAbsoluteAngle(fx, fy);
            WalkTo(bot, bot->GetPositionX() + step * std::cos(angle), bot->GetPositionY() + step * std::sin(angle));
            return;
        }
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
            return;
    }

    bot->GetMotionMaster()->Clear();
    bot->StopMoving();
    SpellCastResult const result = bot->CastSpell(bot, ArchaeologyMgr::ARCHAEOLOGY_SURVEY_SPELL);
    ++state.Surveys;
    TC_LOG_INFO("bots", "Bot '{}' archaeology: survey #{} in site {} at ({:.0f}, {:.0f}), cast result {}",
        bot->GetName(), state.Surveys, bestSite, bot->GetPositionX(), bot->GetPositionY(), uint32(result));
    state.CastWaitUntilMs = now + CAST_WAIT_MS;
}
