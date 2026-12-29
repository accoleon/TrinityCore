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
// BotQuestMgr: the walk to a point - guide walk rows into and out of a place, the move itself and its watch.

#include "BotGuideCondition.h"
#include "GitRevision.h"
#include "GridNotifiersImpl.h"
#include "BotQuestMgr.h"
#include "Creature.h"
#include "CellImpl.h"
#include "CriteriaHandler.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "MoveSplineInit.h"
#include "PhasingHandler.h"
#include "PreyHuntMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

namespace
{
    char const* const STOP_WALK_OSCILLATION = "walk_oscillation";
    /// A step's quest walk that flips back to its previous target this many times, over at least this long, is two
    /// targets of the step pulling the bot back and forth: the step fails instead of walking between them for its
    /// whole travel budget.
    constexpr uint32 QUEST_WALK_FLIP_FAIL_COUNT = 20;
    constexpr uint32 QUEST_WALK_FLIP_FAIL_MS = 30000;   // inside ROUTED_WALK_STALL_MS: the fail comes before a stall trip
    /// A step's quest walk BotSteer accepts no leg for (Travel.steer.blocked) on every call for this long does not move the
    /// bot at all: it is handed to the routed stall handling then, without waiting out ROUTED_WALK_STALL_MS.
    constexpr uint32 QUEST_WALK_BLOCKED_FIRE_MS = 10000;
}

void BotQuestMgr::MoveTo(Player* bot, State& state, float x, float y, float z)
{
    MoveToArriving(bot, state, x, y, z, BOT_ARRIVE_RANGE);
}

bool BotQuestMgr::HoldForLanding(Player* bot, State& state)
{
    if (!BotTravelMgr::InAir(bot))
        return false;
    if (bot->IsFlying() && !bot->IsInFlight() && bot->movespline->Finalized())
    {
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ() + 0.5f, true, 200.0f);
        if (ground > INVALID_HEIGHT)
        {
            // Landed: a flight that ended on the ground leaves MOVEMENTFLAG_FLYING set, and nothing else clears it.
            if (std::fabs(bot->GetPositionZ() - ground) <= 0.5f)
            {
                bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
                BotEvent("Travel", "executor", "landed_flag_cleared").Bot(bot).Real("x", bot->GetPositionX())
                    .Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Real("ground_z", ground).Emit();
                return false;
            }
            // A flight stopped short of its goal, over the edge of the goal's floor, lands on that floor: no walk leads back
            // up to it from the ground below. Where no air leg gets there, the bot lands under itself.
            constexpr float OTHER_LEVEL_YD = 10.0f;
            constexpr float GOAL_NEAR_YD = 100.0f;
            float const gx = state.MoveX, gy = state.MoveY, gz = state.MoveZ;
            if ((gx != 0.0f || gy != 0.0f) && std::fabs(gz - ground) > OTHER_LEVEL_YD && bot->GetExactDist2d(gx, gy) <= GOAL_NEAR_YD)
            {
                PathGenerator path(bot);
                path.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), ground, gx, gy, gz, false);
                if (path.GetPathType() != PATHFIND_NORMAL
                    && MoveToArriving(bot, state, gx, gy, gz, BOT_ARRIVE_RANGE, /*allowFly*/ false, "land_goal") == BotMoveOutcome::Walking)
                    return true;
            }
            MoveToArriving(bot, state, bot->GetPositionX(), bot->GetPositionY(), ground, BOT_ARRIVE_RANGE, /*allowFly*/ false, "land");
        }
    }
    return true;
}

bool BotQuestMgr::RewindToWalkInChain(Player* bot, State& state, BotGuideStep const& step)
{
    // A step on another map whose way in is the guide's own `|walk` chain just before it (Westfall order 71, the
    // Defias Hideout's building, cellar hole and mine tunnel down to Deadmines trigger 78, then order 72 inside map 36).
    // A bot outside that map and away from the chain (back from a graveyard or a hearth) walks the chain again from its
    // first row: the router's own way there is the portal edge's source, a point with no z under the hill over the mine,
    // where a flight lands on the hill and no walk leads down. A bot at the chain (within CHAIN_NEAR_YD of a row and
    // indoors: the building, the tunnel, the portal cave) goes on with the step's own travel.
    constexpr uint32 GAP_ROWS = 3;              // non-`|walk` rows between the chain's last row and the step
    constexpr uint32 CHAIN_ROWS = 40;
    constexpr float CHAIN_NEAR_YD = 60.0f;
    constexpr float WALK_CHAIN_RECHECK_YD = 30.0f;  // a bot this far from its last check's place is checked again
    constexpr uint32 MAX_REWINDS = 3;           // rewinds to one chain start before the bot reaches the step's map
    if (!state.Route || !step.HasMapId || state.Step == 0)
        return false;
    if (step.MapId == bot->GetMapId())
    {
        if (bot->GetMapId() != state.WalkChainRewindMap)
            state.WalkChainRewinds = 0;         // off the chain's map: the chain led in, a later way back starts a new count
        return false;
    }
    if (!bot->IsAlive() || bot->GetVehicle() || bot->GetTransport() || bot->IsBeingTeleported())
        return false;
    // Once per step, map and place: a bot moved WALK_CHAIN_RECHECK_YD since (a graveyard, a hearth, a GM stage on the same
    // step) is asked again, so a death in the tunnel does not send it back by the portal edge's source.
    if (state.WalkChainCheckedRoute == state.Route && state.WalkChainCheckedStep == state.Step
        && state.WalkChainCheckedMap == bot->GetMapId()
        && bot->GetExactDist2d(state.WalkChainCheckedX, state.WalkChainCheckedY) < WALK_CHAIN_RECHECK_YD)
        return false;
    state.WalkChainCheckedRoute = state.Route;
    state.WalkChainCheckedStep = state.Step;
    state.WalkChainCheckedMap = bot->GetMapId();
    state.WalkChainCheckedX = bot->GetPositionX();
    state.WalkChainCheckedY = bot->GetPositionY();
    uint32 i = state.Step;
    uint32 gap = 0;
    while (i > 0 && !state.Route->Steps[i - 1].ForceWalk && gap < GAP_ROWS)
    {
        --i;
        ++gap;
    }
    if (i == 0 || !state.Route->Steps[i - 1].ForceWalk)
        return false;
    uint32 const chainEnd = i;
    while (i > 0 && state.Route->Steps[i - 1].ForceWalk && chainEnd - (i - 1) <= CHAIN_ROWS)
        --i;
    uint32 const chainStart = i;
    // The chain walks in on the bot's map: a bot inside the step's instance on a later step is not sent back out.
    BotGuideStep const& first = state.Route->Steps[chainStart];
    if (!first.HasMapId || first.MapId != bot->GetMapId())
        return false;
    float nearest = std::numeric_limits<float>::infinity();
    for (uint32 r = chainStart; r < state.Step; ++r)
    {
        BotGuideStep const& row = state.Route->Steps[r];
        if (!row.HasCoordinate())
            continue;
        if (row.HasMapId && row.MapId != bot->GetMapId())
            continue;
        if (!row.HasMapId && r < chainEnd)
            return false;                       // a chain row the bot's map cannot place
        float x, y, z;
        if (!sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
            continue;
        nearest = std::min(nearest, bot->GetExactDist2d(x, y));
    }
    // At the chain: near a row and under its cover (the building, the tunnel, the portal cave). The ground over the tunnel
    // is near its rows too, but the chain is walked into from its first row.
    bool const underCover = BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
        bot->GetPositionZ());
    if (!std::isfinite(nearest) || (nearest <= CHAIN_NEAR_YD && underCover))
        return false;
    // A chain the bot never gets through (a cover test that fails on its last rows) is not walked again without end.
    if (state.WalkChainRewindRoute != state.Route || state.WalkChainRewindStart != chainStart)
    {
        state.WalkChainRewindRoute = state.Route;
        state.WalkChainRewindStart = chainStart;
        state.WalkChainRewindMap = first.MapId;
        state.WalkChainRewinds = 0;
    }
    if (state.WalkChainRewinds >= MAX_REWINDS)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "walk_in_chain_cap").UInt("to_step", chainStart)
            .UInt("rewinds", state.WalkChainRewinds).Real("nearest_row_yd", nearest).Bool("under_cover", underCover).Emit();
        return false;
    }
    ++state.WalkChainRewinds;
    uint32 const from = state.Step;
    state.Step = chainStart;
    state.EvWhy = "rewind";
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;
    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "walk_in_chain").UInt("to_step", state.Step)
        .UInt("from_step", from).UInt("from_order", step.Order).UInt("step_map", step.MapId).UInt("chain_rows", chainEnd - chainStart)
        .Real("nearest_row_yd", nearest).Bool("under_cover", underCover).UInt("rewinds", state.WalkChainRewinds).Emit();
    return true;
}

bool BotQuestMgr::WalkInFirst(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 WALK_IN_CHECK_MS = 1000;
    constexpr uint32 WALK_IN_ROWS = 8;          // the `|walk` row is this close before the step
    constexpr float WALK_IN_KEEP_YD = 40.0f;    // a bot that passed the row stays passed this close to it
    constexpr uint32 WALK_IN_MAX_BEGINS = 3;    // a walk-in that never holds is begun this often per step
    constexpr float WALK_IN_FLY_YD = 250.0f;    // a walk-in farther than this from its row rides and flies
    constexpr float WALK_IN_LAST_YD = 80.0f;    // the flight lands this far short of the row
    constexpr uint32 WALK_IN_MOUNT_RETRY_MS = 10000;
    // A `|walk` row leads to the row's point: an accept row sent on to its starter's spawn is not walked back in to it.
    if (!state.Route || step.ForceWalk || !step.HasCoordinate() || step.InstanceMap || bot->GetVehicle() || bot->GetTransport()
        || !bot->IsAlive() || (step.Action == BotGuideAction::Accept && AcceptStarterSpawnHolds(bot, state)))
        return false;
    uint32 const now = getMSTime();
    if (state.WalkInRoute != state.Route || state.WalkInStep != state.Step)
    {
        state.WalkInRoute = state.Route;
        state.WalkInStep = state.Step;
        state.WalkInRow = -1;
        state.WalkInIndoor = false;
        state.WalkInActive = false;
        state.WalkInPassed = false;
        state.WalkInCheckMs = 0;
        state.WalkInBegins = 0;
        for (uint32 i = state.Step; i-- > 0 && state.Step - i <= WALK_IN_ROWS;)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (!row.ForceWalk)
            {
                // A row with its own point away from the step's point is another destination: the `|walk` row before
                // it leads there, not into this step.
                float sx, sy, sz, rx, ry, rz;
                if (row.HasCoordinate() && row.HasMapId && step.HasMapId && row.MapId == step.MapId
                    && sBotGuideMgr->ResolveCoordinate(bot, step, sx, sy, sz) && sBotGuideMgr->ResolveCoordinate(bot, row, rx, ry, rz)
                    && std::hypot(rx - sx, ry - sy) > std::max(BOT_ARRIVE_RANGE, step.ArriveRadius))
                    break;
                continue;
            }
            // A `|walk` row leading out of a building (WalkRowLeadsOut) is no way in: the step after it is
            // outside, its point only the door's (a `talk` row whose location the compiler inherited from the row).
            if (WalkRowLeadsOut(bot, state, i))
            {
                GuideEv("step", "walk_in", bot, state).Str("phase", "walk_out_row").UInt("row", i)
                    .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
                break;
            }
            float x, y, z, fx, fy, fz;
            if (!row.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                || !sBotGuideMgr->ResolveCoordinate(bot, row, fx, fy, fz))
                break;
            state.WalkInRow = int32(i);
            state.WalkInIndoor = BotSteer::IndoorColumn(bot->GetMap(), bot->GetPhaseShift(), x, y, z);
            state.WalkInX = fx;
            state.WalkInY = fy;
            state.WalkInZ = fz;
            state.WalkInRadius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
            break;
        }
    }
    if (state.WalkInRow < 0 || !state.WalkInIndoor)
        return false;

    bool const atRow = bot->GetExactDist2d(state.WalkInX, state.WalkInY) <= state.WalkInRadius
        && BotTravelMgr::OnTargetFloor(bot, state.WalkInX, state.WalkInY, state.WalkInZ);
    if (atRow)
    {
        if (state.WalkInActive)
            GuideEv("step", "walk_in", bot, state).Str("phase", "passed").UInt("row", uint32(state.WalkInRow))
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        state.WalkInActive = false;
        state.WalkInPassed = true;
        return false;
    }
    if (!state.WalkInActive)
    {
        if (state.WalkInCheckMs && getMSTimeDiff(state.WalkInCheckMs, now) < WALK_IN_CHECK_MS)
            return false;
        state.WalkInCheckMs = now;
        if (state.WalkInPassed && bot->GetExactDist2d(state.WalkInX, state.WalkInY) <= WALK_IN_KEEP_YD)
            return false;
        if (BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
            return false;
        if (state.WalkInBegins >= WALK_IN_MAX_BEGINS)
            return false;
        ++state.WalkInBegins;
        state.WalkInActive = true;
        state.WalkInPassed = false;
        GuideEv("step", "walk_in", bot, state).Str("phase", "begin").UInt("row", uint32(state.WalkInRow))
            .Real("row_x", state.WalkInX).Real("row_y", state.WalkInY).Real("row_z", state.WalkInZ)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
    }
    // Far from the row and outdoors (a revive at a graveyard across the zone), the walk-in is the routed walk hop's
    // ride: mount, and fly to WALK_IN_LAST_YD short of the row on the line toward the bot, so the arrival at the row
    // is walked. Combat, cover and a refused mount or flight leave the walk below.
    float const rowYd = bot->GetExactDist2d(state.WalkInX, state.WalkInY);
    if (rowYd > WALK_IN_FLY_YD && !bot->IsInCombat()
        && !BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
    {
        if (!bot->IsMounted() && !bot->HasUnitState(UNIT_STATE_CASTING)
            && (!state.WalkInMountMs || getMSTimeDiff(state.WalkInMountMs, now) >= WALK_IN_MOUNT_RETRY_MS))
        {
            state.WalkInMountMs = now;
            std::string summary;
            bool indoors = false;
            bool const mounted = sBotTravelMgr->TryStartMount(bot, rowYd, summary, &indoors, /*walkBlocked*/ false);
            GuideEv("step", "walk_in", bot, state).Str("phase", "mount").UInt("row", uint32(state.WalkInRow))
                .Bool("mounted", mounted).Str("summary", summary).Real("row_yd", rowYd).Emit();
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            return true;
        if (bot->IsMounted())
        {
            float const lx = state.WalkInX + (bot->GetPositionX() - state.WalkInX) / rowYd * WALK_IN_LAST_YD;
            float const ly = state.WalkInY + (bot->GetPositionY() - state.WalkInY) / rowYd * WALK_IN_LAST_YD;
            float const lz = bot->GetMap()->GetHeight(bot->GetPhaseShift(), lx, ly, state.WalkInZ + 200.0f, true, 600.0f);
            if (lz > INVALID_HEIGHT && sBotTravelMgr->TryFlyTo(bot, lx, ly, lz))
            {
                state.HasMoveTarget = true;
                state.MoveX = state.WalkInX;
                state.MoveY = state.WalkInY;
                state.MoveZ = state.WalkInZ;
                return true;
            }
        }
    }
    MoveToArriving(bot, state, state.WalkInX, state.WalkInY, state.WalkInZ, state.WalkInRadius, /*allowFly*/ true, "walk_in", nullptr,
        BotArriveMetric::Horizontal);
    return true;
}

bool BotQuestMgr::ForceWalkLeadsIn(Player* bot, State const& state, uint32 index, uint32 lastQuest) const
{
    constexpr uint32 LEAD_ROWS = 8;
    // A chain of `|walk` rows is one way: a row leads in when the work after the whole chain needs doing,
    // not only when the work comes before the chain's next `|walk` row. The walk out of the Deadmines' mine (Westfall
    // orders 74-76, 18 rows, 26320's `|c` rows satisfied by the vision) was skipped to its last row once 79620 credited
    // the quest, and the trip from the portal cave to that row had no way up (island recovery by hearth).
    constexpr uint32 CHAIN_ROWS = 40;
    uint32 const size = uint32(state.Route->Steps.size());
    uint32 const limit = std::min<uint32>(index + 1 + CHAIN_ROWS, size);
    uint32 rowsAfterChain = 0;
    for (uint32 i = index + 1; i < limit; ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.ForceWalk)
        {
            rowsAfterChain = 0;         // the chain goes on
            continue;
        }
        if (++rowsAfterChain > LEAD_ROWS)
            break;
        // A row whose `|only if` excludes this bot is no work after the walk (the intro skip's
        // `accept 78529 |only if not completedq(83621)` after the Dalaran introduction's last `|walk`).
        if (row.HasOnly && !EvaluateBotGuideRole(bot, row, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr))
            continue;
        uint32 const quest = row.QuestId ? row.QuestId : lastQuest;
        if (!quest || !IsStepSatisfied(bot, row, quest))
            return true;
    }
    return false;
}

bool BotQuestMgr::WalkRowLeadsOut(Player* bot, State& state, uint32 index)
{
    // Judged once per (route, row) for the bot's map.
    constexpr uint32 WALK_OUT_ROWS = 4;         // rows searched each side of the `|walk` row for the two points
    if (!state.Route || index >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[index];
    if (!row.ForceWalk || !row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId())
        return false;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const radius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
    if (state.WalkOutRoute != state.Route || state.WalkOutRow != int32(index))
    {
        state.WalkOutRoute = state.Route;
        state.WalkOutRow = int32(index);
        state.WalkOutLeadsOut = false;
        state.WalkOutKeptLogged = false;
        state.WalkOutPrev = state.WalkOutNext = -1;
        state.WalkOutPrevIndoor = state.WalkOutNextIndoor = false;
        // A point's column from its highest surface down: a tower's top floor, its inner floors and the terrain under
        // them are one column, whatever floor the bot would be routed to.
        auto const indoorColumn = [&](BotGuideStep const& r)
        {
            float const ground = map->GetHeight(ps, r.WorldX, r.WorldY, MAX_HEIGHT);
            float const base = ground > INVALID_HEIGHT ? ground : bot->GetPositionZ();
            float const top = map->GetHeight(ps, r.WorldX, r.WorldY, base + 150.0f, true, 300.0f);
            return BotSteer::IndoorColumn(map, ps, r.WorldX, r.WorldY, top > INVALID_HEIGHT ? top : base);
        };
        // A row at the `|walk` row's own point (a location the compiler inherited from it) tells nothing about the way.
        auto const usable = [&](BotGuideStep const& r)
        {
            return r.HasCoordinate() && r.HasMapId && r.MapId == row.MapId
                && std::hypot(r.WorldX - row.WorldX, r.WorldY - row.WorldY) > radius;
        };
        for (uint32 i = index; i-- > 0 && index - i <= WALK_OUT_ROWS;)
            if (usable(state.Route->Steps[i]))
            {
                state.WalkOutPrev = int32(i);
                break;
            }
        for (uint32 i = index + 1, seen = 0; i < state.Route->Steps.size() && seen < WALK_OUT_ROWS; ++i)
        {
            BotGuideStep const& r = state.Route->Steps[i];
            if (r.ForceWalk)
                continue;
            ++seen;
            if (usable(r))
            {
                state.WalkOutNext = int32(i);
                break;
            }
        }
        if (state.WalkOutPrev >= 0 && state.WalkOutNext >= 0)
        {
            state.WalkOutPrevIndoor = indoorColumn(state.Route->Steps[state.WalkOutPrev]);
            state.WalkOutNextIndoor = indoorColumn(state.Route->Steps[state.WalkOutNext]);
            state.WalkOutLeadsOut = state.WalkOutPrevIndoor && !state.WalkOutNextIndoor;
        }
    }
    return state.WalkOutLeadsOut;
}

bool BotQuestMgr::PassWalkOutRow(Player* bot, State& state, uint32 index)
{
    // Westfall order 55 `Leave the tower |goto 69.96,74.06 < 10 |walk` (Mortwake's Tower's door): the walk out
    // of the tower is kept while the turn-in after it needs doing (ForceWalkLeadsIn) and is walked on foot (MoveToArriving:
    // no flight on a `|walk` row). A bot already outdoors (back from a graveyard, a relog, a recovery) walked to the door
    // through the Moonbrook Mercenaries' camp in front of it and died there. A bot out of the building has nothing to
    // walk out of: the row is passed. A row leading in, and a bot under cover, keep the walk.
    if (!state.Route || index >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[index];
    if (!row.ForceWalk || !row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId())
        return false;
    if (!bot->IsAlive() || bot->GetVehicle() || bot->GetTransport() || bot->IsBeingTeleported())
        return false;
    if (!WalkRowLeadsOut(bot, state, index))
        return false;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const radius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
    float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
    bool const indoors = BotSteer::IndoorsAt(map, ps, bx, by, bz);
    bool const inColumn = !indoors && BotSteer::IndoorColumn(map, ps, bx, by, bz);
    auto const fill = [&](BotEvent& ev)
    {
        ev.UInt("row", index).UInt("step_id", row.StepId).Real("row_x", row.WorldX).Real("row_y", row.WorldY).Real("radius", radius)
            .Int("prev_row", state.WalkOutPrev).Bool("prev_indoor_column", state.WalkOutPrevIndoor)
            .Int("next_row", state.WalkOutNext).Bool("next_indoor_column", state.WalkOutNextIndoor)
            .Real("x", bx).Real("y", by).Real("z", bz).Bool("bot_indoors", indoors).Bool("bot_indoor_column", inColumn)
            .Real("row_dist", bot->GetExactDist2d(row.WorldX, row.WorldY));
    };
    if (indoors || inColumn)
    {
        if (!state.WalkOutKeptLogged)
        {
            state.WalkOutKeptLogged = true;
            BotEvent ev = GuideEv("step", "walk_out", bot, state);
            ev.Str("phase", "kept");
            fill(ev);
            ev.Emit();
        }
        return false;
    }
    BotEvent ev = GuideEv("step", "walk_out", bot, state);
    ev.Str("phase", "passed");
    fill(ev);
    ev.Emit();
    return true;
}

int32 BotQuestMgr::WalkOutPointRow(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 WALK_OUT_ROWS = 4;
    if (step.Action != BotGuideAction::Talk || step.QuestId || !step.HasCoordinate() || !state.Route)
        return -1;
    for (uint32 i = state.Step; i-- > 0 && state.Step - i <= WALK_OUT_ROWS;)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (!row.ForceWalk)
            continue;
        float const radius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
        if (std::hypot(step.WorldX - row.WorldX, step.WorldY - row.WorldY) <= radius && WalkRowLeadsOut(bot, state, i))
            return int32(i);
        return -1;
    }
    return -1;
}

bool BotQuestMgr::WalkRowFlyClamp(Player* bot, State const& state, float& x, float& y, float& z)
{
    // A `|walk` or `|notravel` row's trip flies while the bot is farther than WALK_ROW_FLY_YD (horizontal) from the row's point and
    // stands outdoors; the flight target is kept WALK_ROW_LAST_YD from the point, on the line toward the bot, so the
    // last stretch (and the arrival) is walked. A bot inside the radius, or under cover, walks all of it.
    constexpr float WALK_ROW_FLY_YD = 250.0f;
    constexpr float WALK_ROW_LAST_YD = 80.0f;
    constexpr float CAVE_ROOF_ABOVE_YD = 30.0f;
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[state.Step];
    if ((!row.ForceWalk && !row.NoTravel) || !row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId())
        return false;
    float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
    float const away = std::hypot(bx - row.WorldX, by - row.WorldY);
    if (away <= WALK_ROW_FLY_YD)
        return false;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    if (BotSteer::IndoorsAt(map, ps, bx, by, bz) || BotSteer::IndoorColumn(map, ps, bx, by, bz))
        return false;
    // A target already farther from the point than the walked stretch is flown to as given.
    if (std::hypot(x - row.WorldX, y - row.WorldY) >= WALK_ROW_LAST_YD)
        return true;
    float const lx = row.WorldX + (bx - row.WorldX) / away * WALK_ROW_LAST_YD;
    float const ly = row.WorldY + (by - row.WorldY) / away * WALK_ROW_LAST_YD;
    float const lz = map->GetHeight(ps, lx, ly, bz + 200.0f, true, 600.0f);
    if (lz <= INVALID_HEIGHT)
        return false;
    // The ground that far above a `|notravel` row's target is the roof of its cave, which no walk leaves for the inside.
    if (row.NoTravel && lz - z > CAVE_ROOF_ABOVE_YD)
        return false;
    x = lx;
    y = ly;
    z = lz;
    return true;
}

namespace
{
    /// The landing beside the step's NPC is this much inside BOT_INTERACT_RANGE.
    constexpr float INTERACT_LAND_MARGIN_YD = 0.5f;
}

float BotQuestMgr::GroundAirPoint(Player* bot, State& state, float x, float y, float z, char const* caller)
{
    // A point hanging in the air over the floor under it (a flying creature's position) is no walk or flight goal: the
    // bot goes to that floor and acts from there. For a bot standing near the point, a floor far below its own level (the
    // ground under a ledge the point hangs past) is not one either: the bot keeps its level, under the point where that
    // level reaches it, else at its own height. A floor above the bot, and any floor for a bot in the air, whose height is
    // no level, stays the goal. A point in water keeps its depth.
    constexpr float AIR_POINT_ABOVE_FLOOR_YD = 10.0f;
    constexpr float AIR_POINT_OWN_LEVEL_YD = 100.0f;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const groundZ = map->GetHeight(ps, x, y, z + 0.5f, true, 400.0f);
    if (groundZ <= INVALID_HEIGHT || z - groundZ <= AIR_POINT_ABOVE_FLOOR_YD
        || (map->GetLiquidStatus(ps, x, y, z, {}, nullptr, bot->GetCollisionHeight()) & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)))
        return z;

    float const botZ = bot->GetPositionZ();
    float floorZ = groundZ;
    char const* floorKind = "under_point";
    if (botZ - groundZ > AIR_POINT_ABOVE_FLOOR_YD && !BotTravelMgr::InAir(bot) && bot->GetExactDist2d(x, y) <= AIR_POINT_OWN_LEVEL_YD)
    {
        float const level = map->GetHeight(ps, x, y, botZ + AIR_POINT_ABOVE_FLOOR_YD, true, 2.0f * AIR_POINT_ABOVE_FLOOR_YD);
        bool const onLevel = level > INVALID_HEIGHT && std::fabs(level - botZ) <= AIR_POINT_ABOVE_FLOOR_YD;
        floorZ = onLevel ? level : botZ;
        floorKind = onLevel ? "bot_level" : "bot_height";
    }
    if (std::fabs(state.AirFlooredX - x) > 1.0f || std::fabs(state.AirFlooredY - y) > 1.0f
        || std::fabs(state.AirFlooredZ - floorZ) > 1.0f)
    {
        state.AirFlooredX = x;
        state.AirFlooredY = y;
        state.AirFlooredZ = floorZ;
        BotEvent("Travel", "steer", "air_point_floored").Bot(bot).Str("caller", caller ? caller : "")
            .Real("x", x).Real("y", y).Real("z", z).Real("ground_z", groundZ).Real("floor_z", floorZ).Str("floor", floorKind)
            .Real("bot_z", botZ).Emit();
    }
    return floorZ;
}

BotMoveOutcome BotQuestMgr::MoveToArriving(Player* bot, State& state, float x, float y, float z, float arrivalRange, bool allowFly,
    char const* caller, BotSteer::Issue* issue, BotArriveMetric metric)
{
    z = GroundAirPoint(bot, state, x, y, z, caller);

    // Horizontal is BotTravelMgr::HorizontalDistance, the measure the travel code tests its own radii with.
    float const distance = metric == BotArriveMetric::Horizontal
        ? BotTravelMgr::HorizontalDistance(bot, Position(x, y, z))
        : bot->GetDistance(x, y, z);
    // A horizontal arrival also needs the bot on the target's floor (BotTravelMgr::OnTargetFloor).
    // Either metric arrives on the ground only (OnTargetFloor answers false in the air).
    if (distance <= arrivalRange && (metric != BotArriveMetric::Horizontal || BotTravelMgr::OnTargetFloor(bot, x, y, z))
        && !BotTravelMgr::InAir(bot))
    {
        sBotTravelMgr->NoteArrival(bot);
        return BotMoveOutcome::Arrived;
    }

    // A mounted bot with a flying capability takes the air leg - unless the step is
    // `|notravel` (a goal inside a cave floor is walked in from its mouth)
    // or `|walk` - the step's own trip is walked too ('Enter the building |walk': a flight to its doorway landed
    // on the roof above it) - except while the bot is far from the row's point and outdoors: that stretch is flown and
    // lands WALK_ROW_LAST_YD short of the point, so the arrival at the point is on foot (WalkRowFlyClamp).
    // The walk-in-first leg to such a row runs under a later step and may still fly.
    BotGuideStep const* const current = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    // A flight leg already in the air (the walk watchdog's stuck recovery on such a row) is flown on, not walked under.
    bool const rowNoTravel = current && RowNoTravel(bot, state, *current);
    bool const rowForceWalk = current && RowForceWalk(bot, *current);
    bool const noTravel = current && (rowNoTravel || rowForceWalk) && !BotTravelMgr::OnFlightLeg(bot);
    float flyX = x, flyY = y, flyZ = z;
    bool const farWalkRow = allowFly && current && (rowForceWalk || rowNoTravel) && WalkRowFlyClamp(bot, state, flyX, flyY, flyZ);
    // A talk, accept or turn-in step's NPC: a trip to the step's point may land beside the NPC (TryFlyTo).
    BotFlightInteract interactNpc;
    if (current && !rowNoTravel && !rowForceWalk)
    {
        if (current->Action == BotGuideAction::Talk || current->Action == BotGuideAction::Accept || current->Action == BotGuideAction::TurnIn)
        {
            if (current->NpcId)
                interactNpc.Entries.push_back(current->NpcId);
            else if (current->Action == BotGuideAction::Accept)
                interactNpc.Entries = sBotGuideMgr->GetQuestStarters(current->QuestId);
            else if (current->Action == BotGuideAction::TurnIn)
                for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(current->QuestId))
                    interactNpc.Entries.push_back(entry);
        }
    }
    bool const interactStep = !interactNpc.Entries.empty();
    if (interactStep)
    {
        interactNpc.RangeYd = BOT_INTERACT_RANGE - INTERACT_LAND_MARGIN_YD;
        if (allowFly && sBotTravelMgr->AtInteractLanding(bot, flyX, flyY))
        {
            sBotTravelMgr->NoteArrival(bot);
            return BotMoveOutcome::Arrived;
        }
    }
    if (allowFly && (!noTravel || farWalkRow)
        && sBotTravelMgr->TryFlyTo(bot, flyX, flyY, flyZ, nullptr, interactStep ? &interactNpc : nullptr))
    {
        state.HasMoveTarget = true;
        state.MoveX = x;
        state.MoveY = y;
        state.MoveZ = z;
        return BotMoveOutcome::Flying;
    }

    state.HasMoveTarget = true;
    state.MoveX = x;
    state.MoveY = y;
    state.MoveZ = z;
    // The walk steers within the visible horizon. An in-flight path to the same destination
    // is not reset every tick (BotSteer compares against this target); a horizon leg hands over to the
    // next one when it ends. Arrival stays the range check above.
    // The step's own walk (no trip) has the routed walk hop's progress watchdog, judged after the steer call as
    // the executor's is (the leg it issued, a nav link's or another away leg, is its input). A fire opens a routed trip
    // from here whose first walk hop is already expired, so the stall handling (island search, exit object, island
    // recovery, hop_failed) is the routed one.
    bool const questWalk = !state.Trip.Mode && caller && !strcmp(caller, "quest");
    BotSteer::Issue steer;
    // A flight that starts from an open place the bot walks to first: that walk may lead away from the target.
    BotSteer::Issue* const issued = issue ? issue : &steer;
    float lx = 0.0f, ly = 0.0f, lz = 0.0f;
    bool const toLaunch = allowFly && (!noTravel || farWalkRow) && sBotTravelMgr->LaunchWalk(bot, flyX, flyY, lx, ly, lz);
    bool const walking = toLaunch ? BotSteer::MoveTo(bot, lx, ly, lz, caller, issued) : BotSteer::MoveTo(bot, x, y, z, caller, issued);
    if (toLaunch && issued->Issued)
        issued->AwayLeg = true;
    if (issued->Blocked && toLaunch)
        BotTravelMgr::NoteFlightRefused(bot, flyX, flyY);
    else if (issued->Blocked)
        BotTravelMgr::NoteWalkBlocked(bot, x, y);
    if (questWalk && (issue ? issue->Blocked : steer.Blocked))
        state.QuestWalkRefused = true;
    if (questWalk && WatchQuestWalk(bot, state, x, y, z, issue ? *issue : steer))
        return BotMoveOutcome::Holding;
    return walking ? BotMoveOutcome::Walking : BotMoveOutcome::Holding;
}

bool BotQuestMgr::WatchQuestWalk(Player* bot, State& state, float x, float y, float z, BotSteer::Issue const& steer)
{
    using namespace BotRoutedWalk;
    uint32 const now = getMSTime();
    uint32 const step = state.Step;
    // The routed walk hop's measures (BotTravelMgr::ReadWalkProgress): the 3D distance always, the navmesh path left off
    // the target's floor; `progress` is the one in use, `best` its best, `best_d3`/`best_path` both, `d2` the horizontal
    // distance kept for the readers of these rows.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, x, y, z, now, state.QuestWalkGauge);
    float const d2 = prog.M.D2;
    bool const held = FightHolds(bot) || BotTravelMgr::WaitsOutCast(bot);
    auto emit = [&](char const* change, char const* why)
    {
        BotEvent ev("Travel", "quest_walk", "watchdog");
        ev.Bot(bot).Str("change", change).Str("caller", "quest").UInt("step", step).Real("d2", d2)
            .Real("best", BotTravelMgr::WalkBestInUse(state.QuestWalkGauge, prog))
            .UInt("best_age_ms", now - state.QuestWalkBestMs).Real("x", x).Real("y", y).Real("z", z)
            .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Real("path_left", prog.PathLeft).Str("measure", prog.Kind).Real("progress", prog.Value)
            .Real("best_d3", state.QuestWalkGauge.BestD3).Real("best_path", state.QuestWalkGauge.BestPath);
        if (*why)
            ev.Str("why", why);
        ev.Emit();
    };
    // A new step or another target is a new walk: a target moved more than a few yards, or to another floor
    // (BotTravelMgr::SameTarget).
    bool const fresh = state.QuestWalkStep != step || !state.QuestWalkBest
        || !BotTravelMgr::SameTarget(state.QuestWalkX, state.QuestWalkY, state.QuestWalkZ, x, y, z, 3.0f);
    uint32 const gap = state.QuestWalkTickMs ? now - state.QuestWalkTickMs : 0;
    // A target that changed back to the one before it within the step (A, B, A, ...) is not a new walk: it does not
    // restart the stall clock, and a run of such flips fails the step. A third target, another step or a pause in
    // the walk ends the run.
    bool const retarget = state.QuestWalkStep == step && state.QuestWalkBest
        && !BotTravelMgr::SameTarget(state.QuestWalkX, state.QuestWalkY, state.QuestWalkZ, x, y, z, 3.0f);
    bool const flipBack = retarget && gap <= ROUTED_WALK_GAP_MS && state.QuestWalkHasPrev
        && BotTravelMgr::SameTarget(state.QuestWalkPrevX, state.QuestWalkPrevY, state.QuestWalkPrevZ, x, y, z, 3.0f);
    if (state.QuestWalkStep != step || (retarget && !flipBack) || gap > ROUTED_WALK_GAP_MS)
    {
        state.QuestWalkFlips = 0;
        state.QuestWalkFlipSinceMs = 0;
    }
    if (state.QuestWalkStep != step)
        state.QuestWalkHasPrev = false;
    if (flipBack)
    {
        if (!state.QuestWalkFlipSinceMs)
            state.QuestWalkFlipSinceMs = now;
        ++state.QuestWalkFlips;
    }
    if (retarget)
    {
        state.QuestWalkHasPrev = true;
        state.QuestWalkPrevX = state.QuestWalkX;
        state.QuestWalkPrevY = state.QuestWalkY;
        state.QuestWalkPrevZ = state.QuestWalkZ;
    }
    bool const rebase = !fresh && !held && (state.QuestWalkHeld || gap > ROUTED_WALK_GAP_MS);
    if (rebase)
        emit("rebase", state.QuestWalkHeld ? "hold_ended" : "gap");
    state.QuestWalkTickMs = now;
    state.QuestWalkHeld = held;
    if (fresh)
    {
        state.QuestWalkStep = step;
        state.QuestWalkX = x;
        state.QuestWalkY = y;
        state.QuestWalkZ = z;
        state.QuestWalkAwayLeg = false;
        state.QuestWalkAwaySinceMs = 0;
        if (!flipBack)
            state.QuestWalkEvWatch = 0;
    }
    // The routed walk hop's away-leg rule (UpdateRoutedTrip): a leg that leads away from the target on purpose
    // (a nav link's mouth, the polygon-capped prefix of a way out that winds away) counts the bot moving as progress, and
    // an away leg issued or the first plain leg after one restarts the watchdog, for ROUTED_NAV_LINK_WINDOW_MS from the
    // walk's first away leg.
    bool awayRebase = false;
    if (steer.Issued && (steer.AwayLeg || state.QuestWalkAwayLeg))
    {
        if (!state.QuestWalkAwaySinceMs)
            state.QuestWalkAwaySinceMs = now;
        bool const inWindow = getMSTimeDiff(state.QuestWalkAwaySinceMs, now) <= ROUTED_NAV_LINK_WINDOW_MS;
        awayRebase = inWindow;
        state.QuestWalkAwayLeg = steer.AwayLeg && inWindow;
    }
    if (awayRebase)
        emit("rebase", !steer.AwayLeg ? "nav_link_done" : steer.NavLink ? "nav_link_leg" : "away_leg");
    float const moved = bot->GetExactDist(state.QuestWalkAnchorX, state.QuestWalkAnchorY, state.QuestWalkAnchorZ);
    // Each measure keeps its own best (BotTravelMgr::NoteWalkProgress): the bot stepping onto or off the target's floor
    // neither counts as progress nor resets one.
    bool const restart = fresh || held || rebase || awayRebase || (state.QuestWalkAwayLeg && moved > ROUTED_WALK_PROGRESS_YD);
    // A flip back restarts the measure (the distances are to another target now) but keeps the stall clock.
    bool const flipOnly = flipBack && !held && !rebase && !awayRebase;
    if (restart || (!state.QuestWalkAwayLeg && BotTravelMgr::NoteWalkProgress(state.QuestWalkGauge, prog)))
    {
        if (restart)
            BotTravelMgr::RestartWalkBest(state.QuestWalkGauge, prog);
        state.QuestWalkBest = state.QuestWalkGauge.BestD3;
        if (!flipOnly)
            state.QuestWalkBestMs = now;
        state.QuestWalkAnchorX = bot->GetPositionX();
        state.QuestWalkAnchorY = bot->GetPositionY();
        state.QuestWalkAnchorZ = bot->GetPositionZ();
    }
    if (state.QuestWalkFlips >= QUEST_WALK_FLIP_FAIL_COUNT && now - state.QuestWalkFlipSinceMs >= QUEST_WALK_FLIP_FAIL_MS)
    {
        emit("oscillating", "target_flips");
        std::string const detail = Trinity::StringFormat("the step's walk flipped {} times in {} ms between ({:.1f}, {:.1f}, {:.1f}) and "
            "({:.1f}, {:.1f}, {:.1f}) without arriving", state.QuestWalkFlips, now - state.QuestWalkFlipSinceMs, x, y, z,
            state.QuestWalkPrevX, state.QuestWalkPrevY, state.QuestWalkPrevZ);
        state.QuestWalkFlips = 0;
        state.QuestWalkFlipSinceMs = 0;
        state.QuestWalkHasPrev = false;
        bot->StopMoving();
        state.HasMoveTarget = false;
        FailStep(bot, state, 0, STOP_WALK_OSCILLATION, detail);
        return true;
    }
    // Every call of the walk blocked (no leg accepted) since QuestWalkBlockedSinceMs; a hold, a new walk or a leg ends the run.
    if (!steer.Blocked || held || fresh || rebase)
        state.QuestWalkBlockedSinceMs = 0;
    else if (!state.QuestWalkBlockedSinceMs)
        state.QuestWalkBlockedSinceMs = now ? now : 1;
    bool const blockedStall = state.QuestWalkBlockedSinceMs && now - state.QuestWalkBlockedSinceMs >= QUEST_WALK_BLOCKED_FIRE_MS;
    // A walk that is refused, or has come under its point, ends there when the point is held above the floor
    // (BotTravelMgr::PointHeldAloft): the routed stall handling flies to it at once. Until then the walk goes on, since a
    // target a few yards up may come into the step's own range from below.
    constexpr float QUEST_WALK_UNDER_YD = 1.0f;
    bool const aloft = !held && (steer.Blocked || d2 <= QUEST_WALK_UNDER_YD) && z - bot->GetPositionZ() > BotTravelMgr::FLOOR_YD
        && BotTravelMgr::CanFlyByTravel(bot) && BotTravelMgr::PointHeldAloft(bot, x, y, z);
    if (!blockedStall && !aloft && ((restart && !flipOnly) || now - state.QuestWalkBestMs <= ROUTED_WALK_STALL_MS))
    {
        // The watchdog's own state, written when it changes (the executor's rows): held by combat/a cast, progressing,
        // or 5 s without progress.
        uint8 const watch = held ? 2 : (now - state.QuestWalkBestMs > 5000 ? 3 : 1);
        if (watch != state.QuestWalkEvWatch)
        {
            static char const* const WATCH[] = { "", "progress", "held", "no_progress_5s" };
            emit(WATCH[watch], "");
            state.QuestWalkEvWatch = watch;
        }
        return false;
    }
    emit("fired", aloft ? "aloft" : blockedStall ? "steer_blocked" : "");
    state.QuestWalkBlockedSinceMs = 0;
    // The routed stall handling takes the bot from here: a trip from where it stands to the walk's target.
    BotGuideStep const* gstep = state.Route && step < state.Route->Steps.size() ? &state.Route->Steps[step] : nullptr;
    // The bot stands at the step's own point, on what the routed trip reads as its floor, and only the resolved height keeps
    // the walk from arriving: a trip would close as arrived and the same walk start over. The point takes the bot's height.
    if (gstep && !aloft && d2 <= QUEST_WALK_UNDER_YD && BotTravelMgr::OnTargetFloor(bot, x, y, z)
        && sBotGuideMgr->SettleStepPoint(bot, *gstep, x, y))
    {
        emit("settled", "own_height");
        state.QuestWalkBest = 0.0f;
        state.QuestWalkGauge = BotWalkGauge();
        state.QuestWalkEvWatch = 0;
        state.HasMoveTarget = false;
        return true;
    }
    WorldLocation const dest(bot->GetMapId(), x, y, z);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    state.TravelStartedStep = step;
    state.QuestWalkBest = 0.0f;
    state.QuestWalkGauge = BotWalkGauge();
    state.QuestWalkAwayLeg = false;
    state.QuestWalkAwaySinceMs = 0;
    state.QuestWalkEvWatch = 0;
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartStallTrip(bot, state.Trip, host, dest, gstep ? gstep->LocUiMap : 0u, gstep ? gstep->TravelCfg : std::string(),
        gstep && RowNoTravelTo(bot, state, *gstep, dest), r);
    return true;
}

void BotQuestMgr::WalkToTarget(Player* bot, State& state, float x, float y, float z)
{
    // Already at the point (MoveToArriving's metric and radius): nothing to walk, so the
    // travel clock is not charged - a kill step with no target in reach would otherwise
    // re-walk the point it stands on every tick until the travel budget fails the step.
    // NoteArrival is what MoveToArriving does on arrival, so a flight landing is still recorded.
    if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
    {
        sBotTravelMgr->NoteArrival(bot);
        return;
    }

    // Only a step that interacts with what it walks to has two budgets
    // (StepSplitsTravelBudget); every other walk keeps the single one it had.
    if (state.Route && state.Step < state.Route->Steps.size()
        && StepSplitsTravelBudget(state.Route->Steps[state.Step]))
        BeginTravelPhase(state, getMSTime());

    MoveTo(bot, state, x, y, z);
}

void BotQuestMgr::RideToTarget(Player* bot, State& state, float x, float y, float z)
{
    constexpr uint32 MOUNT_RETRY_MS = 10000;
    uint32 const now = getMSTime();
    if (!bot->IsMounted() && !bot->IsInCombat() && !bot->HasUnitState(UNIT_STATE_CASTING)
        && (!state.HuntMountMs || getMSTimeDiff(state.HuntMountMs, now) >= MOUNT_RETRY_MS))
    {
        state.HuntMountMs = now ? now : 1;
        std::string summary;
        sBotTravelMgr->TryStartMount(bot, bot->GetExactDist2d(x, y), summary);
    }
    // A step taken now would break the mount's cast.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return;
    BeginTravelPhase(state, now);   // the way between far spawns is no time spent at the objective
    WalkToTarget(bot, state, x, y, z);
}
