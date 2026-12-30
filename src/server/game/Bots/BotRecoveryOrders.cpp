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

#include "BotCompletionOrders.h"
#include "BotRecoveryOrders.h"
#include "BotGroupMembers.h"
#include "BotAfterTankOrders.h"
#include "BotAI.h"
#include "BotCarryOrders.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotGroupEvent.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotNavLinks.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPassageOrders.h"
#include "BotPatrolOrders.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullerOrders.h"
#include "BotRaidBuffs.h"
#include "BotRecoveryRules.h"
#include "BotResourcePlanner.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "BotWayOrders.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WaypointManager.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::RecoveryStep;
    using BotRecoveryRules::DeathCall;
    using Run = BotInstanceController::Run;

    constexpr float RAISE_HEIGHT_YD = 40.0f;        // the range of a resurrection
    // The cleared route: a point every ROUTE_STEP_YD of the leader's walk, at most ROUTE_CAP points (a whole dungeon at
    // the step).
    constexpr float ROUTE_STEP_YD = 6.0f;
    constexpr std::size_t ROUTE_CAP = 4000;
    // A wipe re-forms this much walked route before the wiped pull.
    constexpr float WIPE_SAFE_BACK_YD = 30.0f;
    // A run-back waypoint is reached within this; a member further than RUN_BACK_FAR_YD from the regroup point after its
    // death runs back along the route, a nearer one walks straight to the point.
    constexpr float RUN_BACK_ARRIVE_YD = 5.0f;
    constexpr float RUN_BACK_FAR_YD = 40.0f;
    // A nav link on the way back counts as this much walking (its cast and the landing).
    constexpr float RUN_BACK_HOP_YD = 35.0f;
    // A run-back walks to the route point this many points past its waypoint.
    constexpr std::size_t RUN_BACK_LOOKAHEAD = 4;
    // A member that goes back before a patrol goes to the first route point behind it this far off.
    constexpr float RUN_BACK_STEP_YD = 12.0f;
    // A run-back that gets no nearer its waypoint for RUN_BACK_STALL_MS takes the next one; one that stalls at the regroup
    // point's own waypoint for RUN_BACK_STUCK_MS is put on the point (the member cannot walk there).
    constexpr uint32 RUN_BACK_STALL_MS = 6000;
    constexpr uint32 RUN_BACK_STUCK_MS = 20000;
    // A running walk is re-issued this often (a point move that ended short of its target).
    constexpr uint32 WALK_REISSUE_MS = 6000;
    // A member that stands before creatures nobody has pulled tests its walk again this often.
    constexpr uint32 SHUT_TEST_MS = 1000;
    // The reach of the creatures nobody has pulled is read again this often while a member is down.
    constexpr uint32 STANDING_READ_MS = 2000;
    // The regroup holds a member within this of the point.
    constexpr float REGROUP_HOLD_YD = 4.0f;
    // A recovery that has not resumed after this ends as if it had (the party is not held for good).
    constexpr uint32 RECOVERY_BOUND_MS = 240000;
    // A closed recovery order stays on the board this long.
    constexpr uint32 KEEP_MS = 60000;

    // A combat reference to a creature farther than this that does not attack the member is no fight of the recovery's.
    constexpr float FIGHT_REACH_YD = 50.0f;
    /// The regroup point and the route before it stay this far outside each wiped creature's aggro radius round its home
    /// and the spot it stood at the wipe's call.
    constexpr float WIPE_CLEAR_MARGIN_YD = 10.0f;
    /// A route point this far above or below a creature's spot is on another floor.
    constexpr float WIPE_CLEAR_FLOOR_YD = 12.0f;
    /// The living hostile creatures whose home is this near the wipe are kept clear of too.
    constexpr float WIPE_NEARBY_YD = 80.0f;

    /// Whether \a member fights: in combat with an attacker (`AttackerFights`), or with a living creature within `FIGHT_REACH_YD`. A summon
    /// that engages every player in its radius and never moves (Den of Nalorakk's Starvation Effigy, 180 s) keeps a member
    /// that left it far behind in combat with nothing to fight.
    bool Fights(Player* member)
    {
        if (!member->IsInCombat())
            return false;
        for (Unit const* const attacker : member->getAttackers())
            if (attacker && BotRecoveryRules::AttackerFights(member->GetDistance(attacker), attacker->isMoving(), FIGHT_REACH_YD))
                return true;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
            if (Unit* const other = reference->GetOther(member); other && other->IsAlive() && member->IsWithinDistInMap(other, FIGHT_REACH_YD))
                return true;
        return false;
    }

    /// A fight in which no health changes for this long is none: the member and what holds it in combat do not reach each other.
    constexpr uint32 FIGHT_QUIET_MS = 15000;

    /// Whether \a member fights and its fight is not a quiet one (`RecoveryState::Fights`).
    bool Fights(Player* member, Run const& run)
    {
        auto const fight = run.Recovery.Fights.find(member->GetGUID());
        return (fight == run.Recovery.Fights.end() || !fight->second.Quiet) && Fights(member);
    }

    BotEvent RecoveryRow(char const* type, Player const* actor, Run const& run);

    /// Follows the health of \a member and of the creatures it fights.
    void WatchFight(Run& run, Player* member, uint32 now)
    {
        if (!Fights(member))
        {
            run.Recovery.Fights.erase(member->GetGUID());
            return;
        }
        uint64 seen = member->GetHealth();
        Unit const* holder = nullptr;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        {
            Unit const* const other = reference->GetOther(member);
            if (!other || !other->IsAlive() || (other->GetVictim() != member && !member->IsWithinDistInMap(other, FIGHT_REACH_YD)))
                continue;
            seen += other->GetHealth() * 7 + 1;
            holder = other;
        }
        Run::RecoveryState::Fight& fight = run.Recovery.Fights[member->GetGUID()];
        if (!fight.SinceMs || seen != fight.Health)
        {
            fight.Health = seen;
            fight.SinceMs = now ? now : 1;
            fight.Quiet = false;
        }
        else if (!fight.Quiet && getMSTimeDiff(fight.SinceMs, now) >= FIGHT_QUIET_MS)
        {
            fight.Quiet = true;
            RecoveryRow("quiet_fight", member, run).Str("holder", holder ? holder->GetName() : std::string())
                .UInt("holder_entry", holder ? holder->GetEntry() : 0).Real("holder_x", holder ? holder->GetPositionX() : 0.0f)
                .Real("holder_y", holder ? holder->GetPositionY() : 0.0f)
                .Real("holder_yd", holder ? member->GetExactDist2d(holder) : -1.0f).Emit();
        }
    }

    bool EncounterInProgress(Player const* member)
    {
        InstanceScript const* const script = member->GetInstanceScript();
        return script && script->IsEncounterInProgress();
    }

    /// The route point where a released member of \a member's party stands up.
    std::size_t ReleaseIndex(Run const& run, Player const* member)
    {
        std::vector<BotRecoveryRules::Point> const& route = run.Recovery.Route;
        Optional<TeleportLocation> const at = member->GetDungeonEntrance();
        if (!at || route.empty())
            return 0;
        return BotRecoveryRules::NearestIndex(route, at->Location.GetPositionX(), at->Location.GetPositionY(), at->Location.GetPositionZ());
    }

    /// Reads the creatures that stand unpulled on \a corpse's map into \a rec with the berth the way lane gives them, a patrol left out: it walks on.
    void ReadStanding(Run::RecoveryState& rec, Player* corpse, uint32 now)
    {
        if (rec.StandingMs && getMSTimeDiff(rec.StandingMs, now) < STANDING_READ_MS)
            return;
        rec.StandingMs = now ? now : 1;
        rec.Standing.clear();
        for (auto const& [spawnId, creature] : corpse->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature->IsAlive() && !creature->IsInCombat() && !creature->IsInEvadeMode() && !creature->IsCritter() && !creature->IsCivilian()
                && creature->HasReactState(REACT_AGGRESSIVE) && creature->IsHostileTo(corpse) && !BotDungeonDetail::PatrolPathOf(creature))
                rec.Standing.push_back({ { creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ() }, BotDungeonDetail::AggroRadius(creature, corpse)
                    + BotWayRules::MARGIN_YD + BotCorridorRules::UNPLANNED_MARGIN_YD });
    }

    /// Whether a nav link joins the route's points \a near and \a far.
    bool LinkJoins(uint32 mapId, BotRecoveryRules::Point const& near, BotRecoveryRules::Point const& far)
    {
        std::vector<BotRecoveryRules::LinkEnds> ends;
        for (BotNavLinks::Link const& link : *BotNavLinks::Of(mapId))
            ends.push_back({ { link.Ax, link.Ay, link.Az }, { link.Bx, link.By, link.Bz }, link.Radius, link.Bidirectional });
        return BotRecoveryRules::LinkJoins(ends, near, far);
    }

    bool LivingMemberNear(Group* group, Creature const* creature)
    {
        if (!group)
            return false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive()
                && member->IsWithinDistInMap(creature, FIGHT_REACH_YD))
                return true;
        return false;
    }

    /// \a creature of a wiped fight as the wipe's waits see it; \a playerYd: the distance of the player nearest to it.
    BotRecoveryRules::WipedCreature StateOf(Creature const* creature, Group* group, float& playerYd, bool released = false)
    {
        playerYd = -1.0f;
        for (MapReference const& reference : creature->GetMap()->GetPlayers())
            if (Player const* const player = reference.GetSource(); player && player->IsInWorld())
                if (float const yd = player->GetExactDist2d(creature); playerYd < 0.0f || yd < playerYd)
                    playerYd = yd;
        BotRecoveryRules::WipedCreature state;
        state.Alive = creature->IsAlive();
        state.InCombat = creature->IsInCombat();
        state.Evading = creature->IsInEvadeMode();
        state.Moving = creature->isMoving();
        state.MemberNear = LivingMemberNear(group, creature);
        state.Updated = BotRecoveryRules::MapUpdates(playerYd, BotRecoveryRules::HoldRangeYd(creature->GetMap()->GetVisibilityRange(), released));
        return state;
    }

    /// The creature nearest the party's revival point that endangers a member standing up there (`ThreatensRevival`), or null.
    Creature const* RevivalThreat(Run const& run, Player* voice, float& yards)
    {
        Optional<TeleportLocation> const at = voice->GetDungeonEntrance();
        if (!at || at->Location.GetMapId() != voice->GetMapId())
            return nullptr;
        Creature const* nearest = nullptr;
        auto const consider = [&](Creature const* creature)
        {
            if (!creature || !creature->IsAlive() || creature->IsCritter() || !creature->IsHostileTo(voice))
                return;
            float const yd = creature->GetExactDist(at->Location);
            if (nearest && yd >= yards)
                return;
            float playerYd = -1.0f;
            BotRecoveryRules::WipedCreature const state = StateOf(creature, voice->GetGroup(), playerYd);
            float const aggroYd = creature->HasReactState(REACT_AGGRESSIVE) ? creature->GetAttackDistance(voice) : 0.0f;
            if (!BotRecoveryRules::ThreatensRevival(state, yd, aggroYd))
                return;
            nearest = creature;
            yards = yd;
        };
        for (auto const& [spawnId, creature] : voice->GetMap()->GetCreatureBySpawnIdStore())
            consider(creature);
        for (ObjectGuid const& guid : run.Recovery.WipedPack)
            consider(ObjectAccessor::GetCreature(*voice, guid));
        return nearest;
    }

    BotEvent RecoveryRow(char const* type, Player const* actor, Run const& run)
    {
        BotEvent ev("Group", "recovery", type);
        ev.Bot(actor).By("framework");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        return ev;
    }

    /// The open recovery order of \a bot, or null.
    Order* OpenOf(BotOrder::Board& board, ObjectGuid bot)
    {
        for (Order const& order : std::as_const(board).Of(OrderKind::Recovery))
            if (order.Bot == bot && BotOrder::IsOpen(order.State))
                return board.Find(order.Id);
        return nullptr;
    }

    /// Issues \a bot a recovery order of \a step, closing an open one of another step first; returns the open order.
    Order& Give(BotOrder::Board& board, Player* bot, Run const& run, RecoveryStep step, uint32 now)
    {
        if (Order* const open = OpenOf(board, bot->GetGUID()))
        {
            if (open->Recovery.Step == step)
                return *open;
            board.SetState(*open, OrderState::Landed, Reason::None, now);
        }
        Order order;
        order.Kind = OrderKind::Recovery;
        order.Bot = bot->GetGUID();
        order.BotName = bot->GetName();
        order.Party = run.Group;
        order.Recovery.Step = step;
        order.Recovery.Wipe = run.Recovery.Wipe;
        order.Recovery.X = run.Recovery.X;
        order.Recovery.Y = run.Recovery.Y;
        order.Recovery.Z = run.Recovery.Z;
        order.Recovery.RouteGoal = run.Recovery.RouteGoal;
        order.Recovery.RouteSize = uint32(run.Recovery.Route.size());
        return board.Issue(std::move(order), now);
    }

    bool HealerOf(Player* member)
    {
        return sBotRotationMgr->IsPartyHealer(member);
    }

    float ManaPct(Player* member)
    {
        return member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f;
    }

    /// Sets the regroup point to route point \a index (or to the run's entrance when the route is empty).
    void PointAtRoute(Run& run, std::size_t index)
    {
        std::vector<BotRecoveryRules::Point> const& route = run.Recovery.Route;
        run.Recovery.HasPoint = true;
        if (route.empty())
        {
            run.Recovery.X = run.EntranceX;
            run.Recovery.Y = run.EntranceY;
            run.Recovery.Z = run.EntranceZ;
            run.Recovery.RouteGoal = 0;
            return;
        }
        index = std::min(index, route.size() - 1);
        run.Recovery.X = route[index][0];
        run.Recovery.Y = route[index][1];
        run.Recovery.Z = route[index][2];
        run.Recovery.RouteGoal = uint32(index);
    }

    /// A member this near the regroup point counts as regrouped.
    float RegroupYd()
    {
        return std::max(REGROUP_HOLD_YD * 2.0f, sBotConfig->Dungeon.WipeRegroupRadius);
    }

    /// Whether \a bot, near enough to count as regrouped, has a lasting ground area on the rest of its way to the point: it would
    /// walk in and out of it, and no cast of it would end.
    bool StopsAtGround(Player* bot, float x, float y, float z)
    {
        if (bot->GetExactDist(x, y, z) > RegroupYd())
            return false;
        std::vector<BotPullApproach::Threat> grounds;
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
            if (BotPullApproachOrders::StandGround(hazard))
            {
                float cx = 0.0f, cy = 0.0f;
                BotHazard::GetCentre(hazard, cx, cy);
                grounds.push_back({ cx, cy, hazard.Radius + bot->GetCombatReach() });
            }
        return BotPullApproach::EndsAtGround({ bot->GetPositionX(), bot->GetPositionY() }, { x, y }, grounds);
    }
}

bool BotRecoveryOrders::UpdateWipeLatch(Run& run, Player* voice, uint32 now)
{
    int32 const wipeDeaths = sBotConfig->Dungeon.WipeDeaths;
    if (wipeDeaths <= 0)
    {
        run.Wipe = false;
        run.WipeWatch.DeathTimes.clear();
        return false;
    }

    // The deaths inside the rolling window (`Bot.Dungeon.WipeWindowSeconds`, `NoteDeath`).
    int32 const wipeWindowSeconds = sBotConfig->Dungeon.WipeWindowSeconds;
    BotRecoveryRules::PruneDeaths(run.WipeWatch.DeathTimes, now, wipeWindowSeconds);
    uint32 const windowDeaths = wipeWindowSeconds > 0 ? uint32(run.WipeWatch.DeathTimes.size()) : 0;

    uint32 const members = run.WipeWatch.MembersOnMap;
    if (!run.Wipe)
    {
        bool const called = run.WipeWatch.Called && run.WipeWatch.DeadOnMap;
        run.WipeWatch.Called = false;
        if (!called && !BotRecoveryRules::Wiped(members, run.WipeWatch.DeadOnMap, windowDeaths, wipeDeaths))
            return false;
        bool const encounter = EncounterInProgress(voice);
        run.Wipe = true;
        run.WipeWatch.WipeSinceMs = now ? now : 1;
        ++run.WipeWatch.WipeRecoveries;
        RunRow("wipe", "wipe", voice, run.Group, run.InstanceId).Str("result", "detected").UInt("dead", run.WipeWatch.DeadOnMap)
            .Bool("called", called).UInt("members", members).UInt("window_deaths", windowDeaths).Int("window_s", wipeWindowSeconds)
            .Bool("encounter", encounter).UInt("wipe_n", run.WipeWatch.WipeRecoveries).Emit();
        BotPullerOrders::Announce(run, "Wipe", "release, run back and rebuff", 1, true);
    }

    // The bound: a wipe may not hold the run for ever. Past `Bot.Dungeon.WipeRecoverySeconds` in the wipe, or after
    // `Bot.Dungeon.WipeMaxRecoveries` wipes, the run ends through the finder's leave.
    int32 const recoverySeconds = std::max(0, sBotConfig->Dungeon.WipeRecoverySeconds);
    int32 const maxRecoveries = sBotConfig->Dungeon.WipeMaxRecoveries;
    BotRecoveryRules::WipeEnd const end = BotRecoveryRules::WipeEndOf(
        run.WipeWatch.WipeSinceMs ? getMSTimeDiff(run.WipeWatch.WipeSinceMs, now) : 0, run.WipeWatch.WipeRecoveries, recoverySeconds, maxRecoveries);
    if (end == BotRecoveryRules::WipeEnd::Recovers)
        return false;
    bool const outOfWipes = end == BotRecoveryRules::WipeEnd::OutOfWipes;

    Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
    if (!group)
        return false;
    std::vector<ObjectGuid> present;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMapId() == run.MapId)
            present.push_back(member->GetGUID());
    if (present.empty())
        return false;

    std::string const how = outOfWipes
        ? Trinity::StringFormat("{} wipe(s) of the run, over Bot.Dungeon.WipeMaxRecoveries = {}",
            run.WipeWatch.WipeRecoveries, uint32(std::max(0, maxRecoveries)))
        : Trinity::StringFormat("{:.0f} s in the wipe, past Bot.Dungeon.WipeRecoverySeconds = {}",
            getMSTimeDiff(run.WipeWatch.WipeSinceMs, now) / 1000.0f, recoverySeconds);
    std::string const why = Trinity::StringFormat(
        "the run stood down on its wipe policy: {} of {} member(s) are dead on map {} and {} - the run ends instead of regrouping again",
        run.WipeWatch.DeadOnMap, run.WipeWatch.MembersOnMap, run.MapId, how);
    ObjectGuid const groupGuid = run.Group;
    if (!run.End.EndWritten)
    {
        run.End.EndedBy = "wipe_policy";
        RunRow("wipe", "recover", voice, run.Group, run.InstanceId).Str("result", "stood_down").Str("why", why)
            .UInt("members", present.size()).UInt("wipe_n", run.WipeWatch.WipeRecoveries).Bool("out_of_wipes", outOfWipes).Emit();
        BotCompletionOrders::WriteRunEnd(run, why, voice);
    }
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
    return true;
}

namespace
{
    using BotGroupMembers::MembersOn;
}

bool BotRecoveryOrders::PlanRun(BotInstanceController& controller, InstanceMap* map, Run& run, uint32 now)
{
    Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
    if (!group || map->GetId() != run.MapId || run.Ending)
        return true;
    std::vector<Player*> const members = MembersOn(group, map);
    if (members.empty())
        return true;
    BotOrder::Board& board = controller.OrderBoard();
    Run::RecoveryState& rec = run.Recovery;

    std::vector<Player*> living;
    std::vector<Player*> dead;
    bool partyInCombat = false;
    for (Player* const member : members)
    {
        if (member->IsAlive())
        {
            living.push_back(member);
            if (rec.Active)
                WatchFight(run, member, now);
            partyInCombat = partyInCombat || Fights(member, run);
        }
        else
            dead.push_back(member);
    }
    Player* const voice = !living.empty() ? living.front() : members.front();
    Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);

    // The cleared route: the entrance first, then the tank's walk while it is alive and has not died in the current
    // recovery (its release and run-back are no new ground).
    if (rec.Route.empty() && run.EntranceMap == run.MapId)
        rec.Route.push_back({ run.EntranceX, run.EntranceY, run.EntranceZ });
    if (tank && tank->IsAlive() && !rec.DeadSinceMs.count(tank->GetGUID()))
        BotRecoveryRules::RouteAppend(rec.Route, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
            ROUTE_STEP_YD, ROUTE_CAP);

    if (UpdateWipeLatch(run, voice, now))
        return false;

    if (!rec.Active)
    {
        if (dead.empty() && !run.Wipe)
            return true;
        uint32 const recoveries = rec.Recoveries;
        rec = Run::RecoveryState{ std::move(rec.Route) };
        rec.Active = true;
        rec.SinceMs = now ? now : 1;
        rec.Recoveries = recoveries + 1;
        RecoveryRow("start", voice, run).UInt("dead", uint32(dead.size())).UInt("members", uint32(members.size()))
            .Bool("in_combat", partyInCombat).UInt("route_points", uint32(rec.Route.size())).Emit();
    }

    if (partyInCombat)
        rec.CombatEndMs = 0;
    else if (!rec.CombatEndMs)
    {
        rec.CombatEndMs = now ? now : 1;
        rec.AtTank = false;
    }

    // A wipe re-forms a stretch of route before the wiped pull, set once when the latch closes on it.
    if (run.Wipe && !rec.Wipe)
    {
        rec.Wipe = true;
        Player* const at = !dead.empty() ? dead.front() : voice;
        std::size_t const wiped = BotRecoveryRules::NearestIndex(rec.Route, at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        std::size_t const from = ReleaseIndex(run, at);
        std::size_t const safe = BotRecoveryRules::SafeIndexBefore(rec.Route, wiped, WIPE_SAFE_BACK_YD, from);
        // The wiped fight's creatures go home once nobody fights them: a chained gather drew them along the route, so
        // the regroup point is the last route point the walk from the release point reaches without crossing any of their
        // aggro radii round their homes (and where they stand now).
        rec.WipedPack.clear();
        auto const note = [&](Unit const* unit)
        {
            if (Creature const* const creature = unit ? unit->ToCreature() : nullptr; creature && creature->IsAlive()
                && std::find(rec.WipedPack.begin(), rec.WipedPack.end(), creature->GetGUID()) == rec.WipedPack.end())
                rec.WipedPack.push_back(creature->GetGUID());
        };
        for (std::vector<ObjectGuid> const* guids : { &run.Pack, &run.Chain.ChainOrder })
            for (ObjectGuid const& guid : *guids)
                note(ObjectAccessor::GetCreature(*voice, guid));
        for (Player* const member : living)
            for (Unit* const attacker : member->getAttackers())
                note(attacker);
        // The creatures the regroup point keeps clear of: the wiped fight's, and every living hostile one whose home is
        // within WIPE_NEARBY_YD of the wipe (a creature the gather dropped from its pack, a patrol), with each point of a
        // patrol's waypoint path as one of its spots. And the creatures a passage leads past, wherever the party died: it regroups before them and
        // goes past them as a party (`BotPassageOrders`).
        std::vector<Creature const*> clearOf;
        for (ObjectGuid const& guid : rec.WipedPack)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*voice, guid))
                clearOf.push_back(creature);
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
            if (creature && creature->IsAlive() && creature->IsHostileTo(voice) && !creature->IsCritter()
                && (creature->GetHomePosition().GetExactDist2d(at) <= WIPE_NEARBY_YD || BotPassageOrders::LeadsPast(run, creature))
                && std::find(clearOf.begin(), clearOf.end(), creature) == clearOf.end())
                clearOf.push_back(creature);
        std::vector<BotRecoveryRules::Danger> dangers;
        std::vector<uint32> dangerEntry;
        for (Creature const* const creature : clearOf)
        {
            float const reach = creature->GetAttackDistance(voice) + WIPE_CLEAR_MARGIN_YD;
            auto const add = [&](float x, float y, float z)
            {
                dangers.push_back({ { x, y, z }, reach });
                dangerEntry.push_back(creature->GetEntry());
            };
            Position const& home = creature->GetHomePosition();
            add(home.GetPositionX(), home.GetPositionY(), home.GetPositionZ());
            add(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
            if (uint32 const pathId = creature->GetWaypointPathId())
                if (WaypointPath const* const path = sWaypointMgr->GetPath(pathId))
                    for (WaypointNode const& node : path->Nodes)
                        add(node.X, node.Y, node.Z);
        }
        std::size_t blockedBy = 0;
        std::size_t const clearTo = BotRecoveryRules::ClearGoal(rec.Route, from, safe, dangers, WIPE_CLEAR_FLOOR_YD, blockedBy);
        uint32 const blocker = blockedBy < dangerEntry.size() ? dangerEntry[blockedBy] : 0;
        PointAtRoute(run, clearTo);
        RecoveryRow("point", voice, run).Str("why", "wipe").Real("x", rec.X).Real("y", rec.Y).Real("z", rec.Z)
            .UInt("route_goal", rec.RouteGoal).UInt("route_points", uint32(rec.Route.size())).UInt("safe_goal", uint32(safe))
            .UInt("route_from", uint32(from))
            .UInt("wiped_pack", uint32(rec.WipedPack.size())).UInt("home_blocker", blocker).Emit();
    }
    // A member's death re-forms at its corpse: a member that released runs back to it (to the fight, when the party still
    // fights there), and once the fight is over the carrier raises the dead there. With no corpse seen (a member raised in
    // the fight) the party re-forms on its tank.
    for (Player* const corpse : dead)
        if (!rec.DeathAt.count(corpse->GetGUID()) || !rec.DeadNow.count(corpse->GetGUID()))
            rec.DeathAt[corpse->GetGUID()] = { corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ() };
    // The point goes with the dead: a corpse raised or released gives it to the next one, and a member that died once more lies elsewhere.
    auto const movePoint = [&](Player* anchor, char const* why, std::array<float, 3> const& at)
    {
        std::tie(rec.X, rec.Y, rec.Z) = std::tie(at[0], at[1], at[2]);
        rec.HasPoint = true;
        rec.RouteGoal = uint32(BotRecoveryRules::NearestIndex(rec.Route, rec.X, rec.Y, rec.Z));
        for (Player* const member : living)
            if (Order* const order = OpenOf(board, member->GetGUID()); order && (order->Recovery.Step == RecoveryStep::RunBack || order->Recovery.Step == RecoveryStep::Regroup))
            {
                order->Recovery.X = rec.X;
                order->Recovery.Y = rec.Y;
                order->Recovery.Z = rec.Z;
                order->Recovery.RouteGoal = rec.RouteGoal;
                order->Recovery.BestMs = 0;
            }
        RecoveryRow("point", anchor, run).Str("why", why).Str("anchor", anchor->GetName()).Real("x", rec.X).Real("y", rec.Y).Real("z", rec.Z)
            .UInt("route_goal", rec.RouteGoal).UInt("route_points", uint32(rec.Route.size())).Emit();
    };
    if (!dead.empty() && !living.empty() && !rec.Wipe)
    {
        Player const* const from = tank && tank->IsAlive() ? tank : living.front();
        std::vector<float> yards;
        std::size_t at = dead.size();
        for (std::size_t i = 0; i < dead.size(); ++i)
        {
            yards.push_back(from->GetExactDist(dead[i]));
            if (rec.HasPoint && dead[i]->GetGUID() == rec.PointOf && rec.DeadNow.count(rec.PointOf))
                at = i;
        }
        if (at == dead.size())
        {
            Player* const corpse = dead[BotRecoveryRules::CorpseToRaise(yards, at)];
            rec.PointOf = corpse->GetGUID();
            movePoint(corpse, "corpse", rec.DeathAt[rec.PointOf]);
        }
    }
    if (!rec.HasPoint && !living.empty() && (!partyInCombat || !rec.DeathAt.empty()))
    {
        Player* anchor = nullptr;
        char const* why = "corpse";
        if (!rec.DeathAt.empty())
        {
            std::array<float, 3> const& at = rec.DeathAt.begin()->second;
            rec.X = at[0];
            rec.Y = at[1];
            rec.Z = at[2];
            anchor = ObjectAccessor::GetPlayer(map, rec.DeathAt.begin()->first);
        }
        else
        {
            why = "tank";
            anchor = tank && tank->IsAlive() ? tank : living.front();
            rec.X = anchor->GetPositionX();
            rec.Y = anchor->GetPositionY();
            rec.Z = anchor->GetPositionZ();
        }
        rec.HasPoint = true;
        rec.RouteGoal = uint32(BotRecoveryRules::NearestIndex(rec.Route, rec.X, rec.Y, rec.Z));
        RecoveryRow("point", anchor ? anchor : voice, run).Str("why", why).Str("anchor", anchor ? anchor->GetName() : std::string())
            .Real("x", rec.X).Real("y", rec.Y).Real("z", rec.Z).UInt("route_goal", rec.RouteGoal)
            .UInt("route_points", uint32(rec.Route.size())).Emit();
    }

    // Nobody is down any more: the party re-forms where its tank stands once the fight is over, and who still runs back comes there, in the fight too. The place
    // of the death may lie beside a pack that waits, and the party has gone on from it.
    if (!dead.empty())
        rec.AtTank = false;
    else if (rec.HasPoint && !rec.Wipe && tank && tank->IsAlive() && !rec.Released.count(tank->GetGUID())
        && BotRecoveryRules::PointsAtTank(rec.AtTank, partyInCombat, !rec.Released.empty(), tank->GetExactDist(rec.X, rec.Y, rec.Z)))
    {
        rec.AtTank = true;
        movePoint(tank, "tank", { tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ() });
    }

    // The dead: each corpse's call.
    InstanceScript* const script = map->GetInstanceScript();
    bool const encounter = script && script->IsEncounterInProgress();
    bool const keystone = script && script->IsKeystoneCombatResurrection();
    uint32 const charges = script ? script->GetCombatResurrectionCharges() : 0;
    float const reach = std::max(0.0f, sBotConfig->CorpseRecovery.RezReachYards);
    bool battleResReady = false;
    for (Player* const member : living)
    {
        uint32 const battleRes = sBotRotationMgr->BattleResSpellOf(member);
        if (!battleRes)
            continue;
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(battleRes, DIFFICULTY_NONE))
            if (member->GetSpellHistory()->IsReady(info) && !sBotRotationMgr->KeepsFormFromRaising(member))
                battleResReady = true;
    }
    // The party's last death, and each member's: one that stood up and died again counts anew.
    std::set<ObjectGuid> deadNow;
    for (Player* const corpse : dead)
        if (deadNow.insert(corpse->GetGUID()).second && !rec.DeadNow.count(corpse->GetGUID()))
        {
            rec.LastDeathMs = now ? now : 1;
            if (run.Wipe && rec.Released.count(corpse->GetGUID()))
                rec.DiedAgain.insert(corpse->GetGUID());
            rec.DeadSinceMs[corpse->GetGUID()] = rec.LastDeathMs;
        }
    rec.DeadNow = std::move(deadNow);
    float threatYd = 0.0f;
    Creature const* const threat = !dead.empty() && !encounter && (run.Wipe || living.empty()) ? RevivalThreat(run, voice, threatYd) : nullptr;
    for (Player* const corpse : dead)
    {
        uint32& since = rec.DeadSinceMs[corpse->GetGUID()];
        if (!since)
            since = now ? now : 1;
        rec.Released.erase(corpse->GetGUID());
        BotRecoveryRules::DeathView view;
        view.Wipe = BotRecoveryRules::CountsAsWipe(run.Wipe, rec.DiedAgain.count(corpse->GetGUID()) != 0, uint32(living.size()), uint32(dead.size()));
        view.AllDead = living.empty();
        view.Encounter = encounter;
        view.Keystone = keystone;
        view.Charges = charges;
        view.BattleResReady = battleResReady;
        view.PartyInCombat = partyInCombat;
        view.DeadMs = getMSTimeDiff(since, now);
        view.RevivalThreatened = threat != nullptr;
        view.LastDeathMs = rec.LastDeathMs ? getMSTimeDiff(rec.LastDeathMs, now) : 0;
        view.OutOfCombatMs = rec.CombatEndMs ? getMSTimeDiff(rec.CombatEndMs, now) : 0;
        Player* carrier = nullptr;
        for (Player* const member : living)
            if (sBotRotationMgr->ResurrectSpellOf(member) && member->GetExactDist2d(corpse) <= reach
                // A corpse below a ledge is out of the cast's range from every place above it.
                && std::fabs(member->GetPositionZ() - corpse->GetPositionZ()) <= RAISE_HEIGHT_YD
                && (!carrier || member->GetExactDist2d(corpse) < carrier->GetExactDist2d(corpse)))
                carrier = member;
        view.Carrier = carrier != nullptr;
        view.CarrierYd = carrier ? carrier->GetExactDist2d(corpse) : 0.0f;
        if (keystone && partyInCombat)
            if (float const yards = BotRecoveryRules::RouteYards(rec.Route, ReleaseIndex(run, corpse),
                BotRecoveryRules::NearestIndex(rec.Route, corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ()), RUN_BACK_HOP_YD); yards >= 0.0f)
                view.RunBackSec = BotPaceOrders::WayBackSec(run, corpse, ReleaseIndex(run, corpse),
                    BotRecoveryRules::NearestIndex(rec.Route, corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ()), yards);
        if (view.RunBackSec >= 0.0f)
        {
            ReadStanding(rec, corpse, now);
            view.WayShut = BotRecoveryRules::RouteShut(rec.Route, ReleaseIndex(run, corpse),
                BotRecoveryRules::NearestIndex(rec.Route, corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ()), rec.Standing, WIPE_CLEAR_FLOOR_YD);
        }
        // The battle resurrection plan's answer for this corpse (`BotBattleResRules::CallOf`), which needs its way back.
        BotBattleResPlan::State& raise = controller.BattleResLane().Own();
        raise.RunBackSec[corpse->GetGUID()] = view.WayShut ? -1.0f : view.RunBackSec;
        view.RaiserComes = std::any_of(raise.Approaches.begin(), raise.Approaches.end(), [corpse](auto const& entry)
            { return entry.second.Walks && entry.second.Target == corpse->GetGUID(); });
        for (Player* const member : living)
            if (Spell const* const spell = member->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                view.RaiserComes |= spell->m_targets.GetUnitTargetGUID() == corpse->GetGUID()
                    && (spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT) || spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT_WITH_AURA));
        for (Order const& cast : std::as_const(board).Of(OrderKind::BattleRes))
            view.RaiserComes |= BotOrder::IsOpen(cast.State) && cast.Target == corpse->GetGUID();
        if (auto const answer = raise.Calls.find(corpse->GetGUID()); answer != raise.Calls.end())
        {
            view.ChargeKept = answer->second == BotBattleResRules::Call::Keep || answer->second == BotBattleResRules::Call::Lost;
            float const left = BotAfterTankOrders::FightLeftSec(controller, run.Group);
            view.FightEnds = answer->second == BotBattleResRules::Call::Keep && left >= 0.0f && left < BotBattleResRules::FIGHT_ENDS_SEC;
        }
        DeathCall const call = BotRecoveryRules::DecideDeath(view);

        Order& order = Give(board, corpse, run, RecoveryStep::Dead, now);
        auto const last = rec.Call.find(corpse->GetGUID());
        if (last == rec.Call.end() || last->second != uint8(call))
        {
            rec.Call[corpse->GetGUID()] = uint8(call);
            order.Recovery.Call = uint8(call);
            order.Recovery.Detail = BotRecoveryRules::DeathCallName(call);
            RecoveryRow("call", corpse, run).Str("call", BotRecoveryRules::DeathCallName(call)).Bool("wipe", view.Wipe)
                .Bool("all_dead", view.AllDead).Bool("encounter", encounter).Bool("keystone", keystone).UInt("charges", charges)
                .Bool("battle_res_ready", battleResReady).Str("carrier", carrier ? carrier->GetName() : std::string())
                .Bool("charge_kept", view.ChargeKept).Bool("raiser_comes", view.RaiserComes).Bool("party_in_combat", partyInCombat).UInt("dead_ms", view.DeadMs).UInt("out_of_combat_ms", view.OutOfCombatMs)
                .Real("run_back_s", view.RunBackSec).Bool("way_shut", view.WayShut).Real("carrier_yd", carrier ? view.CarrierYd : -1.0f).UInt("revival_threat", threat ? threat->GetEntry() : 0).Real("revival_threat_yd", threat ? threatYd : -1.0f)
                .UInt("last_death_ms", view.LastDeathMs)
                .UInt("order_id", order.Id).Emit();
        }
    }

    // A party that is whole again in its fight goes on with it: the members a resurrection raised fight where they stand.
    if (dead.empty() && tank)
    {
        std::vector<BotRecoveryRules::MemberReady> back;
        for (Player* const member : living)
        {
            BotRecoveryRules::MemberReady m;
            m.Alive = true;
            m.DistanceYd = member->GetExactDist(tank);
            m.HealthPct = member->GetHealthPct();
            back.push_back(m);
        }
        if (BotRecoveryRules::WholeInFight(run.Wipe || rec.Wipe, partyInCombat, back))
        {
            for (Order const& view : std::as_const(board).Of(OrderKind::Recovery))
                if (view.Party == run.Group && BotOrder::IsOpen(view.State))
                    board.SetState(*board.Find(view.Id), OrderState::Landed, Reason::None, now);
            RecoveryRow("resume", voice, run).Real("seconds", getMSTimeDiff(rec.SinceMs, now) / 1000.0).Bool("wipe", false)
                .Bool("in_fight", true).UInt("run_backs", rec.RunBackArrived).Emit();
            run.Walk.GuideStepMs = now;
            run.Walk.GuideProgressMs = now;
            run.Walk.GuideBestDistance = 0.0f;
            run.Walk.GuideInPlaceMs = 0;
            uint32 const recoveries = rec.Recoveries;
            rec = Run::RecoveryState{ std::move(rec.Route) };
            rec.Recoveries = recoveries;
            return true;
        }
    }

    // The living: a member back from a release runs the route back; the rest go to one that fights on its way, and regroup once the
    // fight is over.
    rec.Holds.clear();
    std::vector<Player*> stopped;
    for (Player* const member : living)
        if (rec.Released.count(member->GetGUID()))
        {
            Order const* const own = OpenOf(board, member->GetGUID());
            bool const stands = own && own->Recovery.Step == RecoveryStep::RunBack && own->Recovery.ShutMs;
            if (Fights(member, run) || (stands && BotRecoveryRules::NeedsEscort(getMSTimeDiff(own->Recovery.ShutMs, now), partyInCombat)))
                stopped.push_back(member);
        }
    bool const tankGoes = tank && tank->IsAlive() && (!rec.Released.count(tank->GetGUID()) || Fights(tank, run));
    if (rec.HasPoint)
    {
        for (Player* const member : living)
        {
            bool const wasDead = rec.DeadSinceMs.count(member->GetGUID()) != 0;
            float const yd = member->GetExactDist(rec.X, rec.Y, rec.Z);
            Order* open = OpenOf(board, member->GetGUID());
            if (open && open->Recovery.Step == RecoveryStep::Dead)
            {
                // Raised at its corpse (a resurrection) or stood up at the entrance (a release).
                board.SetState(*open, OrderState::Landed, Reason::None, now);
                open = nullptr;
                if (wasDead && yd > RUN_BACK_FAR_YD)
                    rec.Released[member->GetGUID()] = true;
            }
            if (rec.Released.count(member->GetGUID()) && (!open || open->Recovery.Step == RecoveryStep::RunBack))
            {
                Order& order = Give(board, member, run, RecoveryStep::RunBack, now);
                if (!order.Recovery.RouteAt && order.Recovery.Detail.empty())
                {
                    order.Recovery.RouteAt = uint32(BotRecoveryRules::NearestIndex(rec.Route, member->GetPositionX(),
                        member->GetPositionY(), member->GetPositionZ()));
                    order.Recovery.Detail = Trinity::StringFormat("{:.0f} yd to the regroup point", yd);
                }
                rec.Holds[member->GetGUID()] = true;
                continue;
            }
            Player* fighter = nullptr;
            for (Player* const other : stopped)
                if (other != member && (!fighter || member->GetExactDist(other) < member->GetExactDist(fighter)))
                    fighter = other;
            BotRecoveryRules::JoinView join;
            join.Encounter = encounter;
            join.TankGoes = tankGoes;
            join.RunsBack = rec.Released.count(member->GetGUID()) != 0;
            join.Fights = Fights(member, run);
            join.Joins = open && open->Recovery.Step == RecoveryStep::Join;
            join.FighterYd = fighter ? member->GetExactDist(fighter) : -1.0f;
            if (BotRecoveryRules::JoinsFight(join))
            {
                Order& order = Give(board, member, run, RecoveryStep::Join, now);
                if (order.Recovery.Detail.empty())
                {
                    order.Recovery.RouteAt = uint32(BotRecoveryRules::NearestIndex(rec.Route, member->GetPositionX(),
                        member->GetPositionY(), member->GetPositionZ()));
                    order.Recovery.Detail = Trinity::StringFormat("{:.0f} yd to {}, who is stopped on the way back", join.FighterYd, fighter->GetName());
                    RecoveryRow("join", member, run).Str("to", fighter->GetName()).Real("yd", join.FighterYd).Bool("fights", Fights(fighter, run)).Emit();
                }
                order.Recovery.X = fighter->GetPositionX();
                order.Recovery.Y = fighter->GetPositionY();
                order.Recovery.Z = fighter->GetPositionZ();
                order.Recovery.RouteGoal = uint32(BotRecoveryRules::NearestIndex(rec.Route, order.Recovery.X, order.Recovery.Y, order.Recovery.Z));
                rec.Holds[member->GetGUID()] = true;
                continue;
            }
            if (join.Joins)
            {
                board.SetState(*open, OrderState::Landed, Reason::None, now);
                // The party re-forms here, where the stopped member is, not at the place it came from.
                rec.AtTank = false;
            }
            if (!partyInCombat)
            {
                Give(board, member, run, RecoveryStep::Regroup, now);
                rec.Holds[member->GetGUID()] = true;
            }
        }
    }

    // The resume: everyone back, alive, at the point, rebuffed and topped up.
    if (dead.empty() && rec.HasPoint)
    {
        BotRaidBuffs::Castable const castable = BotRaidBuffs::CastableBy(group, map);
        std::vector<BotRecoveryRules::MemberReady> ready;
        uint32 lacking = 0;
        std::string lackingNames;
        for (Player* const member : living)
        {
            BotRecoveryRules::MemberReady m;
            m.Alive = true;
            m.DistanceYd = member->GetExactDist(rec.X, rec.Y, rec.Z);
            m.HealthPct = member->GetHealthPct();
            m.ManaPct = ManaPct(member);
            m.Healer = HealerOf(member);
            std::string names;
            m.BuffsMissing = BotRaidBuffs::Missing(castable, member, names);
            m.InCombat = Fights(member, run);
            lacking += m.BuffsMissing;
            if (m.BuffsMissing)
                lackingNames += (lackingNames.empty() ? "" : "; ") + member->GetName() + ": " + names;
            ready.push_back(m);
        }
        BotRecoveryRules::ResumeConfig config;
        config.RegroupYd = RegroupYd();
        bool allThere = true;
        for (BotRecoveryRules::MemberReady const& m : ready)
            allThere = allThere && m.DistanceYd <= config.RegroupYd && !m.InCombat;
        if (allThere && !rec.GatheredMs)
            rec.GatheredMs = now ? now : 1;
        else if (!allThere)
            rec.GatheredMs = 0;
        BotRecoveryRules::Resume resume = BotRecoveryRules::ResumeState(ready, rec.GatheredMs ? getMSTimeDiff(rec.GatheredMs, now) : 0, config);
        bool const bound = getMSTimeDiff(rec.SinceMs, now) >= RECOVERY_BOUND_MS;
        if (bound && resume != BotRecoveryRules::Resume::Wait)
            resume = BotRecoveryRules::Resume::Go;
        if (uint8(resume) != rec.Resume)
        {
            rec.Resume = uint8(resume);
            RecoveryRow("resume_state", voice, run).Str("state", BotRecoveryRules::ResumeName(resume))
                .Real("seconds", getMSTimeDiff(rec.SinceMs, now) / 1000.0).UInt("buffs_missing", lacking).Str("lacking", lackingNames)
                .Bool("bound", bound).Emit();
        }
        if (resume == BotRecoveryRules::Resume::Go)
        {
            for (Order const& view : std::as_const(board).Of(OrderKind::Recovery))
                if (view.Party == run.Group && BotOrder::IsOpen(view.State))
                    board.SetState(*board.Find(view.Id), OrderState::Landed, Reason::None, now);
            RecoveryRow("resume", voice, run).Real("seconds", getMSTimeDiff(rec.SinceMs, now) / 1000.0).Bool("wipe", rec.Wipe)
                .Bool("bound", bound).UInt("run_backs", rec.RunBackArrived).Real("x", rec.X).Real("y", rec.Y).Emit();
            if (rec.Wipe)
            {
                RunRow("wipe", "recover", voice, run.Group, run.InstanceId).Str("result", "regrouped")
                    .Real("seconds", run.WipeWatch.WipeSinceMs ? getMSTimeDiff(run.WipeWatch.WipeSinceMs, now) / 1000.0 : 0.0)
                    .UInt("wipe_n", run.WipeWatch.WipeRecoveries).Emit();
                BotPullerOrders::Announce(run, "Wipe", "ready", 1, true);
            }
            run.Wipe = false;
            // The deaths that opened the latch are consumed by it: the next wipe needs fresh deaths in the window.
            run.WipeWatch.DeathTimes.clear();
            // The regroup is a new between-fights moment: the healers' hold runs again before the next pull.
            BotPrepOrders::NoteResume(controller, voice, run);
            BotCarryOrders::NoteResume(run, voice);
            BotPullerOrders::NoteResume(controller, run);
            // A pack the party fought went home: walked to again as the committed one it would be a chase with no way planned.
            uint32 packLiving = 0, packFights = 0;
            for (ObjectGuid const& guid : run.Pack)
                if (Creature const* const creature = map->GetCreature(guid); creature && creature->IsAlive())
                {
                    ++packLiving;
                    packFights += creature->IsInCombat() ? 1 : 0;
                }
            if (BotRecoveryRules::LetsPullGo(run.Pull.PackEngaged || run.Chain.ChainGathering, packLiving, packFights))
            {
                RunRow("pull", "pull", voice, run.Group, run.InstanceId).Str("result", "let_go").Str("why", "went_home").UInt("pull_n", run.Pulls)
                    .UInt("living", packLiving).Emit();
                BotPullerOrders::LetGo(controller, run, OrderState::Cancelled, Reason::NeedGone, now);
            }
            // A pull picked as the recovery began waited it out: its close-in clock starts again, and the walk to it is
            // planned from where the party stands now.
            run.Pull.PackLastTickMs = 0;
            if (!run.Pack.empty() && !run.Pull.PackEngaged && !run.Chain.ChainGathering)
            {
                run.Pull.PackIdleMs = 0;
                for (ObjectGuid const& guid : run.Pack)
                    if (Creature* const head = map->GetCreature(guid); head && head->IsAlive())
                    {
                        BotPullApproachOrders::Ask(run, head, /*chainAllowed=*/true, now);
                        break;
                    }
            }
            // The guide's give-up clocks know nothing about the recovery: they start again with the resume.
            run.Walk.GuideStepMs = now;
            run.Walk.GuideProgressMs = now;
            run.Walk.GuideBestDistance = 0.0f;
            run.Walk.GuideInPlaceMs = 0;
            uint32 const recoveries = rec.Recoveries;
            rec = Run::RecoveryState{ std::move(rec.Route) };
            rec.Recoveries = recoveries;
        }
    }
    else if (getMSTimeDiff(rec.SinceMs, now) >= RECOVERY_BOUND_MS && rec.Resume != 0xFE)
    {
        rec.Resume = 0xFE;
        RecoveryRow("bound", voice, run).UInt("dead", uint32(dead.size())).Bool("has_point", rec.HasPoint)
            .Real("seconds", getMSTimeDiff(rec.SinceMs, now) / 1000.0).Emit();
    }
    // While the recovery runs, the guide's give-up clocks do not: the walk back is not the step's walk.
    if (rec.Active)
    {
        run.Walk.GuideStepMs = now;
        run.Walk.GuideProgressMs = now;
        run.Walk.GuideInPlaceMs = 0;
    }
    return true;
}

void BotRecoveryOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const run = controller.FindRun(groupGuid);
        if (!run)
            continue;
        PlanRun(controller, map, *run, now);
    }
    BotOrder::EmitChanges(board, map);
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Recovery && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
}

bool BotRecoveryOrders::Execute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    BotOrder::Board& board = controller.OrderBoard();
    Order* const order = OpenOf(board, bot->GetGUID());
    if (!order || order->Recovery.Step == RecoveryStep::Dead || !bot->IsAlive())
        return false;
    Map* const map = bot->GetMap();
    bool changed = false;
    if (order->State == OrderState::Issued)
    {
        board.Ack(order->Id, Reason::None, now);
        changed = true;
    }
    auto const finish = [&](bool owns)
    {
        if (changed)
            BotOrder::EmitChanges(board, map);
        return owns;
    };
    // A fight on the way (a patrol, the wiped pack following) is fought first.
    if (Fights(bot, run))
        return finish(false);

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    BotOrder::RecoveryFields& f = order->Recovery;

    // A wipe's run-back waits where the member stood up until the boss encounter has ended, the wiped fight's creatures are home,
    // no living member fights and everyone stands (`WaitBeforeRunBack`): run back one by one, each walks into the fight and
    // dies again. Each wait is bounded from the wipe's call.
    uint32 const sinceWipe = run.WipeWatch.WipeSinceMs ? getMSTimeDiff(run.WipeWatch.WipeSinceMs, now) : 0;
    BotRecoveryRules::RunBackWait wait = BotRecoveryRules::RunBackWait::None;
    Creature const* resetting = nullptr;
    BotRecoveryRules::WipedCreature resettingState;
    float resettingPlayerYd = -1.0f;
    if (f.Step == RecoveryStep::RunBack && run.Recovery.Wipe)
    {
        for (ObjectGuid const& guid : run.Recovery.WipedPack)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid))
            {
                resettingState = StateOf(creature, bot->GetGroup(), resettingPlayerYd, f.WipeReleased);
                if (BotRecoveryRules::StillResets(resettingState))
                {
                    resetting = creature;
                    break;
                }
            }
        BotRecoveryRules::RunBackView view;
        view.Encounter = EncounterInProgress(bot);
        view.PackResets = resetting != nullptr;
        view.MembersFight = !run.Recovery.CombatEndMs;
        view.MembersDown = !run.Recovery.DeadNow.empty();
        view.SinceWipeMs = sinceWipe;
        wait = BotRecoveryRules::WaitBeforeRunBack(view);
    }
    else if (f.Step == RecoveryStep::RunBack)
    {
        // The member's own place in the fight counts as filled: the fight waits for it.
        bool tankHolds = bot->GetGUID() == run.Tank;
        bool healerHolds = HealerOf(bot);
        bool fights = false;
        if (Group const* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != bot && member->IsInMap(bot) && member->IsAlive() && Fights(member, run))
                {
                    fights = true;
                    if (!run.Recovery.Released.count(member->GetGUID()))
                    {
                        tankHolds = tankHolds || member->GetGUID() == run.Tank;
                        healerHolds = healerHolds || HealerOf(member);
                    }
                }
        wait = BotRecoveryRules::WaitsForOthers(fights && tankHolds && healerHolds, !run.Recovery.DeadNow.empty(), fights, getMSTimeDiff(order->IssuedMs, now));
    }
    if (wait != BotRecoveryRules::RunBackWait::None)
    {
        if (!f.WipeHeldMs || f.WipeWait != uint8(wait))
        {
            if (!f.WipeHeldMs)
                f.WipeHeldMs = now ? now : 1;
            f.WipeWait = uint8(wait);
            BotEvent row = RecoveryRow("wipe_hold", bot, run);
            row.UInt("order_id", order->Id).Str("waits_for", BotRecoveryRules::RunBackWaitName(wait)).Real("since_wipe_s", sinceWipe / 1000.0)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
                .Real("regroup_yd", bot->GetExactDist(f.X, f.Y, f.Z)).Bool("pack_resetting", resetting != nullptr);
            if (resetting)
                row.UInt("resetting_entry", resetting->GetEntry()).UInt("resetting_spawn", resetting->GetSpawnId())
                    .Bool("resetting_evades", resettingState.Evading).Bool("resetting_in_combat", resettingState.InCombat)
                    .Bool("resetting_moves", resettingState.Moving).Real("resetting_player_yd", resettingPlayerYd);
            row.Emit();
        }
        if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_wipe_hold"))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return finish(true);
    }
    if (f.WipeHeldMs && f.Step == RecoveryStep::RunBack)
    {
        RecoveryRow("wipe_hold_end", bot, run).UInt("order_id", order->Id).Real("seconds", getMSTimeDiff(f.WipeHeldMs, now) / 1000.0)
            .Str("waited_for", BotRecoveryRules::RunBackWaitName(BotRecoveryRules::RunBackWait(f.WipeWait)))
            .Bool("encounter", EncounterInProgress(bot)).Real("since_wipe_s", sinceWipe / 1000.0).Emit();
        f.WipeHeldMs = 0;
        f.WipeWait = 0;
        f.WipeReleased = true;
    }
    // A target of a pull that was dropped would lead the member away again between two steps to its party.
    if (Unit const* const victim = bot->GetVictim(); victim && !bot->IsInCombat() && !victim->IsInCombat())
        bot->AttackStop();
    std::vector<BotRecoveryRules::Point> const& route = run.Recovery.Route;

    // The walk's target: the regroup point, or on a run-back the route point RUN_BACK_LOOKAHEAD points past the
    // member's waypoint (the pathfinder walks the short leg between them; the route keeps the walk on cleared ground).
    float gx = f.X;
    float gy = f.Y;
    float gz = f.Z;
    uint32 target = 0xFFFFFFFE;
    // A waypoint across a hop of the route (the leader took a nav link there) that the member has not crossed: the hop's
    // near-side route point, else route.size().
    std::size_t hopFrom = route.size();
    char const* why = "dungeon_regroup";
    bool const joins = f.Step == RecoveryStep::Join;
    bool const alongRoute = f.Step == RecoveryStep::RunBack || joins;
    if (alongRoute)
    {
        why = joins ? "dungeon_join_fight" : "dungeon_run_back";
        bool const routed = route.size() > 1 && f.RouteGoal < route.size();
        bool atGoal = !routed;
        if (routed)
        {
            std::size_t const at = BotRecoveryRules::RunBackNext(route, f.RouteAt, f.RouteGoal, bot->GetPositionX(),
                bot->GetPositionY(), bot->GetPositionZ(), RUN_BACK_ARRIVE_YD);
            if (at != f.RouteAt || !f.BestMs)
            {
                f.RouteAt = uint32(at);
                f.BestYd = bot->GetExactDist(route[at][0], route[at][1], route[at][2]);
                f.BestMs = now ? now : 1;
            }
            atGoal = f.RouteAt == f.RouteGoal;
            std::size_t const ahead = BotRecoveryRules::RunBackAhead(route, f.RouteAt, f.RouteGoal, RUN_BACK_LOOKAHEAD);
            hopFrom = BotRecoveryRules::PendingHopFrom(route, f.RouteAt, bot->GetPositionX(), bot->GetPositionY(),
                bot->GetPositionZ());
            // A gap no link joins (the leader charged or leapt over it) is walked like any other leg.
            if (hopFrom < route.size() && !LinkJoins(bot->GetMapId(), route[hopFrom], route[f.RouteAt]))
                hopFrom = route.size();
            if (ahead != f.RouteGoal || hopFrom < route.size())
            {
                gx = route[ahead][0];
                gy = route[ahead][1];
                gz = route[ahead][2];
                target = uint32(ahead);
            }
            float const yd = bot->GetExactDist(route[f.RouteAt][0], route[f.RouteAt][1], route[f.RouteAt][2]);
            if (yd < f.BestYd - 0.5f)
            {
                f.BestYd = yd;
                f.BestMs = now ? now : 1;
            }
        }
        // No way round the creatures that stand ahead: the member waits for its party there. Neither the next waypoint nor a place on the route
        // beyond them is an answer to that.
        if (!joins)
        {
            bool const laneHolds = BotWayOrders::HeldByStanding(run, bot->GetGUID());
            bool stands = BotRecoveryRules::StandsBefore(laneHolds, f.ShutMs != 0, true);
            Creature const* before = nullptr;
            if (stands && !laneHolds && getMSTimeDiff(f.ShutTestMs, now) >= SHUT_TEST_MS)
            {
                f.ShutTestMs = now;
                before = BotWayOrders::StandingMeets(bot, gx, gy, gz);
                stands = BotRecoveryRules::StandsBefore(false, true, before != nullptr);
            }
            if (stands)
            {
                if (!f.ShutMs)
                {
                    f.ShutMs = now ? now : 1;
                    f.ShutTestMs = now;
                    before = BotWayOrders::StandingMeets(bot, gx, gy, gz);
                    RecoveryRow("shut", bot, run).UInt("order_id", order->Id).UInt("before", before ? before->GetEntry() : 0)
                        .UInt("route_at", f.RouteAt).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
                }
                f.BestMs = now ? now : 1;
                f.StillMs = 0;
                f.WalkTarget = 0xFFFFFFFF;
                if (!laneHolds && !movementOverridden)
                {
                    if (ai)
                        ai->ClaimMove(MoveOwner::Run, "dungeon_run_back_shut", getMSTime() + 1000);
                    if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_run_back_shut"))
                    {
                        bot->GetMotionMaster()->MoveIdle();
                        bot->StopMoving();
                    }
                }
                return finish(true);
            }
            if (f.ShutMs)
            {
                RecoveryRow("shut_end", bot, run).UInt("order_id", order->Id).Real("seconds", getMSTimeDiff(f.ShutMs, now) / 1000.0).Emit();
                f.ShutMs = 0;
                f.BestMs = 0;
            }
        }
        float const pointYd = bot->GetExactDist(f.X, f.Y, f.Z);
        if (atGoal && !joins && pointYd <= REGROUP_HOLD_YD * 2.0f)
        {
            ++run.Recovery.RunBackArrived;
            RecoveryRow("arrived", bot, run).Real("seconds", getMSTimeDiff(order->IssuedMs, now) / 1000.0)
                .UInt("route_points", f.RouteSize).UInt("route_goal", f.RouteGoal).UInt("order_id", order->Id).Emit();
            run.Recovery.Released.erase(bot->GetGUID());
            board.SetState(*order, OrderState::Landed, Reason::None, now);
            changed = true;
            return finish(true);
        }
        if (!f.BestMs)
        {
            f.BestYd = pointYd;
            f.BestMs = now ? now : 1;
        }
        else if (atGoal && pointYd < f.BestYd - 0.5f)
        {
            f.BestYd = pointYd;
            f.BestMs = now ? now : 1;
        }
        uint32 const stalledMs = getMSTimeDiff(f.BestMs, now);
        constexpr float StillYd = 3.0f;
        if (!f.StillMs || std::hypot(bot->GetPositionX() - f.StillX, bot->GetPositionY() - f.StillY) > StillYd || !f.WalkMs
            || getMSTimeDiff(f.WalkMs, now) > WALK_REISSUE_MS * 3)
        {
            f.StillX = bot->GetPositionX();
            f.StillY = bot->GetPositionY();
            f.StillMs = now ? now : 1;
        }
        if (hopFrom < route.size())
        {
            // The link is the way: skipping on along the far side would only pull the walk away from its mouth. A member
            // that cannot take it is put across after RUN_BACK_STUCK_MS.
            if (stalledMs >= RUN_BACK_STUCK_MS)
            {
                RecoveryRow("relocated", bot, run).Str("why", "hop").UInt("route_at", f.RouteAt).UInt("hop_from", uint32(hopFrom))
                    .Real("yd", bot->GetExactDist(route[f.RouteAt][0], route[f.RouteAt][1], route[f.RouteAt][2]))
                    .UInt("stalled_ms", stalledMs).Emit();
                bot->NearTeleportTo(route[f.RouteAt][0], route[f.RouteAt][1], route[f.RouteAt][2], bot->GetOrientation());
                f.BestMs = 0;
                return finish(true);
            }
        }
        else if (!atGoal && getMSTimeDiff(f.StillMs, now) >= RUN_BACK_STUCK_MS)
        {
            // No waypoint gives it a walk from here (a ledge cut off the navmesh): put on the route.
            RecoveryRow("relocated", bot, run).Str("why", "no_walk").UInt("route_at", f.RouteAt).Real("yd", f.BestYd)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).UInt("stalled_ms", getMSTimeDiff(f.StillMs, now)).Emit();
            bot->NearTeleportTo(route[f.RouteAt][0], route[f.RouteAt][1], route[f.RouteAt][2], bot->GetOrientation());
            f.BestMs = 0;
            f.StillMs = 0;
            return finish(true);
        }
        else if (!atGoal && stalledMs >= RUN_BACK_STALL_MS)
        {
            // No nearer to this waypoint: the next one along.
            RecoveryRow("skip", bot, run).UInt("route_at", f.RouteAt).Real("yd", f.BestYd).UInt("stalled_ms", stalledMs).Emit();
            f.RouteAt = f.RouteAt < f.RouteGoal ? f.RouteAt + 1 : f.RouteAt - 1;
            f.BestMs = 0;
            return finish(true);
        }
        if (atGoal && !joins && stalledMs >= RUN_BACK_STUCK_MS)
        {
            RecoveryRow("relocated", bot, run).Real("yd", pointYd).UInt("stalled_ms", stalledMs).Emit();
            bot->NearTeleportTo(f.X, f.Y, f.Z, bot->GetOrientation());
            f.BestMs = 0;
            return finish(true);
        }
    }
    else if (bot->GetExactDist(gx, gy, gz) <= REGROUP_HOLD_YD || StopsAtGround(bot, gx, gy, gz))
    {
        // At the point, or at the ground area on it: the member holds (its rotation rebuffs and raises the dead, its healer drinks out of combat).
        if (ai)
            ai->ClaimMove(MoveOwner::Run, "dungeon_regroup_hold", getMSTime() + 1000);
        f.WalkTarget = 0xFFFFFFFF;
        return finish(true);
    }

    if (movementOverridden)
        return finish(true);
    // The cleared route crosses the instance's nav links the way the tank did (a drop, a lift, a jump the navmesh does not
    // join): a walk that cannot reach the waypoint on the mesh takes the link, as the march and the follow do. The
    // crossing owns the member until it lands (`BotCrossOrders::Execute`), and the stall clock waits for it.
    // Short of a hop's link the walk goes to the hop's near side, never toward the far side: the far side's own path is a
    // long walk round (the Ethereal Pyre's far side is reached on foot only back through the hub), which led the member
    // out of the mouth again. The link itself is asked with the far side as its target.
    float wx = gx, wy = gy, wz = gz;
    bool holdAtHop = false;
    if (hopFrom < route.size())
    {
        wx = route[hopFrom][0];
        wy = route[hopFrom][1];
        wz = route[hopFrom][2];
        target = uint32(hopFrom) | 0x80000000u;
        holdAtHop = bot->GetExactDist(wx, wy, wz) <= REGROUP_HOLD_YD;
    }
    // A patrol on the way back: the member stands until it has gone by, or goes back along its way before one that comes to it.
    if (alongRoute)
    {
        std::vector<BotPatrolRules::Point> way{ { bot->GetPositionX(), bot->GetPositionY() } };
        bool const up = f.RouteGoal >= f.RouteAt;
        if (route.size() > 1 && f.RouteAt < route.size() && f.RouteGoal < route.size())
            for (std::size_t i = f.RouteAt;; i = up ? i + 1 : i - 1)
            {
                way.push_back({ route[i][0], route[i][1] });
                if (i == f.RouteGoal)
                    break;
            }
        else
            way.push_back({ gx, gy });
        BotPatrolRules::RunBack answer = BotPatrolOrders::RunBackAnswer(controller, bot, run, way, now);
        std::size_t back = route.size();
        if (answer == BotPatrolRules::RunBack::Back)
            for (std::size_t i = up ? f.RouteAt - 1 : f.RouteAt + 1; i < route.size() && back == route.size(); i = up ? i - 1 : i + 1)
                if (bot->GetExactDist2d(route[i][0], route[i][1]) >= RUN_BACK_STEP_YD)
                    back = i;
        if (answer != BotPatrolRules::RunBack::Goes)
        {
            f.BestMs = now ? now : 1;
            f.StillMs = f.BestMs;
            f.WalkTarget = 0xFFFFFFFF;
            if (ai)
                ai->ClaimMove(MoveOwner::Run, "dungeon_run_back_patrol", getMSTime() + 1000);
            if (!BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_run_back_patrol"))
                return finish(true);
            if (back < route.size())
            {
                if (!bot->isMoving() || !f.WalkMs || getMSTimeDiff(f.WalkMs, now) >= WALK_REISSUE_MS)
                {
                    f.WalkMs = now ? now : 1;
                    BotSteer::MoveTo(bot, route[back][0], route[back][1], route[back][2], "dungeon_run_back_patrol");
                }
            }
            else if (bot->isMoving())
            {
                bot->GetMotionMaster()->MoveIdle();
                bot->StopMoving();
            }
            return finish(true);
        }
    }
    bool const walking = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    bool const reissue = !walking || f.WalkTarget != target || !f.WalkMs || getMSTimeDiff(f.WalkMs, now) >= WALK_REISSUE_MS;
    if (BotCrossOrders::TryCross(bot, gx, gy, gz, "run_back")
        || (reissue && BotCrossOrders::TryApproach(bot, gx, gy, gz, "run_back")))
    {
        f.BestMs = now ? now : 1;
        f.BestYd = alongRoute && f.RouteAt < route.size()
            ? bot->GetExactDist(route[f.RouteAt][0], route[f.RouteAt][1], route[f.RouteAt][2]) : bot->GetExactDist(gx, gy, gz);
        f.WalkTarget = 0xFFFFFFFF;
        return finish(true);
    }
    if (holdAtHop)
    {
        if (ai)
            ai->ClaimMove(MoveOwner::Run, "dungeon_run_back_hop", getMSTime() + 1000);
        return finish(true);
    }
    // A walk is issued when the member stands, its target moved on, or (a walk that stopped short) every WALK_REISSUE_MS.
    if (reissue)
    {
        f.WalkMs = now ? now : 1;
        f.WalkTarget = target;
        if (ai)
            ai->ClaimMove(MoveOwner::Run, why, getMSTime() + WALK_REISSUE_MS * 2);
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, why))
        {
            // The run back goes round a creature that waits for its carry boss (`BotCarryOrders`).
            float rx = wx, ry = wy, rz = wz;
            BotCarryOrders::WaypointRound(bot, wx, wy, wz, rx, ry, rz, why);
            BotSteer::MoveTo(bot, rx, ry, rz, why);
        }
    }
    return finish(true);
}

std::optional<uint8> BotRecoveryOrders::DeathCallOf(Player* bot)
{
    if (!bot)
        return std::nullopt;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return std::nullopt;
    auto const found = entry->Recovery.Call.find(bot->GetGUID());
    if (found == entry->Recovery.Call.end() || !entry->Recovery.Active)
        return std::nullopt;
    return found->second;
}

bool BotRecoveryOrders::Owns(Player* bot)
{
    if (!bot)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;
    bool const ordered = entry->Recovery.Holds.count(bot->GetGUID()) != 0;
    return BotRecoveryRules::OwnsMember(entry->Wipe, entry->Wipe && EncounterInProgress(bot), ordered, ordered && Fights(bot, *entry));
}

void BotRecoveryOrders::NoteRoster(Run& run, uint32 members, uint32 dead)
{
    run.WipeWatch.MembersOnMap = members;
    run.WipeWatch.DeadOnMap = dead;
}

void BotRecoveryOrders::NoteRaised(Run& run, ObjectGuid const& member)
{
    BotRecoveryRules::ForgetDeaths(run.WipeWatch.DeathTimes, member);
}

void BotRecoveryOrders::NoteDeath(Run& run, ObjectGuid const& member, uint32 now)
{
    run.WipeWatch.DeathTimes.push_back({ now ? now : 1, member });
    BotRecoveryRules::PruneDeaths(run.WipeWatch.DeathTimes, now, sBotConfig->Dungeon.WipeWindowSeconds);
}

void BotRecoveryOrders::Reset(Run& run)
{
    run.Wipe = false;
    run.WipeWatch.DeathTimes.clear();
    run.WipeWatch.WipeSinceMs = 0;
    uint32 const recoveries = run.Recovery.Recoveries;
    run.Recovery = Run::RecoveryState{ std::move(run.Recovery.Route) };
    run.Recovery.Recoveries = recoveries;
}
