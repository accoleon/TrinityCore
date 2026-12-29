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

#include "BotShelterOrders.h"
#include "BotAI.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonRoute.h"
#include "BotEncounterBoss.h"
#include "BotGroupEvent.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotOutputModel.h"
#include "BotPassageOrders.h"
#include "BotPatrolOrders.h"
#include "BotPullApproachOrders.h"
#include "BotRootBreak.h"
#include "BotShelterPlan.h"
#include "BotSteer.h"
#include "BotWakeGate.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <string_view>
#include <tuple>
#include <utility>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotShelterPlan::InEllipse;
    using BotShelterPlan::ShelterAt;
    using Run = BotInstanceController::Run;

    constexpr uint32 EVAL_MS = 1000;        // the tank's lead and leave gate are re-measured this often
    constexpr uint32 SLACK_MS = 3000;       // a walk into a shelter must end this long before the hazard
    constexpr uint32 MIN_LEAD_MS = 6000;    // the seek starts at least this long before the hazard
    constexpr uint32 RELOG_MS = 5000;       // a held leave decision is written again after this
    constexpr uint32 KEEP_MS = 60000;       // a closed shelter order stays on the board this long
    constexpr uint32 NONE_AGAIN_MS = 1000;  // and for one that found none and no way back to its tank
    constexpr uint32 WAIT_PLAN_MS = 500;    // a shelter is looked for this often for a member waiting outside a hazard
    constexpr float SEARCH_YD = 120.0f;     // shelters farther than this in a straight line are not path-tested
    constexpr float ENTRY_PROBE_YD = 15.0f; // a member whose walk enters the hazard's area within this far stands at its edge
    constexpr uint32 THROUGH_EVAL_MS = 250; // whether a draw goes on through the hazard is asked again this often
    constexpr uint32 ENTRY_EVAL_MS = 500;   // its wait there is decided this often
    constexpr float OPEN_TOGETHER_YD = 40.0f;  // the party is together at the edge of an area nobody is in: in the healer's reach
    constexpr std::size_t LEAVE_SHELTERS = 3; // the shelters nearest a pack that are path-tested as the fight's shelter
    constexpr float DRAW_BACK_YD = 40.0f;   // the puller of a gather walks at most this far back out of the hazard's reach
    constexpr float EDGE_CLEAR_YD = 6.0f;   // and stands this far before its edge: the members strike round it
    constexpr float INSIDE_MARGIN_YD = 1.0f; // a member this far inside the rim has arrived
    constexpr uint32 EXPOSED_MS = 15000;    // the hazard this near: time to break a prison and to walk to a shelter
    using BotShelterPlan::ON_SPOT_YD;       // or this near its spot
    constexpr uint32 PRISON_WALK_MAX_MS = 6000;  // a longer walk to a shelter does not start the seek for a prison earlier
    constexpr uint32 PRISON_LOOK_MS = BotShelterPlan::PRISON_HELD_MS + PRISON_WALK_MAX_MS + BotShelterPlan::PRISON_SPARE_MS;
    constexpr uint32 FREES_HOLD_MS = 700;   // a member breaking a prison first is asked again every tick; its shelter order takes over this long after the last
    constexpr uint32 AWAY_LEAD_MS = 10000;  // the lead of a party at the end of a walk that led it away from its shelter
    constexpr uint32 ENTER_SLACK_MS = 1000; // a member waiting before a pack on the way to its shelter goes in this long before it must

    char const* PhaseName(BotShelterState::Phase phase)
    {
        switch (phase)
        {
            case BotShelterState::Phase::Warning: return "warning";
            case BotShelterState::Phase::Wind: return "wind";
            default: return "calm";
        }
    }

    /// The instance's shelter state on \a map for \a run, false when it reports none. A cycle nobody has started is none, unless \a waiting.
    /// A shelter a creature's fight opens counts once the run has that creature in its pack, or is asked about pulling it (\a target).
    bool ReadState(Map* map, Run const& run, BotShelterState& out, bool waiting = false, Unit const* target = nullptr)
    {
        InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
        InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
        if (!InstanceBotInfo::Of(script).GetShelterState(out) || (!out.running && !waiting))
            return false;
        BotShelterPlan::KeepOpened(out.shelters, [&](ObjectGuid const& opener)
        {
            return (target && target->GetGUID() == opener) || std::find(run.Pack.begin(), run.Pack.end(), opener) != run.Pack.end();
        });
        return !out.shelters.empty();
    }

    /// The ground under (x, y), searched down from above \a refZ; \a refZ when there is none.
    float GroundZ(Player* bot, float x, float y, float refZ)
    {
        float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, refZ + 20.0f, true, 60.0f);
        return z > INVALID_HEIGHT ? z : refZ;
    }

    /// The walked length of \a bot's navmesh path to (x, y, z); false when the path does not get there.
    bool PathYd(Player* bot, float x, float y, float z, float& outYd, float* outEndZ = nullptr,
        std::vector<BotShelterPlan::Point>* outPoints = nullptr)
    {
        PathGenerator path(bot);
        if (!path.CalculatePath(x, y, z, false))
            return false;
        if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_BLANK))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        float yd = 0.0f;
        for (size_t i = 1; i < points.size(); ++i)
            yd += (points[i] - points[i - 1]).length();
        outYd = yd;
        if (outEndZ && !points.empty())
            *outEndZ = points.back().z;
        if (outPoints)
            for (G3D::Vector3 const& point : points)
                outPoints->emplace_back(point.x, point.y);
        return true;
    }

    /// The walk time over \a yd at the bot's run speed, at least the base run speed: a snare of the moment does not
    /// stretch the estimate (the party lead would otherwise cover the whole calm).
    uint32 WalkMs(Player* bot, float yd)
    {
        float const speed = std::max(baseMoveSpeed[MOVE_RUN], bot->GetSpeed(MOVE_RUN));
        return uint32(yd / speed * 1000.0f);
    }

    /// How long before the hazard a pull that ends at shelter \a index of \a state is over: one the pull opens stands before the party seeks it.
    uint32 PullSlackMs(BotShelterState const& state, int32 index)
    {
        return index >= 0 && !state.shelters[index].Opener.IsEmpty() ? MIN_LEAD_MS : SLACK_MS;
    }

    /// The calm between two hazards of \a state.
    uint32 CalmMs(BotShelterState const& state)
    {
        return state.periodMs > state.windMs + SLACK_MS ? state.periodMs - state.windMs - SLACK_MS : 0;
    }

    /// Adds to \a idle the shelters behind creatures \a bot's party has passed (`BotPassageOrders::PassedBefore`): nobody walks back to one.
    void AddPassed(Player* bot, Run const& run, BotShelterPlan::IdleReach& idle)
    {
        BotShelterState state;
        BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
        BotInstanceController* const controller = entry ? entry.Controller() : nullptr;
        if (!controller || !ReadState(bot->GetMap(), run, state))
            return;
        for (BotShelterEllipse const& e : state.shelters)
            if (BotPassageOrders::PassedBefore(*controller, bot, run, e.X, e.Y))
            {
                BotHazard::EscapeShape shape;
                shape.X = e.X;
                shape.Y = e.Y;
                shape.Radius = BotShelterPlan::PASSED_SHELTER_YD;
                idle.Left.push_back(shape);
            }
    }

    /// The reach of the creatures round \a bot that are not in a fight: an aggressive creature starts one with a member that
    /// walks into it. The run's own pack and the route pull of \a target are no part of it.
    BotShelterPlan::IdleReach IdleOf(Player* bot, Run const& run, Unit const* target = nullptr)
    {
        BotShelterPlan::IdleReach idle;
        auto const check = [bot](Unit* unit)
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && IsFightableHostile(bot, creature) && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE);
        };
        std::vector<Unit*> found;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
        Cell::VisitAllObjects(bot, searcher, SEARCH_YD);

        BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
        Creature const* const head = target ? target->ToCreature() : nullptr;
        BotDungeonRoute::Pull const* const pull = route && head ? route->PullOfSpawn(head->GetSpawnId()) : nullptr;
        for (Unit* const unit : found)
        {
            Creature* const creature = unit->ToCreature();
            if (creature == head || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                continue;
            if (pull && route->PullOfSpawn(creature->GetSpawnId()) == pull)
                continue;
            BotHazard::EscapeShape shape;
            shape.X = creature->GetPositionX();
            shape.Y = creature->GetPositionY();
            shape.Radius = AggroRadius(creature, bot);
            // One that has not begun a fight with the bot inside its reach does not see it there.
            if (bot->GetExactDist2d(creature) <= shape.Radius)
                continue;
            bool const left = BotDungeonRoute::WalksPast(route, creature->GetSpawnId(), IsEncounterBoss(creature), false);
            (left ? idle.Left : idle.Later).push_back(shape);
        }
        AddPassed(bot, run, idle);
        return idle;
    }

    /// The nearest shelter of \a state to \a bot by path among those \a accept takes, one that draws no idle creature
    /// (\a idle) before one that draws a creature the run fights later; -1 when none is reachable.
    template <typename Accept>
    int32 NearestByPath(Player* bot, BotShelterState const& state, BotShelterPlan::IdleReach const& idle, Accept accept, float& outYd)
    {
        int32 best = -1;
        uint32 bestDraws = 0;
        outYd = 0.0f;
        for (size_t i = 0; i < state.shelters.size(); ++i)
        {
            BotShelterEllipse const& e = state.shelters[i];
            if (!accept(e))
                continue;
            if (bot->GetExactDist2d(e.X, e.Y) > SEARCH_YD)
                continue;
            float const z = GroundZ(bot, e.X, e.Y, bot->GetPositionZ());
            float yd = 0.0f;
            std::vector<BotShelterPlan::Point> points;
            if (!PathYd(bot, e.X, e.Y, z, yd, nullptr, &points))
                continue;
            uint32 const draws = BotShelterPlan::Draws(idle, { e.X, e.Y }, points);
            if (draws > 1)
                continue;
            if (best < 0 || std::tie(draws, yd) < std::tie(bestDraws, outYd))
            {
                best = int32(i);
                bestDraws = draws;
                outYd = yd;
            }
        }
        return best;
    }

    /// The walked length from (x, y, z) to the shelter nearest to it by path, among the LEAVE_SHELTERS nearest as the crow
    /// flies; one that draws an idle creature (\a idle) only when each of them does. No way at all from a place on a shelter. False when
    /// none is reached.
    bool ShelterYdFrom(Player* bot, BotShelterState const& state, BotShelterPlan::IdleReach const& idle, float x, float y, float z, float& outYd, int32& outIndex)
    {
        std::vector<std::pair<float, int32>> near;
        for (std::size_t i = 0; i < state.shelters.size(); ++i)
            near.emplace_back(std::hypot(state.shelters[i].X - x, state.shelters[i].Y - y), int32(i));
        std::sort(near.begin(), near.end());
        near.resize(std::min(near.size(), LEAVE_SHELTERS));
        auto const draws = [&](std::pair<float, int32> const& entry)
        {
            BotShelterPlan::Point const at{ state.shelters[entry.second].X, state.shelters[entry.second].Y };
            return BotShelterPlan::Draws(idle, at, { at }) != 0;
        };
        if (int32 const on = ShelterAt(state.shelters, x, y, 0.0f); on >= 0 && !draws({ 0.0f, on }))
        {
            outYd = 0.0f;
            outIndex = on;
            return true;
        }
        if (!std::all_of(near.begin(), near.end(), draws))
            std::erase_if(near, draws);
        outIndex = -1;
        for (std::size_t i = 0; i < near.size(); ++i)
        {
            BotShelterEllipse const& e = state.shelters[near[i].second];
            if (near[i].first > SEARCH_YD || (outIndex >= 0 && near[i].first >= outYd))
                break;
            PathGenerator path(bot);
            if (!path.CalculatePath(x, y, z, e.X, e.Y, GroundZ(bot, e.X, e.Y, z), false)
                || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_BLANK)))
                continue;
            Movement::PointsArray const& points = path.GetPath();
            float yd = 0.0f;
            for (std::size_t p = 1; p < points.size(); ++p)
                yd += (points[p] - points[p - 1]).length();
            if (outIndex < 0 || yd < outYd)
            {
                outYd = yd;
                outIndex = near[i].second;
            }
        }
        return outIndex >= 0;
    }

    /// The walked yards from \a tank to \a target before the way leaves the hazard's reach, and where it does; none when \a target stands
    /// in its reach or no path leads there.
    std::optional<float> OutYd(Player* tank, BotShelterState const& state, Unit const* target, BotShelterPlan::Point& out)
    {
        if (state.Reaches(target->GetAreaId(), *target))
            return std::nullopt;
        float yd = 0.0f;
        std::vector<BotShelterPlan::Point> points;
        if (!PathYd(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), yd, nullptr, &points))
            return std::nullopt;
        return BotShelterPlan::ExposedYd(points, state.edge, out);
    }

    /// The shelter the tank walks on to while the hazard would meet its way to \a target: the one nearest the target that it reaches in
    /// time, waking nothing (`BotShelterPlan::WalksOn`); -1 for none.
    int32 ShelterOnWay(Player* tank, BotShelterState const& state, Run const& run, Unit const* target, float& outYd)
    {
        BotShelterPlan::IdleReach const idle = IdleOf(tank, run);
        float const hereYd = tank->GetExactDist2d(target);
        int32 best = -1;
        float bestYd = 0.0f;
        for (std::size_t i = 0; i < state.shelters.size(); ++i)
        {
            BotShelterEllipse const& e = state.shelters[i];
            float const leftYd = target->GetExactDist2d(e.X, e.Y);
            if ((best >= 0 && leftYd >= bestYd) || hereYd - leftYd < BotShelterPlan::WALK_ON_MIN_YD || tank->GetExactDist2d(e.X, e.Y) > SEARCH_YD)
                continue;
            float yd = 0.0f;
            std::vector<BotShelterPlan::Point> points;
            if (!PathYd(tank, e.X, e.Y, GroundZ(tank, e.X, e.Y, tank->GetPositionZ()), yd, nullptr, &points)
                || !BotShelterPlan::WalksOn(WalkMs(tank, yd), SLACK_MS, state.msUntilWind, hereYd - leftYd)
                || BotShelterPlan::Draws(idle, { e.X, e.Y }, points) || BotPatrolOrders::WalkMeets(tank, run, e.X, e.Y))
                continue;
            best = int32(i);
            bestYd = leftYd;
            outYd = yd;
        }
        return best;
    }

    /// \a member's slot in its group (0..), for the spread of the spots round a shelter's centre.
    uint32 SlotOf(Player* member)
    {
        uint32 slot = 0;
        if (Group* const group = member->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                if (reference.GetSource() == member)
                    return slot;
                ++slot;
            }
        return slot;
    }

    /// The open shelter order of \a bot, or null.
    Order* OpenOf(BotOrder::Board& board, ObjectGuid bot)
    {
        for (Order const& order : std::as_const(board).Of(OrderKind::Shelter))
            if (order.Bot == bot && BotOrder::IsOpen(order.State))
                return board.Find(order.Id);
        return nullptr;
    }

    /// Closes the open shelter orders of \a group's run: a member that reached its shelter landed its order.
    void CloseOrders(BotOrder::Board& board, ObjectGuid group, uint32 now)
    {
        std::vector<uint64> ids;
        for (Order const& order : std::as_const(board).Of(OrderKind::Shelter))
            if (order.Party == group && BotOrder::IsOpen(order.State))
                ids.push_back(order.Id);
        for (uint64 const id : ids)
            if (Order* const order = board.Find(id))
                board.SetState(*order, order->Shelter.Arrived ? OrderState::Landed : OrderState::Expired,
                    order->Shelter.Arrived ? Reason::None : Reason::Deadline, now);
    }

    BotEvent ShelterRow(char const* type, Player* actor, Run const& run, BotShelterState const& state)
    {
        BotEvent ev("Dungeon", "shelter", type);
        ev.Bot(actor).By("bot");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.UInt("cycle", state.cycle).Str("phase", PhaseName(state.phase)).UInt("ms_until_wind", state.msUntilWind)
            .UInt("ms_until_calm", state.msUntilCalm);
        return ev;
    }

    /// The shelter phase of a bot's run, with the controller held while this object lives.
    class PartyRef
    {
    public:
        explicit PartyRef(Player const* bot)
        {
            if (!bot || !bot->IsInWorld())
                return;
            _run = BotRunRef::OfBot(bot->GetGUID());
            if (!_run.Member() || !_run || _run->Ending || _run->MapId != bot->GetMapId())
                return;
            BotShelterOrders::State& state = _run.Controller()->ShelterState();
            if (auto const it = state.Parties.find(_run->Group); it != state.Parties.end())
                _party = &it->second;
        }
        explicit operator bool() const { return _party != nullptr; }
        BotShelterOrders::Party* operator->() const { return _party; }
        BotShelterOrders::Party& operator*() const { return *_party; }
        Run const& RunOf() const { return *_run; }
        /// Whether the party seeks shelter and \a bot stands in the hazard's area; not while \a bot breaks a prison first.
        bool Seeks(Player const* bot) const { return SeeksAtAll(bot) && !Frees(bot->GetGUID()); }
        bool Frees(ObjectGuid bot) const
        {
            auto const it = _party->Members.find(bot);
            return it != _party->Members.end() && it->second.FreesMs && getMSTimeDiff(it->second.FreesMs, getMSTime()) < FREES_HOLD_MS;
        }
        bool SeeksAtAll(Player const* bot) const { return _party && _party->Active && _party->Seek && bot->GetAreaId() == _party->AreaId && _party->Edge.PastYd(bot->GetPositionX(), bot->GetPositionY()) >= 0.0f; }
        Order const* OrderOf(ObjectGuid bot) const { return OpenOf(_run.Controller()->OrderBoard(), bot); }

    private:
        BotRunRef _run;
        BotShelterOrders::Party* _party = nullptr;
    };

    /// Whether \a bot stands in one of \a state's shelters, free to walk and on no walk out of a hazard yet.
    bool LetsStrikeCome(Player* bot, BotShelterState const& state)
    {
        BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
        return ai && !ai->IsHazardEscaping() && !bot->HasUnitState(UNIT_STATE_ROOT)
            && ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f) >= 0;
    }

    /// Whether \a hazard is a creature's cast at an area \a bot still walks out of in time later.
    bool StrikeFarOff(Player* bot, BotHazard::Hazard const& hazard)
    {
        if (!BotHazard::IsCastArea(hazard) || hazard.Moving || hazard.HalfWidth > 0.0f)
            return false;
        BotHazard::EscapeShape const shape = BotHazard::ShapeOf(bot, hazard);
        float const exitYd = shape.Radius + BotShelterPlan::SPOT_CLEARANCE_YD - bot->GetExactDist2d(shape.X, shape.Y);
        return BotShelterPlan::StaysUnder(shape.StrikesInSec, exitYd, bot->GetSpeed(MOVE_RUN));
    }

    /// \a bot's view of the shelters and the ground hazards round it. The effect its own victim carries is no shape: every
    /// spot that keeps a melee member on the victim is inside it, as for the hazard escape. An area the victim is casting
    /// (`bot_hazard_spell_area`) is one: the member leaves it until the cast has landed. An effect a shelter consists of is one
    /// for every other shelter only.
    BotShelterPlan::View ViewOf(Player* bot, BotShelterState const& state, BotShelterPlan::IdleReach idle = {})
    {
        bool const sheltered = LetsStrikeCome(bot, state);
        BotShelterPlan::View view;
        view.Bot = { bot->GetPositionX(), bot->GetPositionY() };
        Unit const* const victim = bot->GetVictim();
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
        {
            if (!hazard.Source || (!hazard.Frontal && !hazard.HasPoint && !hazard.TriggerSpellId && hazard.Source == victim))
                continue;
            if (sheltered && StrikeFarOff(bot, hazard))
                continue;
            auto const shelter = std::find_if(state.shelters.begin(), state.shelters.end(), [&hazard](BotShelterEllipse const& e)
                { return !e.Effect.IsEmpty() && e.Effect == hazard.Source->GetGUID(); });
            if (shelter != state.shelters.end())
                view.Effects.push_back({ int32(shelter - state.shelters.begin()), BotHazard::ShapeOf(bot, hazard) });
            else
                view.Shapes.push_back(BotHazard::ShapeOf(bot, hazard));
        }
        view.Idle = std::move(idle);
        view.Shelters = state.shelters;
        view.SpeedYd = std::max(baseMoveSpeed[MOVE_RUN], bot->GetSpeed(MOVE_RUN));
        view.HealthPct = bot->GetHealthPct();
        view.ReachYd = float(state.msUntilCalm) / 1000.0f * view.SpeedYd;
        view.HazardInSec = float(state.msUntilWind) / 1000.0f;
        view.Path = [bot](BotShelterPlan::Point from, BotShelterPlan::Point to, std::vector<BotShelterPlan::Point>& points, float& yd)
        {
            float const refZ = bot->GetPositionZ();
            bool const own = std::hypot(from.first - bot->GetPositionX(), from.second - bot->GetPositionY()) < 0.1f;
            PathGenerator path(bot);
            if (!path.CalculatePath(from.first, from.second, own ? refZ : GroundZ(bot, from.first, from.second, refZ),
                to.first, to.second, GroundZ(bot, to.first, to.second, refZ), false)
                || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_BLANK)))
                return false;
            Movement::PointsArray const& walked = path.GetPath();
            points.clear();
            yd = 0.0f;
            for (std::size_t i = 0; i < walked.size(); ++i)
            {
                points.emplace_back(walked[i].x, walked[i].y);
                if (i)
                    yd += (walked[i] - walked[i - 1]).length();
            }
            return !points.empty();
        };
        return view;
    }

    void SetLeg(Player* bot, BotShelterPlan::Goal const& goal, BotOrder::ShelterFields& f)
    {
        if (goal.HasLeg && (!f.HasLeg || f.LegX != goal.Leg.first || f.LegY != goal.Leg.second))
        {
            f.LegX = goal.Leg.first;
            f.LegY = goal.Leg.second;
            f.LegZ = GroundZ(bot, f.LegX, f.LegY, bot->GetPositionZ());
        }
        f.HasLeg = goal.HasLeg;
        f.Side = goal.Side;
    }

    /// A waiting member's spot: on the way to the party's shelter \a toward (-1: none), before the first hazard on it (`BotShelterPlan::WaitPlace`), else where it
    /// stands once that is clear of every hazard, kept while it stays clear.
    void WaitWhereClear(Player* bot, BotShelterPlan::View const& view, BotOrder::ShelterFields& f, int32 toward)
    {
        std::vector<BotHazard::EscapeShape> const shapes = BotShelterPlan::ShapesFor(view, -1);
        if (std::optional<BotShelterPlan::Point> const place = BotShelterPlan::WaitPlace(view, toward))
        {
            f.HasSpot = true;
            f.X = place->first;
            f.Y = place->second;
            f.Z = GroundZ(bot, f.X, f.Y, bot->GetPositionZ());
            return;
        }
        if (f.HasSpot && BotShelterPlan::Clear(shapes, { f.X, f.Y }, BotShelterPlan::WALK_CLEARANCE_YD))
            return;
        f.HasSpot = BotShelterPlan::Clear(shapes, view.Bot, BotShelterPlan::WALK_CLEARANCE_YD);
        if (!f.HasSpot)
            return;
        f.X = bot->GetPositionX();
        f.Y = bot->GetPositionY();
        f.Z = bot->GetPositionZ();
    }

    /// Where an order sends its member now: the waypoint round a hazard, else the spot. False while it has none.
    bool GoalOf(BotOrder::ShelterFields const& f, float& x, float& y, float& z)
    {
        if (!f.HasSpot)
            return false;
        x = f.HasLeg ? f.LegX : f.X;
        y = f.HasLeg ? f.LegY : f.Y;
        z = f.HasLeg ? f.LegZ : f.Z;
        return true;
    }

    /// Whether the shelter of \a f is still there and its spot still inside: one that consists of a creature's area effect ends
    /// and moves with the creature.
    bool Stands(BotOrder::ShelterFields const& f, BotShelterState const& state)
    {
        return std::size_t(f.Index) < state.shelters.size() && InEllipse(state.shelters[f.Index], f.X, f.Y, 0.0f);
    }

    /// The living healer of \a bot's group on its map; none without one.
    Player* HealerOf(Player* bot)
    {
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& ref : group->GetMembers())
                if (Player* const member = ref.GetSource(); member && member != bot && member->IsInWorld() && member->GetMap() == bot->GetMap()
                    && member->IsAlive() && BotOutputModel::Store::RoleOf(member) == BotOutputModel::Role::Healer)
                    return member;
        return nullptr;
    }

    /// The healer of \a tank's group that stands in the hazard's reach with it; none otherwise.
    Player* HealerInReach(Player* tank, BotShelterState const& state)
    {
        Player* const healer = HealerOf(tank);
        return healer && state.Reaches(healer->GetAreaId(), *healer) && state.Reaches(tank->GetAreaId(), *tank) ? healer : nullptr;
    }

    /// The one shelter \a tank and \a healer take (`BotShelterPlan::SharedShelter`), with what rules one out for either: the walk, the creatures
    /// not in the fight, the ground hazards over it. \a chosen gets the walks of both to it. -1: none serves both.
    int32 SharedOf(Player* tank, Player* healer, Run const& run, BotShelterState const& state, int32 keep, BotShelterPlan::SharedOption& chosen)
    {
        std::vector<BotShelterPlan::SharedOption> options;
        // A party that is about to pull starts the pull together: what fights nothing takes the shelter every member gets to.
        std::vector<std::pair<Player*, BotShelterPlan::IdleReach>> others;
        if (Group* const group = !tank->IsInCombat() && tank->getAttackers().empty() ? tank->GetGroup() : nullptr)
            for (GroupReference const& ref : group->GetMembers())
                if (Player* const member = ref.GetSource(); member && member != tank && member != healer && member->IsInWorld() && member->IsAlive()
                    && member->GetMap() == tank->GetMap() && state.Reaches(member->GetAreaId(), *member))
                    others.emplace_back(member, IdleOf(member, run));
        std::pair<Player*, BotShelterPlan::View> const views[] = { { tank, ViewOf(tank, state, IdleOf(tank, run)) }, { healer, ViewOf(healer, state, IdleOf(healer, run)) } };
        for (std::size_t i = 0; i < state.shelters.size(); ++i)
        {
            BotShelterEllipse const& e = state.shelters[i];
            uint32 walkMs[2] = {};
            uint32 draws = 0;
            uint32 clearMs = 0;
            bool serves = true;
            for (std::size_t m = 0; m < 2 && serves; ++m)
            {
                auto const& [member, view] = views[m];
                std::vector<BotShelterPlan::Point> points{ view.Bot };
                float yd = 0.0f;
                if (!InEllipse(e, member->GetPositionX(), member->GetPositionY(), INSIDE_MARGIN_YD))
                {
                    points.clear();
                    serves = member->GetExactDist2d(e.X, e.Y) <= SEARCH_YD && PathYd(member, e.X, e.Y, GroundZ(member, e.X, e.Y, member->GetPositionZ()), yd, nullptr, &points);
                    if (!serves)
                        break;
                    draws = std::max(draws, BotShelterPlan::Draws(view.Idle, { e.X, e.Y }, points));
                }
                walkMs[m] = WalkMs(member, yd);
                std::optional<uint32> const clears = BotShelterPlan::ClearsInMs(view, int32(i));
                serves = clears.has_value();
                clearMs = std::max(clearMs, clears.value_or(0));
            }
            if (!serves)
                continue;
            uint32 apart = 0;
            for (auto const& [member, idle] : others)
            {
                if (InEllipse(e, member->GetPositionX(), member->GetPositionY(), INSIDE_MARGIN_YD))
                    continue;
                std::vector<BotShelterPlan::Point> points;
                float yd = 0.0f;
                if (member->GetExactDist2d(e.X, e.Y) > SEARCH_YD || !PathYd(member, e.X, e.Y, GroundZ(member, e.X, e.Y, member->GetPositionZ()), yd, nullptr, &points)
                    || !BotShelterPlan::InSharedTime(WalkMs(member, yd), state.msUntilWind) || BotShelterPlan::Draws(idle, { e.X, e.Y }, points))
                    ++apart;
            }
            options.push_back({ int32(i), walkMs[0], walkMs[1], draws, apart, clearMs });
        }
        int32 const index = BotShelterPlan::SharedShelter(options, keep, state.msUntilWind);
        for (BotShelterPlan::SharedOption const& option : options)
            if (option.Index == index)
                chosen = option;
        return index;
    }

    /// The shelter at the stand \a tank brings its gather's pack to, once every creature is drawn or the last one's leg is under way; -1: none.
    int32 StandShelter(Player* tank, Run const& run, BotShelterState const& state)
    {
        std::size_t const legs = run.Pull.WalkLegs.size(), at = run.Pull.WalkLegIdx;
        bool const last = at >= legs || (at + 1 == legs && run.Pull.Jail.UnderWay == run.Pull.WalkLegs[at].Target);
        bool const placed = run.Chain.StandKind == BotPullChain::StandKind::Party || run.Chain.TankPlace;
        if (!run.Pull.WalkGather || !run.Pull.WalkCarryBoss.IsEmpty() || (!last && !BotShelterOrders::DrawsThrough(tank)) || !placed
            || !tank->IsInCombat())
            return -1;
        return ShelterAt(state.shelters, run.Chain.StandPos.GetPositionX(), run.Chain.StandPos.GetPositionY(), -BotShelterPlan::STAND_SHELTER_YD);
    }

    /// The order's place beside the \a tank: on the line from it to \a bot. False when the walk there wakes a creature the run leaves standing.
    bool PlaceAtTank(Player* bot, Player const* tank, BotShelterPlan::View const& view, BotOrder::ShelterFields& f)
    {
        float const angle = tank->GetAbsoluteAngle(bot);
        BotShelterPlan::Point const at{ tank->GetPositionX() + std::cos(angle) * BotShelterPlan::BACK_STAND_YD,
            tank->GetPositionY() + std::sin(angle) * BotShelterPlan::BACK_STAND_YD };
        std::vector<BotShelterPlan::Point> points;
        float yd = 0.0f;
        if (!view.Path(view.Bot, at, points, yd) || !BotShelterPlan::WalkClear(view.Idle.Left, points))
            return false;
        f.HasSpot = true;
        f.HasLeg = false;
        f.X = at.first;
        f.Y = at.second;
        f.Z = GroundZ(bot, at.first, at.second, tank->GetPositionZ());
        f.PathYd = yd;
        f.EtaMs = WalkMs(bot, yd);
        return true;
    }

    /// The shelters in heal reach of the one \a bot's healer goes to or stands at: \a bot's own is one of them when it gets there no later than `JoinLateMs` after
    /// the hazard's start. -1: none, or no healer.
    int32 HealedShelter(BotOrder::Board& board, Player* bot, BotShelterState const& state, BotShelterPlan::IdleReach const& idle, float& yd)
    {
        Player* const healer = HealerOf(bot);
        if (!healer)
            return -1;
        Order const* const order = OpenOf(board, healer->GetGUID());
        bool const goes = order && order->Shelter.HasSpot;
        float const x = goes ? order->Shelter.X : healer->GetPositionX(), y = goes ? order->Shelter.Y : healer->GetPositionY();
        int32 const index = NearestByPath(bot, state, idle, [&](BotShelterEllipse const& e) { return std::hypot(e.X - x, e.Y - y) <= BotShelterPlan::HEAL_APART_YD; }, yd);
        return index >= 0 && WalkMs(bot, yd) <= state.msUntilWind + BotShelterPlan::JoinLateMs(bot->GetHealthPct()) ? index : -1;
    }

    /// Whether \a bot waits the hazard out beside the puller, whose draw it interrupts outside its reach, instead of \a shelterYd away in its shelter.
    bool WaitsAtPuller(Player* bot, Run const& run, BotShelterState const& state, float shelterYd)
    {
        if (run.Tank == bot->GetGUID() || run.Pull.Jail.Wait != BotPullJail::Wait::Cover)
            return false;
        Position const& at = run.Pull.Jail.CoverPos;
        return BotShelterPlan::WaitsWithPuller(!state.Reaches(bot->GetMap()->GetAreaId(bot->GetPhaseShift(), at), at),
            WalkMs(bot, shelterYd), WalkMs(bot, bot->GetExactDist2d(at)), state.msUntilWind);
    }

    /// Adds to \a idle the creatures of the run's pull that are not in the fight and wait for the tank (`BotShelterPlan::LeavesToTank`): a member
    /// that shelters beside one draws it alone.
    void AddUndrawn(BotOrder::Board& board, Player* bot, Run const& run, BotShelterPlan::IdleReach& idle)
    {
        if (run.Tank == bot->GetGUID())
            return;
        Player const* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
        Order const* const lead = OpenOf(board, run.Tank);
        for (ObjectGuid const& guid : run.Pack)
        {
            Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
            if (!creature || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE) || !IsFightableHostile(bot, creature))
                continue;
            BotHazard::EscapeShape shape;
            shape.X = creature->GetPositionX();
            shape.Y = creature->GetPositionY();
            shape.Radius = AggroRadius(creature, bot);
            if (bot->GetExactDist2d(creature) <= shape.Radius)
                continue;
            float tankYd = tank && tank->IsAlive() && tank->GetMap() == bot->GetMap() ? tank->GetExactDist2d(creature) : std::numeric_limits<float>::max();
            if (lead && !lead->Shelter.Wait)
                tankYd = std::min(tankYd, creature->GetExactDist2d(lead->Shelter.X, lead->Shelter.Y));
            if (BotShelterPlan::LeavesToTank(false, tankYd, shape.Radius))
                idle.Left.push_back(shape);
        }
    }

    /// Whether creatures the party of \a bot passed stand between it and a shelter.
    bool PastCreatures(Player* bot, Run const& run, BotShelterState const& state)
    {
        BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
        BotInstanceController* const controller = entry ? entry.Controller() : nullptr;
        return controller && std::any_of(state.shelters.begin(), state.shelters.end(), [&](BotShelterEllipse const& e)
            { return BotPassageOrders::PassedBefore(*controller, bot, run, e.X, e.Y); });
    }

    /// Whether the open shelter order of \a member leads to shelter \a index.
    bool GoesThere(BotOrder::Board& board, ObjectGuid member, int32 index)
    {
        Order const* const order = OpenOf(board, member);
        return order && !order->Shelter.Wait && order->Shelter.Index == index;
    }

    /// Whether something holds \a bot where it stands, so that no order moves it.
    bool HeldInPlace(Player const* bot)
    {
        return bot->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED) || bot->HasAuraType(SPELL_AURA_MOD_ROOT) || bot->HasAuraType(SPELL_AURA_MOD_ROOT_2);
    }

    /// The shelter the open order of \a run's tank leads to when \a bot is another member; -1: none.
    int32 TanksShelter(BotOrder::Board& board, Player const* bot, Run const& run, BotShelterState const& state)
    {
        Order const* const order = run.Tank == bot->GetGUID() ? nullptr : OpenOf(board, run.Tank);
        return order && !order->Shelter.Wait && std::size_t(order->Shelter.Index) < state.shelters.size() ? order->Shelter.Index : -1;
    }

    /// Whether \a bot goes to the tank's shelter, \a walkMs over \a points away, instead of its own, \a ownMs() away (`BotShelterPlan::JoinsParty`). Late for the
    /// hazard it is on the way alone: the walk wakes no idle creature (\a idle).
    template <typename OwnMs>
    bool JoinsTanks(Player const* bot, BotShelterState const& state, uint32 walkMs, OwnMs ownMs, std::vector<BotShelterPlan::Point> const& points,
        BotShelterPlan::IdleReach const& idle)
    {
        bool const healer = BotOutputModel::Store::RoleOf(bot) == BotOutputModel::Role::Healer;
        if (healer ? BotShelterPlan::InSharedTime(walkMs, state.msUntilWind) : walkMs <= state.msUntilWind + BotShelterPlan::JoinLateMs(bot->GetHealthPct()))
            return true;
        return !points.empty() && !BotShelterPlan::Draws(idle, points.back(), points)
            && BotShelterPlan::JoinsParty(walkMs, ownMs(), state.msUntilWind, bot->GetHealthPct());
    }

    /// \a bot's shelter for the seek: the tank's is chosen for it and the healer together (`SharedOf`). Another member's is the one it stands on unless the tank's lies out of heal reach of it, else the tank's when the member gets there before the hazard,
    /// else its own nearest by path; and its spot there, as a shelter order still to be issued. \a replaced is the member's
    /// order this one takes the place of. None when the member reaches no shelter at all.
    std::optional<Order> Pick(BotOrder::Board& board, Player* bot, Run const& run, BotShelterOrders::Party& party, BotShelterState const& state,
        uint32 now, Order const* replaced = nullptr)
    {
        bool const isTank = run.Tank == bot->GetGUID();
        bool const isHealer = !isTank && BotOutputModel::Store::RoleOf(bot) == BotOutputModel::Role::Healer;
        BotShelterPlan::IdleReach idle = IdleOf(bot, run);
        AddUndrawn(board, bot, run, idle);
        BotShelterPlan::IdleReach const all = idle;
        // A member whose spot a hazard took looks for another part of the same shelter first, one on its way to another shelter than the
        // tank's for the tank's.
        Order const* const lead = isTank ? nullptr : OpenOf(board, run.Tank);
        bool const again = replaced && !replaced->Shelter.Wait && Stands(replaced->Shelter, state);
        bool const moved = again && (replaced->Shelter.Arrived || !lead || lead->Shelter.Wait || lead->Shelter.Index == replaced->Shelter.Index);
        int32 index = moved ? replaced->Shelter.Index
            : ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), INSIDE_MARGIN_YD);
        // Whether the shelter \a e, reached \a late or in time, leads \a bot out of the party's heal reach (`BotShelterPlan::Strays`).
        auto const strays = [&](BotShelterEllipse const& e, bool late) -> bool
        {
            Player const* const tank = isTank ? nullptr : ObjectAccessor::GetPlayer(*bot, run.Tank);
            if (!tank || !tank->IsAlive())
                return false;
            float tankYd = std::hypot(e.X - tank->GetPositionX(), e.Y - tank->GetPositionY());
            if (int32 const tanks = TanksShelter(board, bot, run, state); tanks >= 0)
                tankYd = std::min(tankYd, std::hypot(e.X - state.shelters[tanks].X, e.Y - state.shelters[tanks].Y));
            Player const* const healer = isHealer ? nullptr : HealerOf(bot);
            float healerYd = -1.0f;
            if (healer && healer->IsAlive())
            {
                Order const* const goes = OpenOf(board, healer->GetGUID());
                healerYd = goes && goes->Shelter.HasSpot ? std::hypot(e.X - goes->Shelter.X, e.Y - goes->Shelter.Y)
                    : std::hypot(e.X - healer->GetPositionX(), e.Y - healer->GetPositionY());
            }
            return BotShelterPlan::Strays(isHealer, tankYd, healerYd, late);
        };
        float yd = 0.0f;
        char const* via = moved ? "hazard" : "inside";
        if (!isTank && !moved)
            if (int32 const tanks = TanksShelter(board, bot, run, state); tanks >= 0 && tanks != index)
            {
                BotShelterEllipse const& e = state.shelters[tanks];
                float const apartYd = index < 0 ? -1.0f : std::hypot(state.shelters[index].X - e.X, state.shelters[index].Y - e.Y);
                float const z = GroundZ(bot, e.X, e.Y, bot->GetPositionZ());
                std::vector<BotShelterPlan::Point> points;
                // The way to a shelter of its own: none while it stands in one, the rest of the hazard when it finds none.
                auto const ownMs = [&]() -> uint32
                {
                    float ownYd = 0.0f;
                    return index >= 0 ? 0 : NearestByPath(bot, state, idle, [&](BotShelterEllipse const& own) { return !strays(own, true); }, ownYd) >= 0
                        ? WalkMs(bot, ownYd) : state.msUntilCalm;
                };
                if (BotShelterPlan::LeavesForTanks(apartYd) && PathYd(bot, e.X, e.Y, z, yd, nullptr, &points)
                    && JoinsTanks(bot, state, WalkMs(bot, yd), ownMs, points, idle))
                {
                    index = tanks;
                    via = "tank";
                    // What the walk there wakes was weighed when the shelter was chosen for the tank and the healer: the party fights it together.
                    if (BotShelterPlan::PartysShelter(index, party.SharedIndex))
                        idle = {};
                }
            }
        if (Player* const healer = isTank && !moved ? HealerInReach(bot, state) : nullptr)
        {
            BotShelterPlan::SharedOption chosen;
            int32 const shared = SharedOf(bot, healer, run, state,
                BotShelterPlan::KeptShelter(index, party.SharedIndex, StandShelter(bot, run, state)), chosen);
            if (shared != index || shared < 0)
                ShelterRow("shared", bot, run, state).Str("result", shared >= 0 ? "one" : "none").Int("index", shared).Int("stands_in", index)
                    .UInt("tank_ms", chosen.TankMs).UInt("healer_ms", chosen.HealerMs).UInt("draws", chosen.Draws).UInt("apart", chosen.Apart)
                    .UInt("clear_ms", chosen.ClearMs).Emit();
            // The healer's shelter the tank went to stays the party's.
            if (shared >= 0 || party.SharedIndex != index)
                party.SharedIndex = shared;
            // What the walks there wake was weighed for both.
            if (shared >= 0)
                idle = {};
            if (shared >= 0 && shared != index)
            {
                index = shared;
                yd = float(chosen.TankMs) / 1000.0f * std::max(baseMoveSpeed[MOVE_RUN], bot->GetSpeed(MOVE_RUN));
                via = "shared";
            }
        }
        if (index < 0 && again)
        {
            index = replaced->Shelter.Index;
            via = "hazard";
        }
        if (index < 0)
        {
            index = isTank || isHealer ? -1 : HealedShelter(board, bot, state, idle, yd);
            via = index >= 0 ? "healed" : "own";
            if (index < 0)
                index = NearestByPath(bot, state, idle, [](BotShelterEllipse const&) { return true; }, yd);
            // A tank that fights nothing goes to the healer's shelter instead of one past the pack it was about to pull.
            if (Player* const healer = isTank ? HealerInReach(bot, state) : nullptr)
            {
                int32 healers = ShelterAt(state.shelters, healer->GetPositionX(), healer->GetPositionY(), INSIDE_MARGIN_YD);
                float healerYd = 0.0f;
                if (healers < 0)
                    healers = NearestByPath(healer, state, IdleOf(healer, run), [](BotShelterEllipse const&) { return true; }, healerYd);
                if (healers >= 0 && healers != index)
                {
                    BotShelterEllipse const& to = state.shelters[healers];
                    float const apartYd = index < 0 ? -1.0f : std::hypot(state.shelters[index].X - to.X, state.shelters[index].Y - to.Y);
                    float walkYd = 0.0f;
                    if (PathYd(bot, to.X, to.Y, GroundZ(bot, to.X, to.Y, bot->GetPositionZ()), walkYd)
                        && BotShelterPlan::TankJoinsHealer(bot->IsInCombat() || !bot->getAttackers().empty(), apartYd, WalkMs(bot, walkYd), state.msUntilWind))
                    {
                        index = healers;
                        yd = walkYd;
                        via = "healer";
                        party.SharedIndex = index;
                        // What its walk there wakes comes to the healer and the party.
                        idle = {};
                    }
                }
            }
        }

        Order order;
        order.Kind = OrderKind::Shelter;
        order.Bot = bot->GetGUID();
        order.BotName = bot->GetName();
        order.Party = run.Group;
        order.Shelter.Cycle = state.cycle;
        if (replaced)
        {
            order.Replaces = replaced->Id;
            order.Attempt = uint8(std::min<uint32>(replaced->Attempt + 1, 255));
        }
        // A member out of heal reach of its fighting tank, with no shelter within that reach either, goes back to the tank.
        auto const goesBack = [&](BotShelterPlan::View const& view) -> bool
        {
            Player const* const tank = isTank || GoesThere(board, run.Tank, index) ? nullptr : ObjectAccessor::GetPlayer(*bot, run.Tank);
            if (!tank || !tank->IsAlive())
                return false;
            float const goalYd = index < 0 ? -1.0f : std::hypot(state.shelters[index].X - tank->GetPositionX(), state.shelters[index].Y - tank->GetPositionY());
            float const hereYd = bot->GetExactDist2d(tank);
            BotOrder::ShelterFields back = order.Shelter;
            if (!BotShelterPlan::ReturnsToTank(tank->IsInCombat(), hereYd, goalYd, 0, state.msUntilWind, 0) || !PlaceAtTank(bot, tank, view, back)
                || !BotShelterPlan::ReturnsToTank(true, hereYd, goalYd, back.EtaMs, state.msUntilWind, BotShelterPlan::JoinLateMs(bot->GetHealthPct())))
                return false;
            back.Wait = true;
            back.Via = "back";
            back.PlanMs = now;
            back.Hazards = uint32(BotShelterPlan::ShapesFor(view, -1).size());
            order.Shelter = back;
            return true;
        };
        // Ahead of a tank that still stands outside the hazard's reach it waits beside it, not in a shelter of its own.
        if (Player const* const tank = isTank || moved || ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f) >= 0 ? nullptr
            : ObjectAccessor::GetPlayer(*bot, run.Tank); tank && tank->IsAlive() && std::isfinite(state.edge.At))
        {
            constexpr float OUTSIDE_YD = 2.0f;
            float const backYd = state.edge.PastYd(bot->GetPositionX(), bot->GetPositionY()) + OUTSIDE_YD;
            if (BotShelterPlan::StepsBack(!state.Reaches(tank->GetAreaId(), *tank), bot->IsInCombat() || tank->IsInCombat(), WalkMs(bot, backYd),
                index < 0 ? state.msUntilCalm : WalkMs(bot, yd) + SLACK_MS, state.msUntilWind))
            {
                BotOrder::ShelterFields& f = order.Shelter;
                f.Wait = true;
                f.Via = "edge";
                f.PlanMs = now;
                f.HasSpot = true;
                f.X = bot->GetPositionX() - state.edge.NormalX * backYd;
                f.Y = bot->GetPositionY() - state.edge.NormalY * backYd;
                f.Z = GroundZ(bot, f.X, f.Y, bot->GetPositionZ());
                f.PathYd = backYd;
                f.EtaMs = WalkMs(bot, backYd);
                return order;
            }
        }
        if (index < 0)
            return goesBack(ViewOf(bot, state, idle)) ? std::optional<Order>(order) : std::nullopt;

        BotShelterEllipse const& e = state.shelters[index];
        // The party stands in a ring round the tank's spot, the shelter's centre while no hazard covers it: the pack, the tank
        // and every member (and any creature summoned on one) stay inside one area strike's radius.
        BotShelterPlan::Point centre{ e.X, e.Y };
        BotShelterPlan::Point spot = centre;
        if (!isTank)
        {
            if (Order const* const tankOrder = OpenOf(board, run.Tank); tankOrder && !tankOrder->Shelter.Wait && tankOrder->Shelter.Index == index)
                centre = { tankOrder->Shelter.X, tankOrder->Shelter.Y };
            spot = BotShelterPlan::MemberSpot(e, centre, SlotOf(bot));
        }

        BotShelterPlan::View const view = ViewOf(bot, state, idle);
        bool const plain = idle.Empty() && BotShelterPlan::ShapesFor(view, index).empty() && InEllipse(e, spot.first, spot.second, 0.0f);
        BotShelterPlan::Goal goal;
        if (!plain)
        {
            goal = BotShelterPlan::Choose(view, index, spot);
            if (BotShelterPlan::WeighsAgain(index, goal.Index, !idle.Empty() || all.Empty()))
                goal = BotShelterPlan::Choose(ViewOf(bot, state, all), index, spot);
            if (goal.Index != index)
                via = BotShelterPlan::ShapesFor(view, index).empty() ? "idle" : "hazard";
            index = goal.Index;
            spot = goal.Spot;
            yd = goal.PathYd;
        }
        if (index >= 0 && !isTank)
            if (Player const* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank); tank && tank->IsAlive() && BotShelterPlan::StaysBesideTank(
                BotShelterPlan::HoldsParty(tank->IsInCombat(), PastCreatures(bot, run, state)),
                bot->GetExactDist2d(tank), std::hypot(state.shelters[index].X - tank->GetPositionX(), state.shelters[index].Y - tank->GetPositionY()))
                && !GoesThere(board, run.Tank, index))
                index = -1;
        // The shelter it stands in already is kept.
        if (index >= 0 && ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), INSIDE_MARGIN_YD) != index
            && strays(state.shelters[index], WalkMs(bot, yd) > state.msUntilWind))
            index = -1;
        if (goesBack(view))
            return order;
        if (index < 0)
        {
            // Every shelter it reaches in time is covered, or lies out of its party's reach: it waits outside the hazard.
            order.Shelter.Wait = true;
            order.Shelter.HasSpot = false;
            order.Shelter.Via = "hazard";
            order.Shelter.PlanMs = now;
            WaitWhereClear(bot, view, order.Shelter, isTank ? party.SharedIndex : TanksShelter(board, bot, run, state));
        }
        else
        {
            float spotZ = GroundZ(bot, spot.first, spot.second, bot->GetPositionZ());
            float spotYd = 0.0f;
            if (!PathYd(bot, spot.first, spot.second, spotZ, spotYd, &spotZ) && plain)
            {
                spot = { e.X, e.Y };
                spotZ = GroundZ(bot, spot.first, spot.second, bot->GetPositionZ());
                PathYd(bot, spot.first, spot.second, spotZ, spotYd, &spotZ);
            }
            order.Shelter.Index = index;
            order.Shelter.Place = state.shelters[index].Order;
            order.Shelter.X = spot.first;
            order.Shelter.Y = spot.second;
            order.Shelter.Z = spotZ;
            order.Shelter.PathYd = yd;
            order.Shelter.EtaMs = WalkMs(bot, yd);
            order.Shelter.Via = via;
            SetLeg(bot, goal, order.Shelter);
        }

        if (index >= 0 && WaitsAtPuller(bot, run, state, std::max(yd, bot->GetExactDist2d(order.Shelter.X, order.Shelter.Y))))
        {
            Position const& at = run.Pull.Jail.CoverPos;
            order.Shelter = BotOrder::ShelterFields();
            order.Shelter.Cycle = state.cycle;
            order.Shelter.Wait = true;
            order.Shelter.HasSpot = true;
            order.Shelter.X = at.GetPositionX();
            order.Shelter.Y = at.GetPositionY();
            order.Shelter.Z = at.GetPositionZ();
            order.Shelter.PathYd = bot->GetExactDist2d(at);
            order.Shelter.EtaMs = WalkMs(bot, order.Shelter.PathYd);
            order.Shelter.Via = "puller";
            order.Shelter.PlanMs = now;
            index = -1;
        }

        order.Shelter.Hazards = uint32(BotShelterPlan::ShapesFor(view, index).size());
        return order;
    }

    void Issue(BotOrder::Board& board, Player* bot, Run const& run, BotShelterState const& state, Order order, uint32 now)
    {
        Order const& issued = board.Issue(std::move(order), now);
        ShelterRow("target", bot, run, state).Str("result", issued.Shelter.Wait ? "wait" : "picked").Str("via", issued.Shelter.Via)
            .Int("index", issued.Shelter.Index).UInt("order", issued.Shelter.Place).Real("path_yd", issued.Shelter.PathYd)
            .UInt("eta_ms", issued.Shelter.EtaMs).Bool("in_time", !issued.Shelter.Wait && issued.Shelter.EtaMs <= state.msUntilWind)
            .Real("spot_x", issued.Shelter.X).Real("spot_y", issued.Shelter.Y).Real("spot_z", issued.Shelter.Z).Bool("tank", run.Tank == bot->GetGUID())
            .Bool("in_combat", bot->IsInCombat()).UInt("hazards", issued.Shelter.Hazards).Bool("round", issued.Shelter.HasLeg)
            .UInt("order_id", issued.Id).UInt("replaces", issued.Replaces).Emit();
    }

    /// Whether \a bot, on its way to the shelter of \a f, looks again for the tank's, before the hazard and while it runs: the tank's order leads to another one out of
    /// heal reach of it, and the walk there is worth it (`JoinsTanks`). Asked every WAIT_PLAN_MS.
    bool JoinsTank(BotOrder::Board& board, Player* bot, Run const& run, BotShelterState const& state, BotOrder::ShelterFields& f, uint32 now)
    {
        int32 const tanks = TanksShelter(board, bot, run, state);
        if (f.Arrived || tanks < 0 || tanks == f.Index || getMSTimeDiff(f.PlanMs, now) < WAIT_PLAN_MS)
            return false;
        f.PlanMs = now;
        BotShelterEllipse const& e = state.shelters[tanks];
        // Once the hazard runs, only a shelter apart from the party's is left for it.
        if (!state.msUntilWind && std::size_t(f.Index) < state.shelters.size()
            && !BotShelterPlan::LeavesForTanks(std::hypot(state.shelters[f.Index].X - e.X, state.shelters[f.Index].Y - e.Y)))
            return false;
        float yd = 0.0f;
        std::vector<BotShelterPlan::Point> points;
        return PathYd(bot, e.X, e.Y, GroundZ(bot, e.X, e.Y, bot->GetPositionZ()), yd, nullptr, &points)
            && JoinsTanks(bot, state, WalkMs(bot, yd), [&] { return WalkMs(bot, bot->GetExactDist2d(f.X, f.Y)); }, points, IdleOf(bot, run));
    }

    /// Checks \a bot's open shelter order against the hazards round it: a spot or walk a hazard took is replaced, a waiting
    /// member gets a shelter once one is hazard-free.
    void Recheck(BotOrder::Board& board, Player* bot, Run const& run, BotShelterOrders::Party& party, BotShelterState const& state, uint64 id, uint32 now)
    {
        Order* const order = board.Find(id);
        BotOrder::ShelterFields& f = order->Shelter;
        if (BotShelterPlan::WaitsForRelease(HeldInPlace(bot), ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f) >= 0))
            return;
        BotShelterPlan::View const view = ViewOf(bot, state);
        if (f.Wait)
        {
            // On its way back to the tank the place goes with the tank; within reach of it the member waits like any other.
            Player const* const tank = std::string_view(f.Via) == "back" ? ObjectAccessor::GetPlayer(*bot, run.Tank) : nullptr;
            bool const back = tank && tank->IsAlive() && bot->GetExactDist2d(tank) > BotShelterPlan::BACK_YD;
            if (tank && !back)
            {
                f.Via = "hazard";
                f.HasSpot = false;
            }
            if (getMSTimeDiff(f.PlanMs, now) < WAIT_PLAN_MS)
            {
                if (!back)
                    WaitWhereClear(bot, view, f, -1);
                return;
            }
            f.PlanMs = now;
            BotShelterPlan::View const walk = ViewOf(bot, state, IdleOf(bot, run));
            if (back)
                PlaceAtTank(bot, tank, walk, f);
            else
                WaitWhereClear(bot, walk, f, run.Tank == bot->GetGUID() ? party.SharedIndex : TanksShelter(board, bot, run, state));
            if (std::optional<Order> next = Pick(board, bot, run, party, state, now, order); next && !next->Shelter.Wait)
            {
                board.SetState(*order, OrderState::Cancelled, Reason::NeedGone, now);
                Issue(board, bot, run, state, std::move(*next), now);
            }
            return;
        }

        bool const stands = Stands(f, state);
        BotShelterPlan::Goal goal;
        goal.Index = f.Index;
        goal.Spot = { f.X, f.Y };
        goal.HasLeg = f.HasLeg;
        goal.Leg = { f.LegX, f.LegY };
        goal.Side = f.Side;
        bool const keeps = stands && BotShelterPlan::Keep(view, goal);
        bool const atPuller = !f.Arrived && WaitsAtPuller(bot, run, state, bot->GetExactDist2d(f.X, f.Y));
        if (keeps)
        {
            SetLeg(bot, goal, f);
            if (!atPuller && !JoinsTank(board, bot, run, state, f, now))
                return;
        }
        // The bearer of an area walks too: its circle takes another spot at every look, and each new order turns the member's walk.
        if (stands && !keeps && !f.Arrived && getMSTimeDiff(order->IssuedMs, now) < WAIT_PLAN_MS)
            return;
        std::optional<Order> next = Pick(board, bot, run, party, state, now, order);
        if (!next || (keeps && (atPuller ? !next->Shelter.Wait : next->Shelter.Wait || next->Shelter.Index == f.Index)))
            return;
        board.SetState(*order, OrderState::Cancelled, stands ? Reason::Hazard : Reason::NeedGone, now);
        Issue(board, bot, run, state, std::move(*next), now);
    }

    /// Whether a prison (`BotPullApproachOrders::Jails`) lands before the hazard and the members must start for their shelters now to be
    /// in them before it does.
    bool PrisonSeeks(std::vector<Player*> const& members, Run const& run, BotShelterState const& state)
    {
        if (state.msUntilWind > PRISON_LOOK_MS)
            return false;
        int32 landMs = -1;
        for (ObjectGuid const& guid : run.Pack)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*members.front(), guid); creature && creature->IsAlive()
                && creature->IsInCombat() && BotPullApproachOrders::Jails(creature))
                if (int32 const ms = BotPullApproachOrders::PrisonLandsMs(creature); ms >= 0 && uint32(ms) < state.msUntilWind)
                    landMs = std::max(landMs, ms);
        if (landMs < 0)
            return false;
        uint32 walkMs = 0;
        for (Player* const member : members)
        {
            float yd = 0.0f;
            if (state.Reaches(member->GetAreaId(), *member)
                && ShelterAt(state.shelters, member->GetPositionX(), member->GetPositionY(), INSIDE_MARGIN_YD) < 0
                && NearestByPath(member, state, IdleOf(member, run), [](BotShelterEllipse const&) { return true; }, yd) >= 0)
                walkMs = std::max(walkMs, WalkMs(member, yd));
        }
        return walkMs && BotShelterPlan::SeeksBeforePrison(landMs, state.msUntilWind, std::min(walkMs, PRISON_WALK_MAX_MS));
    }

    void PlanRun(BotInstanceController& controller, InstanceMap* map, Run const& run, BotShelterOrders::Party& party, uint32 now)
    {
        // The living members on the map, the tank first: the others take its shelter when they reach it in time.
        std::vector<Player*> members;
        Player* tank = nullptr;
        for (MapReference const& ref : map->GetPlayers())
            if (Player* const member = ref.GetSource(); member && member->IsInWorld() && member->IsAlive()
                && controller.FindMemberRun(member->GetGUID()) == &run)
            {
                if (member->GetGUID() == run.Tank)
                {
                    tank = member;
                    members.insert(members.begin(), member);
                }
                else
                    members.push_back(member);
            }
        if (members.empty())
            return;
        Player* const voice = members.front();
        BotOrder::Board& board = controller.OrderBoard();

        BotShelterState state;
        if (!ReadState(map, run, state))
        {
            // The hazard's cycle is over (or it has not started).
            if (party.Active)
            {
                BotEvent ev("Dungeon", "shelter", "phase");
                ev.Bot(voice).By("bot");
                GroupJoinKey(ev, run.Group, run.InstanceId);
                ev.Str("result", "off").UInt("cycle", party.SeekCycle).Emit();
                party.Active = false;
                party.Seek = false;
                party.Members.clear();
                party.LastPhase = 0xFF;
                party.SharedIndex = -1;
                CloseOrders(board, run.Group, now);
            }
            return;
        }

        party.Active = true;
        party.AreaId = state.areaId;
        party.Edge = state.edge;

        // The party's lead: how long before the hazard it starts for its shelter, from the tank's walk to the nearest one,
        // re-measured in the calm. In a recovery the members are apart, and a tank without a shelter goes to the healer's: the longest walk of any member sets it.
        if (state.phase == BotShelterState::Phase::Calm && !party.Seek
            && (!party.LeadEvalMs || getMSTimeDiff(party.LeadEvalMs, now) >= EVAL_MS))
        {
            std::vector<uint32> walks;
            bool measured = false;
            bool tankFinds = false;
            for (Player* const member : members)
            {
                bool const fights = !tank || tank->IsInCombat() || !tank->getAttackers().empty();
                if (((!tank || member != tank) && !BotShelterPlan::MeasuresAll(run.Recovery.Active, fights, tankFinds)) || !state.Reaches(member->GetAreaId(), *member))
                    continue;
                measured = true;
                float yd = 0.0f;
                bool const inside = ShelterAt(state.shelters, member->GetPositionX(), member->GetPositionY(), INSIDE_MARGIN_YD) >= 0;
                bool const finds = inside || NearestByPath(member, state, IdleOf(member, run), [](BotShelterEllipse const&) { return true; }, yd) >= 0;
                if (member == tank)
                    tankFinds = finds;
                if (finds && !inside)
                    walks.push_back(WalkMs(member, yd));
            }
            // The tank and the healer end in one shelter: the longer walk of the two to it sets the start.
            if (Player* const healer = tank ? HealerInReach(tank, state) : nullptr)
            {
                BotShelterPlan::SharedOption chosen;
                if (SharedOf(tank, healer, run, state, BotShelterPlan::KeptShelter(
                    ShelterAt(state.shelters, tank->GetPositionX(), tank->GetPositionY(), INSIDE_MARGIN_YD), -1, StandShelter(tank, run, state)), chosen) >= 0)
                {
                    walks.push_back(chosen.TankMs);
                    walks.push_back(chosen.HealerMs);
                }
            }
            if (measured)
            {
                party.LeadEvalMs = now ? now : 1;
                party.LeadMs = BotShelterPlan::LeadMs(walks, SLACK_MS, MIN_LEAD_MS, CalmMs(state));
                if (PrisonSeeks(members, run, state))
                    party.LeadMs = std::max(party.LeadMs, state.msUntilWind);
            }
        }

        // A party on its way past creatures began that walk in a calm that holds it: nobody turns back on it.
        uint32 const lead = BotPassageOrders::Underway(controller, run) ? 0 : tank && BotShelterOrders::DrawsThrough(tank) ? MIN_LEAD_MS
            : std::max(party.LeadMs, MIN_LEAD_MS);
        bool const seek = state.phase != BotShelterState::Phase::Calm || state.msUntilWind <= lead;

        // The run's phase: the seek starts for a cycle once and ends when that cycle's hazard has passed.
        if (seek && (!party.Seek || party.SeekCycle != state.cycle))
        {
            CloseOrders(board, run.Group, now);
            party.Seek = true;
            party.SeekCycle = state.cycle;
            party.SeekSinceMs = now ? now : 1;
            party.Members.clear();
            ShelterRow("phase", voice, run, state).Str("result", "seek").UInt("lead_ms", lead).Emit();
        }
        else if (!seek && party.Seek)
        {
            CloseOrders(board, run.Group, now);
            party.Seek = false;
            party.Members.clear();
            party.SharedIndex = -1;
            party.GateEvalMs = 0;
            ShelterRow("phase", voice, run, state).Str("result", "calm").UInt("seek_ms", getMSTimeDiff(party.SeekSinceMs, now)).Emit();
        }
        if (party.LastPhase != uint32(state.phase))
        {
            party.LastPhase = uint32(state.phase);
            if (state.phase == BotShelterState::Phase::Warning && !party.Seek)
                ShelterRow("phase", voice, run, state).Str("result", "warning_unseen").Emit();
        }
        if (!party.Seek)
            return;

        // A member outside the hazard's area is not moved by the shelter phase and follows as usual.
        for (Player* const member : members)
        {
            BotShelterOrders::Member& seeker = party.Members[member->GetGUID()];
            // One that found no shelter is asked again: its party draws the creatures on its way into the fight.
            if (!state.Reaches(member->GetAreaId(), *member) || (seeker.None && getMSTimeDiff(seeker.NoneMs, now) < NONE_AGAIN_MS) || BotCrossOrders::IsCrossing(member))
                continue;
            // The tank a few steps from the edge of the hazard's reach goes on to its pack.
            float outYd = 0.0f;
            if (member == tank && party.OutCycle == state.cycle && state.msUntilWind
                && PathYd(tank, party.OutX, party.OutY, GroundZ(tank, party.OutX, party.OutY, tank->GetPositionZ()), outYd)
                && BotShelterPlan::WalksOut(WalkMs(tank, outYd), state.msUntilWind))
                continue;
            if (Order const* const open = OpenOf(board, member->GetGUID()))
                Recheck(board, member, run, party, state, open->Id, now);
            else if (std::optional<Order> order = Pick(board, member, run, party, state, now))
            {
                seeker.None = false;
                Issue(board, member, run, state, std::move(*order), now);
            }
            else
            {
                seeker.NoneMs = now;
                if (std::exchange(seeker.None, true))
                    continue;
                ShelterRow("target", member, run, state).Str("result", "none").Real("x", member->GetPositionX())
                    .Real("y", member->GetPositionY()).Emit();
            }
        }
    }

    /// Whether a living member of \a bot's party stands near it outside the hazard's area.
    bool OthersOutside(Player* bot, BotShelterState const& state)
    {
        if (Group const* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != bot && member->IsAlive() && member->GetMap() == bot->GetMap()
                    && !state.Reaches(member->GetAreaId(), *member) && member->GetExactDist2d(bot) <= OPEN_TOGETHER_YD)
                    return true;
        return false;
    }

    /// Whether \a bot, outside the hazard's area with its walk entering it within ENTRY_PROBE_YD, waits there: the hazard is near or
    /// on, or it comes before the member stands in the nearest shelter.
    bool EntryHolds(Player* bot, Run const& run, BotShelterOrders::Party& party, BotShelterState const& state, uint32 now)
    {
        BotShelterOrders::Entry& entry = party.Entries[bot->GetGUID()];
        if (entry.EvalMs && getMSTimeDiff(entry.EvalMs, now) < ENTRY_EVAL_MS)
            return entry.Hold;
        entry.EvalMs = now ? now : 1;
        bool const held = entry.Hold;
        entry.Hold = false;
        if (BotCrossOrders::IsCrossing(bot))
            return false;
        // Where it walks: its move's end, or the one it was stopped on.
        if (!bot->movespline->Finalized())
        {
            entry.X = bot->movespline->FinalDestination().x;
            entry.Y = bot->movespline->FinalDestination().y;
        }
        else if (!held)
            return false;
        float const goalYd = bot->GetExactDist2d(entry.X, entry.Y);
        bool enters = false;
        for (float at = 1.0f; at <= std::min(goalYd, ENTRY_PROBE_YD) && !enters; at += 1.0f)
        {
            float const x = bot->GetPositionX() + (entry.X - bot->GetPositionX()) * at / goalYd;
            float const y = bot->GetPositionY() + (entry.Y - bot->GetPositionY()) * at / goalYd;
            enters = state.Reaches(bot->GetMap()->GetAreaId(bot->GetPhaseShift(), x, y, GroundZ(bot, x, y, bot->GetPositionZ())), x, y);
        }
        char const* why = "elsewhere";
        float yd = 0.0f;
        if (enters && !state.running)
        {
            Player* tank = nullptr;
            bool gathered = run.Recovery.DeadNow.empty();
            if (Group const* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource(); member && member->GetMap() == bot->GetMap())
                    {
                        if (!member->IsAlive())
                            gathered = false;
                        else if (member->GetExactDist2d(bot) > OPEN_TOGETHER_YD)
                            gathered = false;
                        if (member->IsAlive() && member->GetGUID() == run.Tank)
                            tank = member;
                    }
            if (!entry.OpenSinceMs)
                entry.OpenSinceMs = entry.EvalMs;
            BotShelterPlan::OpenWait const wait = BotShelterPlan::OpensArea(tank == bot, tank != nullptr, gathered,
                getMSTimeDiff(entry.OpenSinceMs, now), BotShelterPlan::OpenBoundMs(run.Recovery.Active));
            entry.Hold = wait != BotShelterPlan::OpenWait::None;
            why = BotShelterPlan::OpenWaitName(wait);
        }
        else if (enters)
        {
            entry.OpenSinceMs = 0;
            // A path too long for the navmesh search counts as the straight way and a quarter.
            BotShelterPlan::IdleReach const idle = IdleOf(bot, run);
            if (NearestByPath(bot, state, idle, [](BotShelterEllipse const&) { return true; }, yd) < 0)
            {
                yd = std::numeric_limits<float>::max();
                for (BotShelterEllipse const& e : state.shelters)
                    if (BotShelterPlan::Draws(idle, { e.X, e.Y }, { { e.X, e.Y } }) < 2)
                        yd = std::min(yd, bot->GetExactDist2d(e.X, e.Y) * 1.25f);
                if (yd == std::numeric_limits<float>::max())
                    yd = 0.0f;
            }
            BotShelterPlan::LeaveDecision const leave = BotShelterPlan::Leave(WalkMs(bot, yd) + SLACK_MS, CalmMs(state),
                state.phase == BotShelterState::Phase::Calm ? state.msUntilWind : 0);
            entry.Hold = leave.Hold;
            why = leave.Why;
            // The healer goes in behind a tank that shelters out of its reach.
            Player const* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
            if (entry.Hold && tank && tank != bot && tank->IsAlive() && tank->GetMap() == bot->GetMap() && state.Reaches(tank->GetAreaId(), *tank)
                && BotOutputModel::Store::RoleOf(bot) == BotOutputModel::Role::Healer
                && BotShelterPlan::FollowsIn(bot->GetExactDist2d(tank), WalkMs(bot, yd), state.msUntilWind, bot->GetHealthPct()))
            {
                entry.Hold = false;
                why = "follows_tank";
            }
        }
        if (entry.Hold != held || std::string_view(why) == "follows_tank")
            ShelterRow("entry", bot, run, state).Str("result", entry.Hold ? "hold" : "enter").Str("why", why)
                .Real("path_yd", yd).Bool("tank", run.Tank == bot->GetGUID()).Bool("recovery", run.Recovery.Active).Emit();
        return entry.Hold;
    }
}

void BotShelterOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    State& lane = controller.ShelterState();
    std::erase_if(lane.Parties, [&](auto const& entry)
    {
        if (controller.FindRun(entry.first))
            return false;
        CloseOrders(board, entry.first, now);
        return true;
    });
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run const* const run = controller.FindRun(groupGuid);
        if (run && run->MapId == map->GetId() && !run->Ending)
            PlanRun(controller, map, *run, lane.Parties[groupGuid], now);
    }
    BotOrder::EmitChanges(board, map);
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Shelter && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
}

bool BotShelterOrders::Execute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    PartyRef const party(bot);
    if (!party || !bot->IsAlive())
        return false;
    BotShelterState state;
    // On a run-back the wait at the edge begins before the cycle does (`BotShelterPlan::OpensArea`).
    if (!ReadState(bot->GetMap(), run, state, run.Recovery.Active) || (state.running && !party->Active))
        return false;
    if (!state.running && state.Reaches(bot->GetAreaId(), *bot))
        return false;
    if (!state.Reaches(bot->GetAreaId(), *bot))
    {
        if (movementOverridden || bot->GetVictim() || !EntryHolds(bot, run, *party, state, now))
            return false;
        MovementGeneratorType const active = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if ((active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE) && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter_entry"))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }
    if (!party.Seeks(bot))
        return false;

    BotOrder::Board& board = controller.OrderBoard();
    Order* const order = OpenOf(board, bot->GetGUID());
    // The tank that entered first on a run-back keeps to the edge, in the healer's reach, until the hazard has passed and the
    // others follow: no shelter lies within its walk before the hazard starts.
    if (run.Recovery.Active && run.Tank == bot->GetGUID() && !bot->GetVictim() && !movementOverridden
        && ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f) < 0 && OthersOutside(bot, state)
        && (!order || order->Shelter.Wait || order->Shelter.EtaMs > state.msUntilWind))
    {
        if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter_entry"))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }
    if (order && order->State == OrderState::Issued)
    {
        board.Ack(order->Id, Reason::None, now);
        BotOrder::EmitChanges(board, bot->GetMap());
    }
    BotOrder::ShelterFields const* const spot = order ? &order->Shelter : nullptr;

    bool const isTank = run.Tank == bot->GetGUID();
    int32 const standing = ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f);
    bool const fighting = bot->GetVictim() && (!isTank || BotShelterPlan::TankFights(bot->GetVictim()->IsInCombat(), run.Pull.Jail.Wait == BotPullJail::Wait::Cover));

    // The member's state as the hazard starts, once per seek: sheltered, or where it stands and why it is not.
    Member& member = party->Members[bot->GetGUID()];
    if (state.phase == BotShelterState::Phase::Wind && !member.HoldLogged)
    {
        member.HoldLogged = true;
        BotEvent row = ShelterRow("hold", bot, run, state);
        row.Bool("sheltered", standing >= 0).Int("standing", standing).Int("index", spot ? spot->Index : member.None ? -2 : -1)
            .UInt("order", spot ? spot->Place : 0).Bool("tank", isTank).Bool("fighting", fighting).Bool("hazard_escape", movementOverridden)
            .Str("victim", fighting ? bot->GetVictim()->GetName() : std::string());
        if (standing < 0)
        {
            float nearestYd = 0.0f;
            int32 nearest = -1;
            for (std::size_t i = 0; i < state.shelters.size(); ++i)
            {
                float const d = bot->GetExactDist2d(state.shelters[i].X, state.shelters[i].Y);
                if (nearest < 0 || d < nearestYd)
                {
                    nearest = int32(i);
                    nearestYd = d;
                }
            }
            char const* why = !spot ? "no_shelter"
                : spot->Wait ? "hazard_covers"
                : movementOverridden ? "hazard_escape"
                : fighting ? "fighting"
                : spot->EtaMs > getMSTimeDiff(order->IssuedMs, now) ? "too_far"
                : "not_arrived";
            row.Str("why", why).Int("nearest", nearest).Real("nearest_centre_yd", nearestYd)
                .Real("spot_yd", spot && spot->HasSpot ? bot->GetExactDist2d(spot->X, spot->Y) : -1.0f)
                .UInt("eta_ms", spot ? spot->EtaMs : 0).UInt("seek_ms", getMSTimeDiff(party->SeekSinceMs, now))
                .UInt("picked_ms_ago", spot ? getMSTimeDiff(order->IssuedMs, now) : 0);
        }
        row.Emit();
    }

    if (!spot || (!spot->Wait && std::size_t(spot->Index) >= state.shelters.size()))
        return false;

    // A spot a hazard pushed to the shelter's rim is reached on the spot itself.
    float const spotYd = bot->GetExactDist2d(spot->X, spot->Y);
    bool const inside = !spot->Wait && (InEllipse(state.shelters[spot->Index], bot->GetPositionX(), bot->GetPositionY(), INSIDE_MARGIN_YD)
        || (spotYd <= ON_SPOT_YD && standing >= 0));
    if (inside && !spot->Arrived)
    {
        order->Shelter.Arrived = true;
        ShelterRow("arrive", bot, run, state).Int("index", spot->Index).UInt("order", spot->Place)
            .UInt("walk_ms", getMSTimeDiff(order->IssuedMs, now)).UInt("eta_ms", spot->EtaMs).Bool("tank", isTank)
            .Bool("fighting", fighting).UInt("order_id", order->Id).Emit();
    }

    // The tank's fight, and a melee member's on a target inside the shelter, are moved by the posture (`TankHoldsSpot`,
    // the melee chase); every other member walks to its spot whether or not it holds a target (an assist held back
    // for threat keeps the victim and runs no posture). A hazard escape outranks the shelter.
    if (movementOverridden)
        return false;
    // Its walk to a member no heal or dispel reaches from the shelter goes on; the shelter takes it back afterwards.
    if (BotAI::WalksToHeal(bot))
        return true;
    // The walk would take a member that raises another out of the raise's reach before the cast ends.
    if (Spell const* const cast = inside ? nullptr : bot->GetCurrentSpell(CURRENT_GENERIC_SPELL); cast && cast->getState() == SPELL_STATE_PREPARING
        && (cast->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT) || cast->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT_WITH_AURA))
        && BotShelterPlan::RaisesFirst(uint32(std::max(cast->GetTimer(), 0)), WalkMs(bot, spotYd), state.msUntilWind))
    {
        if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter"))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }
    float goalX = 0.0f, goalY = 0.0f, goalZ = 0.0f;
    // A waiting member still inside the hazard: its escape moves it out.
    if (!GoalOf(*spot, goalX, goalY, goalZ))
        return !fighting;
    MotionMaster* const motion = bot->GetMotionMaster();
    // The posture leaves a running point move alone: one that leads to a goal a hazard has taken is ended here.
    if (std::hypot(spot->WalkX - goalX, spot->WalkY - goalY) > 0.5f)
    {
        bool const stale = fighting && (spot->WalkX != 0.0f || spot->WalkY != 0.0f || order->Replaces) && bot->isMoving()
            && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        bool const may = !stale || BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter");
        if (stale && may)
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
        if (may)
        {
            order->Shelter.WalkX = goalX;
            order->Shelter.WalkY = goalY;
        }
    }
    // A fighting member walks to the point its posture walks it to and stops where the posture stops it.
    if (fighting && (isTank || !MemberSpot(bot, bot->GetVictim(), goalX, goalY, goalZ)))
        return false;

    if (BotShelterPlan::Settled(fighting, inside || spot->Wait, spot->HasLeg, fighting ? bot->GetExactDist2d(goalX, goalY) : spotYd))
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE || active == CHASE_MOTION_TYPE)
            BotSteer::Halt(bot);
        return true;
    }

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter"))
        BotSteer::MoveTo(bot, goalX, goalY, goalZ, "dungeon_shelter");
    return true;
}

bool BotShelterOrders::Active(Player* bot)
{
    PartyRef const party(bot);
    return party && party->Active;
}

bool BotShelterOrders::EntersNow(Player* bot)
{
    PartyRef const party(bot);
    BotShelterState state;
    if (!party || !party.Seeks(bot) || !ReadState(bot->GetMap(), party.RunOf(), state))
        return false;
    Order const* const order = party.OrderOf(bot->GetGUID());
    if (!order || order->Shelter.Wait || !order->Shelter.HasSpot)
        return false;
    return state.phase == BotShelterState::Phase::Wind
        || state.msUntilWind <= WalkMs(bot, bot->GetExactDist2d(order->Shelter.X, order->Shelter.Y)) + ENTER_SLACK_MS;
}

bool BotShelterOrders::LeadsPast(Player* bot, float x, float y)
{
    if (!EntersNow(bot))
        return false;
    Order const* const order = PartyRef(bot).OrderOf(bot->GetGUID());
    BotShelterState state;
    return order && ReadState(bot->GetMap(), PartyRef(bot).RunOf(), state) && std::size_t(order->Shelter.Index) < state.shelters.size()
        && !InEllipse(state.shelters[order->Shelter.Index], x, y, 0.0f);
}

bool BotShelterOrders::PartySeeks(Player* bot)
{
    PartyRef const party(bot);
    return party && party->Active && party->Seek;
}

bool BotShelterOrders::Seeking(Player* bot)
{
    return PartyRef(bot).Seeks(bot);
}

bool BotShelterOrders::OwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    PartyRef const party(bot);
    if (party && party->Active && (bot->GetAreaId() != party->AreaId || party->Edge.PastYd(bot->GetPositionX(), bot->GetPositionY()) < 0.0f))
        if (auto const entry = party->Entries.find(bot->GetGUID()); entry != party->Entries.end() && entry->second.Hold
            && getMSTimeDiff(entry->second.EvalMs, getMSTime()) < 4 * ENTRY_EVAL_MS)
            return true;
    if (!party.Seeks(bot))
        return false;
    // A member with no reachable shelter keeps following the tank.
    auto const it = party->Members.find(bot->GetGUID());
    return it == party->Members.end() || !it->second.None;
}

bool BotShelterOrders::Shelters(Player* bot)
{
    if (OwnsMovement(bot))
        return true;
    PartyRef const party(bot);
    return party && bot->IsAlive() && party.SeeksAtAll(bot) && party.Frees(bot->GetGUID());
}

bool BotShelterOrders::TimeToFree(Player* bot, Unit const* prison, double ratePerSec)
{
    PartyRef const party(bot);
    BotShelterState state;
    if (!prison || !party || !bot->IsAlive() || !party.SeeksAtAll(bot) || party.RunOf().Tank == bot->GetGUID()
        || !ReadState(bot->GetMap(), party.RunOf(), state))
        return false;
    Order const* const order = party.OrderOf(bot->GetGUID());
    if (!order || !order->Shelter.HasSpot)
        return false;
    uint32 const backMs = WalkMs(bot, prison->GetExactDist2d(order->Shelter.X, order->Shelter.Y));
    bool const wind = state.phase == BotShelterState::Phase::Wind;
    TempSummon const* const summon = prison->ToTempSummon();
    Player const* const prisoner = summon ? ObjectAccessor::GetPlayer(*bot, summon->GetSummonerGUID()) : nullptr;
    // The dealers beside the prison strike it together, its own member too: one that leaves alone leaves it to the others.
    uint32 dealers = 0;
    for (GroupReference const& reference : bot->GetGroup()->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == bot->GetMap()
            && party.RunOf().Tank != member->GetGUID() && !BotAI::HoldsHealerPosture(member) && (member == prisoner || !BotPullApproachOrders::Imprisoned(member))
            && member->GetExactDist2d(prison) <= BotShelterPlan::PRISON_STRIKER_YD)
            ++dealers;
    if (!wind && BotShelterPlan::FreesFirst(WalkMs(bot, bot->GetExactDist2d(prison)), double(prison->GetHealth()), ratePerSec * double(std::max(dealers, 1u)),
            backMs, state.msUntilWind, bot->GetHealthPct()))
        return true;
    // Only at arm's length: from range the prison is struck on the way and from the shelter.
    Creature const* const jailer = prisoner ? BotPullApproachOrders::JailerOf(prisoner) : nullptr;
    if (!jailer || BotAI::ResolveCombatPosture(bot) != BotAI::CombatPosture::Melee)
        return false;
    float strikeYd = 0.0f;
    int32 const strikeMs = BotPullApproachOrders::JailerStrikesMs(jailer, &strikeYd);
    if (strikeMs < 0 || strikeYd <= 0.0f || prisoner->GetExactDist2d(jailer) > strikeYd + prisoner->GetCombatReach())
        return false;
    float const outYd = std::max(0.0f, strikeYd + bot->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN - prison->GetExactDist2d(jailer));
    uint32 const walkMs = bot->IsWithinMeleeRange(prison) ? 0 : std::max(1u, WalkMs(bot, std::max(0.0f, bot->GetExactDist2d(prison) - bot->GetMeleeRange(prison))));
    // The free melee dealers strike it together.
    uint32 strikers = 0;
    for (GroupReference const& reference : bot->GetGroup()->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == bot->GetMap() && member != prisoner
            && !BotPullApproachOrders::Imprisoned(member) && party.RunOf().Tank != member->GetGUID() && BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee)
            ++strikers;
    double const breaksPerSec = std::max(1.0, ratePerSec * BotShelterPlan::PRISON_RATE_SHARE * double(std::max(strikers, 1u)));
    uint32 const breakMs = uint32(std::min(60.0, double(prison->GetHealth()) / breaksPerSec) * 1000.0);
    return BotShelterPlan::FreesFromStrike(walkMs, strikeMs, WalkMs(bot, outYd), backMs, wind ? 0 : state.msUntilWind, bot->GetHealthPct(), breakMs);
}

void BotShelterOrders::Frees(Player* bot)
{
    PartyRef const party(bot);
    if (!party || !party.SeeksAtAll(bot))
        return;
    uint32 const now = getMSTime();
    bool const fresh = !party.Frees(bot->GetGUID());
    party->Members[bot->GetGUID()].FreesMs = now ? now : 1;
    BotShelterState state;
    if (fresh && ReadState(bot->GetMap(), party.RunOf(), state))
        ShelterRow("frees", bot, party.RunOf(), state).Str("result", "prison_first").Emit();
}

bool BotShelterOrders::HeldOutside(Player* bot, int32 rootLeftMs)
{
    PartyRef const party(bot);
    BotShelterState state;
    if (!party || !bot->IsAlive() || !party.SeeksAtAll(bot) || !ReadState(bot->GetMap(), party.RunOf(), state)
        || ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f) >= 0)
        return false;
    Order const* const order = party.OrderOf(bot->GetGUID());
    return order && order->Shelter.HasSpot && BotRootBreak::DueForShelter(state.phase == BotShelterState::Phase::Wind, state.msUntilWind,
        WalkMs(bot, bot->GetExactDist2d(order->Shelter.X, order->Shelter.Y)), rootLeftMs);
}

bool BotShelterOrders::HoldsMember(Player* bot)
{
    PartyRef const party(bot);
    bool const seeks = bot->IsAlive() && party.Seeks(bot) && party.RunOf().Tank != bot->GetGUID();
    Order const* const order = seeks ? party.OrderOf(bot->GetGUID()) : nullptr;
    return order && BotShelterPlan::OrderMoves(seeks, order->Shelter.HasSpot, order->Shelter.Wait);
}

bool BotShelterOrders::StaysUnder(Player* bot, BotHazard::Hazard const& hazard)
{
    if (!BotHazard::IsCastArea(hazard))
        return false;
    PartyRef const party(bot);
    BotShelterState state;
    return party.Seeks(bot) && ReadState(bot->GetMap(), party.RunOf(), state) && LetsStrikeCome(bot, state) && StrikeFarOff(bot, hazard);
}

bool BotShelterOrders::TankSpot(Player* tank, float& x, float& y, float& z)
{
    PartyRef const party(tank);
    if (!party.Seeks(tank))
        return false;
    Order const* const order = party.OrderOf(tank->GetGUID());
    return order && GoalOf(order->Shelter, x, y, z);
}

bool BotShelterOrders::GatherSpot(Player* tank, Position& spot, bool& inTime)
{
    PartyRef const party(tank);
    BotShelterState state;
    if (!party.Seeks(tank) || !ReadState(tank->GetMap(), party.RunOf(), state))
        return false;
    Order const* const order = party.OrderOf(tank->GetGUID());
    if (!order || order->Shelter.Wait || !order->Shelter.HasSpot || std::size_t(order->Shelter.Index) >= state.shelters.size()
        || !state.shelters[order->Shelter.Index].Opener.IsEmpty())
        return false;
    spot.Relocate(order->Shelter.X, order->Shelter.Y, order->Shelter.Z);
    inTime = BotShelterPlan::GatherInTime(WalkMs(tank, tank->GetExactDist2d(spot)), state.msUntilWind);
    return true;
}

bool BotShelterOrders::DrawsThrough(Player* tank)
{
    PartyRef const party(tank);
    if (!party || !party->Active || !tank->IsAlive() || party.RunOf().Tank != tank->GetGUID())
        return false;
    Run const& run = party.RunOf();
    if (!run.Pull.WalkGather || !run.Pull.WalkCarryBoss.IsEmpty() || run.Pull.WalkRegroup || run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size()
        || run.Chain.StandKind != BotPullChain::StandKind::Party || !tank->IsInCombat())
        return false;
    uint32 const now = getMSTime();
    if (party->ThroughEvalMs && getMSTimeDiff(party->ThroughEvalMs, now) < THROUGH_EVAL_MS)
        return party->Through;
    party->ThroughEvalMs = now ? now : 1;
    bool const before = std::exchange(party->Through, false);
    BotShelterState state;
    if (!ReadState(tank->GetMap(), run, state) || !state.Reaches(tank->GetAreaId(), *tank))
        return false;
    Position const& stand = run.Chain.StandPos;
    int32 const index = ShelterAt(state.shelters, stand.GetPositionX(), stand.GetPositionY(), -BotShelterPlan::STAND_SHELTER_YD);
    // The party was sent to another shelter in this seek: the puller goes there too.
    if (index < 0 || (party->Seek && party->SharedIndex >= 0 && party->SharedIndex != index))
        return false;
    float wayYd = 0.0f;
    if (!PathYd(tank, stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ(), wayYd))
        return false;
    std::vector<BotShelterPlan::Point> legs;
    for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target); creature && creature->IsAlive()
            && !creature->IsInCombat() && !InEllipse(state.shelters[index], creature->GetPositionX(), creature->GetPositionY(), 0.0f))
            legs.push_back({ creature->GetPositionX(), creature->GetPositionY() });
    uint32 const walkMs = WalkMs(tank, BotShelterPlan::DrawYd({ tank->GetPositionX(), tank->GetPositionY() }, legs,
        { stand.GetPositionX(), stand.GetPositionY() }, wayYd));
    party->Through = BotShelterPlan::DrawsThrough(true, walkMs, state.msUntilWind, tank->GetHealthPct());
    if (party->Through != before)
        ShelterRow("through", tank, run, state).Str("result", party->Through ? "goes_on" : "waits").Int("index", index).UInt("walk_ms", walkMs)
            .UInt("legs", legs.size()).Real("way_yd", wayYd).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    return party->Through;
}

uint32 BotShelterOrders::LongestCalmMs(Player* tank)
{
    PartyRef const party(tank);
    BotShelterState state;
    return party && ReadState(tank->GetMap(), party.RunOf(), state) ? CalmMs(state) : std::numeric_limits<uint32>::max();
}

uint32 BotShelterOrders::CalmInMs(Player* tank)
{
    PartyRef const party(tank);
    BotShelterState state;
    return party && party->Active && ReadState(tank->GetMap(), party.RunOf(), state) ? state.msUntilCalm : 0;
}

BotShelterPlan::DrawPause BotShelterOrders::DrawPauses(Player* tank, bool fights, bool legsLeft, Unit* next, float reachYd, std::vector<Position> const& trail,
    bool waits, uint32 heldMs, uint32 now, Position& spot, Position const* stand /*= nullptr*/)
{
    using BotShelterPlan::DrawPause;
    PartyRef const party(tank);
    BotShelterState state;
    if (!legsLeft || !party || !party->Active || (!fights && !party.Seeks(tank)) || !ReadState(tank->GetMap(), party.RunOf(), state))
        return DrawPause::None;
    BotShelterPlan::DrawView view;
    view.Fights = fights;
    view.LegsLeft = legsLeft;
    view.Waits = waits;
    view.HeldMs = heldMs;
    view.InReach = state.Reaches(tank->GetAreaId(), *tank);
    view.UntilHazardMs = state.msUntilWind;
    view.UntilCalmMs = state.msUntilCalm;
    Position shelter, edge;
    view.Seeks = view.InReach ? party.Seeks(tank) : party->Seek;
    if (!view.InReach)
        view.TooLate = next ? LegEntersTooLate(tank, next, reachYd, now) : stand && WalkEntersTooLate(tank, *stand, now);
    auto const clear = [&](Position const& at)
    {
        return tank->GetMap()->GetAreaId(tank->GetPhaseShift(), at) != state.areaId || state.edge.PastYd(at.GetPositionX(), at.GetPositionY()) < -EDGE_CLEAR_YD;
    };
    if (view.TooLate || view.Seeks)
    {
        bool inTime = false;
        if (view.InReach && GatherSpot(tank, shelter, inTime))
            view.ShelterMs = WalkMs(tank, tank->GetExactDist2d(shelter));
        // The newest place of its own way that lies clear of the reach: where it stands, or a few steps back.
        Position from = tank->GetPosition();
        float yd = 0.0f;
        if (!view.InReach)
        {
            edge = from;
            view.EdgeMs = 0;
        }
        for (std::size_t i = clear(from) ? 0 : trail.size(); i-- > 0 && yd <= DRAW_BACK_YD;)
        {
            yd += from.GetExactDist2d(trail[i]);
            from = trail[i];
            if (!clear(from))
                continue;
            edge = from;
            view.EdgeMs = WalkMs(tank, yd);
            break;
        }
        if (next && view.EdgeMs != BotShelterPlan::NO_WAY_MS)
        {
            float const nextYd = edge.GetExactDist2d(next);
            float const share = nextYd > reachYd ? (nextYd - reachYd) / nextYd : 0.0f;
            Position const turn(edge.GetPositionX() + (next->GetPositionX() - edge.GetPositionX()) * share,
                edge.GetPositionY() + (next->GetPositionY() - edge.GetPositionY()) * share, edge.GetPositionZ());
            view.LegOutside = !state.Reaches(tank->GetMap()->GetAreaId(tank->GetPhaseShift(), turn), turn);
        }
    }
    view.Through = next && DrawsThrough(tank);
    DrawPause const pause = BotShelterPlan::PausesDraw(view);
    spot = pause == DrawPause::Shelter ? shelter : pause != DrawPause::None ? edge : tank->GetPosition();
    return pause;
}

namespace
{
    /// Where a melee member with its place at \a spot in shelter \a index strikes a target at \a target: inside its own shelter, else inside one whose
    /// ground joins that, to which it walks without leaving the two.
    std::optional<BotShelterPlan::Point> StrikeFrom(BotShelterState const& state, BotShelterPlan::View const& view, int32 index, BotShelterPlan::Point spot,
        BotShelterPlan::Point target, float reachYd)
    {
        constexpr float STEP_YD = 0.5f;
        BotShelterEllipse const& own = state.shelters[index];
        if (std::optional<BotShelterPlan::Point> const strike = BotShelterPlan::StrikeSpot(own, BotShelterPlan::ShapesFor(view, index), spot, target, reachYd))
            return strike;
        std::optional<BotShelterPlan::Point> best;
        float bestYd = 0.0f;
        for (std::size_t i = 0; i < state.shelters.size(); ++i)
        {
            BotShelterEllipse const& other = state.shelters[i];
            if (int32(i) == index || !InEllipse(other, target.first, target.second, -reachYd))
                continue;
            std::optional<BotShelterPlan::Point> const strike = BotShelterPlan::StrikeSpot(other, BotShelterPlan::ShapesFor(view, int32(i)), spot, target, reachYd);
            if (!strike)
                continue;
            float const yd = std::hypot(strike->first - spot.first, strike->second - spot.second);
            bool covered = !best || yd < bestYd;
            for (float walked = 0.0f; covered && walked < yd; walked += STEP_YD)
            {
                float const x = spot.first + (strike->first - spot.first) * walked / yd, y = spot.second + (strike->second - spot.second) * walked / yd;
                covered = InEllipse(own, x, y, INSIDE_MARGIN_YD) || InEllipse(other, x, y, INSIDE_MARGIN_YD);
            }
            if (covered)
            {
                best = strike;
                bestYd = yd;
            }
        }
        return best;
    }
}

bool BotShelterOrders::MemberSpot(Player* member, Unit* target, float& x, float& y, float& z)
{
    if (!member || !member->IsAlive())
        return false;
    PartyRef const party(member);
    if (!party.Seeks(member) || party.RunOf().Tank == member->GetGUID())
        return false;
    Order const* const order = party.OrderOf(member->GetGUID());
    if (!order)
        return false;

    // A melee member fights a target that stands at least its melee range inside the shelter's rim, so the chase keeps
    // it inside (the tank holds the pack there). A target nearer the rim, outside it or in a ground hazard is struck from the
    // place inside that reaches it (`StrikeSpot`); one no place reaches is left until the hazard has passed and the member
    // holds its spot.
    if (target && BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee)
    {
        BotShelterState state;
        if (ReadState(member->GetMap(), party.RunOf(), state) && (order->Shelter.Wait || (std::size_t(order->Shelter.Index) < state.shelters.size()
                && InEllipse(state.shelters[order->Shelter.Index], target->GetPositionX(), target->GetPositionY(),
                    member->GetMeleeRange(target))))
            && BotShelterPlan::Clear(BotShelterPlan::ShapesFor(ViewOf(member, state), order->Shelter.Wait ? -1 : order->Shelter.Index),
                { target->GetPositionX(), target->GetPositionY() }, BotShelterPlan::WALK_CLEARANCE_YD))
            return false;
        if (!GoalOf(order->Shelter, x, y, z))
            return false;
        if (!order->Shelter.Wait && std::size_t(order->Shelter.Index) < state.shelters.size())
            if (std::optional<BotShelterPlan::Point> const strike = StrikeFrom(state, ViewOf(member, state), order->Shelter.Index, { x, y },
                { target->GetPositionX(), target->GetPositionY() }, member->GetMeleeRange(target)); strike && *strike != BotShelterPlan::Point{ x, y })
            {
                std::tie(x, y) = *strike;
                member->UpdateAllowedPositionZ(x, y, z);
            }
        return true;
    }
    return GoalOf(order->Shelter, x, y, z);
}

bool BotShelterOrders::EscapeGoal(Player* bot, Unit* victim, float& x, float& y, float& z)
{
    PartyRef const party(bot);
    if (!party.Seeks(bot))
        return false;
    Order const* const order = party.OrderOf(bot->GetGUID());
    if (!order || order->Shelter.Wait)
        return false;
    return party.RunOf().Tank == bot->GetGUID() || !victim ? GoalOf(order->Shelter, x, y, z) : MemberSpot(bot, victim, x, y, z);
}

ObjectGuid BotShelterOrders::ShelterEffect(Player* bot)
{
    PartyRef const party(bot);
    if (!party.Seeks(bot))
        return ObjectGuid::Empty;
    Order const* const order = party.OrderOf(bot->GetGUID());
    BotShelterState state;
    if (!order || order->Shelter.Wait || !ReadState(bot->GetMap(), party.RunOf(), state) || std::size_t(order->Shelter.Index) >= state.shelters.size())
        return ObjectGuid::Empty;
    return state.shelters[order->Shelter.Index].Effect;
}

bool BotShelterOrders::Exposed(Player* bot)
{
    PartyRef const ref(bot);
    BotShelterState state;
    return ref && ReadState(bot->GetMap(), ref.RunOf(), state) && state.msUntilWind <= EXPOSED_MS && state.Reaches(bot->GetAreaId(), *bot)
        && ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f) < 0;
}

bool BotShelterOrders::WindMeets(Player* tank, Unit* target, uint32 stayMs /*= 0*/, float reachYd /*= 0.0f*/)
{
    PartyRef const ref(tank);
    BotShelterState state;
    if (!ref || !ReadState(tank->GetMap(), ref.RunOf(), state, false, target))
        return false;
    bool const inReach = state.Reaches(tank->GetAreaId(), *tank);
    if (inReach && ref->Seek)
        return true;
    BotShelterPlan::Point out;
    if (inReach)
        if (std::optional<float> const outYd = OutYd(tank, state, target, out))
            return BotShelterPlan::Leave(WalkMs(tank, *outYd) + SLACK_MS, CalmMs(state), state.msUntilWind).Hold;
    float yd = 0.0f;
    std::vector<BotShelterPlan::Point> points;
    if (!PathYd(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), yd, nullptr, &points))
        return inReach;
    Position turn = target->GetPosition();
    if (reachYd > 0.0f)
    {
        BotShelterPlan::Point const at = BotShelterPlan::TurnsBackAt(points, reachYd, yd);
        turn.Relocate(at.first, at.second, GroundZ(tank, at.first, at.second, target->GetPositionZ()));
    }
    bool const turnInReach = state.Reaches(tank->GetMap()->GetAreaId(tank->GetPhaseShift(), turn), turn);
    if (!inReach && !turnInReach)
        return false;
    float onYd = yd;
    int32 to = -1;
    if (ShelterYdFrom(tank, state, IdleOf(tank, ref.RunOf(), target), turn.GetPositionX(), turn.GetPositionY(), turn.GetPositionZ(), onYd, to))
        yd += std::min(onYd, yd);
    else
        yd += yd;
    uint32 const neededMs = WalkMs(tank, yd) + PullSlackMs(state, to) + stayMs;
    return inReach ? BotShelterPlan::Leave(neededMs, CalmMs(state), state.msUntilWind).Hold
        : BotShelterPlan::EntersTooLate(turnInReach, neededMs, CalmMs(state), state.msUntilWind);
}

bool BotShelterOrders::HazardComes(Player* bot, Position const& at, uint32 withinMs)
{
    PartyRef const ref(bot);
    BotShelterState state;
    return ref && ReadState(bot->GetMap(), ref.RunOf(), state) && state.msUntilWind <= withinMs
        && state.Reaches(bot->GetMap()->GetAreaId(bot->GetPhaseShift(), at), at);
}

bool BotShelterOrders::CalmHolds(Player* tank, std::vector<Position> const& way, uint32 neededMs, uint32 endMs)
{
    PartyRef const ref(tank);
    BotShelterState state;
    if (!ref || !ReadState(tank->GetMap(), ref.RunOf(), state) || std::none_of(way.begin(), way.end(), [&](Position const& at)
        { return state.Reaches(tank->GetMap()->GetAreaId(tank->GetPhaseShift(), at), at); }))
        return true;
    // From the way's end the party has a shelter to reach before the hazard: as far off as the nearest one lies.
    uint32 shelterMs = 0;
    float yd = 0.0f;
    int32 to = -1;
    if (ShelterYdFrom(tank, state, IdleOf(tank, ref.RunOf(), nullptr), way.back().GetPositionX(), way.back().GetPositionY(), way.back().GetPositionZ(), yd, to))
        shelterMs = BotShelterPlan::PassedLeadMs(WalkMs(tank, yd));
    return !ref->Seek && !BotShelterPlan::Leave(neededMs + (endMs ? endMs : BotShelterPlan::EndLeadMs(shelterMs, AWAY_LEAD_MS)), CalmMs(state), state.msUntilWind).Hold;
}

std::optional<Position> BotShelterOrders::ShelterBeside(Player* tank, Position const& at, uint32 maxMs)
{
    PartyRef const ref(tank);
    BotShelterState state;
    float yd = 0.0f;
    int32 to = -1;
    if (!ref || !ReadState(tank->GetMap(), ref.RunOf(), state)
        || !ShelterYdFrom(tank, state, IdleOf(tank, ref.RunOf(), nullptr), at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), yd, to)
        || to < 0 || std::size_t(to) >= state.shelters.size() || WalkMs(tank, yd) > maxMs)
        return std::nullopt;
    BotShelterEllipse const& shelter = state.shelters[to];
    return Position(shelter.X, shelter.Y, GroundZ(tank, shelter.X, shelter.Y, at.GetPositionZ()));
}

bool BotShelterOrders::LegEntersTooLate(Player* tank, Unit* target, float reachYd, uint32 now)
{
    PartyRef const ref(tank);
    if (!ref || !ref->Active || (tank->GetAreaId() == ref->AreaId && ref->Edge.PastYd(tank->GetPositionX(), tank->GetPositionY()) >= 0.0f))
        return false;
    Party& party = *ref;
    if (party.LegEvalMs && party.LegTarget == target->GetGUID() && getMSTimeDiff(party.LegEvalMs, now) < EVAL_MS)
        return party.LegLate;
    party.LegEvalMs = now ? now : 1;
    party.LegTarget = target->GetGUID();
    party.LegLate = WindMeets(tank, target, 0, reachYd);
    return party.LegLate;
}

bool BotShelterOrders::WalkEntersTooLate(Player* tank, Position const& to, uint32 now)
{
    PartyRef const ref(tank);
    if (!ref || !ref->Active || (tank->GetAreaId() == ref->AreaId && ref->Edge.PastYd(tank->GetPositionX(), tank->GetPositionY()) >= 0.0f))
        return false;
    Party& party = *ref;
    if (party.LegEvalMs && party.LegTarget.IsEmpty() && getMSTimeDiff(party.LegEvalMs, now) < EVAL_MS)
        return party.LegLate;
    party.LegEvalMs = now ? now : 1;
    party.LegTarget.Clear();
    party.LegLate = false;
    BotShelterState state;
    float yd = 0.0f;
    if (!ReadState(tank->GetMap(), ref.RunOf(), state) || !state.Reaches(tank->GetMap()->GetAreaId(tank->GetPhaseShift(), to), to)
        || !PathYd(tank, to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), yd))
        return false;
    float onYd = yd;
    int32 shelter = -1;
    bool const sheltered = ShelterYdFrom(tank, state, IdleOf(tank, ref.RunOf()), to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), onYd, shelter);
    party.LegLate = BotShelterPlan::EntersTooLate(true, WalkMs(tank, yd + (sheltered ? std::min(onYd, yd) : yd)) + SLACK_MS, CalmMs(state), state.msUntilWind);
    return party.LegLate;
}

Creature* BotShelterOrders::EnderAmong(Player* tank, std::vector<Creature*> const& fighting, uint32& untilHazardMs)
{
    PartyRef const ref(tank);
    BotShelterState state;
    if (!ref || !ReadState(tank->GetMap(), ref.RunOf(), state) || state.ender.IsEmpty())
        return nullptr;
    untilHazardMs = state.msUntilWind;
    auto const it = std::find_if(fighting.begin(), fighting.end(), [&state](Creature const* creature) { return creature->GetGUID() == state.ender; });
    return it != fighting.end() ? *it : nullptr;
}

ObjectGuid BotShelterOrders::EnderOf(Map* map)
{
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
    BotShelterState state;
    return InstanceBotInfo::Of(script).GetShelterState(state) ? state.ender : ObjectGuid::Empty;
}

Creature* BotShelterOrders::EnderStands(Player* tank, std::vector<Creature*> const& gather, std::vector<Position>& places)
{
    places.clear();
    ObjectGuid const guid = EnderOf(tank->GetMap());
    auto const it = std::find_if(gather.begin(), gather.end(), [&guid](Creature const* creature) { return creature->GetGUID() == guid; });
    PartyRef const ref(tank);
    BotShelterState state;
    if (guid.IsEmpty() || it == gather.end() || !ref || !ReadState(tank->GetMap(), ref.RunOf(), state, false, *it))
        return nullptr;
    Creature* const ender = *it;
    int32 const shelter = BotShelterPlan::EnderShelter(state.shelters, ender->GetPositionX(), ender->GetPositionY());
    if (shelter < 0)
        return nullptr;
    for (BotShelterPlan::Point const& at : BotShelterPlan::EnderStands(state.shelters[shelter], { tank->GetPositionX(), tank->GetPositionY() }))
        places.emplace_back(at.first, at.second, GroundZ(tank, at.first, at.second, ender->GetPositionZ()));
    return ender;
}

AreaTrigger const* BotShelterOrders::EnderArea(Player const* bot)
{
    InstanceMap* const instance = bot->GetMap() ? bot->GetMap()->ToInstanceMap() : nullptr;
    InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
    BotShelterState state;
    if (!bot->GetGroup() || !InstanceBotInfo::Of(script).GetShelterState(state) || state.ender.IsEmpty())
        return nullptr;
    Creature const* const ender = ObjectAccessor::GetCreature(*bot, state.ender);
    if (!ender || !ender->IsAlive() || !BotWakeGate::FightsParty(ender, bot->GetGroup()))
        return nullptr;
    int32 const shelter = BotShelterPlan::EnderShelter(state.shelters, ender->GetPositionX(), ender->GetPositionY());
    return shelter < 0 || state.shelters[shelter].Effect.IsEmpty() ? nullptr : ObjectAccessor::GetAreaTrigger(*bot, state.shelters[shelter].Effect);
}

bool BotShelterOrders::LeaveHolds(Player* bot, uint32 now, Unit* pullTarget)
{
    PartyRef const ref(bot);
    if (!ref)
        return false;
    Run const& run = ref.RunOf();
    Party& party = *ref;

    BotShelterState state;
    if (!ReadState(bot->GetMap(), run, state, false, pullTarget) || !state.Reaches(bot->GetAreaId(), *bot))
        return false;
    if (party.Seek)
    {
        party.WalkOn = false;
        return true;
    }

    int32 const current = ShelterAt(state.shelters, bot->GetPositionX(), bot->GetPositionY(), 0.0f);
    if (current < 0)
    {
        // Between the shelter it left and the one it walks on to.
        if (party.WalkOn && party.WalkOnCycle == state.cycle && !bot->IsInCombat())
            return true;
        party.WalkOn = false;
        party.GateLogged = -1;
        return false;
    }

    bool const pull = pullTarget != nullptr;
    ObjectGuid const targetGuid = pull ? pullTarget->GetGUID() : ObjectGuid::Empty;
    if (party.GateEvalMs && getMSTimeDiff(party.GateEvalMs, now) < EVAL_MS
        && party.GatePull == pull && party.GateTarget == targetGuid)
        return party.GateHold;

    party.GateEvalMs = now ? now : 1;
    party.GatePull = pull;
    party.GateTarget = targetGuid;

    uint32 const calmMs = CalmMs(state);
    uint32 const fromOrder = state.shelters[current].Order;
    float yd = 0.0f;
    int32 to = current;
    uint32 neededMs = 0;
    bool known = true;
    BotShelterPlan::Point out;
    std::optional<float> const outYd = pull ? OutYd(bot, state, pullTarget, out) : std::nullopt;
    if (outYd)
    {
        // The pack stands beyond the hazard's reach: the walk is over once the tank is out of it.
        yd = *outYd;
        neededMs = WalkMs(bot, yd) + SLACK_MS;
    }
    else if (pull)
    {
        // The time out of a shelter is the walk to the pack and on to the shelter nearest it: the fight moves into that one
        // when the hazard comes (this one, when no other is nearer).
        known = PathYd(bot, pullTarget->GetPositionX(), pullTarget->GetPositionY(), pullTarget->GetPositionZ(), yd);
        float onYd = yd;
        if (known && ShelterYdFrom(bot, state, IdleOf(bot, run, pullTarget), pullTarget->GetPositionX(), pullTarget->GetPositionY(), pullTarget->GetPositionZ(), onYd, to))
            onYd = std::min(onYd, yd);
        else
        {
            onYd = yd;
            to = current;
        }
        yd += onYd;
        neededMs = WalkMs(bot, yd) + PullSlackMs(state, to);
    }
    else
    {
        to = NearestByPath(bot, state, IdleOf(bot, run), [fromOrder](BotShelterEllipse const& e) { return e.Order > fromOrder; }, yd);
        known = to >= 0;
        neededMs = WalkMs(bot, yd) + SLACK_MS;
    }

    bool hold = false;
    char const* why = "in_time";
    if (!known)
        why = pull ? "no_path" : "none_ahead";
    else
    {
        BotShelterPlan::LeaveDecision const leave = BotShelterPlan::Leave(neededMs, calmMs, state.msUntilWind);
        hold = leave.Hold;
        why = outYd && !hold ? "leaves_reach" : leave.Why;
    }
    party.OutCycle = outYd && !hold ? state.cycle : 0;
    party.OutX = out.first;
    party.OutY = out.second;
    party.WalkOn = false;
    int32 on = -1;
    float onWayYd = 0.0f;
    if (hold && pull && state.phase == BotShelterState::Phase::Calm && neededMs <= calmMs && !bot->IsInCombat())
        on = ShelterOnWay(bot, state, run, pullTarget, onWayYd);
    if (on >= 0)
    {
        BotShelterEllipse const& e = state.shelters[on];
        party.WalkOn = true;
        party.WalkOnCycle = state.cycle;
        party.WalkOnX = e.X;
        party.WalkOnY = e.Y;
        party.WalkOnZ = GroundZ(bot, e.X, e.Y, bot->GetPositionZ());
        why = "walks_on";
    }

    if (party.GateLogged != int32(hold) || (hold && getMSTimeDiff(party.GateLogMs, now) >= RELOG_MS))
    {
        BotEvent ev("Dungeon", "shelter", "leave");
        ev.Bot(bot).By("bot");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.UInt("cycle", state.cycle).Str("phase", PhaseName(state.phase)).UInt("ms_until_wind", state.msUntilWind)
            .Str("result", hold ? "hold" : "leave").Str("kind", pull ? "pull" : "walk").Str("why", why)
            .Int("from", current).UInt("from_order", fromOrder).Int("to", to)
            .UInt("to_order", to >= 0 ? state.shelters[to].Order : 0).Real("path_yd", yd).UInt("needed_ms", neededMs)
            .UInt("calm_ms", calmMs);
        if (on >= 0)
            ev.UInt("on_order", state.shelters[on].Order).Real("on_yd", onWayYd);
        if (pull)
            ev.UInt("entry", pullTarget->GetEntry()).Str("name", pullTarget->GetName());
        ev.Emit();
        party.GateLogMs = now ? now : 1;
        party.GateLogged = int32(hold);
    }

    party.GateHold = hold;
    return hold;
}

bool BotShelterOrders::WalkOnSpot(Player* bot, float& x, float& y, float& z)
{
    PartyRef const ref(bot);
    if (!ref || ref->Seek || !ref->WalkOn || bot->GetExactDist2d(ref->WalkOnX, ref->WalkOnY) <= ON_SPOT_YD)
        return false;
    x = ref->WalkOnX;
    y = ref->WalkOnY;
    z = ref->WalkOnZ;
    return true;
}
