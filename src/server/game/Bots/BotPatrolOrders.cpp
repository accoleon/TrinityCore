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
#include "BotPatrolRules.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotSteer.h"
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
#include <set>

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
    /// `WalkHolds`: the longest wait for a patrol to pass, how often it is asked, the gap that ends a walk's wait, how far the
    /// last member walks behind the puller
    constexpr uint32 PASS_MAX_MS = 20000;
    constexpr uint32 PASS_ASK_MS = 500;
    constexpr uint32 PASS_GAP_MS = 5000;
    /// (at least and at most), and the yards kept beyond the patrol's aggro reach.
    constexpr float PASS_TAIL_YD = 12.0f;
    constexpr float PASS_TAIL_MAX_YD = 30.0f;
    constexpr float PASS_MARGIN_YD = 3.0f;
    /// `WatchOf`: the seconds of a fight whose length is not known, the bounds of a watch, how far short of its
    /// stand the tank stops once the pack is on it, and how far from the tank the party's area damage
    /// reaches (a creature in melee, a 12 yd radius round it and the patrol's own reach).
    constexpr float WATCH_UNKNOWN_SEC = 60.0f;
    constexpr float WATCH_MIN_SEC = 20.0f;
    constexpr float WATCH_MAX_SEC = 150.0f;
    constexpr float WATCH_SHORT_YD = 12.0f;
    constexpr float WATCH_AREA_YD = 18.0f;
    /// `WatchOf`: a creature whose walk stays within this many yards of where it is counts as standing.
    constexpr float WATCH_ROAM_YD = 10.0f;
    // A gather's walk (`Joiners`): the last member this far behind the tank, a pack's creatures this near each other one point of the way, the
    // slowest pace of a tank that stops at its packs, and the radius within which a woken creature calls its neighbours.
    constexpr float GATHER_TAIL_YD = 45.0f;
    constexpr float GATHER_WAY_STEP_YD = 10.0f;
    constexpr float GATHER_SLOWEST_YD_PER_SEC = 4.0f;
    constexpr float CALL_YD = 10.0f;

    /// The waypoint patrols near \a puller that no pull of its keystone route holds, each with its course.
    template <class Run>
    std::vector<std::pair<Creature*, uint32>> OffRoutePatrols(Player* puller, Run const& run)
    {
        std::vector<std::pair<Creature*, uint32>> out;
        BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
        if (!route || !run.PullRoute.KeyLevel)
            return out;
        for (auto const& [spawnId, creature] : puller->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && !route->Holds(spawnId)
                && creature->HasReactState(REACT_AGGRESSIVE) && IsFightableHostile(puller, creature)
                && puller->GetExactDist2d(creature) <= BOT_DUNGEON_ROAM_SEARCH_YARDS)
                if (uint32 const path = PatrolPathOf(creature))
                    out.emplace_back(creature, path);
        return out;
    }

    /// How far behind \a puller the last living member of its party is, within the walk's bounds.
    float TailOf(Player* puller)
    {
        float tail = PASS_TAIL_YD;
        if (Group* const group = puller->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == puller->GetMap())
                    tail = std::max(tail, member->GetExactDist2d(puller));
        return std::min(tail, PASS_TAIL_MAX_YD);
    }

    /// How near \a patrol may come to a member on a walk (centre to centre).
    float PassReach(Creature const* patrol, Player const* puller)
    {
        return AggroRadius(patrol, puller) + PASS_MARGIN_YD;
    }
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

BotPatrolOrders::StandWatch BotPatrolOrders::WatchOf(Player* tank, Position const& place, std::function<bool(Creature const*)> const& pulled, float fromSec, double fightSec)
{
    StandWatch watch;
    watch.FromSec = std::max(0.0f, fromSec);
    watch.ToSec = watch.FromSec + std::clamp(fightSec > 0.0 ? float(fightSec) : WATCH_UNKNOWN_SEC, WATCH_MIN_SEC, WATCH_MAX_SEC);
    for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || !BotPatrolRules::Watched({ creature->GetPositionX(), creature->GetPositionY() }, { tank->GetPositionX(), tank->GetPositionY() },
                { place.GetPositionX(), place.GetPositionY() }, BOT_DUNGEON_ROAM_SEARCH_YARDS)
            || !IsFightableHostile(tank, creature) || pulled(creature))
            continue;
        uint32 const path = PatrolPathOf(creature);
        if (!path)
            continue;
        StandWatch::Walker walker;
        walker.Patrol = creature;
        walker.Track = PatrolTrackOf(creature, path, watch.ToSec);
        walker.Reach = BotPatrolRules::StandReach(AggroRadius(creature, tank), BOT_DUNGEON_PARTY_SPREAD_YD, WATCH_SHORT_YD, WATCH_AREA_YD, PASS_MARGIN_YD);
        if (BotPatrolRules::Roams(walker.Track, WATCH_ROAM_YD))
            watch.Walkers.push_back(std::move(walker));
    }
    return watch;
}

float BotPatrolOrders::ReachedAt(Player* tank, StandWatch const& watch, float x, float y, float z, Creature** by)
{
    float first = -1.0f;
    Map* const map = tank->GetMap();
    auto const sees = [&](BotPatrolRules::TrackPoint const& at)
    {
        return std::fabs(at.Z - z) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT && map->isInLineOfSight(tank->GetPhaseShift(), at.X, at.Y, at.Z + 2.0f, x, y, z + 2.0f,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    };
    for (StandWatch::Walker const& walker : watch.Walkers)
        if (float const sec = BotPatrolRules::FirstReach(walker.Track, x, y, walker.Reach, watch.FromSec, first < 0.0f ? watch.ToSec : first, sees);
            sec >= 0.0f && (first < 0.0f || sec < first))
        {
            first = sec;
            if (by)
                *by = walker.Patrol;
        }
    return first;
}

std::vector<PatrolJoin> BotPatrolOrders::Joiners(Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack,
    Position const* stand, double fightSec, bool walks)
{
    std::vector<PatrolJoin> out;
    if (pack.empty())
        return out;
    auto const planned = [&](Creature const* creature) { return std::find(pack.begin(), pack.end(), creature) != pack.end(); };
    float const fight = fightSec < 0.0 ? WATCH_MAX_SEC : std::min(float(fightSec), WATCH_MAX_SEC);
    Position place = stand ? *stand : pack.back()->GetPosition();
    // The stand moves off a patrol's way when a free spot is near; the walk to it still crosses that way.
    StandWatch const watch = WatchOf(tank, place, planned, 0.0f, fight);
    if (ReachedAt(tank, watch, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ()) >= 0.0f)
    {
        std::vector<ObjectGuid> own;
        for (Creature const* const creature : pack)
            own.push_back(creature->GetGUID());
        Position spot;
        uint32 tested = 0;
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        if (BotPullApproachOrders::ClearStandSpot(tank, run, { place }, spot, tested, blocker, blockerMargin, BotPullApproachOrders::STAND_MOVE_STEP_YD,
            &watch, BotPullApproachOrders::STAND_PATROL_MAX_YD, &own))
            place = spot;
    }

    BotPatrolRules::GatherCourse course;
    course.TailYd = walks ? GATHER_TAIL_YD : 0.0f;
    course.FightSec = fight;
    if (walks)
        course.Add(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
    for (Creature const* const creature : pack)
        if (course.Way.empty() || creature->GetExactDist2d(course.Way.back().X, course.Way.back().Y) > GATHER_WAY_STEP_YD || creature == pack.front())
        {
            course.Add(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
            if (creature == pack.front())
                course.LeadYd = course.Yards();
        }
    course.Add(place.GetPositionX(), place.GetPositionY(), place.GetPositionZ());

    Map* const map = tank->GetMap();
    auto const sees = [&](BotPatrolRules::TrackPoint const& from, BotPatrolRules::TrackPoint const& to)
    {
        return std::fabs(from.Z - to.Z) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT && map->isInLineOfSight(tank->GetPhaseShift(), from.X, from.Y, from.Z + 2.0f,
            to.X, to.Y, to.Z + 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    };
    BotPatrolRules::TrackPoint const at = course.Way.back();
    float const trackSec = std::max(course.LeadYd / GATHER_SLOWEST_YD_PER_SEC + fight, course.Yards() / GATHER_SLOWEST_YD_PER_SEC);
    std::vector<Creature*> standing;
    for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || std::none_of(course.Way.begin(), course.Way.end(), [&](BotPatrolRules::TrackPoint const& point) { return creature->GetExactDist2d(point.X, point.Y) <= BOT_DUNGEON_ROAM_SEARCH_YARDS; })
            || !IsFightableHostile(tank, creature) || planned(creature) || IsEncounterBoss(creature))
            continue;
        float const aggro = AggroRadius(creature, tank);
        float const yd = creature->GetExactDist2d(at.X, at.Y);
        if (uint32 const path = PatrolPathOf(creature))
            if (std::vector<BotPatrolRules::TrackPoint> const track = PatrolTrackOf(creature, path, trackSec); BotPatrolRules::Roams(track, WATCH_ROAM_YD))
            {
                BotPatrolRules::Coming const coming = BotPatrolRules::Comes(course, track, aggro, aggro + BOT_DUNGEON_PARTY_SPREAD_YD,
                    { 8.0f, 7.0f, 6.0f, 5.0f, GATHER_SLOWEST_YD_PER_SEC }, sees);
                if (coming.Chance > 0.0f)
                    out.push_back({ creature, uint32(coming.Sec * 1000.0f), yd, coming.Chance, uint32(out.size()) });
                continue;
            }
        standing.push_back(creature);
    }

    // The creatures that stand beside the stand: one that is woken calls those within the assistance radius of it.
    std::set<Creature*> taken;
    float const standSec = std::max(0.0f, course.Yards() - course.LeadYd) / 8.0f;
    for (Creature* const creature : standing)
    {
        if (taken.count(creature) || creature->GetExactDist2d(at.X, at.Y) > BOT_DUNGEON_PARTY_SPREAD_YD + std::max(AggroRadius(creature, tank), WATCH_AREA_YD))
            continue;
        std::vector<Creature*> group{ creature };
        taken.insert(creature);
        for (std::size_t i = 0; i < group.size(); ++i)
            for (Creature* const other : standing)
                if (group[i]->GetExactDist2d(other) <= CALL_YD && taken.insert(other).second)
                    group.push_back(other);
        float chance = 0.0f;
        for (Creature* const member : group)
            if (sees({ member->GetPositionX(), member->GetPositionY(), 0.0f, member->GetPositionZ() }, at))
                chance = std::max(chance, BotPatrolRules::WakeChance(member->GetExactDist2d(at.X, at.Y), AggroRadius(member, tank), BOT_DUNGEON_PARTY_SPREAD_YD, WATCH_AREA_YD));
        uint32 const together = uint32(out.size());
        if (chance > 0.0f)
            for (Creature* const member : group)
                out.push_back({ member, uint32(standSec * 1000.0f), member->GetExactDist2d(at.X, at.Y), chance, together });
    }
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

bool BotPatrolOrders::WalkMeets(Player* puller, BotDungeonMgr::Run const& run, float x, float y)
{
    std::vector<BotPatrolRules::Point> const way{ { puller->GetPositionX(), puller->GetPositionY() }, { x, y } };
    float const speed = std::max(1.0f, puller->GetSpeed(MOVE_RUN));
    float const tail = TailOf(puller);
    float const seconds = (BotPatrolRules::LengthOf(way) + tail) / speed;
    for (auto const& [patrol, path] : OffRoutePatrols(puller, run))
        if (BotPatrolRules::Meets(way, speed, tail, PatrolTrackOf(patrol, path, seconds), PassReach(patrol, puller), 0.0f))
            return true;
    return false;
}

bool BotPatrolOrders::WalkHolds(BotInstanceController& controller, Player* puller, BotDungeonMgr::Run const& run, float x, float y, float z,
    char const* walk)
{
    if (!run.PullRoute.KeyLevel || !run.Guided || BotPrepOrders::FightsForErrand(run, puller))
        return false;
    uint32 const now = getMSTime();
    Pass& pass = controller.PatrolState().Passes[run.Group];
    if (pass.AskedMs && getMSTimeDiff(pass.AskedMs, now) < PASS_ASK_MS)
        return pass.Holds;
    if (pass.SinceMs && getMSTimeDiff(pass.AskedMs, now) > PASS_GAP_MS)
        pass = Pass();
    pass.AskedMs = now ? now : 1;
    uint32 const waitedMs = pass.SinceMs ? getMSTimeDiff(pass.SinceMs, now) : 0;
    bool const held = pass.Holds;
    pass.Holds = false;
    int32 delay = 0;
    Creature* by = nullptr;
    std::vector<std::pair<Creature*, uint32>> const patrols = OffRoutePatrols(puller, run);
    if (!patrols.empty() && waitedMs < PASS_MAX_MS)
    {
        std::vector<BotPatrolRules::Point> way{ { puller->GetPositionX(), puller->GetPositionY() } };
        Movement::PointsArray points;
        if (BotSteer::WalkedPath(puller, x, y, z, points))
            for (G3D::Vector3 const& p : points)
                way.push_back({ p.x, p.y });
        else
            way.push_back({ x, y });
        float const speed = std::max(1.0f, puller->GetSpeed(MOVE_RUN));
        float const tail = TailOf(puller);
        uint32 const maxSec = (PASS_MAX_MS - waitedMs) / 1000;
        float const seconds = (BotPatrolRules::LengthOf(way) + tail) / speed + float(maxSec);
        // Each patrol asks for its own wait; the longest is taken, and one that no wait avoids is not waited for.
        for (auto const& [patrol, path] : patrols)
            if (int32 const sec = BotPatrolRules::WalkDelay(way, speed, tail, PatrolTrackOf(patrol, path, seconds),
                PassReach(patrol, puller), maxSec); sec > delay)
            {
                delay = sec;
                by = patrol;
            }
    }
    pass.Holds = delay > 0;
    if (pass.Holds && !pass.SinceMs)
        pass.SinceMs = now ? now : 1;
    if (pass.Holds != held)
    {
        BotEvent row = RunRow("pull", "patrol_pass", puller, run.Group, run.InstanceId);
        row.Str("result", pass.Holds ? "holds" : "goes").Str("walk", walk).UInt("waited_ms", waitedMs).Int("wait_s", delay)
            .Real("to_yd", puller->GetExactDist2d(x, y));
        if (by)
            row.UInt("entry", by->GetEntry()).UInt("spawn_id", uint32(by->GetSpawnId())).Real("patrol_yd", puller->GetExactDist2d(by));
        row.Emit();
    }
    return pass.Holds;
}
