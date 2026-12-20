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

#include "BotRecoveryOrders.h"
#include "BotCarryOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotRaidBuffs.h"
#include "BotRecoveryRules.h"
#include "BotRotationMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "WaypointManager.h"
#include <algorithm>
#include <cmath>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::RecoveryStep;
    using BotRecoveryRules::DeathCall;
    using Run = BotInstanceController::Run;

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
    // A run-back walks to the route point this many points past its waypoint.
    constexpr std::size_t RUN_BACK_LOOKAHEAD = 4;
    // A run-back that gets no nearer its waypoint for RUN_BACK_STALL_MS takes the next one; one that stalls at the regroup
    // point's own waypoint for RUN_BACK_STUCK_MS is put on the point (the member cannot walk there).
    constexpr uint32 RUN_BACK_STALL_MS = 6000;
    constexpr uint32 RUN_BACK_STUCK_MS = 20000;
    // A running walk is re-issued this often (a point move that ended short of its target).
    constexpr uint32 WALK_REISSUE_MS = 6000;
    // The regroup holds a member within this of the point.
    constexpr float REGROUP_HOLD_YD = 4.0f;
    // A recovery that has not resumed after this ends as if it had (the party is not held for good).
    constexpr uint32 RECOVERY_BOUND_MS = 240000;
    // A closed recovery order stays on the board this long.
    constexpr uint32 KEEP_MS = 60000;

    // A combat reference to a creature farther than this that does not attack the member is no fight of the recovery's.
    constexpr float FIGHT_REACH_YD = 50.0f;
    // A wipe's run-back waits for the members still fighting at most this long from the wipe's call.
    constexpr uint32 WIPE_HOLD_MAX_MS = 45000;
    /// A wipe's run-back waits at most this long from the wipe's call for the wiped fight's creatures to reset.
    constexpr uint32 WIPE_RESET_MAX_MS = 90000;
    /// The regroup point and the route before it stay this far outside each wiped creature's aggro radius round its home
    /// and the spot it stood at the wipe's call.
    constexpr float WIPE_CLEAR_MARGIN_YD = 10.0f;
    /// A route point this far above or below a creature's spot is on another floor.
    constexpr float WIPE_CLEAR_FLOOR_YD = 12.0f;
    /// The living hostile creatures whose home is this near the wipe are kept clear of too.
    constexpr float WIPE_NEARBY_YD = 80.0f;

    /// Whether \a member fights: in combat with an attacker, or with a living creature within `FIGHT_REACH_YD`. A summon
    /// that engages every player in its radius and never moves (Den of Nalorakk's Starvation Effigy, 180 s) keeps a member
    /// that left it far behind in combat with nothing to fight.
    bool Fights(Player* member)
    {
        if (!member->IsInCombat())
            return false;
        if (!member->getAttackers().empty())
            return true;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
            if (Unit* const other = reference->GetOther(member); other && other->IsAlive() && member->IsWithinDistInMap(other, FIGHT_REACH_YD))
                return true;
        return false;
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

    // The deaths inside the rolling window (`Bot.Dungeon.WipeWindowSeconds`, kept by `SyncRun`'s death transition).
    int32 const wipeWindowSeconds = sBotConfig->Dungeon.WipeWindowSeconds;
    uint32 windowDeaths = 0;
    if (wipeWindowSeconds > 0)
    {
        uint32 const windowMs = uint32(wipeWindowSeconds) * 1000u;
        while (!run.WipeWatch.DeathTimes.empty() && getMSTimeDiff(run.WipeWatch.DeathTimes.front(), now ? now : 1) > windowMs)
            run.WipeWatch.DeathTimes.pop_front();
        windowDeaths = uint32(run.WipeWatch.DeathTimes.size());
    }

    uint32 const members = run.WipeWatch.MembersOnMap;
    uint32 const threshold = members > 5 ? std::max<uint32>(uint32(wipeDeaths), members / 2) : uint32(wipeDeaths);
    if (!run.Wipe)
    {
        if (members < 3 || (run.WipeWatch.DeadOnMap < threshold && windowDeaths < threshold))
            return false;
        bool const encounter = sBotDungeonMgr->EncounterInProgress(voice);
        run.Wipe = true;
        run.WipeWatch.WipeSinceMs = now ? now : 1;
        ++run.WipeWatch.WipeRecoveries;
        RunRow("wipe", "wipe", voice, run.Group, run.InstanceId).Str("result", "detected").UInt("dead", run.WipeWatch.DeadOnMap)
            .UInt("members", members).UInt("window_deaths", windowDeaths).Int("window_s", wipeWindowSeconds)
            .Bool("encounter", encounter).UInt("wipe_n", run.WipeWatch.WipeRecoveries).Emit();
        sBotDungeonMgr->Announce(run, "Wipe", "release, run back and rebuff", 1, true);
    }

    // The bound: a wipe may not hold the run for ever. Past `Bot.Dungeon.WipeRecoverySeconds` in the wipe, or after
    // `Bot.Dungeon.WipeMaxRecoveries` wipes, the run ends through the finder's leave.
    uint32 const recoverySeconds = uint32(std::max(0, sBotConfig->Dungeon.WipeRecoverySeconds));
    int32 const maxRecoveries = sBotConfig->Dungeon.WipeMaxRecoveries;
    bool const outOfTime = recoverySeconds && run.WipeWatch.WipeSinceMs
        && getMSTimeDiff(run.WipeWatch.WipeSinceMs, now) >= recoverySeconds * 1000u;
    bool const outOfWipes = maxRecoveries > 0 && run.WipeWatch.WipeRecoveries > uint32(maxRecoveries);
    if (!outOfTime && !outOfWipes)
        return false;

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
        sBotDungeonMgr->WriteRunEnd(run, why, voice);
    }
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
    return true;
}

namespace
{
    /// The members of \a group on \a map.
    std::vector<Player*> MembersOn(Group* group, Map const* map)
    {
        std::vector<Player*> out;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                out.push_back(member);
        return out;
    }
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
            partyInCombat = partyInCombat || Fights(member);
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
        rec.CombatEndMs = now ? now : 1;

    // A wipe re-forms a stretch of route before the wiped pull, set once when the latch closes on it.
    if (run.Wipe && !rec.Wipe)
    {
        rec.Wipe = true;
        Player* const at = !dead.empty() ? dead.front() : voice;
        std::size_t const wiped = BotRecoveryRules::NearestIndex(rec.Route, at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        std::size_t const safe = BotRecoveryRules::SafeIndexBefore(rec.Route, wiped, WIPE_SAFE_BACK_YD);
        // The wiped fight's creatures go home once nobody fights them: a chained gather drew them along the route, so
        // the regroup point is the last route point the walk from the entrance reaches without crossing any of their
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
        // patrol's waypoint path as one of its spots.
        std::vector<Creature const*> clearOf;
        for (ObjectGuid const& guid : rec.WipedPack)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*voice, guid))
                clearOf.push_back(creature);
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
            if (creature && creature->IsAlive() && creature->IsHostileTo(voice) && !creature->IsCritter()
                && creature->GetHomePosition().GetExactDist2d(at) <= WIPE_NEARBY_YD
                && std::find(clearOf.begin(), clearOf.end(), creature) == clearOf.end())
                clearOf.push_back(creature);
        std::size_t clearTo = safe;
        uint32 blocker = 0;
        for (Creature const* const creature : clearOf)
        {
            if (!creature->IsAlive())
                continue;
            float const reach = creature->GetAttackDistance(voice) + WIPE_CLEAR_MARGIN_YD;
            std::vector<Position> spots = { creature->GetHomePosition(), creature->GetPosition() };
            if (uint32 const pathId = creature->GetWaypointPathId())
                if (WaypointPath const* const path = sWaypointMgr->GetPath(pathId))
                    for (WaypointNode const& node : path->Nodes)
                        spots.emplace_back(node.X, node.Y, node.Z);
            for (Position const& spot : spots)
                for (std::size_t i = 0; i <= clearTo && i < rec.Route.size(); ++i)
                {
                    float const dx = rec.Route[i][0] - spot.GetPositionX();
                    float const dy = rec.Route[i][1] - spot.GetPositionY();
                    if (std::fabs(rec.Route[i][2] - spot.GetPositionZ()) <= WIPE_CLEAR_FLOOR_YD && dx * dx + dy * dy <= reach * reach)
                    {
                        clearTo = i ? i - 1 : 0;
                        blocker = creature->GetEntry();
                        break;
                    }
                }
        }
        PointAtRoute(run, clearTo);
        RecoveryRow("point", voice, run).Str("why", "wipe").Real("x", rec.X).Real("y", rec.Y).Real("z", rec.Z)
            .UInt("route_goal", rec.RouteGoal).UInt("route_points", uint32(rec.Route.size())).UInt("safe_goal", uint32(safe))
            .UInt("wiped_pack", uint32(rec.WipedPack.size())).UInt("home_blocker", blocker).Emit();
    }
    // A member's death re-forms at its corpse: a member that released runs back to it (to the fight, when the party still
    // fights there), and once the fight is over the carrier raises the dead there. With no corpse seen (a member raised in
    // the fight) the party re-forms on its tank.
    for (Player* const corpse : dead)
        if (!rec.DeathAt.count(corpse->GetGUID()))
            rec.DeathAt[corpse->GetGUID()] = { corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ() };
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
            if (member->GetSpellHistory()->IsReady(info))
                battleResReady = true;
    }
    for (Player* const corpse : dead)
    {
        uint32& since = rec.DeadSinceMs[corpse->GetGUID()];
        if (!since)
            since = now ? now : 1;
        rec.Released.erase(corpse->GetGUID());
        BotRecoveryRules::DeathView view;
        view.Wipe = run.Wipe;
        view.AllDead = living.empty();
        view.Encounter = encounter;
        view.Keystone = keystone;
        // The party's tank by its role: `run.Tank` is re-resolved every tick and names a living member once the tank died.
        view.TankOrHealer = sBotLfgMgr->IsPartyTank(corpse) || HealerOf(corpse);
        view.Charges = charges;
        view.BattleResReady = battleResReady;
        view.PartyInCombat = partyInCombat;
        view.DeadMs = getMSTimeDiff(since, now);
        view.OutOfCombatMs = rec.CombatEndMs ? getMSTimeDiff(rec.CombatEndMs, now) : 0;
        Player* carrier = nullptr;
        for (Player* const member : living)
            if (sBotRotationMgr->ResurrectSpellOf(member) && member->GetExactDist2d(corpse) <= reach)
            {
                carrier = member;
                break;
            }
        view.Carrier = carrier != nullptr;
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
                .Bool("party_in_combat", partyInCombat).UInt("dead_ms", view.DeadMs).UInt("out_of_combat_ms", view.OutOfCombatMs)
                .UInt("order_id", order.Id).Emit();
        }
    }

    // The living: a member back from a release runs the route back; the rest regroup once the fight is over.
    rec.Holds.clear();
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
            m.InCombat = Fights(member);
            lacking += m.BuffsMissing;
            if (m.BuffsMissing)
                lackingNames += (lackingNames.empty() ? "" : "; ") + member->GetName() + ": " + names;
            ready.push_back(m);
        }
        BotRecoveryRules::ResumeConfig config;
        config.RegroupYd = std::max(REGROUP_HOLD_YD * 2.0f, sBotConfig->Dungeon.WipeRegroupRadius);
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
                sBotDungeonMgr->Announce(run, "Wipe", "ready", 1, true);
            }
            run.Wipe = false;
            // The deaths that opened the latch are consumed by it: the next wipe needs fresh deaths in the window.
            run.WipeWatch.DeathTimes.clear();
            // The regroup is a new between-fights moment: the healers' hold runs again before the next pull.
            run.Prep.HealerHoldSinceMs = 0;
            run.Prep.HealerHoldSpentPull = std::numeric_limits<uint32>::max();
            run.Prep.HealerHoldReopen = !run.Pack.empty();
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
    if (Fights(bot))
        return finish(false);

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    BotOrder::RecoveryFields& f = order->Recovery;

    // A wipe's run-back waits where the member stood up while the members still alive fight: run back one by one, each
    // walks into the wiped pack and dies again. Once no living member fights, the pack goes home and the run-back starts.
    // The hold is bounded from the wipe's call (a lone tank can hold the pack for minutes): the held members then run back
    // together and the party fights the rest of the pack as one.
    // It also waits while a creature of the wiped fight still fights or walks home (it resets there), at most
    // WIPE_RESET_MAX_MS from the wipe's call.
    uint32 const sinceWipe = run.WipeWatch.WipeSinceMs ? getMSTimeDiff(run.WipeWatch.WipeSinceMs, now) : 0;
    bool packResetting = false;
    if (f.Step == RecoveryStep::RunBack && run.Recovery.Wipe && sinceWipe < WIPE_RESET_MAX_MS)
        for (ObjectGuid const& guid : run.Recovery.WipedPack)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
                && (creature->IsInCombat() || creature->IsInEvadeMode()))
            {
                packResetting = true;
                break;
            }
    if (f.Step == RecoveryStep::RunBack && run.Recovery.Wipe
        && ((!run.Recovery.CombatEndMs && sinceWipe < WIPE_HOLD_MAX_MS) || packResetting))
    {
        if (!f.WipeHeldMs)
        {
            f.WipeHeldMs = now ? now : 1;
            RecoveryRow("wipe_hold", bot, run).UInt("order_id", order->Id).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
                .Real("regroup_yd", bot->GetExactDist(f.X, f.Y, f.Z)).Bool("pack_resetting", packResetting).Emit();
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
            .Real("since_wipe_s", sinceWipe / 1000.0).Emit();
        f.WipeHeldMs = 0;
    }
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
    if (f.Step == RecoveryStep::RunBack)
    {
        why = "dungeon_run_back";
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
        float const pointYd = bot->GetExactDist(f.X, f.Y, f.Z);
        if (atGoal && pointYd <= REGROUP_HOLD_YD * 2.0f)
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
        else if (!atGoal && stalledMs >= RUN_BACK_STALL_MS)
        {
            // No nearer to this waypoint: the next one along.
            RecoveryRow("skip", bot, run).UInt("route_at", f.RouteAt).Real("yd", f.BestYd).UInt("stalled_ms", stalledMs).Emit();
            f.RouteAt = f.RouteAt < f.RouteGoal ? f.RouteAt + 1 : f.RouteAt - 1;
            f.BestMs = 0;
            return finish(true);
        }
        if (atGoal && stalledMs >= RUN_BACK_STUCK_MS)
        {
            RecoveryRow("relocated", bot, run).Real("yd", pointYd).UInt("stalled_ms", stalledMs).Emit();
            bot->NearTeleportTo(f.X, f.Y, f.Z, bot->GetOrientation());
            f.BestMs = 0;
            return finish(true);
        }
    }
    else if (bot->GetExactDist(gx, gy, gz) <= REGROUP_HOLD_YD)
    {
        // At the point: the member holds (its rotation rebuffs and its healer drinks out of combat).
        if (ai)
            ai->ClaimMove(MoveOwner::Run, "dungeon_regroup_hold", getMSTime() + 1000);
        f.WalkTarget = 0xFFFFFFFF;
        return finish(true);
    }

    if (movementOverridden)
        return finish(true);
    // The cleared route crosses the instance's nav links the way the tank did (a drop, a lift, a jump the navmesh does not
    // join): a walk that cannot reach the waypoint on the mesh takes the link, as the march and the follow do. The
    // crossing owns the member until it lands (`UpdateCross`), and the stall clock waits for it.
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
    bool const walking = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    bool const reissue = !walking || f.WalkTarget != target || !f.WalkMs || getMSTimeDiff(f.WalkMs, now) >= WALK_REISSUE_MS;
    if (sBotDungeonMgr->TryNavLinkCross(bot, gx, gy, gz, "run_back")
        || (reissue && sBotDungeonMgr->TryNavLinkApproach(bot, gx, gy, gz, "run_back")))
    {
        f.BestMs = now ? now : 1;
        f.BestYd = f.Step == RecoveryStep::RunBack && f.RouteAt < route.size()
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
