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

#include "BotPatrolOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonRoute.h"
#include "BotInstanceController.h"
#include "Cell.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>

namespace
{
    using namespace BotDungeonDetail;

    /// The hold spot's draw test: the patrols looked for round the midpoint of the tank and the head (their path within
    /// this much more than their aggro reach of it), and the step along the head-to-spot line.
    constexpr float HOLD_DRAW_PATROL_SEARCH_YD = 40.0f;
    constexpr float HOLD_DRAW_STEP_YD = 3.0f;
    /// `StandSpot`: a member moves beside the tank when a patrol's walk reaches its point within the horizon (with the extra
    /// reach), at the offset from the tank; the spot holds that long, and a member's point is tested that often.
    constexpr uint32 STAND_HORIZON_MS = 15000;
    constexpr float STAND_EXTRA_YD = 3.0f;
    constexpr float STAND_OFFSET_YD = 3.0f;
    constexpr uint32 STAND_HOLD_MS = 6000;
    constexpr uint32 STAND_TEST_MS = 1000;
}

std::vector<PatrolJoin> BotPatrolOrders::Reaching(Player* bot, float x, float y, float z, float extraYd,
    std::function<bool(Creature const*)> const& skip)
{
    std::vector<PatrolJoin> out;
    if (!bot || !bot->GetMap())
        return out;
    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && IsFightableHostile(Bot, creature) && !creature->IsInCombat()
                && creature->HasReactState(REACT_AGGRESSIVE) && PatrolPathOf(creature);
        }
    } check{ bot };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, BOT_DUNGEON_ROAM_SEARCH_YARDS);
    for (Unit* const unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (skip && skip(creature))
            continue;
        RoamThreat threat;
        if (!RoamThreatOf(bot, creature, x, y, z, extraYd, threat) || !threat.Reaches || !threat.PathId)
            continue;
        PatrolCourse course;
        std::vector<RoamSpot> const spots{ RoamSpot{ x, y, z, extraYd } };
        if (!PatrolCourseOf(creature, threat.PathId, creature->GetAttackDistance(bot), spots, course))
            continue;
        out.push_back({ creature, course.NowMargin <= 0.0f ? 0u : course.ReturnMs, threat.Distance });
    }
    return out;
}

std::vector<PatrolJoin> BotPatrolOrders::DrawPatrols(Player* bot, BotDungeonMgr::Run const& run, Creature* head)
{
    if (!head)
        return {};
    float const midX = (head->GetPositionX() + bot->GetPositionX()) * 0.5f;
    float const midY = (head->GetPositionY() + bot->GetPositionY()) * 0.5f;
    return Reaching(bot, midX, midY, head->GetPositionZ(), HOLD_DRAW_PATROL_SEARCH_YD,
        [&run](Creature const* creature)
        {
            return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
        });
}

Creature* BotPatrolOrders::DrawCrossedBy(Player* bot, Creature* head, std::vector<PatrolJoin> const& patrols,
    std::array<float, 3> const& spot)
{
    if (!head || patrols.empty())
        return nullptr;
    float const len = head->GetExactDist2d(spot[0], spot[1]);
    uint32 const steps = std::max<uint32>(1, uint32(len / HOLD_DRAW_STEP_YD));
    for (uint32 k = 0; k <= steps; ++k)
    {
        float const t = float(k) / float(steps);
        float const x = head->GetPositionX() + t * (spot[0] - head->GetPositionX());
        float const y = head->GetPositionY() + t * (spot[1] - head->GetPositionY());
        float const z = head->GetPositionZ() + t * (spot[2] - head->GetPositionZ());
        for (PatrolJoin const& join : patrols)
        {
            RoamThreat threat;
            if (RoamThreatOf(bot, join.Patrol, x, y, z, 0.0f, threat) && threat.Reaches)
                return join.Patrol;
        }
    }
    return nullptr;
}

std::vector<PatrolJoin> BotPatrolOrders::Joiners(Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack,
    double fightSec)
{
    std::vector<PatrolJoin> out;
    if (pack.empty())
        return out;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    for (Creature const* const creature : pack)
    {
        x += creature->GetPositionX() / float(pack.size());
        y += creature->GetPositionY() / float(pack.size());
        z += creature->GetPositionZ() / float(pack.size());
    }
    BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
    std::vector<PatrolJoin> const reaching = Reaching(tank, x, y, z, BOT_DUNGEON_PARTY_SPREAD_YD,
        [&](Creature const* creature)
        {
            return std::find(pack.begin(), pack.end(), creature) != pack.end()
                || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
                || (route && route->PullOfSpawn(creature->GetSpawnId()));
        });
    for (PatrolJoin const& join : reaching)
        if (fightSec < 0.0 || double(join.ReturnMs) < fightSec * 1000.0)
            out.push_back(join);
    return out;
}

bool BotPatrolOrders::StandSpot(Player* member, float& x, float& y, float& z)
{
    if (!member || !member->IsAlive() || !member->IsInCombat() || !member->GetMap() || !member->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member() || !entry)
        return false;
    BotDungeonMgr::Run& run = *entry;
    if (run.Wipe || run.Ending || run.MapId != member->GetMapId() || run.Tank == member->GetGUID())
        return false;
    Player* const tank = ObjectAccessor::GetPlayer(*member, run.Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != member->GetMap())
        return false;

    uint32 const now = getMSTime();
    Stand& stand = entry.Controller()->PatrolState().Stands[run.Group][member->GetGUID()];
    if (stand.UntilMs && int32(stand.UntilMs - now) > 0 && member->GetExactDist2d(stand.X, stand.Y) > 1.0f)
    {
        x = stand.X;
        y = stand.Y;
        z = stand.Z;
        return true;
    }
    if (stand.TestedMs && getMSTimeDiff(stand.TestedMs, now) < STAND_TEST_MS)
        return false;
    stand.TestedMs = now ? now : 1;
    stand.UntilMs = 0;

    // A patrol walks in soon when its path reaches the point (with the member's own spread) and its walk until it is in
    // reach is inside the horizon.
    auto const threat = [&](float px, float py, float pz) -> PatrolJoin const*
    {
        static thread_local std::vector<PatrolJoin> joins;
        joins = Reaching(member, px, py, pz, STAND_EXTRA_YD, nullptr);
        for (PatrolJoin const& join : joins)
            if (join.ReturnMs <= STAND_HORIZON_MS)
                return &join;
        return nullptr;
    };
    PatrolJoin const* const here = threat(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());
    if (!here)
        return false;
    Creature* const patrol = here->Patrol;
    uint32 const returnMs = here->ReturnMs;

    // The member's slot round the tank (its bearing in the party), else the tank's own point.
    uint32 slot = 0;
    if (Group* const group = member->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            if (reference.GetSource() == member)
                break;
            ++slot;
        }
    Map* const map = member->GetMap();
    float const a = float(slot) * 2.0f * float(M_PI) / 5.0f;
    std::array<std::array<float, 3>, 2> candidates{};
    candidates[0] = { tank->GetPositionX() + std::cos(a) * STAND_OFFSET_YD,
        tank->GetPositionY() + std::sin(a) * STAND_OFFSET_YD, tank->GetPositionZ() };
    candidates[0][2] = map->GetHeight(member->GetPhaseShift(), candidates[0][0], candidates[0][1], tank->GetPositionZ() + 4.0f, true, 10.0f);
    candidates[1] = { tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ() };
    bool found = false;
    for (std::array<float, 3> const& c : candidates)
    {
        if (!std::isfinite(c[2]) || c[2] <= INVALID_HEIGHT || std::fabs(c[2] - tank->GetPositionZ()) > 3.0f)
            continue;
        if (threat(c[0], c[1], c[2]))
            continue;
        stand.X = c[0];
        stand.Y = c[1];
        stand.Z = c[2];
        found = true;
        break;
    }
    RunRow("pull", "patrol_stand", member, run.Group, run.InstanceId).Str("result", found ? "moved" : "no_spot")
        .UInt("entry", patrol->GetEntry()).UInt("spawn_id", uint32(patrol->GetSpawnId())).UInt("return_ms", returnMs)
        .Real("patrol_yd", member->GetExactDist2d(patrol)).Real("tank_yd", member->GetExactDist2d(tank))
        .Real("x", found ? stand.X : 0.0f).Real("y", found ? stand.Y : 0.0f).Emit();
    if (!found)
        return false;
    stand.UntilMs = now + STAND_HOLD_MS;
    x = stand.X;
    y = stand.Y;
    z = stand.Z;
    return true;
}
