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
#include "BotAI.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonRoute.h"
#include "BotEncounterBoss.h"
#include "BotGatherCapacity.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotPaceOrders.h"
#include "BotPatrolRules.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotRouteView.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "BotWakeGate.h"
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
#include <utility>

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
    /// With no free point beside the tank the member stands on this ring round it, where the patrol's walk stays farthest away and at least
    /// that much farther than from the member's own place.
    constexpr float STAND_FAR_RING_YD = 8.0f;
    constexpr float STAND_FAR_GAIN_YD = 3.0f;
    /// A member this near its far place stands at it.
    constexpr float STAND_KEEP_YD = 1.5f;
    constexpr uint32 STAND_HOLD_MS = 6000;
    constexpr uint32 STAND_TEST_MS = 1000;
    /// `WalkHolds`: the longest wait for a patrol to pass, how often it is asked, the gap that ends a walk's wait, how far the
    /// last member walks behind the puller
    constexpr uint32 PASS_MAX_MS = 12000;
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
    /// `PlacesOf`: packs nearer each other than this are one place. `GatherHolds`, `DrawHolds`: the longest wait of a pull for the patrols to go by
    /// (half a patrol's loop: one that joins lengthens the whole fight), and the longest one for a patrol that is met at some paces only.
    constexpr float PLACE_APART_YD = 15.0f;
    constexpr uint32 GATHER_WAIT_MS = 45000;
    constexpr uint32 GATHER_PART_WAIT_MS = 12000;
    /// `DrawHolds` of a pack that is brought back: the longest wait (a patrol's whole loop: a patrol that joins costs the party its whole fight), how far
    /// from its creature the tank draws it, how long it stands there until the pack is on it, and the slower pace the walk is tested at too.
    constexpr uint32 FETCH_WAIT_MS = 75000;
    constexpr float FETCH_DRAW_YD = 40.0f;
    constexpr float FETCH_DRAW_SEC = 4.0f;
    /// A pack of several creatures is not drawn whole from its first one's range: the tank runs on to this far from it and turns there.
    constexpr float FETCH_TURN_YD = 8.0f;
    constexpr float FETCH_TURN_SEC = 2.0f;
    /// How far behind the tank the last of the pack runs on the way back, how far a creature stands from where it is counted, and how far behind the tank
    /// the member walks that goes with it.
    constexpr float FETCH_PACK_YD = 10.0f;
    constexpr float FETCH_PACK_REACH_YD = 2.0f;
    constexpr float FETCH_ESCORT_YD = 14.0f;
    constexpr float FETCH_ESCORT_NEAR_YD = 25.0f;
    /// A patrol's whole loop, whichever part of it the patrol is on.
    constexpr float LOOP_SEC = 120.0f;
    /// `WalkHolds` of a walk that goes on while members fight: its longest wait.
    constexpr uint32 WALK_ON_WAIT_MS = 15000;
    constexpr float FETCH_SLOW_SHARE = 0.85f;
    /// The paces a way back is asked for first: a tank with the pack on it sprints with its own ability, or is slowed and stops to strike.
    constexpr float BACK_FAST_SHARE = 1.25f;
    constexpr float BACK_SLOW_SHARE = 0.7f;
    /// The yards a fetch keeps beyond a patrol's aggro reach: its places are planned to the second, a wider berth finds no way beside a walk that
    /// leads along the way back.
    constexpr float FETCH_MARGIN_YD = 1.5f;
    /// `BackHolds`: its longest wait, with the pack on the tank. The ways back are found again for a draw's place this far from the last one.
    constexpr uint32 BACK_WAIT_MS = 8000;
    constexpr float BACKS_APART_YD = 6.0f;
    /// `PlaceOf`: the pace at which a tank that stops at its packs is at the stand at the latest.
    constexpr float GATHER_LATE_YD_PER_SEC = 6.0f;
    /// `RunBackAnswer`: the way looked at ahead of a member that stands and of one that walks, how long the place it stands at stays free,
    /// and its longest wait.
    constexpr float RUN_BACK_LOOK_YD = 60.0f;
    constexpr float RUN_BACK_STOP_YD = 35.0f;
    constexpr float RUN_BACK_FREE_SEC = 8.0f;
    constexpr uint32 RUN_BACK_WAIT_MS = 60000;

    /// The waypoint patrols near \a puller that nobody fights, each with its course; \a offRoute: only those no pull of its keystone route holds.
    template <class Run>
    std::vector<std::pair<Creature*, uint32>> PatrolsNear(Player* puller, Run const& run, bool offRoute)
    {
        std::vector<std::pair<Creature*, uint32>> out;
        BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
        if (!route || !run.PullRoute.KeyLevel)
            return out;
        for (auto const& [spawnId, creature] : puller->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && !(offRoute && route->Holds(spawnId))
                && creature->HasReactState(REACT_AGGRESSIVE) && IsFightableHostile(puller, creature)
                && puller->GetExactDist2d(creature) <= BOT_DUNGEON_ROAM_SEARCH_YARDS)
                if (uint32 const path = PatrolPathOf(creature))
                    out.emplace_back(creature, path);
        return out;
    }

    template <class Run>
    std::vector<std::pair<Creature*, uint32>> OffRoutePatrols(Player* puller, Run const& run)
    {
        return PatrolsNear(puller, run, true);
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

    /// The course of a party to the fight of \a pack at \a place, \a fightSec long; \a walks: the tank walks from where it is over the packs.
    BotPatrolRules::GatherCourse CourseOf(Player const* tank, std::vector<Creature*> const& pack, Position const& place, float fightSec, bool walks)
    {
        BotPatrolRules::GatherCourse course;
        course.TailYd = walks ? GATHER_TAIL_YD : 0.0f;
        course.FightSec = fightSec;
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
        return course;
    }

    bool InSight(Map* map, Player const* tank, BotPatrolRules::TrackPoint const& from, BotPatrolRules::TrackPoint const& to)
    {
        return std::fabs(from.Z - to.Z) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT && map->isInLineOfSight(tank->GetPhaseShift(), from.X, from.Y, from.Z + 2.0f,
            to.X, to.Y, to.Z + 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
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

BotPatrolOrders::StandWatch BotPatrolOrders::WatchOf(Player* tank, Position const& place, std::function<bool(Creature const*)> const& pulled, float fromSec, double fightSec,
    float lateSec)
{
    StandWatch watch;
    watch.FromSec = std::max(0.0f, fromSec);
    watch.ToSec = BotPatrolRules::WatchEnd(watch.FromSec, lateSec, std::clamp(fightSec > 0.0 ? float(fightSec) : WATCH_UNKNOWN_SEC, WATCH_MIN_SEC, WATCH_MAX_SEC));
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
        walker.Notice = BotPatrolRules::NoticeReach(AggroRadius(creature, tank), BOT_DUNGEON_PARTY_SPREAD_YD, PASS_MARGIN_YD);
        if (BotPatrolRules::Roams(walker.Track, WATCH_ROAM_YD))
            watch.Walkers.push_back(std::move(walker));
    }
    return watch;
}

float BotPatrolOrders::ReachedAt(Player* tank, StandWatch const& watch, float x, float y, float z, Creature** by, bool notices)
{
    float first = -1.0f;
    Map* const map = tank->GetMap();
    auto const sees = [&](BotPatrolRules::TrackPoint const& at)
    {
        return std::fabs(at.Z - z) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT && map->isInLineOfSight(tank->GetPhaseShift(), at.X, at.Y, at.Z + 2.0f, x, y, z + 2.0f,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    };
    for (StandWatch::Walker const& walker : watch.Walkers)
        if (float const sec = BotPatrolRules::FirstReach(walker.Track, x, y, notices ? walker.Notice : walker.Reach, watch.FromSec, first < 0.0f ? watch.ToSec : first, sees);
            sec >= 0.0f && (first < 0.0f || sec < first))
        {
            first = sec;
            if (by)
                *by = walker.Patrol;
        }
    return first;
}

BotPatrolOrders::StandWatch BotPatrolOrders::Noticing(StandWatch watch)
{
    for (StandWatch::Walker& walker : watch.Walkers)
        walker.Reach = walker.Notice;
    return watch;
}

std::vector<Position> BotPatrolOrders::PlacesOf(std::vector<Creature*> const& pack)
{
    std::vector<Position> places;
    for (auto it = pack.rbegin(); it != pack.rend(); ++it)
        if (!PatrolPathOf(*it) && std::none_of(places.begin(), places.end(), [&](Position const& place) { return (*it)->GetExactDist2d(place) <= PLACE_APART_YD; }))
            places.push_back((*it)->GetPosition());
    if (places.empty() && !pack.empty())
        places.push_back(pack.back()->GetPosition());
    return places;
}

BotPatrolOrders::FightPlace BotPatrolOrders::PlaceOf(Player* tank, BotDungeonMgr::Run const& run, std::vector<Position> const& places,
    std::vector<ObjectGuid> const& own, bool walks, double fightSec)
{
    auto const pulled = [&](Creature const* creature)
    {
        return std::find(own.begin(), own.end(), creature->GetGUID()) != own.end()
            || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
    };
    std::vector<Creature*> drawn;
    if (walks)
        for (ObjectGuid const& guid : own)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid))
                drawn.push_back(creature);
    FightPlace out;
    for (std::size_t i = 0; i < places.size(); ++i)
    {
        Position const& place = places[i];
        float const fromSec = walks ? tank->GetExactDist2d(place) / std::max(1.0f, tank->GetSpeed(MOVE_RUN)) : 0.0f;
        float const lateSec = walks ? CourseOf(tank, drawn, place, 0.0f, true).Yards() / GATHER_LATE_YD_PER_SEC : 0.0f;
        StandWatch const watch = WatchOf(tank, place, pulled, fromSec, fightSec, lateSec);
        Creature* by = nullptr;
        float const sec = ReachedAt(tank, watch, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ(), &by);
        if (!i)
        {
            out.Pos = place;
            out.FromSec = fromSec;
            out.UntilSec = watch.ToSec;
            out.PatrolSec = sec;
            out.By = by;
            out.Clear = sec < 0.0f;
        }
        if (out.Clear)
            break;
        Position spot;
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        out.Moved = out.Clear = BotPullApproachOrders::ClearStandSpot(tank, run, { place }, spot, out.Tested, blocker, blockerMargin,
            i ? 0.0f : BotPullApproachOrders::STAND_MOVE_STEP_YD, &watch, BotPullApproachOrders::STAND_PATROL_MAX_YD, &own);
        if (out.Moved)
        {
            out.Pos = spot;
            out.FromSec = fromSec;
            out.UntilSec = watch.ToSec;
            break;
        }
    }
    // Every place lies near a patrol's walk: the nearest one from which it notices no member. The fight's area damage may still reach it.
    for (std::size_t i = 0; i < places.size() && !out.Clear; ++i)
    {
        float const fromSec = walks ? tank->GetExactDist2d(places[i]) / std::max(1.0f, tank->GetSpeed(MOVE_RUN)) : 0.0f;
        float const lateSec = walks ? CourseOf(tank, drawn, places[i], 0.0f, true).Yards() / GATHER_LATE_YD_PER_SEC : 0.0f;
        StandWatch const watch = Noticing(WatchOf(tank, places[i], pulled, fromSec, fightSec, lateSec));
        Position spot;
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        if (!BotPullApproachOrders::ClearStandSpot(tank, run, { places[i] }, spot, out.Tested, blocker, blockerMargin, 0.0f, &watch,
            BotPullApproachOrders::STAND_PATROL_MAX_YD, &own))
            continue;
        out.Moved = spot.GetExactDist2d(places[i]) > 0.5f;
        out.Pos = spot;
        out.FromSec = fromSec;
        out.UntilSec = watch.ToSec;
        break;
    }
    return out;
}

namespace
{
    /// The patrols nobody fights near \a way that are in neither \a pack nor the run's pack, with their walk of the next \a trackSec, their reach
    /// widened by \a marginYd on a walk; their spawns in \a names, themselves in \a found.
    template <class Run>
    std::vector<BotPatrolRules::Patrol> PatrolsBy(Player* tank, Run const& run, std::vector<BotPatrolRules::TrackPoint> const& way, float trackSec,
        std::vector<Creature*> const* pack, float marginYd, std::string* names, std::vector<Creature*>* found = nullptr)
    {
        std::vector<BotPatrolRules::Patrol> patrols;
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
                || (pack && std::find(pack->begin(), pack->end(), creature) != pack->end())
                || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
                || std::none_of(way.begin(), way.end(),
                    [&](BotPatrolRules::TrackPoint const& point) { return creature->GetExactDist2d(point.X, point.Y) <= BOT_DUNGEON_ROAM_SEARCH_YARDS; }))
                continue;
            // Few creatures patrol: whether the tank may attack one is asked only of those.
            uint32 const path = PatrolPathOf(creature);
            if (!path || !IsFightableHostile(tank, creature))
                continue;
            std::vector<BotPatrolRules::TrackPoint> track = PatrolTrackOf(creature, path, trackSec);
            if (!BotPatrolRules::Roams(track, WATCH_ROAM_YD))
                continue;
            float const aggro = AggroRadius(creature, tank);
            if (names)
                *names += Trinity::StringFormat("{}{}", names->empty() ? "" : ",", creature->GetSpawnId());
            if (found)
                found->push_back(creature);
            float const procYd = BotWakeGate::WornProcYd(tank);
            patrols.push_back({ std::move(track), aggro + marginYd, aggro + BOT_DUNGEON_PARTY_SPREAD_YD,
                procYd > 0.0f ? procYd + creature->GetCombatReach() + FETCH_PACK_REACH_YD : 0.0f });
        }
        return patrols;
    }

    /// The wait of a pull for the patrols: \a pass is its state, \a walk its name in the row, \a delayOf(the seconds left to wait, the patrols' spawns)
    /// how long it takes from now (-1: no wait helps).
    template <class Run, class Delay>
    bool Waits(BotPatrolOrders::Pass& pass, Player* tank, Run const& run, char const* walk, uint32 now, uint32 maxMs, Delay const& delayOf)
    {
        if (pass.AskedMs && getMSTimeDiff(pass.AskedMs, now) > PASS_GAP_MS)
        {
            uint32 const spentMs = pass.Pulls == run.Pulls ? pass.SpentMs + (pass.SinceMs ? getMSTimeDiff(pass.SinceMs, pass.AskedMs) : 0) : 0;
            pass = BotPatrolOrders::Pass();
            pass.SpentMs = spentMs;
        }
        if (pass.AskedMs && getMSTimeDiff(pass.AskedMs, now) < PASS_ASK_MS)
        {
            if (pass.Holds)
                BotInstanceLog::Because("patrol");
            return pass.Holds;
        }
        pass.AskedMs = now ? now : 1;
        pass.Pulls = run.Pulls;
        uint32 const waitedMs = pass.SpentMs + (pass.SinceMs ? getMSTimeDiff(pass.SinceMs, now) : 0);
        bool const held = pass.Holds;
        int32 delay = 0;
        std::string by;
        if (uint32 const leftMs = BotPatrolRules::WaitLeftMs(pass.SinceMs != 0, waitedMs, maxMs))
            delay = delayOf(leftMs / 1000, by);
        pass.Holds = delay > 0;
        if (pass.Holds && !pass.SinceMs)
            pass.SinceMs = now ? now : 1;
        else if (!pass.Holds && pass.SinceMs)
        {
            pass.SpentMs = waitedMs;
            pass.SinceMs = 0;
        }
        bool const none = delay < 0 && !pass.NoneLogged;
        pass.NoneLogged = pass.NoneLogged || none;
        if (pass.Holds != held || none)
            RunRow("pull", "patrol_pass", tank, run.Group, run.InstanceId).Str("result", pass.Holds ? "holds" : delay < 0 ? "no_wait_avoids" : "goes")
                .Str("walk", walk).UInt("waited_ms", waitedMs).Int("wait_s", delay).Bool("in_combat", tank->IsInCombat()).Str("patrols", by).Emit();
        if (pass.Holds)
            BotInstanceLog::Because("patrol");
        return pass.Holds;
    }

    /// The wait of a pull for the patrols outside \a pack on the course \a courseOf gives when it is asked: none for patrols the party lives through
    /// beside the pack (`BotGatherCapacity::FitsBeside`).
    template <class Run, class Course>
    bool PullWaits(BotInstanceController& controller, BotPatrolOrders::Pass& pass, Player* tank, Run const& run, std::vector<Creature*> const& pack, char const* walk, uint32 now,
        uint32 maxMs, Course const& courseOf)
    {
        return Waits(pass, tank, run, walk, now, maxMs, [&](uint32 maxSec, std::string& by)
        {
            BotPatrolRules::GatherCourse const course = courseOf();
            float const trackSec = std::max(course.LeadYd / GATHER_SLOWEST_YD_PER_SEC + course.FightSec, course.Yards() / GATHER_SLOWEST_YD_PER_SEC) + float(maxSec);
            std::vector<Creature*> fight;
            std::vector<BotPatrolRules::Patrol> const patrols = PatrolsBy(tank, run, course.Way, trackSec, &pack, 0.0f, &by, &fight);
            Map* const map = tank->GetMap();
            std::initializer_list<float> const paces = { 8.0f, 6.0f, GATHER_SLOWEST_YD_PER_SEC };
            auto const sees = [&](BotPatrolRules::TrackPoint const& from, BotPatrolRules::TrackPoint const& to) { return InSight(map, tank, from, to); };
            if (!pass.SinceMs && course.LeadYd > BotPatrolRules::WAIT_NEAR_YD)
            {
                float meetSec = -1.0f;
                for (BotPatrolRules::Patrol const& patrol : patrols)
                    if (float const sec = BotPatrolRules::Comes(course, patrol.Track, patrol.WalkReach, patrol.StandReach, paces, sees).FirstSec; sec >= 0.0f)
                        meetSec = meetSec < 0.0f ? sec : std::min(meetSec, sec);
                if (!BotPatrolRules::WaitsHere(course.LeadYd, meetSec))
                    return 0;
            }
            int32 const delay = BotPatrolRules::GatherDelay(course, patrols, paces, maxSec,
                pass.SinceMs ? maxSec : GATHER_PART_WAIT_MS / 1000,     // a wait that has begun is seen through
                sees);
            if (delay <= 0)
                return delay;
            fight.insert(fight.end(), pack.begin(), pack.end());
            double killSec = 0.0;
            return BotGatherCapacity::FitsBeside(controller, tank, run, {}, fight, killSec) ? 0 : delay;
        });
    }

    /// The melee damage dealer with the most health beside the puller that sets out to fetch a pack, who goes with it; null when there is none.
    Player* EscortOf(Player* tank)
    {
        Player* best = nullptr;
        if (Group* const group = tank->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != tank && member->IsInWorld() && member->IsAlive() && member->GetMap() == tank->GetMap()
                    && !sBotRotationMgr->IsPartyHealer(member) && BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee
                    && tank->GetExactDist2d(member) <= FETCH_ESCORT_NEAR_YD && (!best || member->GetMaxHealth() > best->GetMaxHealth()))
                    best = member;
        return best;
    }

    /// The wait of a tank that draws a pack at the end of \a asked (empty: it is drawn), \a drawSec long, and brings it to \a stand by one of the ways
    /// back. \a taken receives another way out that is free now where \a asked is not.
    template <class Run>
    bool FetchWaits(BotPatrolOrders::Pass& pass, Player* tank, Run& run, std::vector<BotPatrolRules::TrackPoint> const& asked, float drawSec, Position const& stand,
        char const* walk, uint32 now, uint32 maxMs, std::vector<BotPatrolRules::TrackPoint>* taken)
    {
        using Way = std::vector<BotPatrolRules::TrackPoint>;
        return Waits(pass, tank, run, walk, now, maxMs, [&](uint32 maxSec, std::string& by)
        {
            BotPatrolRules::TrackPoint const at{ tank->GetPositionX(), tank->GetPositionY(), 0.0f, tank->GetPositionZ() };
            if (pass.Out.empty() || !BotPatrolRules::KeepsFetch(pass.Holds, pass.Out.front(), at))
                pass.Out = asked;
            Way const& out = pass.Out;
            Position const draw = out.empty() ? tank->GetPosition() : Position(out.back().X, out.back().Y, out.back().Z);
            auto const written = [](std::vector<Way> const& ways)
            {
                std::string text;
                for (Way const& way : ways)
                {
                    text += text.empty() ? "" : " | ";
                    for (BotPatrolRules::TrackPoint const& point : way)
                        text += Trinity::StringFormat("({:.0f},{:.0f})", point.X, point.Y);
                }
                return text;
            };
            if (!pass.BacksFound || pass.BacksFrom.GetExactDist2d(draw) > BACKS_APART_YD || pass.BacksTo.GetExactDist2d(stand) > 1.0f)
            {
                pass.Backs = BotPullApproachOrders::BackWays(tank, run, draw, stand);
                pass.BacksFound = true;
                pass.BacksFrom = draw;
                pass.BacksTo = stand;
                RunRow("pull", "patrol_backs", tank, run.Group, run.InstanceId).Str("walk", walk).Real("draw_x", draw.GetPositionX()).Real("draw_y", draw.GetPositionY())
                    .Real("out_yd", out.empty() ? 0.0f : out.back().Sec).Real("pace", BotPaceOrders::FootSpeed(tank)).Str("ways", written(pass.Backs)).Emit();
            }
            float const pace = std::max(1.0f, BotPaceOrders::FootSpeed(tank));
            float const slow = pace * FETCH_SLOW_SHARE;
            Map* const map = tank->GetMap();
            auto const sees = [&](BotPatrolRules::TrackPoint const& from, BotPatrolRules::TrackPoint const& to) { return InSight(map, tank, from, to); };
            std::vector<BotPatrolRules::Fetch> fetches;
            std::vector<BotPatrolRules::Patrol> patrols;
            // The fetches by \a outs, each with every way back, and the patrols beside them for \a waitSec more.
            auto const read = [&](std::vector<Way const*> const& outs, float escortYd, uint32 waitSec)
            {
                fetches.clear();
                Way all;
                float seconds = 0.0f;
                for (Way const* const way : outs)
                {
                    all.insert(all.end(), way->begin(), way->end());
                    for (Way const& back : pass.Backs)
                    {
                        fetches.push_back({ *way, way->empty() ? 0.0f : drawSec, back, FETCH_PACK_YD, escortYd });
                        seconds = std::max(seconds, fetches.back().Seconds(way->empty() ? pace * BACK_SLOW_SHARE : slow));
                    }
                }
                for (Way const& back : pass.Backs)
                    all.insert(all.end(), back.begin(), back.end());
                by.clear();
                patrols = PatrolsBy(tank, run, all, seconds + float(waitSec) + 1.0f, nullptr, FETCH_MARGIN_YD, &by);
            };
            // The member that went with the tank comes back with it: left at the draw it would walk to the party alone, across the patrol's walk.
            bool const together = out.empty() && !run.Chain.Escort.IsEmpty();
            // The members behind the tank where the party goes with it.
            float const behindYd = together || (run.Chain.PartyPlaceAsked && !run.Chain.PartyPlaceSet) ? FETCH_ESCORT_YD : 0.0f;
            // Free as it is: with the member that goes along when that one is not met either.
            Player const* const escort = !run.Chain.PartyPlaceSet ? nullptr
                : run.Chain.Escort.IsEmpty() ? (run.Pull.WalkRegroup || out.empty() || run.Chain.EscortLeft ? nullptr : EscortOf(tank))
                : ObjectAccessor::GetPlayer(*tank, run.Chain.Escort);
            auto const leads = [&](bool goes)
            {
                if (together || goes == !run.Chain.Escort.IsEmpty())
                    return;
                Player const* const member = goes ? escort : ObjectAccessor::GetPlayer(*tank, run.Chain.Escort);
                run.Chain.EscortLeft = !goes;
                run.Chain.Escort = goes ? escort->GetGUID() : ObjectGuid::Empty;
                RunRow("pull", "patrol_escort", member ? member : tank, run.Group, run.InstanceId).Str("result", goes ? "goes" : "leaves").Str("patrols", by).Emit();
            };
            std::vector<Way const*> const own{ &out };
            if (escort && escort->IsAlive() && !together)
            {
                read(own, FETCH_ESCORT_YD, 0);
                if (BotPatrolRules::FetchDelay(fetches, patrols, { pace, slow }, 0, sees) == 0)
                {
                    leads(true);
                    return 0;
                }
            }
            read(own, behindYd, maxSec);
            // With the pack drawn: a second at which a way back is free at every pace the tank may walk it.
            if (out.empty())
                if (int32 const sec = BotPatrolRules::FetchDelay(fetches, patrols, { pace * BACK_FAST_SHARE, pace, pace * BACK_SLOW_SHARE }, maxSec, sees); sec >= 0)
                    return sec;
            if (BotPatrolRules::FetchDelay(fetches, patrols, { pace, slow }, 0, sees) == 0)
            {
                leads(false);
                return 0;
            }
            leads(false);
            std::vector<Way const*> outs{ &out };
            if (!out.empty() && taken)
            {
                if (!pass.OutsFound || pass.OutsFrom.GetExactDist2d(at.X, at.Y) > BACKS_APART_YD || pass.OutsTo.GetExactDist2d(draw) > 1.0f)
                {
                    pass.OutsFrom = tank->GetPosition();
                    pass.OutsTo = draw;
                    pass.OutsFound = true;
                    pass.Outs = BotPullApproachOrders::BackWays(tank, run, pass.OutsFrom, draw);
                    RunRow("pull", "patrol_outs", tank, run.Group, run.InstanceId).Str("walk", walk).Str("own", written({ out })).Str("ways", written(pass.Outs)).Emit();
                }
                for (Way const& way : pass.Outs)
                    outs.push_back(&way);
                read(outs, behindYd, maxSec);
            }
            std::size_t walked = 0;
            auto const answer = [&](int32 sec)
            {
                if (sec == 0 && taken && walked >= pass.Backs.size())
                    *taken = fetches[walked].Out;
                return sec;
            };
            if (int32 const sec = BotPatrolRules::FetchDelay(fetches, patrols, { pace, slow }, maxSec, sees, &walked); sec >= 0)
                return answer(sec);
            // No wait leaves the margins: one that passes just outside the patrol's aggro radius at the tank's own pace is taken.
            for (BotPatrolRules::Patrol& patrol : patrols)
                patrol.WalkReach -= FETCH_MARGIN_YD;
            if (int32 const sec = BotPatrolRules::FetchDelay(fetches, patrols, { pace }, maxSec, sees, &walked); sec >= 0)
                return answer(sec);
            uint32 const farthest = BotPatrolRules::FetchFarthest(fetches, patrols, pace, BotPatrolRules::FarthestSec(maxSec, maxMs / 1000), sees);
            return farthest ? int32(farthest) : -1;
        });
    }
}

bool BotPatrolOrders::GatherHolds(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack,
    Position const* stand, uint32 now)
{
    if (!run.PullRoute.KeyLevel || pack.empty() || tank->IsInCombat())
        return false;
    return PullWaits(controller, controller.PatrolState().Gathers[run.Group], tank, run, pack, "gather", now, GATHER_WAIT_MS, [&]
    {
        std::vector<ObjectGuid> own;
        for (Creature const* const creature : pack)
            own.push_back(creature->GetGUID());
        FightPlace const fought = PlaceOf(tank, run, stand ? std::vector<Position>{ *stand } : PlacesOf(pack), own, true, WATCH_UNKNOWN_SEC);
        return CourseOf(tank, pack, fought.Pos, WATCH_UNKNOWN_SEC, true);
    });
}

void BotPatrolOrders::PlaceParty(Player* tank, BotDungeonMgr::Run& run, Pass const& pass)
{
    if (!pass.BacksFound || pass.Out.empty() || run.Chain.PartyPlaceSet
        || (run.Chain.PartyPlaceAsked && run.Chain.PartyPlaceDraw.GetExactDist2d(pass.BacksFrom) <= BACKS_APART_YD))
        return;
    run.Chain.PartyPlaceAsked = true;
    run.Chain.PartyPlaceDraw = pass.BacksFrom;
    std::vector<BotPatrolRules::TrackPoint> around{ pass.Out.front() };
    for (std::vector<BotPatrolRules::TrackPoint> const& back : pass.Backs)
        around.insert(around.end(), back.begin(), back.end());
    std::string by;
    std::vector<BotPatrolRules::Patrol> const patrols = PatrolsBy(tank, run, around, LOOP_SEC, nullptr, 0.0f, &by);
    BotPatrolRules::TrackPoint const draw{ pass.BacksFrom.GetPositionX(), pass.BacksFrom.GetPositionY(), 0.0f, pass.BacksFrom.GetPositionZ() };
    BotPatrolRules::WaitPlace const place = BotPatrolRules::PartyPlace(pass.Out.front(), pass.Backs, pass.Out, patrols, [&](BotPatrolRules::TrackPoint const& at)
        {
            return BotPullChainOrders::PointClear(tank, run, at.X, at.Y, at.Z);
        });
    run.Chain.PartyPlaceSet = place.Set;
    run.Chain.PartyPlaceYd = place.WayYd;
    run.Chain.PartyPlaceLeftYd = place.WayYd;
    if (place.Set)
    {
        run.Chain.PartyPlace.Relocate(place.At.X, place.At.Y, place.At.Z);
        // Not in the air over a ledge: below it where that is clear too.
        for (BotPullApproach::Drop const& drop : BotRouteView::Drops(tank, run))
        {
            float const gapYd = std::hypot(drop.To.X - drop.From.X, drop.To.Y - drop.From.Y);
            if (std::hypot(place.At.X - drop.From.X, place.At.Y - drop.From.Y) >= gapYd || std::hypot(place.At.X - drop.To.X, place.At.Y - drop.To.Y) >= gapYd)
                continue;
            bool const below = !BotPatrolRules::OnWalk(patrols, { drop.To.X, drop.To.Y, 0.0f, drop.To.Z })
                && BotPullChainOrders::PointClear(tank, run, drop.To.X, drop.To.Y, drop.To.Z);
            BotPullApproach::WalkPoint const& stand = below ? drop.To : drop.From;
            run.Chain.PartyPlace.Relocate(stand.X, stand.Y, stand.Z);
        }
    }
    float const drawYd = place.Set ? run.Chain.PartyPlace.GetExactDist2d(pass.BacksFrom) : -1.0f;
    bool const parts = BotPatrolRules::PartsParty(drawYd);
    if (parts)
    {
        run.Chain.PartyPlaceSet = false;
        run.Chain.PartyPlaceYd = run.Chain.PartyPlaceLeftYd = 0.0f;
    }
    RunRow("pull", "patrol_party", tank, run.Group, run.InstanceId).Str("result", parts ? "too_far" : place.Set ? "waits" : BotPatrolRules::CrossesWalk(patrols, pass.Out) ? "no_place" : "goes")
        .Str("patrols", by).Real("draw_x", draw.X).Real("draw_y", draw.Y).Real("x", place.At.X).Real("y", place.At.Y)
        .Real("way_yd", place.WayYd)
        .Real("draw_yd", drawYd).Emit();
}

namespace
{
    /// The course of a walk that draws its packs one after the other: \a ahead to the next one (\a legs from \a next on), then over each later leg's
    /// own planned way, and to the fight at \a place.
    BotPatrolRules::GatherCourse DrawCourse(Player const* tank, auto const& legs, std::size_t next, std::vector<Position> const& ahead,
        Position const& place)
    {
        BotPatrolRules::GatherCourse course;
        course.TailYd = GATHER_TAIL_YD;
        course.FightSec = WATCH_UNKNOWN_SEC;
        course.Add(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
        for (Position const& at : ahead)
            course.Add(at.GetPositionX(), at.GetPositionY(), at.GetPositionZ());
        bool led = false;
        for (std::size_t i = next; i < legs.size(); ++i)
        {
            auto const& leg = legs[i];
            std::vector<ObjectGuid> guids{ leg.Target };
            guids.insert(guids.end(), leg.Members.begin(), leg.Members.end());
            bool walked = i == next;
            for (ObjectGuid const& guid : guids)
            {
                Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
                if (!creature || !creature->IsAlive())
                    continue;
                if (!std::exchange(walked, true))
                    for (BotPullApproach::WalkPoint const& at : leg.Waypoints)
                        course.Add(at.X, at.Y, at.Z);
                if (led && creature->GetExactDist2d(course.Way.back().X, course.Way.back().Y) <= GATHER_WAY_STEP_YD)
                    continue;
                course.Add(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
                if (!std::exchange(led, true))
                    course.LeadYd = course.Yards();
            }
        }
        course.Add(place.GetPositionX(), place.GetPositionY(), place.GetPositionZ());
        return course;
    }
}

namespace
{
    /// Whether the gather is brought to a place where the party waits for it.
    template <class Run>
    bool FetchesToParty(Run const& run)
    {
        return run.Pull.WalkGather && run.Chain.StandKind == BotPullChainOrders::ChainStandKind::Party;
    }

    /// Whether the walk to the pull's first creature waits for the patrols (`BotPatrolRules::DrawWaits`). \a pack receives what is still to be drawn.
    template <class Run>
    bool AsksDraw(Player* tank, Run const& run, std::vector<Creature*>& pack)
    {
        Group const* const group = tank->GetGroup();
        if (!group || run.Pull.WalkRegroup)
            return false;
        bool memberFights = false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == tank->GetMap() && member->IsInCombat())
                memberFights = memberFights || BotPrepOrders::FightsBesidesLeftover(run, member);
        bool drawn = false, boss = false;
        for (std::size_t i = 0; i < run.Pull.WalkLegs.size(); ++i)
        {
            auto const& leg = run.Pull.WalkLegs[i];
            drawn = drawn || leg.Drawn;
            if (i < run.Pull.WalkLegIdx)
                continue;
            std::vector<ObjectGuid> guids{ leg.Target };
            guids.insert(guids.end(), leg.Members.begin(), leg.Members.end());
            for (ObjectGuid const& guid : guids)
                if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive())
                {
                    drawn = drawn || creature->IsInCombat();
                    boss = boss || IsEncounterBoss(creature);
                    pack.push_back(creature);
                }
        }
        return !pack.empty() && BotPatrolRules::DrawWaits(run.PullRoute.KeyLevel != 0, memberFights, drawn, boss);
    }
}

bool BotPatrolOrders::TimesDraw(Player* tank, BotDungeonMgr::Run const& run)
{
    std::vector<Creature*> pack;
    return FetchesToParty(run) && AsksDraw(tank, run, pack);
}

bool BotPatrolOrders::DrawHolds(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, std::vector<Position> const& ahead, uint32 now,
    std::vector<Position>& taken)
{
    std::vector<Creature*> pack;
    if (!AsksDraw(tank, run, pack))
        return false;
    if (FetchesToParty(run))
    {
        // No patrol comes to the way up to the party's place: the puller lets one go by near that place, where it sees the opening sooner.
        if (run.Chain.PartyPlaceSet && !BotPatrolRules::HoldsOnWay(run.Chain.PartyPlaceLeftYd))
            return false;
        // The walk ends where the last creature it fetches is drawn from; the way over the ones before it is part of it.
        std::vector<BotPatrolRules::TrackPoint> points{ { tank->GetPositionX(), tank->GetPositionY(), 0.0f, tank->GetPositionZ() } };
        for (Position const& at : ahead)
            points.push_back({ at.GetPositionX(), at.GetPositionY(), 0.0f, at.GetPositionZ() });
        for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target); creature && creature->IsAlive())
                BotPatrolRules::WalkUpTo(points, { creature->GetPositionX(), creature->GetPositionY(), 0.0f, creature->GetPositionZ() },
                    run.Pull.WalkLegs[i].Members.empty() ? FETCH_DRAW_YD : FETCH_TURN_YD);
        Pass& pass = controller.PatrolState().Gathers[run.Group];
        // Another way leads to the last pack: with one before it the puller keeps the way over all of them.
        std::vector<BotPatrolRules::TrackPoint> way;
        std::vector<BotPatrolRules::TrackPoint> const asked = BotPatrolRules::WayOf(std::move(points));
        bool holds = FetchWaits(pass, tank, run, asked, run.Pull.WalkLegs.back().Members.empty() ? FETCH_DRAW_SEC : FETCH_TURN_SEC,
            run.Chain.StandPos, "draw", now, FETCH_WAIT_MS, run.Pull.WalkLegIdx + 1 < run.Pull.WalkLegs.size() ? nullptr : &way);
        for (std::size_t i = 1; !holds && i < way.size(); ++i)
            taken.emplace_back(way[i].X, way[i].Y, way[i].Z);
        PlaceParty(tank, run, pass);
        return holds;
    }
    Position const place = !run.Pull.WalkGather ? pack.front()->GetPosition()
        : run.Chain.StandKind == BotPullChainOrders::ChainStandKind::Party ? run.Chain.StandPos : run.Chain.FightPos;
    return PullWaits(controller, controller.PatrolState().Gathers[run.Group], tank, run, pack, "draw", now, GATHER_WAIT_MS,
        [&] { return DrawCourse(tank, run.Pull.WalkLegs, run.Pull.WalkLegIdx, ahead, place); });
}

bool BotPatrolOrders::BackHolds(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, uint32 now)
{
    if (!run.PullRoute.KeyLevel || !run.PullRoute.Route)
        return false;
    return FetchWaits(controller.PatrolState().Backs[run.Group], tank, run, {}, 0.0f, run.Chain.StandPos, "back", now, BACK_WAIT_MS, nullptr);
}

std::vector<std::vector<BotPatrolRules::TrackPoint>> BotPatrolOrders::BacksOf(BotInstanceController& controller, BotDungeonMgr::Run const& run, Position const& from)
{
    auto const& backs = controller.PatrolState().Backs;
    auto const it = backs.find(run.Group);
    if (it == backs.end() || !it->second.BacksFound || it->second.BacksFrom.GetExactDist2d(from) > BACKS_APART_YD
        || it->second.BacksTo.GetExactDist2d(run.Chain.StandPos) > 1.0f)
        return {};
    return it->second.Backs;
}

Creature* BotPatrolOrders::OverWalk(BotInstanceController& controller, Player* member, BotDungeonMgr::Run const& run, float x, float y, float z, float radius)
{
    if (!run.PullRoute.KeyLevel)
        return nullptr;
    for (auto const& [spawnId, creature] : member->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || creature->GetExactDist2d(x, y) > BOT_DUNGEON_ROAM_SEARCH_YARDS
            || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || !IsFightableHostile(member, creature))
            continue;
        uint32 const path = PatrolPathOf(creature);
        if (!path)
            continue;
        auto const [walk, fresh] = controller.PatrolState().Walks.try_emplace(creature->GetGUID());
        if (fresh)
            walk->second = PatrolTrackOf(creature, path, LOOP_SEC);
        if (BotPatrolRules::Roams(walk->second, WATCH_ROAM_YD)
            && BotPatrolRules::WalkYd(walk->second, { x, y }) <= radius + creature->GetCombatReach()
            && std::fabs(creature->GetPositionZ() - z) <= 2.0f * BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
            return creature;
    }
    return nullptr;
}

bool BotPatrolOrders::HoldsAside(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run, uint32 now)
{
    constexpr uint32 ASIDE_TEST_MS = 1000;
    constexpr double ASIDE_LOOK_SEC = 15.0;
    if (!run.PullRoute.KeyLevel || tank->IsInCombat() || tank->GetVictim())
        return false;
    Aside& aside = controller.PatrolState().Asides[run.Group];
    if (aside.TestedMs && getMSTimeDiff(aside.TestedMs, now) < ASIDE_TEST_MS)
        return aside.Walks;
    bool const walked = aside.Walks && getMSTimeDiff(aside.TestedMs, now) < 2 * ASIDE_TEST_MS;
    aside.TestedMs = now ? now : 1;
    if (walked && tank->GetExactDist2d(aside.Place) > 1.0f)
        return true;
    aside.Walks = false;
    FightPlace const place = PlaceOf(tank, run, { tank->GetPosition() }, {}, false, ASIDE_LOOK_SEC);
    if (!place.Moved || !BotAI::MayMoveBot(tank, MoveOwner::Run, "dungeon_hold_aside"))
        return false;
    aside.Walks = true;
    aside.Place = place.Pos;
    RunRow("pull", "hold_aside", tank, run.Group, run.InstanceId).UInt("spawn_id", place.By ? uint32(place.By->GetSpawnId()) : 0).Real("patrol_s", place.PatrolSec)
        .Real("x", place.Pos.GetPositionX()).Real("y", place.Pos.GetPositionY()).Real("yd", tank->GetExactDist2d(place.Pos)).Emit();
    BotSteer::MoveTo(tank, place.Pos.GetPositionX(), place.Pos.GetPositionY(), place.Pos.GetPositionZ(), "dungeon_hold_aside");
    return true;
}

Creature* BotPatrolOrders::ComesBy(Player* member, BotDungeonMgr::Run const& run, float x, float y, float z, float radius, float sec)
{
    if (!run.PullRoute.KeyLevel)
        return nullptr;
    auto const always = [](BotPatrolRules::TrackPoint const&) { return true; };
    for (auto const& [spawnId, creature] : member->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || creature->GetExactDist2d(x, y) > radius + creature->GetCombatReach() + sec * creature->GetSpeed(MOVE_RUN)
            || std::fabs(creature->GetPositionZ() - z) > 2.0f * BOT_DUNGEON_CLEAR_SPOT_HEIGHT
            || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || !IsFightableHostile(member, creature))
            continue;
        uint32 const path = PatrolPathOf(creature);
        if (path && BotPatrolRules::FirstReach(PatrolTrackOf(creature, path, sec), x, y, radius + creature->GetCombatReach(), 0.0f, sec, always) >= 0.0f)
            return creature;
    }
    return nullptr;
}

BotPatrolRules::Passing BotPatrolOrders::PassingOn(Player* tank, BotDungeonMgr::Run const& run, std::vector<BotPatrolRules::TrackPoint> const& way, Creature*& by)
{
    float const pace = std::max(1.0f, BotPaceOrders::FootSpeed(tank));
    BotPatrolRules::Fetch const fetch{ {}, 0.0f, way, FETCH_PACK_YD,
        run.Chain.Escort.IsEmpty() && (run.Chain.PartyPlaceSet || !run.Chain.PartyPlaceAsked) ? 0.0f : FETCH_ESCORT_YD };
    std::vector<Creature*> creatures;
    std::vector<BotPatrolRules::Patrol> const patrols = PatrolsBy(tank, run, way, fetch.Seconds(pace * FETCH_SLOW_SHARE) + 1.0f, nullptr, FETCH_MARGIN_YD,
        nullptr, &creatures);
    Map* const map = tank->GetMap();
    BotPatrolRules::Passing least;
    for (float const share : { 1.0f, FETCH_SLOW_SHARE })
        if (BotPatrolRules::Passing const passing = BotPatrolRules::PassingOf(fetch, patrols, pace * share, 0.0f,
            [&](BotPatrolRules::TrackPoint const& from, BotPatrolRules::TrackPoint const& to) { return InSight(map, tank, from, to); }); passing.ClearYd < least.ClearYd)
            least = passing;
    by = least.By < creatures.size() ? creatures[least.By] : nullptr;
    return least;
}

bool BotPatrolOrders::FightClear(Player* tank, BotDungeonMgr::Run const& run, Position const& place)
{
    StandWatch const watch = WatchOf(tank, place, [&](Creature const* creature)
        { return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end(); }, 0.0f, 0.0);
    return ReachedAt(tank, watch, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ()) < 0.0f;
}

BotPatrolRules::RunBack BotPatrolOrders::RunBackAnswer(BotInstanceController& controller, Player* member, BotDungeonMgr::Run const& run,
    std::vector<BotPatrolRules::Point> const& way, uint32 now)
{
    using BotPatrolRules::RunBack;
    if (!run.PullRoute.KeyLevel || way.size() < 2)
        return RunBack::Goes;
    Pass& pass = controller.PatrolState().RunBacks[member->GetGUID()];
    if (pass.AskedMs && getMSTimeDiff(pass.AskedMs, now) > PASS_GAP_MS)
        pass = Pass();
    pass.AskedMs = now ? now : 1;
    std::vector<BotPatrolRules::Point> const ahead = BotPatrolRules::FirstOf(way, RUN_BACK_LOOK_YD);
    std::vector<BotPatrolRules::Point> const next = BotPatrolRules::FirstOf(way, RUN_BACK_STOP_YD);
    float const speed = std::max(1.0f, member->GetSpeed(MOVE_RUN));
    float const seconds = std::max(RUN_BACK_FREE_SEC, BotPatrolRules::LengthOf(ahead) / speed) + 1.0f;
    Creature const* by = nullptr;
    bool near = false;
    bool comes = false;
    auto const always = [](BotPatrolRules::TrackPoint const&) { return true; };
    for (auto const& [patrol, path] : PatrolsNear(member, run, false))
    {
        if (std::fabs(patrol->GetPositionZ() - member->GetPositionZ()) > 2.0f * BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
            continue;
        std::vector<BotPatrolRules::TrackPoint> const track = PatrolTrackOf(patrol, path, seconds);
        float const reach = PassReach(patrol, member);
        if (BotPatrolRules::Meets(ahead, speed, 0.0f, track, reach, 0.0f))
            by = by ? by : patrol;
        near = near || BotPatrolRules::Meets(next, speed, 0.0f, track, reach, 0.0f);
        comes = comes || BotPatrolRules::FirstReach(track, member->GetPositionX(), member->GetPositionY(), reach, 0.0f, RUN_BACK_FREE_SEC, always) >= 0.0f;
    }
    uint32 const waitedMs = pass.SinceMs ? getMSTimeDiff(pass.SinceMs, now) : 0;
    RunBack const answer = BotPatrolRules::RunBackOf(near, by != nullptr, pass.Holds, comes, waitedMs, RUN_BACK_WAIT_MS);
    bool const holds = answer != RunBack::Goes;
    if (holds && !pass.SinceMs)
        pass.SinceMs = now ? now : 1;
    // The wait is one patrol's: with the way clear the next one has its own.
    if (!holds && !by)
        pass.SinceMs = 0;
    if (holds != pass.Holds)
    {
        BotEvent row = RunRow("pull", "patrol_pass", member, run.Group, run.InstanceId);
        row.Str("result", answer == RunBack::Holds ? "holds" : answer == RunBack::Back ? "back" : by ? "gave_up" : "goes").Str("walk", "run_back").UInt("waited_ms", waitedMs);
        if (by)
            row.UInt("entry", by->GetEntry()).UInt("spawn_id", uint32(by->GetSpawnId())).Real("patrol_yd", member->GetExactDist2d(by));
        row.Emit();
    }
    pass.Holds = holds;
    return answer;
}

std::vector<PatrolJoin> BotPatrolOrders::Joiners(Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack,
    Position const* stand, double fightSec, bool walks)
{
    std::vector<PatrolJoin> out;
    if (pack.empty())
        return out;
    auto const planned = [&](Creature const* creature) { return std::find(pack.begin(), pack.end(), creature) != pack.end(); };
    float const fight = fightSec < 0.0 ? WATCH_MAX_SEC : std::min(float(fightSec), WATCH_MAX_SEC);
    // The stand moves off a patrol's way when a free spot is near; the walk to it still crosses that way.
    std::vector<ObjectGuid> own;
    for (Creature const* const creature : pack)
        own.push_back(creature->GetGUID());
    FightPlace const fought = PlaceOf(tank, run, stand ? std::vector<Position>{ *stand } : PlacesOf(pack), own, walks, fight);
    BotPatrolRules::GatherCourse const course = CourseOf(tank, pack, fought.Pos, fight, walks);

    Map* const map = tank->GetMap();
    auto const sees = [&](BotPatrolRules::TrackPoint const& from, BotPatrolRules::TrackPoint const& to) { return InSight(map, tank, from, to); };
    BotPatrolRules::TrackPoint const at = course.Way.back();
    float const trackSec = std::max(course.LeadYd / GATHER_SLOWEST_YD_PER_SEC + fight, course.Yards() / GATHER_SLOWEST_YD_PER_SEC);
    std::vector<Creature*> standing;
    for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || planned(creature) || IsEncounterBoss(creature) || std::none_of(course.Way.begin(), course.Way.end(), [&](BotPatrolRules::TrackPoint const& point) { return creature->GetExactDist2d(point.X, point.Y) <= BOT_DUNGEON_ROAM_SEARCH_YARDS; })
            || !IsFightableHostile(tank, creature))
            continue;
        float const aggro = AggroRadius(creature, tank);
        float const yd = creature->GetExactDist2d(at.X, at.Y);
        if (uint32 const path = PatrolPathOf(creature))
            if (std::vector<BotPatrolRules::TrackPoint> const track = PatrolTrackOf(creature, path, std::max(trackSec, fought.UntilSec)); BotPatrolRules::Roams(track, WATCH_ROAM_YD))
            {
                BotPatrolRules::Coming coming = BotPatrolRules::Comes(course, track, aggro, aggro + BOT_DUNGEON_PARTY_SPREAD_YD,
                    { 8.0f, 7.0f, 6.0f, 5.0f, GATHER_SLOWEST_YD_PER_SEC }, sees);
                if (!fought.Clear)
                {
                    BotPatrolRules::Nearest const nearest = BotPatrolRules::NearestOf(track, at.X, at.Y, fought.FromSec, fought.UntilSec,
                        [&](BotPatrolRules::TrackPoint const& from) { return sees(from, at); });
                    if (float const chance = BotPatrolRules::StandChance(nearest.Yd, aggro + BOT_DUNGEON_PARTY_SPREAD_YD,
                        BotPatrolRules::StandReach(aggro, BOT_DUNGEON_PARTY_SPREAD_YD, WATCH_SHORT_YD, WATCH_AREA_YD, PASS_MARGIN_YD)); chance > coming.Chance)
                        coming = { chance, std::max(0.0f, nearest.Sec - course.LeadYd / std::max(1.0f, tank->GetSpeed(MOVE_RUN))) };
                }
                if (coming.Chance > 0.0f)
                    out.push_back({ creature, uint32(coming.Sec * 1000.0f), yd, BotPatrolRules::JoinChance(coming.Chance), uint32(out.size()) });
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
    if (BotPatrolRules::GoesWithPuller(run.Pull.WalkGather && run.Chain.ChainGathering, run.Pull.WalkLegIdx, run.Pull.WalkLegs.size()))
    {
        stand.UntilMs = 0;
        return false;
    }
    if (stand.UntilMs && int32(stand.UntilMs - now) > 0 && (stand.Far || member->GetExactDist2d(stand.X, stand.Y) > 1.0f))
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
    bool const wasFar = stand.Far && member->GetExactDist2d(stand.X, stand.Y) <= STAND_KEEP_YD;
    stand.Far = false;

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
    bool far = false;
    if (!found)
    {
        uint32 const path = PatrolPathOf(patrol);
        float const horizonSec = float(STAND_HORIZON_MS) / 1000.0f;
        std::vector<BotPatrolRules::TrackPoint> const track = path ? PatrolTrackOf(patrol, path, horizonSec)
            : std::vector<BotPatrolRules::TrackPoint>{ { patrol->GetPositionX(), patrol->GetPositionY(), 0.0f, patrol->GetPositionZ() } };
        // A member that strikes in melee keeps to the pack on the tank.
        Unit const* const victim = member->GetVictim();
        float const ringYd = victim && member->IsWithinMeleeRange(victim) ? STAND_OFFSET_YD : STAND_FAR_RING_YD;
        auto const heightAt = [&](BotPatrolRules::Point at) { return map->GetHeight(member->GetPhaseShift(), at.X, at.Y, tank->GetPositionZ() + 4.0f, true, 10.0f); };
        BotPatrolRules::FarPlace const place = BotPatrolRules::FarthestPlace(track, { tank->GetPositionX(), tank->GetPositionY() },
            { member->GetPositionX(), member->GetPositionY() }, ringYd, horizonSec, STAND_FAR_GAIN_YD, [&](BotPatrolRules::Point at)
        {
            float const pz = heightAt(at);
            if (pz <= INVALID_HEIGHT || std::fabs(pz - tank->GetPositionZ()) > 3.0f || !map->isInLineOfSight(member->GetPhaseShift(), tank->GetPositionX(),
                tank->GetPositionY(), tank->GetPositionZ() + 2.0f, at.X, at.Y, pz + 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                return false;
            // No other creature that waits is nearer to the place than its aggro radius.
            return std::none_of(map->GetCreatureBySpawnIdStore().begin(), map->GetCreatureBySpawnIdStore().end(), [&](auto const& spawned)
            {
                Creature* const creature = spawned.second;
                return creature && creature != patrol && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat()
                    && creature->HasReactState(REACT_AGGRESSIVE) && std::fabs(creature->GetPositionZ() - pz) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT
                    && creature->GetExactDist2d(at.X, at.Y) <= AggroRadius(creature, member) + STAND_EXTRA_YD && IsFightableHostile(member, creature);
            });
        });
        if (place.Set)
        {
            stand.X = place.At.X;
            stand.Y = place.At.Y;
            stand.Z = heightAt(place.At);
            found = far = true;
        }
        // At its far place already: it stays there until the patrol has gone by.
        else if (wasFar)
        {
            stand.Far = true;
            stand.UntilMs = now + STAND_TEST_MS;
            x = stand.X;
            y = stand.Y;
            z = stand.Z;
            return true;
        }
    }
    RunRow("pull", "patrol_stand", member, run.Group, run.InstanceId).Str("result", far ? "moved_far" : found ? "moved" : "no_spot")
        .UInt("entry", patrol->GetEntry()).UInt("spawn_id", uint32(patrol->GetSpawnId())).UInt("return_ms", returnMs)
        .Real("patrol_yd", member->GetExactDist2d(patrol)).Real("tank_yd", member->GetExactDist2d(tank))
        .Real("x", found ? stand.X : 0.0f).Real("y", found ? stand.Y : 0.0f).Emit();
    if (!found)
        return false;
    stand.Far = far;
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

bool BotPatrolOrders::FetchMeets(Player* puller, BotDungeonMgr::Run const& run, std::vector<BotPatrolRules::Point> const& way)
{
    std::vector<BotPatrolRules::Point> const both = BotPatrolRules::OutAndBack(way);
    float const speed = std::max(1.0f, puller->GetSpeed(MOVE_RUN));
    float const seconds = BotPatrolRules::LengthOf(both) / speed + 1.0f;
    for (auto const& [patrol, path] : OffRoutePatrols(puller, run))
        if (BotPatrolRules::Meets(both, speed, 0.0f, PatrolTrackOf(patrol, path, seconds), PassReach(patrol, puller), 0.0f))
            return true;
    return false;
}

bool BotPatrolOrders::WalkHolds(BotInstanceController& controller, Player* puller, BotDungeonMgr::Run const& run, float x, float y, float z,
    char const* walk, bool walksOn)
{
    if (!run.PullRoute.KeyLevel || !run.Guided
        || !BotPatrolRules::WalkLooks(BotPrepOrders::FightsForErrand(run, puller), walksOn, !puller->getAttackers().empty()))
        return false;
    uint32 const maxMs = walksOn ? WALK_ON_WAIT_MS : PASS_MAX_MS;
    uint32 const now = getMSTime();
    Pass& pass = controller.PatrolState().Passes[run.Group];
    if (pass.AskedMs && getMSTimeDiff(pass.AskedMs, now) < PASS_ASK_MS)
    {
        if (pass.Holds)
            BotInstanceLog::Because("patrol");
        return pass.Holds;
    }
    if (pass.SinceMs && getMSTimeDiff(pass.AskedMs, now) > PASS_GAP_MS)
        pass = Pass();
    pass.AskedMs = now ? now : 1;
    uint32 const waitedMs = pass.SinceMs ? getMSTimeDiff(pass.SinceMs, now) : 0;
    bool const held = pass.Holds;
    pass.Holds = false;
    int32 delay = 0;
    Creature* by = nullptr;
    std::vector<std::pair<Creature*, uint32>> const patrols = OffRoutePatrols(puller, run);
    if (!patrols.empty() && waitedMs < maxMs)
    {
        std::vector<BotPatrolRules::Point> way{ { puller->GetPositionX(), puller->GetPositionY() } };
        Movement::PointsArray points;
        if (BotSteer::WalkedPath(puller, x, y, z, points))
            for (G3D::Vector3 const& p : points)
                way.push_back({ p.x, p.y });
        else
            way.push_back({ x, y });
        float const speed = std::max(1.0f, puller->GetSpeed(MOVE_RUN));
        // On a walk out of the members' fight nobody follows the puller.
        float const tail = walksOn && BotPrepOrders::FightsForErrand(run, puller) ? 0.0f : TailOf(puller);
        uint32 const maxSec = (maxMs - waitedMs) / 1000;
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
    if (pass.Holds)
        BotInstanceLog::Because("patrol");
    return pass.Holds;
}
