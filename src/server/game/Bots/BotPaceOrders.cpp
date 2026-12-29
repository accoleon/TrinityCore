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

#include "BotPaceOrders.h"
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotBoonOrders.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotPassageOrders.h"
#include "BotPaceRules.h"
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "BotPrepOrders.h"
#include "BotPullerOrders.h"
#include "BotQuestMgr.h"
#include "BotRecoveryRules.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotTravelMgr.h"
#include "BotWayRules.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "BotGateOrders.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapDefines.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
    using Run = BotInstanceController::Run;

    struct Row
    {
        uint32 Spell = 0;
        BotPaceRules::Ability Ability;
    };
    /// spec id (0: every spec) -> its rows in table order. Written at boot only.
    std::map<uint32, std::vector<Row>> Rows;

    /// The yards a second of a run, and the seconds a route pull before the next boss takes.
    constexpr float PACE_YD_S = 7.0f;
    constexpr uint32 PULL_MS = 45000;
    /// The reach of a group speed spell, and how far ahead a dash or leap is tested for waiting creatures.
    constexpr float GROUP_SPEED_YD = 15.0f;
    constexpr float JUMP_TEST_YD = 40.0f;

    BotPaceRules::Clock ClockOf(Player* bot, SpellInfo const* info)
    {
        BotPaceRules::Clock clock;
        clock.CooldownMs = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
        if (info->ChargeCategoryId && bot->GetSpellHistory()->GetMaxCharges(info->ChargeCategoryId) > 0)
        {
            clock.Charges = bot->GetSpellHistory()->GetCharges(info->ChargeCategoryId);
            clock.MaxCharges = bot->GetSpellHistory()->GetMaxCharges(info->ChargeCategoryId);
            clock.RechargeMs = uint32(std::max(0, bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId)));
        }
        return clock;
    }

    /// Whether one of the creatures within \a yd of \a bot that wait and notice who comes near has \a reaches true of its place and its aggro
    /// radius with \a marginYd. Whether the bot may attack a creature is asked only of one that has.
    template <typename Reaches>
    bool AnyThreatNear(Player* bot, float yd, float marginYd, Reaches&& reaches)
    {
        for (auto const& [spawnId, creature] : bot->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
                || bot->GetExactDist2d(creature) >= yd)
                continue;
            bool const reached = reaches(BotDungeonRoute::Threat{ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, bot) + marginYd, 1 });
            BotPerf::CountShort<BotPerf::Id::HostileAsked>(reached);
            if (reached && IsFightableHostile(bot, creature))
                return true;
        }
        return false;
    }

    /// Whether a jump toward the point comes within the aggro radius of a creature that waits.
    bool JumpWakes(Player* bot, float x, float y)
    {
        float const yd = bot->GetExactDist2d(x, y);
        float const part = yd > JUMP_TEST_YD ? JUMP_TEST_YD / yd : 1.0f;
        float const toX = bot->GetPositionX() + (x - bot->GetPositionX()) * part;
        float const toY = bot->GetPositionY() + (y - bot->GetPositionY()) * part;
        return AnyThreatNear(bot, JUMP_TEST_YD * 2.0f, BotWayRules::MARGIN_YD, [&](BotDungeonRoute::Threat const& threat)
        {
            return BotDungeonRoute::ApproachCost(bot->GetPositionX(), bot->GetPositionY(), toX, toY, { threat }) != 0;
        });
    }

    /// Calls \a use for each movement ability of \a member that `BotPaceRules::Decide` spends on \a walk, until one returns true.
    template <typename Use>
    bool EachAbility(Player* member, BotPaceRules::Walk const& walk, InstanceMap* map, Use&& use)
    {
        auto const& table = std::as_const(Rows);
        auto const own = table.find(uint32(member->GetPrimarySpecialization()));
        for (uint32 const spec : { uint32(member->GetPrimarySpecialization()), 0u })
        {
            auto const it = table.find(spec);
            if (it == table.end())
                continue;
            for (Row const& row : it->second)
            {
                // A spec's own row replaces the one of every spec.
                if (!member->HasSpell(row.Spell) || (!spec && own != table.end() && std::any_of(own->second.begin(), own->second.end(),
                        [&](Row const& mine) { return mine.Spell == row.Spell; })))
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, map->GetDifficultyID());
                if (info && member->GetSpellHistory()->IsReady(info)
                    && BotPaceRules::Decide(row.Ability, ClockOf(member, info), walk) == BotPaceRules::Use::Yes && use(row))
                    return true;
            }
        }
        return false;
    }

    /// A ride that ended or was refused is not planned again before this.
    constexpr uint32 RIDE_RETRY_MS = 5000;
    /// The same where the summon could not begin or was broken off out of combat, and where a way was not ridden.
    constexpr uint32 RIDE_ASK_MS = 1000;
    /// A refusal this long after the last one is of another walk.
    constexpr uint32 REFUSED_WALK_GAP_MS = 5000;
    /// The way of a ride is cut in steps of this many yards until it wakes no creature.
    constexpr float RIDE_CUT_YD = 15.0f;
    /// The summon's own end: the cast with the server's delays.
    constexpr uint32 SUMMON_BOUND_MS = 3000;
    /// A rider goes on foot this far outside a waiting creature's aggro radius: nearer than the way of a ride may pass one
    /// (`BotWayRules::MARGIN_YD`), so that only a creature that walked up or a rider off its way ends the ride.
    constexpr float RIDE_THREAT_YD = BotWayRules::MARGIN_YD * 0.5f;
    /// A run-back's last steps to its point are walked.
    constexpr float RUN_BACK_FOOT_YD = 5.0f;

    float RideSpeed() { return baseMoveSpeed[MOVE_RUN] * 2.0f; }

    /// Whether a ground mount can be summoned at the point.
    bool MountableAt(Map* map, PhaseShift const& phases, float x, float y, float z)
    {
        PositionFullTerrainStatus status;
        map->GetFullTerrainStatusForPosition(phases, x, y, z, status);
        AreaTableEntry const* const area = sAreaTableStore.LookupEntry(status.areaId);
        return status.outdoors && area && area->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts);
    }

    /// For each point of the run's cleared route whether a mount can be ridden there.
    std::vector<bool> const& RouteRides(Run& run, Player const* member)
    {
        std::vector<BotRecoveryRules::Point> const& route = run.Recovery.Route;
        std::vector<bool>& rides = run.Ride.Route;
        if (rides.size() > route.size())
            rides.clear();
        for (std::size_t i = rides.size(); i < route.size(); ++i)
            rides.push_back(MountableAt(member->GetMap(), member->GetPhaseShift(), route[i][0], route[i][1], route[i][2]));
        return rides;
    }

    /// A Druid rides in Travel Form: 783 puts on 165961 on the ground, at once and at a mount's speed out of combat.
    constexpr uint32 SPELL_TRAVEL_FORM = 783;
    constexpr uint32 SPELL_TRAVEL_FORM_GROUND = 165961;

    bool InTravelForm(Player const* player) { return player->GetClass() == CLASS_DRUID && player->HasAura(SPELL_TRAVEL_FORM_GROUND); }
    bool TakesTravelForm(Player const* player) { return player->GetClass() == CLASS_DRUID && player->HasSpell(SPELL_TRAVEL_FORM) && !player->IsUnderWater() && !player->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING); }

    bool Mounted(Player const* player) { return player->IsMounted() || player->HasAuraType(SPELL_AURA_MOUNTED) || InTravelForm(player); }

    void LeaveRide(Player* member)
    {
        if (InTravelForm(member))
            member->RemoveAurasDueToSpell(SPELL_TRAVEL_FORM);
        else
            BotTravelMgr::Dismount(member);
    }

    float SummonSec(Player const* member) { return TakesTravelForm(member) ? 0.0f : BotPaceRules::MOUNT_CAST_SEC; }

    /// Why \a member cannot summon its mount where it stands, nor could once its cast has ended; empty when it can. A real player mounts by itself, and
    /// a healer heals a member that still bleeds first.
    char const* MountRefused(Player* member)
    {
        if (member->IsInCombat())
            return "combat";
        if (Mounted(member))
            return "mounted";
        if (member->GetVehicle() || member->GetTransport())
            return "vehicle";
        if (sBotQuestMgr->IsDrinking(member) || sBotQuestMgr->IsEating(member) || sBotQuestMgr->IsResting(member))
            return "rests";
        if (!member->IsStandState())
            return "sits";
        AreaTableEntry const* const area = sAreaTableStore.LookupEntry(member->GetAreaId());
        if (!member->IsOutdoors() || !area || !area->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts))
            return "area";
        if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
            return "player";
        if (sBotRotationMgr->AftercarePatient(member))
            return "heals";
        return "";
    }

    bool MayMount(Player* member) { return !*MountRefused(member); }

    /// Whether it can now.
    bool CanMount(Player* member) { return MayMount(member) && !member->HasUnitState(UNIT_STATE_CASTING); }

    /// The way a member has before it, up to the place where it goes on foot.
    struct WayLeft
    {
        char const* Case = "";
        float LeftYd = 0.0f;
        bool Route = false;
        bool Alone = false;                             // each member rides it by itself, the tank too
        std::vector<G3D::Vector3> Points;               // the way as far as it is known, from the member on
    };

    /// The next ride of a member without one is asked after \a waitMs.
    void AskAgain(Run::RideState::Rider& rider, uint32 now, uint32 waitMs)
    {
        rider.EndMs = now - (RIDE_RETRY_MS - waitMs);
        if (!rider.EndMs)
            rider.EndMs = 1;
    }

    void AddSpline(Player const* player, WayLeft& way)
    {
        Movement::MoveSpline const& spline = *player->movespline;
        if (spline.Finalized() || !spline.Initialized())
            return;
        G3D::Vector3 const next = spline.CurrentDestination();
        bool ahead = false;
        for (G3D::Vector3 const& point : spline.GetPathPoints())
            if ((ahead = ahead || (point - next).squaredLength() < 0.01f))
                way.Points.push_back(point);
    }

    /// Whether the first \a way.LeftYd of the way come within the reach of a creature that waits.
    bool WayWakes(Player* member, WayLeft const& way)
    {
        std::vector<std::array<float, 4>> legs;
        float x = member->GetPositionX(), y = member->GetPositionY(), left = way.LeftYd;
        for (G3D::Vector3 const& to : way.Points)
        {
            float const yd = std::hypot(to.x - x, to.y - y);
            if (yd < 0.1f)
                continue;
            float const part = std::min(1.0f, left / yd);
            legs.push_back({ x, y, x + (to.x - x) * part, y + (to.y - y) * part });
            if ((left -= yd) <= 0.0f)
                break;
            x = to.x;
            y = to.y;
        }
        return !legs.empty() && AnyThreatNear(member, way.LeftYd + 60.0f, BotWayRules::MARGIN_YD, [&](BotDungeonRoute::Threat const& threat)
        {
            return std::ranges::any_of(legs, [&](std::array<float, 4> const& leg) { return BotDungeonRoute::ApproachCost(leg[0], leg[1], leg[2], leg[3], { threat }) != 0; });
        });
    }

    /// The yards of the way before the first of its points where no mount can be ridden (a roof, an area without mounts).
    float RideableYd(Player const* member, WayLeft const& way)
    {
        float x = member->GetPositionX(), y = member->GetPositionY(), yards = 0.0f;
        for (G3D::Vector3 const& to : way.Points)
        {
            if (!MountableAt(member->GetMap(), member->GetPhaseShift(), to.x, to.y, to.z))
                return yards;
            yards += std::hypot(to.x - x, to.y - y);
            x = to.x;
            y = to.y;
        }
        return way.LeftYd;
    }

    /// The open recovery order that runs \a member back, or null.
    BotOrder::Order const* RunBackOf(BotInstanceController& controller, Player const* member)
    {
        for (BotOrder::Order const& order : std::as_const(controller.OrderBoard()).Of(BotOrder::OrderKind::Recovery))
            if (order.Bot == member->GetGUID() && BotOrder::IsOpen(order.State)
                && (order.Recovery.Step == BotOrder::RecoveryStep::RunBack || order.Recovery.Step == BotOrder::RecoveryStep::Join))
                return &order;
        return nullptr;
    }

    /// The tank's walk out to the creature its pull begins with, while nothing is drawn: the yards to it, else 0.
    float WalkOutYd(Player* tank, Run const& run)
    {
        if (run.Pull.WalkRegroup || run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size()
            || std::any_of(run.Pull.WalkLegs.begin(), run.Pull.WalkLegs.end(), [](auto const& leg) { return leg.Drawn; }))
            return 0.0f;
        Creature const* const first = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target);
        // Its spline ends at the next waypoint, the creature stands beyond it.
        return first ? std::max(SplineLeftYd(tank), tank->GetExactDist2d(first)) : 0.0f;
    }

    bool Gathers(Run const& run) { return run.Chain.ChainGathering || run.Pull.Walk != Run::PullState::WalkPlanState::None; }

    std::optional<WayLeft> WayOf(BotInstanceController& controller, Run& run, Player* tank, Player* member, bool rides)
    {
        WayLeft way;
        if (BotCrossOrders::IsCrossing(member))
            return std::nullopt;
        if (BotOrder::Order const* const order = RunBackOf(controller, member))
        {
            BotOrder::RecoveryFields const& f = order->Recovery;
            std::vector<BotRecoveryRules::Point> const& route = run.Recovery.Route;
            if (route.size() < 2 || f.RouteAt >= route.size() || f.RouteGoal >= route.size() || (f.WipeHeldMs && !rides))
                return std::nullopt;
            way.Case = f.Step == BotOrder::RecoveryStep::Join ? "join" : "run_back";
            way.Route = true;
            // Up to the next hop, which a nav link takes on foot, or the next roof.
            std::vector<bool> const& outside = RouteRides(run, member);
            std::size_t at = f.RouteAt;
            way.LeftYd = member->GetExactDist2d(route[at][0], route[at][1]) - RUN_BACK_FOOT_YD;
            way.Points.emplace_back(route[at][0], route[at][1], route[at][2]);
            while (at != f.RouteGoal)
            {
                std::size_t const next = BotRecoveryRules::RouteStep(at, f.RouteGoal);
                if (BotRecoveryRules::RouteHop(route, at, next) || !outside[next])
                    break;
                way.LeftYd += BotRecoveryRules::Dist(route[at], route[next][0], route[next][1], route[next][2]);
                way.Points.emplace_back(route[next][0], route[next][1], route[next][2]);
                at = next;
            }
            return way;
        }
        if (!tank || !tank->IsAlive() || !run.Guided || run.Wipe || run.Ending || run.Entry || run.Recovery.Active || BotShelterOrders::PartySeeks(tank))
            return std::nullopt;
        // The party gathers at the start of a passage: nobody waits for the others before it is there.
        if (std::optional<Position> const start = BotPassageOrders::GathersAt(controller, run, member))
        {
            way.Case = "passage";
            way.Alone = true;
            way.LeftYd = member->GetExactDist2d(*start) - BotPaceRules::FOOT_PARTY_YD;
            AddSpline(member, way);
            if (way.Points.empty())
                way.Points.emplace_back(start->GetPositionX(), start->GetPositionY(), start->GetPositionZ());
            return way;
        }
        if (member == tank)
        {
            bool const picked = Gathers(run);
            float const outYd = picked ? WalkOutYd(tank, run) : 0.0f;
            if (!run.Pull.Leftover.empty() || (picked && outYd <= 0.0f))
                return std::nullopt;
            way.Case = picked ? "pull" : "guide";
            // A guide walk ends where the tank picks a pull or stands: between two legs it has no spline.
            way.LeftYd = picked ? outYd - BotPaceRules::FootPullYd(TakesTravelForm(tank)) : rides ? std::max(1.0f, SplineLeftYd(tank)) : SplineLeftYd(tank);
            AddSpline(tank, way);
            return way;
        }
        // The user of a boon rides to its spawn and is on foot there: neither the form nor the use is cast from a mount.
        if (std::optional<Position> const boon = BotBoonOrders::WalksTo(controller, run, member))
        {
            way.Case = "boon";
            way.LeftYd = member->GetExactDist2d(*boon) - BotPaceRules::FOOT_PARTY_YD;
            way.Points.emplace_back(boon->GetPositionX(), boon->GetPositionY(), boon->GetPositionZ());
            return way;
        }
        if (!BotPaceRules::CatchUpRides(BotGateOrders::OnErrand(controller, run, member), Gathers(run), rides,
            run.Gates.Away.count(member->GetGUID()) || BotBoonOrders::UsedPassing(controller, run, member) || BotPrepOrders::RestsBehind(controller, run, member), BotPaceOrders::Rides(tank),
            member->GetExactDist2d(tank)))
            return std::nullopt;
        way.Case = "catch_up";
        bool const together = BotPaceOrders::Rides(tank);
        way.LeftYd = member->GetExactDist2d(tank) - (tank->isMoving() || tank->IsInCombat() ? BotPaceRules::FOOT_TANK_YD : BotPaceRules::FOOT_PARTY_YD);
        if (rides && together)
            way.LeftYd = std::max(1.0f, way.LeftYd);
        else if (together)
            // The tank rides on meanwhile: its way is the member's too.
            if (std::optional<WayLeft> const ahead = WayOf(controller, run, tank, tank, true))
                way.LeftYd += std::max(0.0f, ahead->LeftYd);
        // A member that keeps behind a gather on foot walks to its own place, not to the tank.
        if (!rides && !together && Gathers(run))
            way.LeftYd = std::min(way.LeftYd, SplineLeftYd(member));
        way.Points.emplace_back(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
        return way;
    }

    /// \a again: it is asked again soon.
    void CloseRide(Run& run, Player* member, Run::RideState::Rider& rider, char const* result, uint32 now, bool again = false)
    {
        if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
            ai->ReleaseMove(MoveOwner::Ride);
        BotEvent row("Group", "pace", "ride");
        row.Bot(member).By("framework");
        GroupJoinKey(row, run.Group, run.InstanceId);
        row.Str("case", rider.Case).Str("result", result).Bool("mounted", rider.Mounted).Real("plan_yd", rider.PlanYd).Real("saves_s", rider.SavesSec)
            .Real("rode_yd", rider.RodeYd).Real("seconds", getMSTimeDiff(rider.SinceMs, now) / 1000.0).Emit();
        rider = {};
        AskAgain(rider, now, again ? RIDE_ASK_MS : RIDE_RETRY_MS);
    }

    /// Logs once why \a member walks a way worth a ride, and asks again soon.
    void RefuseRide(Run& run, Player* member, WayLeft const& left, BotPaceRules::RideWay const& way, BotPaceRules::Ride ride, Player const* lags,
        uint32 now)
    {
        Run::RideState::Rider& rider = run.Ride.Riders[member->GetGUID()];
        char const* const why = BotPaceRules::RideName(ride);
        if (std::string_view(rider.Refused) != why || getMSTimeDiff(rider.EndMs, now) > RIDE_RETRY_MS + REFUSED_WALK_GAP_MS)
        {
            BotEvent row("Group", "pace", "ride_refused");
            row.Bot(member).By("framework");
            GroupJoinKey(row, run.Group, run.InstanceId);
            row.Str("case", left.Case).Str("why", why).Real("plan_yd", way.LeftYd).Real("saves_s", BotPaceRules::RideSavesSec(way.LeftYd, way.RunYdS, way.RideYdS, way.CastSec))
                .Real("ability_s", way.AbilitySec).Real("farthest_yd", way.FarthestYd).Bool("party_rides", way.PartyRides)
                .Str("member", lags ? lags->GetName() : "").Str("member_why", way.Lags).Emit();
        }
        rider.Refused = why;
        AskAgain(rider, now, RIDE_ASK_MS);
    }

    void StartRide(Run& run, Player* member, char const* what, float yd, uint32 now)
    {
        Run::RideState::Rider& rider = run.Ride.Riders[member->GetGUID()];
        rider = {};
        rider.Case = what;
        rider.SinceMs = now;
        rider.PlanYd = yd;
        rider.SavesSec = BotPaceRules::RideSavesSec(yd, BotPaceOrders::FootSpeed(member), RideSpeed(), SummonSec(member));
        rider.X = member->GetPositionX();
        rider.Y = member->GetPositionY();
        // The form is taken on the run. No other form casts Travel Form: the client leaves it first.
        if (TakesTravelForm(member))
        {
            if (member->GetSpellHistory()->HasGlobalCooldown(sSpellMgr->AssertSpellInfo(SPELL_TRAVEL_FORM, DIFFICULTY_NONE)))
            {
                CloseRide(run, member, rider, "global_cooldown", now, true);
                return;
            }
            bool refused = false;
            if (!BotPaceOrders::TakeTravelForm(member, &refused))
            {
                CloseRide(run, member, rider, refused ? "refused" : "other_form", now, true);
                return;
            }
            rider.Open = true;
            return;
        }
        BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI());
        if (!ai || !ai->ClaimMove(MoveOwner::Ride, "BotPaceOrders", now + SUMMON_BOUND_MS))
        {
            rider.EndMs = now ? now : 1;
            return;
        }
        member->GetMotionMaster()->MoveIdle();
        member->StopMoving();
        // The client leaves a form that carries no rider before it summons the mount.
        if (member->IsInDisallowedMountForm())
            member->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        std::string summary;
        if (!sBotTravelMgr->TryStartMount(member, yd, summary))
        {
            CloseRide(run, member, rider, summary.empty() ? "refused" : summary.c_str(), now, true);
            return;
        }
        rider.Open = true;
        if (member->GetGUID() == run.Tank)
            run.Walk.GuideMoveTarget = nullptr;
    }

    /// The riders of the run and the members whose way is worth a mount.
    void PlanRides(BotInstanceController& controller, InstanceMap* map, Run& run, uint32 now)
    {
        Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        std::vector<Player*> members;
        for (auto it = run.Ride.Riders.begin(); it != run.Ride.Riders.end();)
        {
            Player* const rider = ObjectAccessor::GetPlayer(map, it->first);
            it = rider && rider->IsAlive() ? std::next(it) : run.Ride.Riders.erase(it);
        }
        Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
        if (!group)
            return;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive()
                && !member->IsBeingTeleported())
                members.push_back(member);
        auto const fightYd = [&](Player const* member)
        {
            float nearest = -1.0f;
            for (Player const* const other : members)
                if (other != member && other->IsInCombat())
                    if (float const yd = member->GetExactDist2d(other); nearest < 0.0f || yd < nearest)
                        nearest = yd;
            return nearest;
        };

        for (Player* const member : members)
        {
            auto const found = run.Ride.Riders.find(member->GetGUID());
            if (found == run.Ride.Riders.end() || !found->second.Open)
                continue;
            Run::RideState::Rider& rider = found->second;
            bool const mounted = Mounted(member);
            if (!mounted && !rider.Mounted)
            {
                // The summon runs, or it was broken off.
                if (!member->IsInCombat() && member->HasUnitState(UNIT_STATE_CASTING) && getMSTimeDiff(rider.SinceMs, now) < SUMMON_BOUND_MS)
                    continue;
                CloseRide(run, member, rider, member->IsInCombat() ? "struck" : "summon_broken", now, !member->IsInCombat());
                continue;
            }
            if (!mounted)
            {
                CloseRide(run, member, rider, "on_foot", now);
                continue;
            }
            if (!rider.Mounted)
            {
                rider.Mounted = true;
                if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
                    ai->ReleaseMove(MoveOwner::Ride);
            }
            float const stepYd = member->GetExactDist2d(rider.X, rider.Y);
            rider.RodeYd += stepYd;
            rider.X = member->GetPositionX();
            rider.Y = member->GetPositionY();
            if (member->isMoving())
                rider.StandMs = 0;
            else if (!rider.StandMs)
                rider.StandMs = now ? now : 1;

            std::optional<WayLeft> const way = WayOf(controller, run, tank, member, true);
            BotPaceRules::Rider view;
            view.Struck = member->IsInCombat();
            view.Rests = sBotQuestMgr->IsResting(member);
            view.Route = way && way->Route;
            view.LeftYd = !way || (rider.CutYd > 0.0f && rider.RodeYd >= rider.CutYd) ? 0.0f : way->LeftYd;
            view.FightYd = fightYd(member);
            view.RodeYd = rider.RodeYd;
            view.StandsMs = rider.StandMs ? getMSTimeDiff(rider.StandMs, now) : 0;
            view.PackNear = AnyThreatNear(member, 60.0f, RIDE_THREAT_YD, [&](BotDungeonRoute::Threat const& threat)
                { return member->GetExactDist2d(threat.X, threat.Y) <= threat.Radius; });
            if (BotPaceRules::RideEnd const end = BotPaceRules::EndOf(view); end != BotPaceRules::RideEnd::Rides)
            {
                LeaveRide(member);
                CloseRide(run, member, rider, BotPaceRules::RideEndName(end), now);
            }
        }

        auto const asked = [&](Player const* member)
        {
            auto const found = run.Ride.Riders.find(member->GetGUID());
            return found == run.Ride.Riders.end() || (!found->second.Open && getMSTimeDiff(found->second.EndMs, now) >= RIDE_RETRY_MS);
        };
        // Whether it rides off with the tank: a refusal of its own way does not keep it from that.
        auto const joins = [&](Player const* member)
        {
            auto const found = run.Ride.Riders.find(member->GetGUID());
            return asked(member) || (!found->second.Open && *found->second.Refused);
        };
        for (Player* const member : members)
        {
            if (!member->isMoving() || member->IsInCombat() || !asked(member))
                continue;
            std::optional<WayLeft> const left = WayOf(controller, run, tank, member, false);
            if (!left)
                continue;
            BotPaceRules::RideWay way;
            way.LeftYd = left->LeftYd;
            // A fight on the way ends the ride before it.
            if (float const yd = fightYd(member); yd >= 0.0f)
                way.LeftYd = std::min(way.LeftYd, left->Route ? way.LeftYd : yd - BotPaceRules::FOOT_FIGHT_YD);
            way.RunYdS = BotPaceOrders::FootSpeed(member);
            way.RideYdS = RideSpeed();
            way.CastSec = SummonSec(member);
            way.Together = member == tank && !left->Route && !left->Alone;
            way.Mountable = CanMount(member);
            if (BotPaceRules::RideSavesSec(way.LeftYd, way.RunYdS, way.RideYdS, way.CastSec) < BotPaceRules::RIDE_MIN_SAVE_SEC)
                continue;
            if (!left->Route)
                way.LeftYd = std::min(way.LeftYd, RideableYd(member, *left));
            Player const* lags = nullptr;       // the first member that keeps the tank from its ride
            Player* drinker = nullptr;          // the healer that keeps its drink and rides after them
            if (way.Together)
            {
                way.PartyRides = true;
                for (Player* const other : members)
                    // A healer that stays behind to drink rides after them by itself.
                    if (other != tank && !BotGateOrders::OnErrand(controller, run, other) && !BotBoonOrders::OnErrand(controller, run, other)
                        && !BotPrepOrders::RestsBehind(controller, run, other))
                    {
                        way.FarthestYd = std::max(way.FarthestYd, other->GetExactDist2d(tank));
                        if (!drinker && Gathers(run) && BotPrepOrders::MayStayToDrink(run, other))
                        {
                            drinker = other;
                            continue;
                        }
                        if (Mounted(other))
                            continue;
                        // A damage dealer that casts now rides after the others; the healer rides with the tank.
                        bool const heals = sBotRotationMgr->IsPartyHealer(other);
                        char const* const refused = MountRefused(other);
                        char const* const why = *refused || !heals ? refused : !CanMount(other) ? "casts" : !joins(other) ? "asked" : "";
                        if (*why && !lags)
                        {
                            lags = other;
                            way.Lags = why;
                        }
                        way.PartyRides = way.PartyRides && !*why;
                    }
                BotPaceRules::Walk walk;
                walk.Tank = true;
                walk.Gathers = Gathers(run);
                walk.LeftYd = way.LeftYd;
                walk.FarthestYd = way.FarthestYd;
                walk.SpedUp = BotPaceOrders::EffectRate(member) >= BotPaceRules::SPED_UP_RATE;
                walk.TankBeside = true;
                walk.Others = walk.Beside = uint32(members.size()) - 1;
                walk.FightMs = uint32(way.LeftYd / PACE_YD_S * 1000.0f);
                walk.BossMs = walk.FightMs;
                // The walk's other means: the tank's own speed ability, and one member's for the whole party.
                uint32 ready = EachAbility(member, walk, map, [](Row const& row) { return !row.Ability.Jump && !row.Ability.Group; }) ? 1 : 0;
                if (std::any_of(members.begin(), members.end(), [&](Player* other)
                    {
                        walk.Tank = other == tank;
                        walk.Gathers = walk.Tank && Gathers(run);
                        return EachAbility(other, walk, map, [](Row const& row) { return row.Ability.Group; });
                    }))
                    ++ready;
                way.AbilitySec = BotPaceRules::AbilitiesSaveSec(ready, way.LeftYd);
            }
            BotPaceRules::Ride ride = BotPaceRules::DecideRide(way);
            // A way that leads up to a waiting creature is ridden as far as it wakes none.
            WayLeft ridden = *left;
            ridden.LeftYd = way.LeftYd;
            while (ride == BotPaceRules::Ride::Yes && WayWakes(member, ridden))
            {
                ridden.LeftYd -= RIDE_CUT_YD;
                way.Wakes = BotPaceRules::RideSavesSec(ridden.LeftYd, way.RunYdS, way.RideYdS, way.CastSec) < BotPaceRules::RIDE_MIN_SAVE_SEC + way.AbilitySec;
                ride = BotPaceRules::DecideRide(way);
            }
            if (ride == BotPaceRules::Ride::Yes && drinker && !BotPrepOrders::StayToDrink(controller, tank, run, drinker, now))
            {
                ride = BotPaceRules::Ride::PartyLags;
                lags = drinker;
                way.Lags = "rests";
            }
            if (ride != BotPaceRules::Ride::Yes)
            {
                RefuseRide(run, member, *left, way, ride, lags, now);
                continue;
            }
            bool const cut = ridden.LeftYd < way.LeftYd;
            way.LeftYd = ridden.LeftYd;
            StartRide(run, member, left->Case, way.LeftYd, now);
            if (Run::RideState::Rider& rider = run.Ride.Riders[member->GetGUID()]; cut && rider.Open)
                rider.CutYd = way.LeftYd;
            if (way.Together && BotPaceOrders::Rides(tank))
                for (Player* const other : members)
                    if (other != tank && CanMount(other) && joins(other) && !BotGateOrders::OnErrand(controller, run, other)
                        && !BotBoonOrders::OnErrand(controller, run, other) && !BotPrepOrders::RestsBehind(controller, run, other))
                        StartRide(run, other, "party", way.LeftYd, now);
        }
    }
}

void BotPaceOrders::Load()
{
    Rows.clear();
    uint32 rows = 0, refused = 0;
    if (QueryResult result = CharacterDatabase.Query("SELECT spec_id, spell, min_yd, kept_for, need_s, charges_kept FROM bot_walk_pace ORDER BY spec_id, ordinal"))
    {
        do
        {
            Field* const fields = result->Fetch();
            Row row;
            row.Spell = fields[1].GetUInt32();
            if (!BotAI::PaceAbilityKind(row.Spell, row.Ability.Jump, row.Ability.Group))
            {
                TC_LOG_ERROR("sql.sql", "Table `bot_walk_pace` names spell {} (spec {}), which is no movement ability of the bots", row.Spell, fields[0].GetUInt32());
                ++refused;
                continue;
            }
            row.Ability.MinYd = fields[2].GetFloat();
            std::string const kept = fields[3].GetString();
            row.Ability.For = kept == "boss" ? BotPaceRules::Kept::Boss : kept == "fight" ? BotPaceRules::Kept::Fight : BotPaceRules::Kept::None;
            row.Ability.NeedMs = fields[4].GetUInt32() * 1000;
            row.Ability.ChargesKept = fields[5].GetInt32();
            Rows[fields[0].GetUInt32()].push_back(row);
            ++rows;
        } while (result->NextRow());
    }
    BotEvent("Debug", "startup", "walk_pace_load").By("framework").UInt("rows", rows).UInt("refused", refused).Emit();
    TC_LOG_INFO("server.loading", ">> Loaded {} bot walk abilities ({} refused)", rows, refused);
}

void BotPaceOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const runPtr = controller.FindRun(groupGuid);
        if (!runPtr || map->GetId() != runPtr->MapId)
            continue;
        Run& run = *runPtr;
        PlanRides(controller, map, run, now);
        if (Rows.empty())
            continue;
        Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        Group* const group = tank ? tank->GetGroup() : nullptr;
        if (!group || !tank->IsAlive() || !tank->isMoving() || !run.PullRoute.KeyLevel || !run.Guided || run.Wipe || run.Ending || run.Entry
            || run.Recovery.Active || !run.Pull.Leftover.empty() || BotCrossOrders::IsCrossing(tank) || BotShelterOrders::PartySeeks(tank))
            continue;
        float const tankLeft = SplineLeftYd(tank);
        if (tankLeft <= 0.0f)
            continue;

        std::vector<Player*> members;
        float farthest = 0.0f;
        bool fights = false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive())
            {
                members.push_back(member);
                // A member away to use an object comes back by itself: the walk does not wait for it.
                if (!BotGateOrders::OnErrand(controller, run, member) && !BotBoonOrders::OnErrand(controller, run, member)
                    && !BotPrepOrders::RestsBehind(controller, run, member))
                    farthest = std::max(farthest, member->GetExactDist2d(tank));
                fights = fights || member->IsInCombat();
            }
        if (fights)
            continue;

        std::size_t before = 0;
        if (BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run); route && run.Guide)
        {
            std::vector<std::vector<Creature*>> creatures;
            before = BotPullerOrders::PendingRoutePulls(controller, tank, run, *route, creatures).size();
        }
        G3D::Vector3 const end = tank->movespline->FinalDestination();
        bool const gathers = Gathers(run);
        float const outYd = gathers ? WalkOutYd(tank, run) : 0.0f;
        for (Player* const member : members)
        {
            if (Rides(member) || !member->IsStandState() || (member == tank && gathers && outYd <= 0.0f) || (member != tank && !member->isMoving()))
                continue;
            BotPaceRules::Walk walk;
            walk.Tank = member == tank;
            walk.Gathers = walk.Tank && gathers;
            walk.LeftYd = walk.Gathers ? outYd : tankLeft + (walk.Tank ? 0.0f : member->GetExactDist2d(tank));
            walk.SpedUp = walk.Tank && BotPaceOrders::EffectRate(member) >= BotPaceRules::SPED_UP_RATE;
            walk.FarthestYd = farthest;
            walk.TankBeside = member->GetExactDist2d(tank) <= GROUP_SPEED_YD;
            walk.Others = uint32(members.size()) - 1;
            for (Player const* const other : members)
                walk.Beside += other != member && member->GetExactDist2d(other) <= GROUP_SPEED_YD ? 1 : 0;
            walk.FightMs = uint32(tankLeft / PACE_YD_S * 1000.0f);
            walk.BossMs = walk.FightMs + uint32(before) * PULL_MS;
            EachAbility(member, walk, map, [&](Row const& row)
            {
                // The others dash up to the tank, never past it.
                bool const toTank = row.Ability.Jump && !walk.Tank;
                float const x = toTank ? tank->GetPositionX() : end.x;
                float const y = toTank ? tank->GetPositionY() : end.y;
                float const z = toTank ? tank->GetPositionZ() : end.z;
                if ((row.Ability.Jump && JumpWakes(member, x, y)) || !BotAI::UsePaceAbility(member, row.Spell, x, y, z))
                    return false;
                // The dash ended the walk's move: the puller's next tick gives it again from where it landed.
                if (walk.Tank && row.Ability.Jump)
                    run.Walk.GuideMoveTarget = nullptr;
                return true;
            });
        }
    }
}

bool BotPaceOrders::Rides(Player const* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->GetMap()->IsDungeon() || (!Mounted(bot) && !bot->HasUnitState(UNIT_STATE_CASTING)))
        return false;
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run)
        return false;
    auto const rider = run->Ride.Riders.find(bot->GetGUID());
    return rider != run->Ride.Riders.end() && rider->second.Open;
}

float BotPaceOrders::CatchUpSec(Player* member, float yards)
{
    bool const rides = !member->IsInCombat() && MountableAt(member->GetMap(), member->GetPhaseShift(), member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());
    float const runYdS = std::max(1.0f, FootSpeed(member));
    float const saves = rides ? BotPaceRules::RideSavesSec(yards, runYdS, RideSpeed(), SummonSec(member)) : 0.0f;
    return yards / runYdS - (saves >= BotPaceRules::RIDE_MIN_SAVE_SEC ? saves : 0.0f);
}

bool BotPaceOrders::TakeTravelForm(Player* member, bool* refused)
{
    if (!TakesTravelForm(member))
        return false;
    SpellInfo const* const info = sSpellMgr->AssertSpellInfo(SPELL_TRAVEL_FORM, DIFFICULTY_NONE);
    if (member->GetSpellHistory()->HasGlobalCooldown(info))
        return false;
    if (info->CheckShapeshift(member->GetShapeshiftForm()) != SPELL_CAST_OK)
        member->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
    // Left without its form the spell's own aura would only be renewed.
    member->RemoveAura(SPELL_TRAVEL_FORM);
    SpellCastResult const result = member->CastSpell(member, SPELL_TRAVEL_FORM);
    if (refused)
        *refused = result != SPELL_CAST_OK;
    return InTravelForm(member);
}

float BotPaceOrders::FootSpeed(Player const* bot)
{
    return Mounted(bot) ? baseMoveSpeed[MOVE_RUN] : bot->GetSpeed(MOVE_RUN);
}

float BotPaceOrders::EffectRate(Player const* bot)
{
    float const rate = bot->GetSpeedRate(MOVE_RUN);
    return bot->IsMounted() ? rate : rate - bot->GetRatingBonusValue(CR_SPEED) / 100.0f;
}

float BotPaceOrders::SteadySpeed(Player const* bot)
{
    return playerBaseMoveSpeed[MOVE_RUN] * (1.0f + bot->GetRatingBonusValue(CR_SPEED) / 100.0f);
}

float BotPaceOrders::SpeedOver(Player const* member, uint32 ms)
{
    float const now = member->GetSpeed(MOVE_RUN);
    // Of the auras of this type only the strongest counts.
    SpellEffectValue strongest = 0, lasting = 0;
    uint32 endsMs = 0;
    for (AuraEffect const* const effect : member->GetAuraEffectsByType(SPELL_AURA_MOD_INCREASE_SPEED))
    {
        int32 const leftMs = effect->GetBase()->GetDuration();
        if (leftMs < 0 || uint32(leftMs) >= ms)
            lasting = std::max(lasting, effect->GetAmount());
        else
            endsMs = std::max(endsMs, uint32(leftMs));
        strongest = std::max(strongest, effect->GetAmount());
    }
    if (!ms || strongest <= lasting)
        return now;
    float const after = now * float((100.0 + lasting) / (100.0 + strongest));
    return (now * float(endsMs) + after * float(ms - endsMs)) / float(ms);
}

float BotPaceOrders::FootYd(Player* member, float yards)
{
    return BotPaceRules::FootYd(CanMount(member), yards, std::max(1.0f, FootSpeed(member)), RideSpeed());
}

float BotPaceOrders::WayBackSec(Run& run, Player const* member, std::size_t from, std::size_t to, float yards)
{
    std::vector<BotRecoveryRules::Point> const& route = run.Recovery.Route;
    std::vector<bool> const& rides = RouteRides(run, member);
    // The longest stretch a mount carries the member along: one summon.
    float longest = 0.0f, stretch = 0.0f;
    if (from < route.size() && to < route.size())
        while (from != to)
        {
            std::size_t const next = BotRecoveryRules::RouteStep(from, to);
            bool const ridden = rides[from] && rides[next] && !BotRecoveryRules::RouteHop(route, from, next);
            stretch = ridden ? stretch + BotRecoveryRules::Dist(route[from], route[next][0], route[next][1], route[next][2]) : 0.0f;
            longest = std::max(longest, stretch);
            from = next;
        }
    return BotPaceRules::WayBackSec(yards, longest, std::max(1.0f, FootSpeed(member)), RideSpeed());
}
