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
#include "BotQuestMgr.h"
#include "BotRouter.h"
#include "BotSteer.h"
#include "BotTravelMgr.h"
#include "Config.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "Timer.h"
#include <cmath>
#include <limits>
#include <set>
#include <mutex>
#include <unordered_map>

namespace
{
    constexpr float WALK_PROGRESS_YD = 10.0f;   // item 443: a walk must close this much on the site ...
    constexpr uint32 WALK_LOG_MS = 20000;       // ... and its progress is logged this often

    constexpr uint32 TICK_MS = 1000;
    constexpr uint32 CAST_WAIT_MS = 2500;
    constexpr uint32 TRAVEL_RETRY_MS = 120000;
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
        BotSteer::MoveTo(bot, x, y, z > INVALID_HEIGHT ? z : bot->GetPositionZ(), "archaeology");
    }
}

BotArchaeologyMgr* BotArchaeologyMgr::instance()
{
    static BotArchaeologyMgr instance;
    return &instance;
}

void BotArchaeologyMgr::StopBot(ObjectGuid guid)
{
    bool erased;
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        erased = _states.erase(guid) != 0;
    }
    TC_LOG_INFO("bots", "Bot {} archaeology: StopBot, State entry {}", guid.ToString(), erased ? "erased" : "was not present");
}

bool BotArchaeologyMgr::HasState(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_stateMutex);
    return _states.find(guid) != _states.end();
}

void BotArchaeologyMgr::OnBotResurrected(Player* bot)
{
    if (!bot)
        return;
    std::lock_guard<std::mutex> lock(_stateMutex);
    auto itr = _states.find(bot->GetGUID());
    if (itr == _states.end() || !itr->second.LogSiteId)
        return;
    ++itr->second.SiteDeaths;
    TC_LOG_INFO("bots", "Bot '{}' archaeology: death #{} at dig site {}",
        bot->GetName(), itr->second.SiteDeaths, itr->second.LogSiteId);
}

bool BotArchaeologyMgr::IsSiteBlacklisted(State const& state, uint32 siteId, uint32 now)
{
    auto itr = state.SiteBlacklistUntilMs.find(siteId);
    return itr != state.SiteBlacklistUntilMs.end() && int32(itr->second - now) > 0;
}

// Item 443: the current site has killed the bot (or kept it fighting) too often - leave it, skip it
// for the cooldown and let the next tick pick another site (on this map, or across maps).
bool BotArchaeologyMgr::LeaveHostileSite(Player* bot, State& state, uint32 now)
{
    if (!state.LogSiteId)
        return false;
    // Read quietly: the keys' comment blocks live in `configs/bots.d/bots.conf`.
    uint32 const deathLimit = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Archaeology.SiteLeaveDeaths", 2, true)));
    uint32 const combatMinutes = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Archaeology.SiteLeaveCombatMinutes", 5, true)));
    bool const deaths = deathLimit && state.SiteDeaths >= deathLimit;
    bool const combat = combatMinutes && state.SiteCombatMs >= combatMinutes * MINUTE * IN_MILLISECONDS;
    if (!deaths && !combat)
        return false;

    uint32 const cooldownMinutes = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Archaeology.SiteBlacklistMinutes", 30, true)));
    TC_LOG_INFO("bots", "Bot '{}' archaeology: leaving site {} after {} death(s) and {} s in combat there; skipping it for {} min",
        bot->GetName(), state.LogSiteId, state.SiteDeaths, state.SiteCombatMs / IN_MILLISECONDS, cooldownMinutes);
    if (cooldownMinutes)
        state.SiteBlacklistUntilMs[state.LogSiteId] = (now + cooldownMinutes * MINUTE * IN_MILLISECONDS) | 1;
    state.LogSiteId = 0;
    state.SiteDeaths = 0;
    state.SiteCombatMs = 0;
    state.Surveys = 0;
    return true;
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

// Item 441(a): the bot's current map has no active site with finds left. Pick the cheapest own site
// on another map that the travel estimator can reach (one candidate per map: the first with finds
// left), priced by BotTravelMgr::EstimateTravelTime (portal / transit / taxi / teleport seconds).
bool BotArchaeologyMgr::ChooseCrossMapSite(Player* bot, State& state)
{
    std::set<uint32> maps;
    for (ResearchSiteEntry const* site : sResearchSiteStore)
        if (site && site->MapID >= 0 && uint32(site->MapID) != bot->GetMapId())
            maps.insert(uint32(site->MapID));

    float bestSeconds = std::numeric_limits<float>::max();
    uint32 bestSite = 0, bestMap = 0;
    float bestX = 0.0f, bestY = 0.0f;
    for (uint32 mapId : maps)
    {
        for (auto const& [siteId, progress] : bot->GetActiveResearchSitesOnMap(mapId))
        {
            ArchaeologyDigSiteInfo const* info = sArchaeologyMgr->GetDigSiteInfo(siteId);
            float x, y;
            if (!info || progress >= info->FindCount || IsSiteBlacklisted(state, siteId, getMSTime()) || !SitePoint(bot, siteId, x, y))
                continue;

            float seconds = std::numeric_limits<float>::max();
            if (sBotRouter->Enabled())
            {
                // Item 751: the router prices the trip (its total seconds); no route = unreachable.
                BotRouterResult const r = sBotRouter->Reach(bot, mapId, x, y, 0.0f);
                if (!r.Found)
                {
                    TC_LOG_INFO("bots", "Bot '{}' archaeology: site {} on map {} is unreachable (the router finds no route)",
                        bot->GetName(), siteId, mapId);
                    break;
                }
                seconds = float(r.TotalS);
            }
            else
            {
                BotTravelEstimate const est = sBotTravelMgr->EstimateTravelTime(bot, WorldLocation(mapId, x, y, 0.0f), /*walkAllowed*/ false);
                if (sBotTravelMgr->PickTravelMode(est) == BotTravelMode::None)
                {
                    TC_LOG_INFO("bots", "Bot '{}' archaeology: site {} on map {} is unreachable ({})",
                        bot->GetName(), siteId, mapId, est.Describe());
                    break;
                }
                for (BotTravelModeEstimate const* m : { &est.Taxi, &est.Portal, &est.Teleport, &est.Transit })
                    if (m->IsReady())
                        seconds = std::min(seconds, m->Seconds);
            }
            if (seconds < bestSeconds)
            {
                bestSeconds = seconds;
                bestSite = siteId;
                bestMap = mapId;
                bestX = x;
                bestY = y;
            }
            break;      // one candidate per map
        }
    }

    if (!bestSite)
        return false;

    state.TravelMap = bestMap;
    state.TravelSite = bestSite;
    state.TravelX = bestX;
    state.TravelY = bestY;
    TC_LOG_INFO("bots", "Bot '{}' archaeology: no site on map {}; choosing own site {} on map {} ({:.0f},{:.0f}), estimated {:.0f} s",
        bot->GetName(), bot->GetMapId(), bestSite, bestMap, bestX, bestY, bestSeconds);
    return true;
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
        // Item 441(e): StopBot may have erased the entry while the body ran; storing
        // unconditionally would re-insert a stale State for a bot that was stopped. Write back
        // only if the entry still exists (it was created by the read above, so a missing one
        // means StopBot ran in between).
        std::lock_guard<std::mutex> lock(_stateMutex);
        auto itr = _states.find(guid);
        if (itr != _states.end())
            itr->second = state;
        else
            TC_LOG_DEBUG("bots", "Bot '{}' archaeology: stopped during a tick, State not written back", bot->GetName());
    }
}

void BotArchaeologyMgr::UpdateBotImpl(Player* bot, uint32 /*diff*/, State& state)
{
    uint32 const now = getMSTime();
    if (now < state.NextTickMs || now < state.CastWaitUntilMs)
        return;
    state.NextTickMs = now + TICK_MS;

    // Item 441(d): every silent early return below goes through Gate(), which logs the reason
    // (throttled to once per 30 s per bot) - the 441c run lost Furybot's tick output after find #1
    // with nothing in the log to say which gate swallowed it.
    auto Gate = [&](char const* reason)
    {
        if (!state.GateLogMs || now - state.GateLogMs > 30000)
        {
            state.GateLogMs = now ? now : 1;
            TC_LOG_INFO("bots", "Bot '{}' archaeology: tick gated: {} (pos {:.0f},{:.0f}, static ticks {})",
                bot->GetName(), reason, bot->GetPositionX(), bot->GetPositionY(), state.StaticTicks);
        }
    };

    // Stuck detector: a walk (or a motion generator) that ends the tick with the bot where it was a
    // tick ago, repeatedly, is dropped so the next tick re-plans instead of waiting on it forever.
    if (bot->GetExactDist2d(state.LastX, state.LastY) < 0.5f)
        ++state.StaticTicks;
    else
        state.StaticTicks = 0;
    state.LastX = bot->GetPositionX();
    state.LastY = bot->GetPositionY();

    if (bot->IsInCombat())
    {
        if (state.LogSiteId)
            state.SiteCombatMs += TICK_MS;
        LeaveHostileSite(bot, state, now);
        Gate("in combat");
        return;
    }
    LeaveHostileSite(bot, state, now);
    // Item 441(a): a cross-map trip owns the bot until it lands; BotQuestMgr's travel plan drives the
    // portal / boat / flight, this tick only keeps out of its way (and must run during a flight).
    if (state.TravelMap)
    {
        switch (sBotQuestMgr->TravelToMap(bot, WorldLocation(state.TravelMap, state.TravelX, state.TravelY, 0.0f)))
        {
            case BotQuestMgr::CrossMapTravel::Travelling:
                Gate("cross-map travel in progress");
                return;
            case BotQuestMgr::CrossMapTravel::Failed:
                TC_LOG_INFO("bots", "Bot '{}' archaeology: cross-map travel to map {} (site {}) failed; retrying in {} s",
                    bot->GetName(), state.TravelMap, state.TravelSite, TRAVEL_RETRY_MS / 1000);
                state.TravelMap = 0;
                state.TravelFailMs = now ? now : 1;
                return;
            case BotQuestMgr::CrossMapTravel::Arrived:
                TC_LOG_INFO("bots", "Bot '{}' archaeology: arrived on map {} for site {}; resuming the dig loop",
                    bot->GetName(), state.TravelMap, state.TravelSite);
                state.TravelMap = 0;
                break;
        }
    }

    // A mounted bot used to be gated here forever: the travel layer mounts it on the way to a site
    // and nothing dismounted it, so the tick (and with it the loot / survey) never ran again.
    // Mounted ticks now run (a mounted walk is fine); the loot and survey steps dismount first.
    if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsInFlight())
    {
        Gate(bot->IsInFlight() ? "in flight" : "casting");
        return;
    }
    if (state.StaticTicks >= 10 && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        TC_LOG_INFO("bots", "Bot '{}' archaeology: stuck {} ticks at ({:.0f}, {:.0f}) in a point move, clearing it",
            bot->GetName(), state.StaticTicks, bot->GetPositionX(), bot->GetPositionY());
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
        state.StaticTicks = 0;
    }

    // 1. A revealed find: walk to it and loot it through the normal chest path.
    if (GameObject* find = bot->GetPendingArchaeologyFindObject())
    {
        if (bot->GetExactDist2d(find) > FIND_LOOT_RANGE)
        {
            WalkTo(bot, find->GetPositionX(), find->GetPositionY());
            return;
        }

        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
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
        if (!info || progress >= info->FindCount || IsSiteBlacklisted(state, siteId, now) || !SitePoint(bot, siteId, x, y))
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
        if ((!state.TravelFailMs || now - state.TravelFailMs > TRAVEL_RETRY_MS) && ChooseCrossMapSite(bot, state))
            return;     // the next tick starts the trip
        if (!state.NoSiteLogMs || now - state.NoSiteLogMs > 60000)
        {
            state.NoSiteLogMs = now ? now : 1;
            TC_LOG_INFO("bots", "Bot '{}' archaeology: no active dig site with finds left on map {}",
                bot->GetName(), bot->GetMapId());
        }
        return;
    }

    if (state.LogSiteId != bestSite)
    {
        state.LogSiteId = bestSite;
        state.SiteDeaths = 0;
        state.SiteCombatMs = 0;
        state.WalkBestDist = 0.0f;
        state.WalkProgressMs = 0;
        state.WalkLogMs = 0;
        TC_LOG_INFO("bots", "Bot '{}' archaeology: heading to dig site {} (nearest of its own, {:.0f} yd away)",
            bot->GetName(), bestSite, bestDist);
    }

    // 4. Not inside the site yet: travel.
    if (!sArchaeologyMgr->IsInsideDigSite(bestSite, bot->GetPositionX(), bot->GetPositionY()))
    {
        // Item 443 run 3: make a non-progressing walk visible and give the site up when it is unreachable.
        uint32 const giveUpSec = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Archaeology.SiteUnreachableSeconds", 120, true)));
        if (!state.WalkProgressMs || bestDist < state.WalkBestDist - WALK_PROGRESS_YD)
        {
            state.WalkBestDist = bestDist;
            state.WalkProgressMs = now ? now : 1;
        }
        bool const first = !state.WalkLogMs;
        if (first || now - state.WalkLogMs >= WALK_LOG_MS)
        {
            state.WalkLogMs = now ? now : 1;
            PathGenerator path(bot);
            bool const found = path.CalculatePath(bestX, bestY, bot->GetMap()->GetHeight(bot->GetPhaseShift(), bestX, bestY, MAX_HEIGHT, true, MAX_FALL_DISTANCE), false);
            uint32 const type = path.GetPathType();
            TC_LOG_INFO("bots", "Bot '{}' archaeology: walking to site {} target ({:.0f},{:.0f}) {:.0f} yd away (best {:.0f}), pos ({:.0f},{:.0f},z {:.0f}), path {} type 0x{:x} points {}, no progress for {} s",
                bot->GetName(), bestSite, bestX, bestY, bestDist, state.WalkBestDist, bot->GetPositionX(), bot->GetPositionY(),
                bot->GetPositionZ(), found ? "found" : "FAILED", type, path.GetPath().size(), (now - state.WalkProgressMs) / IN_MILLISECONDS);
        }
        if (giveUpSec && now - state.WalkProgressMs >= giveUpSec * IN_MILLISECONDS)
        {
            uint32 const cooldownMinutes = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Archaeology.SiteBlacklistMinutes", 30, true)));
            TC_LOG_INFO("bots", "Bot '{}' archaeology: site {} unreachable (closest {:.0f} yd, now {:.0f} yd, no {:.0f} yd of progress in {} s at pos ({:.0f},{:.0f},z {:.0f})); skipping it for {} min",
                bot->GetName(), bestSite, state.WalkBestDist, bestDist, WALK_PROGRESS_YD, giveUpSec,
                bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), cooldownMinutes);
            if (cooldownMinutes)
                state.SiteBlacklistUntilMs[bestSite] = (now + cooldownMinutes * MINUTE * IN_MILLISECONDS) | 1;
            state.LogSiteId = 0;
            state.Surveys = 0;
            state.WalkProgressMs = 0;
            state.WalkLogMs = 0;
            bot->GetMotionMaster()->Clear();
            bot->StopMoving();
            return;
        }
        WalkTo(bot, bestX, bestY);
        return;
    }
    state.WalkProgressMs = 0;
    state.WalkLogMs = 0;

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
        {
            Gate("waiting on a re-survey step");
            return;
        }
    }

    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    bot->GetMotionMaster()->Clear();
    bot->StopMoving();
    SpellCastResult const result = bot->CastSpell(bot, ArchaeologyMgr::ARCHAEOLOGY_SURVEY_SPELL);
    ++state.Surveys;
    TC_LOG_INFO("bots", "Bot '{}' archaeology: survey #{} in site {} at ({:.0f}, {:.0f}), cast result {}",
        bot->GetName(), state.Surveys, bestSite, bot->GetPositionX(), bot->GetPositionY(), uint32(result));
    state.CastWaitUntilMs = now + CAST_WAIT_MS;
}
