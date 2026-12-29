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


#include "BotCarryOrders.h"
#include "BotAI.h"
#include "BotCarryRules.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonRoute.h"
#include "BotEncounterBoss.h"
#include "BotEventLog.h"
#include "BotGateOrders.h"
#include "BotGateRules.h"
#include "BotGatherCapacity.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotPaceOrders.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotPullerOrders.h"
#include "BotSteer.h"
#include "BotTankTools.h"
#include "BotWakeGate.h"
#include "BotWayRules.h"
#include "Creature.h"
#include "Group.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "Map.h"
#include "PathGenerator.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <optional>
#include <set>
#include <sstream>
#include <unordered_map>

namespace
{
    using Run = BotInstanceController::Run;

    /// How often the lane decides; how far from the puller a carry boss is looked for (the carried pulls stand within the
    /// route range of it); how near a carried creature another creature stands to wait with it (a pull of it wakes the
    /// carried pack: their aggro and assist reach).
    constexpr uint32 CARRY_PLAN_MS = 500;
    constexpr float CARRY_BOSS_SEARCH_YD = 250.0f;
    constexpr float CARRY_NEIGHBOUR_YD = 10.0f;
    /// How long a ready boss is held for its carry gather before the puller may pull it alone.
    constexpr uint32 CARRY_BOSS_HOLD_MS = 60000;
    /// A refused pull of a carried creature is tried again after this.
    constexpr uint32 CARRY_PULL_RETRY_MS = 1000;
    /// The tank this near a held boss is at it: the hold's bound runs.
    constexpr float CARRY_AT_BOSS_YD = 60.0f;
    /// A member's own walk keeps this far past a waiting creature's aggro radius; a rim waypoint this near the member is
    /// passed for the next one.
    constexpr float CARRY_ROUND_MARGIN_YD = BotWayRules::MARGIN_YD;
    constexpr float CARRY_ROUND_REACHED_YD = 3.0f;
    /// A member farther than this from the tank walks alone; creatures are read this far past the walk's ends.
    constexpr float LONE_WALK_YD = 25.0f;
    // The way over the floor is searched to a point within this.
    constexpr float LONE_WALK_FLOOR_YD = 150.0f;
    constexpr float LONE_WALK_SEARCH_YD = 40.0f;
    /// A waiting creature more than this above or below a stretch of the walk stands on another floor.
    constexpr float CARRY_ROUND_FLOOR_YD = 10.0f;
    /// A member's last round answer is kept this long while it and its walk's target moved no farther than this.
    constexpr uint32 CARRY_ROUND_KEEP_MS = 1000;
    /// The seconds of a patrol's walk an errand's way goes round, and how far apart its places are read.
    constexpr float ERRAND_WALK_SEC = 60.0f;
    constexpr float ERRAND_WALK_APART_YD = 8.0f;
    constexpr float CARRY_ROUND_KEEP_YD = 2.0f;
    /// A member goes on to the point of a way it found for this long, though no way is found from a place on it.
    constexpr uint32 CARRY_ROUND_WAY_MS = 6000;

    struct RoundAnswer
    {
        uint32 Ms = 0;
        float Bx = 0.0f, By = 0.0f, Tx = 0.0f, Ty = 0.0f;
        bool Round = false;
        float Wx = 0.0f, Wy = 0.0f, Wz = 0.0f;
        uint32 FoundMs = 0;             // when the way over the floor this point is on was found (0: the point is on none)
    };
    std::mutex RoundLock;
    std::unordered_map<ObjectGuid, RoundAnswer> RoundKept;

    /// The way over the floor a member follows round a patrol's walk to (Tx, Ty): searched again at each step, two ways of a like length
    /// would lead it back and forth.
    struct FoundWay
    {
        uint32 Ms = 0;                  // when the member was last led along it
        float Tx = 0.0f, Ty = 0.0f;
        std::vector<BotCarryRules::Point> Points;
    };
    std::unordered_map<ObjectGuid, FoundWay> WaysFound;     // under RoundLock

    /// The living creatures of \a spawns on \a map.
    template <typename F>
    void ForSpawns(Map* map, std::vector<uint64> const& spawns, F&& fn)
    {
        for (uint64 const spawn : spawns)
        {
            auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second; ++it)
                if (Creature* const creature = it->second; creature && creature->IsInWorld() && creature->IsAlive())
                    fn(creature);
        }
    }

    /// The nearest member of \a group to \a creature and its distance.
    std::pair<Player*, float> NearestMember(Group const* group, Creature const* creature)
    {
        std::pair<Player*, float> best{ nullptr, std::numeric_limits<float>::max() };
        if (!group)
            return best;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == creature->GetMap())
                if (float const yd = member->GetExactDist(creature); yd < best.second)
                    best = { member, yd };
        return best;
    }

    /// Whether the pack carried into the gated \a boss can be gathered while its gate is still short (`BotGateOrders::GathersPack`): the party is projected to live through the pack alone (`BotGatherCapacity::FitsBeside`). Whether the tank holds
    /// what is left of it beside the boss is asked when the boss can be pulled (`BotPrepOrders::UpdateLeftover`).
    bool Opens(BotInstanceController& controller, Run& run, Player* tank, Creature const* boss, BotDungeonRoute::Route const* route)
    {
        if (!boss || !boss->IsAlive() || boss->IsInCombat())
            return false;
        std::vector<Creature*> pack;
        for (BotDungeonRoute::Pull const& pull : route->Pulls)
            if (BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == boss->GetEntry())
                ForSpawns(tank->GetMap(), pull.Spawns, [&](Creature* creature) { pack.push_back(creature); });
        double killSec = -1.0;
        // The pack is fought before the boss.
        Position const at = boss->GetPosition();
        return !pack.empty() && BotGatherCapacity::FitsBeside(controller, tank, run, {}, pack, killSec, &at);
    }

    /// Whether the pack carried into the gated \a boss is left alone for a use beside its way that a blow breaks
    /// (`BotGateRules::HoldsForPeace`): one `peace_holds` row as it begins, one `peace_over` as it ends. For a pack opened already the puller stands on its
    /// way to it (`PeaceWaits`): one `peace_waits` row as it stops, one `peace_walks_on` as it goes on.
    /// \a gathers: the draw of the pack gives the gate what it still lacks (`BotGateOrders::GathersPack`). While it does not, a pack that is opened
    /// and not struck is left alone too: the next pack's fight closes the spawns that need peace, and the boss would stay shut to the pack.
    bool LeftForPeace(BotInstanceController& controller, Run& run, Player* tank, Creature const* boss, BotDungeonRoute::Route const* route, bool gathers)
    {
        uint32 const entry = boss->GetEntry();
        uint32 const now = getMSTime();
        std::vector<Creature*> pack;
        float nearest = -1.0f;
        bool struck = false;
        for (BotDungeonRoute::Pull const& pull : route->Pulls)
            if (BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == entry)
                ForSpawns(tank->GetMap(), pull.Spawns, [&](Creature* creature)
                {
                    pack.push_back(creature);
                    struck = struck || BotWakeGate::FightsParty(creature, tank->GetGroup());
                    if (float const yd = tank->GetExactDist2d(creature); nearest < 0.0f || yd < nearest)
                        nearest = yd;
                });
        bool const opening = run.Carry.Opening.count(entry) != 0;
        BotGateOrders::Peace peace = pack.empty() || struck ? BotGateOrders::Peace() : BotGateOrders::PeaceLeft(controller, tank, run, pack, boss->GetPosition());
        if (opening && !gathers && !pack.empty() && !struck && BotGateOrders::LacksPeaceful(controller, tank, run, entry))
            peace = { std::max(peace.LeftMs, BotGateRules::PEACE_USE_MS), false };
        uint32 const leftMs = peace.LeftMs;
        float strikeYd = std::max(BotTankTools::GatherTag(tank).RangeYd, BotTankTools::PullRangeYd(tank));
        for (Creature const* const creature : pack)
            strikeYd = std::max(strikeYd, BotDungeonDetail::AggroRadius(creature, tank));
        // The pack is engaged from the puller's strike on, not from its contact. A speed gained for a few seconds does not carry the puller there.
        uint32 const drawMs = nearest > strikeYd ? uint32((nearest - strikeYd) / std::min(BotPaceOrders::FootSpeed(tank), BotPaceOrders::SteadySpeed(tank)) * 1000.0f) : 0;
        bool const atPack = nearest >= 0.0f && BotGateRules::AtPack(nearest, strikeYd, BotPaceOrders::FootSpeed(tank));
        uint32& since = run.Carry.PeaceHeldMs;
        uint32 const heldMs = since ? getMSTimeDiff(since, now) : 0;
        bool const holds = BotGateRules::HoldsForPeace(leftMs, drawMs, opening && run.Carry.PeaceWaits != entry, heldMs, peace.Known, atPack);
        if ((holds && !since) || (since && !leftMs))
            RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", holds ? "peace_holds" : "peace_over").UInt("boss", entry)
                .UInt("left_ms", leftMs).Bool("known", peace.Known).UInt("draw_ms", drawMs).UInt("held_ms", heldMs).Emit();
        if (bool const waits = holds && opening && !run.Pull.WalkCarryBoss.IsEmpty(); waits != (run.Carry.PeaceWaits == entry))
        {
            run.Carry.PeaceWaits = waits ? entry : 0;
            RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", waits ? "peace_waits" : "peace_walks_on").UInt("boss", entry)
                .UInt("left_ms", leftMs).Bool("known", peace.Known).UInt("draw_ms", drawMs).UInt("held_ms", heldMs).Emit();
        }
        if (!leftMs)
            since = 0;
        else if (holds && !since)
            since = now ? now : 1;
        return holds;
    }

    /// Whether the party takes the pack carried into \a boss beside it (`BotGatherCapacity::FitsBoss`, the boss pulled from the pack's stand): one
    /// `fits` or `refused` row.
    bool TakesPack(BotInstanceController& controller, Run& run, Player* tank, Creature const* boss, BotDungeonRoute::Route const* route)
    {
        std::vector<Creature*> pack;
        for (BotDungeonRoute::Pull const& pull : route->Pulls)
            if (BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == boss->GetEntry())
                ForSpawns(tank->GetMap(), pull.Spawns, [&](Creature* creature) { pack.push_back(creature); });
        if (pack.empty())
            return true;
        BotGatherCapacity::BossFit const fit = BotGatherCapacity::FitsBoss(controller, tank, run, pack, boss,
            BotCarryRules::STAND_YD / BotPaceOrders::FootSpeed(tank), true);
        RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", fit.Fits ? "fits" : "refused").UInt("boss", boss->GetEntry())
            .UInt("creatures", pack.size()).Real("proj_kill_s", fit.KillSec).Real("chance", fit.Chance).Real("tank_chance", fit.TankChance)
            .Real("added_chance", fit.Added).Real("saved_s", fit.SavedSec).Bool("waits", fit.Waits).Real("spare_s", fit.SpareSec).UInt("key_level", run.PullRoute.KeyLevel).Emit();
        return fit.Fits;
    }

    /// \a refused: the carry bosses whose pack the party does not take beside them; their carry is to be ended.
    void Decide(BotInstanceController& controller, Run& run, Player* tank, Map* map, BotDungeonRoute::Route const* route, std::set<uint32>& refused)
    {
        Run::CarryState& carry = run.Carry;
        uint32 const key = run.PullRoute.KeyLevel;
        std::set<uint32> bosses;
        if (route)
            for (BotDungeonRoute::Pull const& pull : route->Pulls)
                if (uint32 const into = BotDungeonRoute::CarriedInto(pull, key))
                    bosses.insert(into);
        if (!run.CarryAllowed && route && !carry.OffNamed)
        {
            carry.OffNamed = true;
            RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "off").Bool("carry", false).UInt("key_level", key).Emit();
        }
        if (!route || bosses.empty())
        {
            carry.Waiting.clear();
            carry.Deferred.clear();
            carry.Opening.clear();
            carry.HeldBosses.clear();
            return;
        }
        Group* const group = tank->GetGroup();
        // Whether no other route pull is left before the pack carried into a boss.
        auto const isNext = [&](uint32 entry)
        {
            return BotDungeonRoute::CarryIsNext(*route, entry, key, [&](uint64 spawn)
            {
                bool alive = false;
                ForSpawns(map, { spawn }, [&](Creature* creature)
                {
                    alive = alive || (!BotWakeGate::FightsParty(creature, group) && !carry.Waiting.count(creature->GetGUID())
                        && !BotAI::HoldsUnreachable(tank, creature->GetGUID()));
                });
                return alive;
            });
        };

        // Each carry boss: ready (it can be pulled now), done (it fought the party or died: its carry is over) or waiting.
        std::set<uint32> waits;
        for (uint32 const entry : bosses)
        {
            if (carry.Done.count(entry))
                continue;
            // The search takes one live state: a living boss first, else its corpse.
            Creature* boss = tank->FindNearestCreature(entry, CARRY_BOSS_SEARCH_YD, true);
            if (!boss)
                boss = tank->FindNearestCreature(entry, CARRY_BOSS_SEARCH_YD, false);
            if (boss && (!boss->IsAlive() || BotWakeGate::FightsParty(boss, group)))
            {
                carry.Done.insert(entry);
                carry.Opening.erase(entry);
                carry.Ready[entry] = ObjectGuid::Empty;
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "boss_done").UInt("boss", entry)
                    .Bool("alive", boss->IsAlive()).UInt("key_level", key).Emit();
                continue;
            }
            bool const pullable = boss && !boss->IsInCombat() && !boss->IsImmuneToPC() && !boss->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)
                && !boss->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE) && IsFightableHostile(tank, boss);
            bool const drawn = tank->IsInCombat() || run.Chain.ChainGathering;
            bool const gathers = boss && !pullable && !run.Wipe && BotGateOrders::GathersPack(controller, tank, run, entry);
            // Asked while the last of the pack before still fights the puller too: the use may be ordered in the tick the pack would be opened in.
            bool const asked = gathers || (boss && !pullable && !run.Wipe && carry.Opening.count(entry));
            bool const left = asked && LeftForPeace(controller, run, tank, boss, route, gathers);
            if (!asked && carry.PeaceWaits == entry)
                carry.PeaceWaits = 0;
            // Once its pack is gathered for the gate's last uses the boss stays ready until it can be pulled; a wipe ends it.
            if (pullable || !boss || run.Wipe)
                carry.Opening.erase(entry);
            else if (gathers && !left && !carry.Opening.count(entry) && Opens(controller, run, tank, boss, route))
                carry.Opening.insert(entry);
            else if (carry.Opening.count(entry) && BotGateRules::LeavesPack(true, drawn, gathers && !left))
            {
                carry.Opening.erase(entry);
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "opening_left").UInt("boss", entry).Emit();
            }
            bool const soon = boss && !boss->IsInCombat()
                && BotCarryRules::ComesSoon(InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss));
            bool ready = pullable || soon || carry.Opening.count(entry);
            // Weighed once its pack is the party's next pull, also while the party still fights: a pack not taken beside the boss is
            // an ordinary pull then, free to be brought to that fight.
            if (boss && (ready || !boss->IsInCombat()) && !run.Wipe && !carry.Weighed.count(entry) && isNext(entry))
            {
                carry.Weighed.insert(entry);
                if (!TakesPack(controller, run, tank, boss, route))
                {
                    refused.insert(entry);
                    carry.Opening.erase(entry);
                    ready = false;
                }
            }
            auto const it = carry.Ready.find(entry);
            bool const wasReady = it != carry.Ready.end() && !it->second.IsEmpty();
            if (it == carry.Ready.end() || wasReady != ready)
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", !ready ? "boss_waits" : pullable ? "boss_ready" : soon ? "boss_soon" : "boss_opening").UInt("boss", entry)
                    .Bool("carry", true).Bool("found", boss != nullptr).Bool("immune", boss && boss->IsImmuneToPC()).Bool("in_combat", boss && boss->IsInCombat())
                    .UInt("key_level", key).Real("yd", boss ? tank->GetExactDist(boss) : -1.0f).Emit();
            carry.Ready[entry] = ready ? boss->GetGUID() : ObjectGuid::Empty;
            if (!ready)
                waits.insert(entry);
        }

        // A waiting creature the party fights now was woken before its boss could be pulled.
        for (auto const& [guid, entry] : carry.Waiting)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                && BotWakeGate::FightsParty(creature, group) && carry.Woken.insert(guid).second)
            {
                auto const [member, yd] = NearestMember(group, creature);
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "woken").UInt("boss", entry)
                    .Bool("carried", BotCarryOrders::IntoOf(run, creature) != 0).UInt("entry", creature->GetEntry()).Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId())
                    .Str("nearest", member ? member->GetName() : std::string()).Real("nearest_yd", member ? yd : -1.0f)
                    .Str("victim", creature->GetVictim() ? creature->GetVictim()->GetName() : std::string()).UInt("pull_n", run.Pulls)
                    .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
            }

        // The waiting creatures: the carried pulls of a waiting boss, the deferred pulls of a boss not done, the creatures
        // standing beside a carried one.
        std::map<ObjectGuid, uint32> waiting;
        std::vector<Creature*> carried;
        auto const wait = [&](Creature* creature, uint32 entry)
        {
            if (!BotWakeGate::FightsParty(creature, group))
                waiting.emplace(creature->GetGUID(), entry);
        };
        for (BotDungeonRoute::Pull const& pull : route->Pulls)
            if (uint32 const into = BotDungeonRoute::CarriedInto(pull, key); into && waits.count(into))
                ForSpawns(map, pull.Spawns, [&](Creature* creature)
                {
                    wait(creature, into);
                    if (!BotWakeGate::FightsParty(creature, group))
                        carried.push_back(creature);
                });
        for (auto it = carry.Deferred.begin(); it != carry.Deferred.end();)
        {
            if (carry.Done.count(it->second))
            {
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "deferred_released").UInt("route_pull", it->first)
                    .UInt("boss", it->second).Emit();
                it = carry.Deferred.erase(it);
                continue;
            }
            for (BotDungeonRoute::Pull const& pull : route->Pulls)
                if (pull.Number == it->first)
                    ForSpawns(map, pull.Spawns, [&](Creature* creature) { wait(creature, it->second); });
            ++it;
        }
        if (!carried.empty())
            for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
            {
                if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || waiting.count(creature->GetGUID())
                    || !creature->HasReactState(REACT_AGGRESSIVE) || IsEncounterBoss(creature) || !IsFightableHostile(tank, creature))
                    continue;
                for (Creature const* c : carried)
                    if (creature->GetExactDist(c) <= CARRY_NEIGHBOUR_YD)
                    {
                        uint32 const entry = waiting.at(c->GetGUID());
                        waiting.emplace(creature->GetGUID(), entry);
                        if (carry.Named.insert(creature->GetGUID()).second)
                            RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "neighbour_waits").UInt("boss", entry)
                                .UInt("entry", creature->GetEntry()).Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId())
                                .UInt("beside_spawn", c->GetSpawnId()).Real("yd", creature->GetExactDist(c)).Emit();
                        break;
                    }
            }
        carry.Waiting = std::move(waiting);

        // The bosses the puller holds: a carried pull of it still lives and does not fight the party (its gather comes
        // first), bounded once the boss is ready.
        uint32 const now = getMSTime();
        carry.HeldBosses.clear();
        for (uint32 const entry : bosses)
        {
            if (carry.Done.count(entry))
                continue;
            bool living = false;
            for (BotDungeonRoute::Pull const& pull : route->Pulls)
                if (BotDungeonRoute::CarriedInto(pull, key) == entry)
                    ForSpawns(map, pull.Spawns, [&](Creature* creature) { living = living || !BotWakeGate::FightsParty(creature, group); });
            if (!living)
                continue;
            // The bound runs from when the carry is the party's next pull, or the tank stands at the boss: a boss that can be
            // pulled all along is ready pulls before its carry comes.
            Creature const* const boss = carry.Ready[entry].IsEmpty() || carry.Opening.count(entry) ? nullptr
                : ObjectAccessor::GetCreature(*tank, carry.Ready[entry]);
            bool const counts = boss && (carry.ReadyHeldMs.count(entry) || tank->GetExactDist2d(boss) <= CARRY_AT_BOSS_YD
                || isNext(entry));
            if (counts && !carry.ReadyHeldMs.count(entry))
                carry.ReadyHeldMs[entry] = now ? now : 1;
            if (counts && getMSTimeDiff(carry.ReadyHeldMs[entry], now) >= CARRY_BOSS_HOLD_MS)
            {
                if (carry.ReadyHeldMs[entry] != 0xFFFFFFFF)
                    RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "boss_hold_bound").UInt("boss", entry)
                        .UInt("key_level", key).Emit();
                carry.ReadyHeldMs[entry] = 0xFFFFFFFF;
                continue;
            }
            carry.HeldBosses.insert(entry);
        }
    }
}

namespace
{
    /// The route \a pulls are carried no more: they are ordinary route pulls for the rest of the run.
    void EndCarry(Run& run, std::set<uint32> const& pulls)
    {
        Run::CarryState& carry = run.Carry;
        uint32 const key = run.PullRoute.KeyLevel;
        bool const same = run.PullRoute.Route == run.PullRoute.Guide;
        run.PullRoute.Guide = std::make_shared<BotDungeonRoute::Route const>(BotDungeonRoute::WithoutCarry(*run.PullRoute.Guide, pulls));
        run.PullRoute.Route = same ? run.PullRoute.Guide
            : std::make_shared<BotDungeonRoute::Route const>(BotDungeonRoute::WithoutCarry(*run.PullRoute.Route, pulls));
        // A pull deferred behind a carry with nothing left of it waits no more.
        for (auto it = carry.Deferred.begin(); it != carry.Deferred.end();)
            if (std::none_of(run.PullRoute.Route->Pulls.begin(), run.PullRoute.Route->Pulls.end(), [&](BotDungeonRoute::Pull const& pull)
                { return BotDungeonRoute::CarriedInto(pull, key) == it->second; }))
                it = carry.Deferred.erase(it);
            else
                ++it;
    }

    /// Ends the carry of the route pulls the puller's walk has no way round (`BotCarryRules::Shut`): they are ordinary route pulls
    /// for the rest of the run. Before the run's route is read in this tick.
    void EndShutCarry(Run& run, Player* tank, uint32 now)
    {
        Run::CarryState& carry = run.Carry;
        if (!carry.Shut.Ends(now) || !run.PullRoute.Route || !run.PullRoute.Guide)
            return;
        std::vector<Creature*> creatures;
        for (ObjectGuid const& guid : carry.ShutBy)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid))
                creatures.push_back(creature);
        carry.Shut = {};
        carry.ShutBy.clear();
        BotCarryOrders::EndsFor(run, tank, creatures, "no_way_round");
    }
}

void BotCarryOrders::NoteShut(Run& run, std::vector<Creature*> const& creatures, uint32 now)
{
    run.Carry.Shut.Note(now);
    run.Carry.ShutBy.clear();
    for (Creature const* const creature : creatures)
        run.Carry.ShutBy.insert(creature->GetGUID());
}

bool BotCarryOrders::EndsFor(Run& run, Player* tank, std::vector<Creature*> const& creatures, char const* result)
{
    if (!run.PullRoute.Route || !run.PullRoute.Guide)
        return false;
    std::vector<BotDungeonRoute::Blocker> blockers;
    for (Creature const* const creature : creatures)
        if (auto const waits = run.Carry.Waiting.find(creature->GetGUID()); waits != run.Carry.Waiting.end())
            blockers.push_back({ creature->GetSpawnId(), waits->second });
    std::set<uint32> const pulls = BotDungeonRoute::PullsToFight(*run.PullRoute.Route, run.PullRoute.KeyLevel, blockers);
    if (pulls.empty())
        return false;
    for (Creature const* const creature : creatures)
        run.Carry.Waiting.erase(creature->GetGUID());
    for (BotDungeonRoute::Pull const& pull : run.PullRoute.Route->Pulls)
        if (pulls.count(pull.Number))
            ForSpawns(tank->GetMap(), pull.Spawns, [&run](Creature* creature) { run.Carry.Waiting.erase(creature->GetGUID()); });
    EndCarry(run, pulls);
    std::ostringstream numbers, spawns;
    for (uint32 const number : pulls)
        numbers << (numbers.tellp() > 0 ? "," : "") << number;
    for (BotDungeonRoute::Blocker const& blocker : blockers)
        spawns << (spawns.tellp() > 0 ? "," : "") << blocker.Spawn;
    RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", result).Str("route_pulls", numbers.str())
        .Str("blockers", spawns.str()).UInt("key_level", run.PullRoute.KeyLevel).Emit();
    return true;
}

namespace
{
    /// The puller pulls a carried creature that stands off from the boss to itself (`BotCarryRules::PullsBeside`), the farthest first:
    /// there it dies to the cleave on the boss.
    void PullInCarried(Run& run, Player* tank, uint32 now)
    {
        Run::CarryState& carry = run.Carry;
        Creature* const boss = carry.Boss.IsEmpty() || !tank->IsAlive() ? nullptr : ObjectAccessor::GetCreature(*tank, carry.Boss);
        if (!boss || !boss->IsAlive() || !sBotMgr->IsBotLoggedIn(tank->GetGUID()))
        {
            carry.StillMs.clear();
            return;
        }
        Group const* const group = tank->GetGroup();
        bool const holdsBoss = boss->GetVictim() == tank && !tank->isMoving() && !boss->isMoving() && tank->IsWithinMeleeRange(boss);
        bool const casts = boss->IsNonMeleeSpellCast(false) || tank->IsNonMeleeSpellCast(false);
        Creature* pick = nullptr;
        float pickYd = 0.0f;
        uint32 spell = 0;
        for (ObjectGuid const& guid : carry.Carried)
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            float const gapYd = creature && creature->IsAlive() ? creature->GetDistance(boss) : 0.0f;
            if (!creature || !creature->IsAlive() || creature->isMoving() || gapYd <= BotCarryRules::PULL_GAP_YD || !BotWakeGate::FightsParty(creature, group))
            {
                carry.StillMs.erase(guid);
                continue;
            }
            uint32 const since = carry.StillMs.try_emplace(guid, now ? now : 1).first->second;
            if (gapYd <= pickYd || !BotCarryRules::PullsBeside(holdsBoss, casts, gapYd, getMSTimeDiff(since, now)))
                continue;
            if (uint32 const ready = BotTankTools::ReadyPull(tank, creature))
            {
                pick = creature;
                pickYd = gapYd;
                spell = ready;
            }
        }
        if (!pick || (carry.PullFailedMs && getMSTimeDiff(carry.PullFailedMs, now) < CARRY_PULL_RETRY_MS))
            return;
        BotAI::FaceForAction(tank, pick);
        SpellCastResult const result = tank->CastSpell(pick, spell, CastSpellExtraArgs());
        carry.PullFailedMs = result == SPELL_CAST_OK ? 0 : (now ? now : 1);
        RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "pull_in" : "pull_in_failed")
            .UInt("boss", boss->GetEntry()).UInt("entry", pick->GetEntry()).Str("name", pick->GetName()).Real("boss_yd", pickYd)
            .Real("creature_yd", tank->GetDistance(pick)).UInt("spell", spell).UInt("cast_result", uint32(result))
            .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    }
}

void BotCarryOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const runPtr = controller.FindRun(groupGuid);
        if (!runPtr || map->GetId() != runPtr->MapId)
            continue;
        Run& run = *runPtr;
        Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        if (!tank || !tank->IsInWorld())
            continue;
        if (run.Carry.PlanMs && getMSTimeDiff(run.Carry.PlanMs, now) < CARRY_PLAN_MS)
            continue;
        run.Carry.PlanMs = now ? now : 1;
        EndShutCarry(run, tank, now);
        std::set<uint32> refused, pulls;
        Decide(controller, run, tank, map, BotPullerOrders::RunRoute(tank, run), refused);
        PullInCarried(run, tank, now);
        // The boss waits a last time in this decision, so nothing is gathered for it before the next one.
        if (!refused.empty() && run.PullRoute.Route && run.PullRoute.Guide)
        {
            for (BotDungeonRoute::Pull const& pull : run.PullRoute.Route->Pulls)
                if (refused.count(BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel)))
                    pulls.insert(pull.Number);
            EndCarry(run, pulls);
        }
    }
}

uint32 BotCarryOrders::IntoOf(Run const& run, Creature const* creature)
{
    BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
    BotDungeonRoute::Pull const* const pull = route && creature ? route->PullOfSpawn(creature->GetSpawnId()) : nullptr;
    return pull ? BotDungeonRoute::CarriedInto(*pull, run.PullRoute.KeyLevel) : 0;
}

bool BotCarryOrders::HoldsBoss(Run const& run, Creature const* boss)
{
    return boss && run.Carry.HeldBosses.count(boss->GetEntry()) != 0;
}

namespace
{
    /// The walk to a boss that is not attackable yet is measured this often.
    constexpr uint32 WAKE_WALK_KEEP_MS = 1000;
}

bool BotCarryOrders::LeavesForBoss(Player* tank, Run& run, Creature* boss, uint32 leadMs)
{
    if (!boss || !boss->IsAlive() || boss->IsInCombat() || !boss->IsImmuneToPC() || boss->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)
        || boss->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE) || !BotDungeonDetail::WaitsHostile(tank, boss, BotWayRules::WAKES_SOON_MS))
        return false;
    uint32 const inMs = BotCarryRules::WithLead(InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss), leadMs);
    float const speed = BotPaceOrders::FootSpeed(tank);
    // The way is looked for only when one twice the straight line would do.
    float const straightYd = tank->GetExactDist2d(boss);
    if (!BotCarryRules::LeavesForBoss(inMs, 2.0f * straightYd, speed))
        return false;
    // The pull's walk keeps to the route's corridor, which is longer than the shortest path.
    uint32 const now = getMSTime();
    if (!run.Carry.WakeWalkMs || getMSTimeDiff(run.Carry.WakeWalkMs, now) >= WAKE_WALK_KEEP_MS)
    {
        run.Carry.WakeWalkMs = now ? now : 1;
        BotPullApproach::RoundWay const corridor = BotPullApproachOrders::CorridorRound(tank, run,
            { boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ() }, {});
        Movement::PointsArray path;
        run.Carry.WakeWalkYd = corridor.Found ? corridor.Length : straightYd;
        if (!corridor.Found && BotSteer::WalkedPath(tank, boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ(), path))
        {
            run.Carry.WakeWalkYd = 0.0f;
            for (std::size_t i = 1; i < path.size(); ++i)
                run.Carry.WakeWalkYd += (path[i] - path[i - 1]).length();
        }
    }
    return BotCarryRules::LeavesForBoss(inMs, std::max(0.0f, run.Carry.WakeWalkYd - tank->GetMeleeRange(boss)), speed);
}

bool BotCarryOrders::Waits(Run const& run, Creature const* creature)
{
    return creature && run.Carry.Waiting.count(creature->GetGUID()) != 0;
}

Creature* BotCarryOrders::ReadyBoss(Player* tank, Run const& run, uint32 entry)
{
    auto const it = run.Carry.Ready.find(entry);
    if (!tank || it == run.Carry.Ready.end() || it->second.IsEmpty() || run.Carry.Done.count(entry))
        return nullptr;
    Creature* const boss = ObjectAccessor::GetCreature(*tank, it->second);
    return boss && boss->IsAlive() && !boss->IsInCombat() ? boss : nullptr;
}

void BotCarryOrders::NothingDrawn(Run& run, Player* tank)
{
    uint32 const entry = run.Pull.WalkCarryBoss.GetEntry();
    // A patrol that shut the way is gone on the next walk.
    bool const again = BotCarryRules::GathersAgain(++run.Carry.NothingDrawn[entry]);
    if (!again)
    {
        run.Carry.Done.insert(entry);
        run.Carry.Opening.erase(entry);
        run.Carry.HeldBosses.erase(entry);
        run.Carry.Ready[entry] = ObjectGuid::Empty;
    }
    RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "nothing_drawn").Bool("again", again).UInt("boss", entry)
        .UInt("key_level", run.PullRoute.KeyLevel).UInt("legs", run.Pull.WalkLegs.size()).Emit();
}

bool BotCarryOrders::Defer(Run& run, Player* tank, Creature* head, Creature* blocker)
{
    BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
    BotDungeonRoute::Pull const* const pull = route && head ? route->PullOfSpawn(head->GetSpawnId()) : nullptr;
    auto const by = blocker ? run.Carry.Waiting.find(blocker->GetGUID()) : run.Carry.Waiting.end();
    if (!pull || by == run.Carry.Waiting.end() || BotDungeonRoute::CarriedInto(*pull, run.PullRoute.KeyLevel))
        return false;
    uint32 const boss = by->second;
    run.Carry.Deferred[pull->Number] = boss;
    ForSpawns(tank->GetMap(), pull->Spawns, [&](Creature* creature)
    {
        if (!BotWakeGate::FightsParty(creature, tank->GetGroup()))
            run.Carry.Waiting.emplace(creature->GetGUID(), boss);
    });
    RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "defer").UInt("route_pull", pull->Number).UInt("boss", boss)
        .UInt("head_spawn", head->GetSpawnId()).Str("head", head->GetName()).UInt("blocker_spawn", blocker->GetSpawnId())
        .Str("blocker", blocker->GetName()).Real("blocker_yd", tank->GetExactDist(blocker)).UInt("pull_n", run.Pulls).Emit();
    return true;
}

namespace
{
    /// Whether \a bot walks without the tank: a living member out of the fight, farther than `LONE_WALK_YD` from the living tank
    /// of a keystone run on its pull route, or any member of a wiped party, or on a walk that
    /// goes round every creature (\a all): that one also while the party's fight has the member in combat.
    bool WalksAlone(Player* bot, BotInstanceController::Run& run, bool all)
    {
        if (run.Tank.IsEmpty() || !bot->IsAlive() || (bot->IsInCombat() && !all) || !run.PullRoute.KeyLevel)
            return false;
        Player* const tank = run.Tank == bot->GetGUID() ? nullptr : ObjectAccessor::GetPlayer(*bot, run.Tank);
        return BotCarryRules::GoesRoundAll(run.Wipe || all, tank && tank->IsAlive() ? tank->GetExactDist2d(bot) : -1.0f, LONE_WALK_YD);
    }
}

bool BotCarryOrders::WaypointRound(Player* bot, float x, float y, float z, float& wx, float& wy, float& wz, char const* caller, bool all)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId())
        return false;
    // A member away for a spawn or a boon is on its own way until it is back.
    bool const alone = WalksAlone(bot, *entry, all || entry->Gates.Away.count(bot->GetGUID()));
    if (entry->Carry.Waiting.empty() && !alone)
        return false;

    // The last answer per member is kept while the member and its target stay put: the callers ask every update while a
    // walk is re-issued, and the walked path of a far target is a wide navmesh search.
    uint32 const now = getMSTime();
    std::optional<RoundAnswer> found;       // the point of a way over the floor to the same end, not reached yet
    {
        std::lock_guard<std::mutex> lock(RoundLock);
        auto const kept = RoundKept.find(bot->GetGUID());
        if (kept != RoundKept.end() && kept->second.FoundMs && getMSTimeDiff(kept->second.FoundMs, now) < CARRY_ROUND_WAY_MS
            && std::hypot(kept->second.Tx - x, kept->second.Ty - y) <= CARRY_ROUND_KEEP_YD
            && bot->GetExactDist2d(kept->second.Wx, kept->second.Wy) > CARRY_ROUND_REACHED_YD)
            found = kept->second;
        if (kept != RoundKept.end() && getMSTimeDiff(kept->second.Ms, now) < CARRY_ROUND_KEEP_MS
            && std::hypot(kept->second.Bx - bot->GetPositionX(), kept->second.By - bot->GetPositionY()) <= CARRY_ROUND_KEEP_YD
            && std::hypot(kept->second.Tx - x, kept->second.Ty - y) <= CARRY_ROUND_KEEP_YD)
        {
            if (!kept->second.Round)
                return false;
            wx = kept->second.Wx;
            wy = kept->second.Wy;
            wz = kept->second.Wz;
            return true;
        }
    }
    auto const keep = [&](bool round, uint32 foundMs = 0)
    {
        std::lock_guard<std::mutex> lock(RoundLock);
        RoundKept[bot->GetGUID()] = { now ? now : 1, bot->GetPositionX(), bot->GetPositionY(), x, y, round, wx, wy, wz, foundMs };
        return round;
    };

    struct Waiter
    {
        BotPullApproach::Threat Disk;
        float Z = 0.0f;
        ObjectGuid Guid = ObjectGuid::Empty;
        bool Walks = false;             // a creature under way, or where its walk leads
    };
    std::vector<Waiter> waiters;
    for (auto const& [guid, boss] : entry->Carry.Waiting)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive() && !creature->IsInCombat())
            waiters.push_back({ { creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, bot) + CARRY_ROUND_MARGIN_YD,
                creature->GetSpawnId() }, creature->GetPositionZ(), guid });
    // A member on its own way (an errand's way out and back) goes round every creature nobody has pulled yet: where it stands
    // and where its walk ends.
    if (alone)
        for (auto const& [spawnId, creature] : bot->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || entry->Carry.Waiting.count(creature->GetGUID())
                || !creature->HasReactState(REACT_AGGRESSIVE) || !IsFightableHostile(bot, creature)
                || creature->GetExactDist2d((bot->GetPositionX() + x) / 2.0f, (bot->GetPositionY() + y) / 2.0f)
                    > bot->GetExactDist2d(x, y) / 2.0f + LONE_WALK_SEARCH_YD)
                continue;
            bool const moves = creature->isMoving() && !creature->movespline->Finalized();
            float const radius = AggroRadius(creature, bot) + (moves ? BotWayRules::PATROL_MARGIN_YD : CARRY_ROUND_MARGIN_YD);
            waiters.push_back({ { creature->GetPositionX(), creature->GetPositionY(), radius, spawnId }, creature->GetPositionZ(), ObjectGuid::Empty,
                moves || PatrolPathOf(creature) != 0 });
            if (moves)
            {
                G3D::Vector3 const end = creature->movespline->FinalDestination();
                waiters.push_back({ { end.x, end.y, radius, spawnId }, end.z, ObjectGuid::Empty, true });
            }
        }
    // An errand goes round the walk of a patrol too, where the floor leaves room for it.
    std::vector<Waiter> walks;
    if (all && entry->PullRoute.KeyLevel)
        for (auto const& [spawnId, creature] : bot->GetMap()->GetCreatureBySpawnIdStore())
        {
            uint32 const path = creature && creature->IsInWorld() && creature->IsAlive() && creature->HasReactState(REACT_AGGRESSIVE)
                && bot->GetExactDist2d(creature) <= BOT_DUNGEON_ROAM_SEARCH_YARDS && IsFightableHostile(bot, creature) ? PatrolPathOf(creature) : 0;
            if (path)
                for (BotPatrolRules::TrackPoint const& place : BotPatrolRules::Spread(PatrolTrackOf(creature, path, ERRAND_WALK_SEC), ERRAND_WALK_APART_YD))
                    walks.push_back({ { place.X, place.Y, AggroRadius(creature, bot) + CARRY_ROUND_MARGIN_YD, spawnId }, place.Z });
        }
    std::vector<BotPullApproach::Threat> threats;
    for (Waiter const& w : waiters)
        threats.push_back(w.Disk);
    // The disks a stretch of the walk at heights [lo, hi] passes on its own floor (a disk on the floor above or below is
    // not walked into).
    auto const onFloor = [&](float lo, float hi)
    {
        std::vector<BotPullApproach::Threat> out;
        for (Waiter const& w : waiters)
            if (w.Z >= lo - CARRY_ROUND_FLOOR_YD && w.Z <= hi + CARRY_ROUND_FLOOR_YD)
                out.push_back(w.Disk);
        return out;
    };
    uint32 nearestSpawn = 0;
    float nearestYd = -1.0f;
    auto const row = [&](char const* result, uint32 points, std::size_t at)
    {
        BotEvent("Travel", "carry", "round").Bot(bot).Str("caller", caller ? caller : "").Str("result", result).UInt("threats", uint32(threats.size()))
            .UInt("points", points).UInt("enter", uint32(at)).Real("to_x", x).Real("to_y", y)
            .Real("way_x", wx).Real("way_y", wy).UInt("nearest_spawn", nearestSpawn).Real("nearest_rim_yd", nearestYd).Emit();
    };
    if (threats.empty() && walks.empty())
        return keep(false);

    // On along the way found before, while no creature that stands reaches what is left of it.
    std::vector<BotCarryRules::Point> onWay;
    {
        std::lock_guard<std::mutex> lock(RoundLock);
        if (auto const way = WaysFound.find(bot->GetGUID()); way != WaysFound.end())
        {
            if (all && getMSTimeDiff(way->second.Ms, now) < CARRY_ROUND_WAY_MS && std::hypot(way->second.Tx - x, way->second.Ty - y) <= CARRY_ROUND_KEEP_YD)
                onWay = BotCarryRules::WayLeft({ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() }, way->second.Points, CARRY_ROUND_REACHED_YD);
            WaysFound.erase(way);
        }
    }
    auto const follow = [&](std::vector<BotCarryRules::Point> points)
    {
        wx = points.front().X;
        wy = points.front().Y;
        wz = points.front().Z;
        std::lock_guard<std::mutex> lock(RoundLock);
        WaysFound[bot->GetGUID()] = { now, x, y, std::move(points) };
    };
    if (!onWay.empty())
    {
        BotPullApproach::Point at{ bot->GetPositionX(), bot->GetPositionY() };
        float atZ = bot->GetPositionZ();
        std::vector<BotCarryRules::Point> legs = onWay;
        legs.push_back({ x, y, z });
        bool met = false;
        for (BotCarryRules::Point const& leg : legs)
        {
            for (Waiter const& w : waiters)
            {
                if (w.Walks || w.Z < std::min(atZ, leg.Z) - CARRY_ROUND_FLOOR_YD || w.Z > std::max(atZ, leg.Z) + CARRY_ROUND_FLOOR_YD)
                    continue;
                // The place the walk leads to, and the member's own, may lie in a creature's reach: only a way deeper into it is shut.
                BotPullApproach::Threat disk = w.Disk;
                disk.Radius = std::min({ disk.Radius, std::max(0.0f, bot->GetExactDist2d(disk.X, disk.Y) - 0.1f), std::max(0.0f, float(std::hypot(x - disk.X, y - disk.Y)) - 0.1f) });
                met = met || BotPullApproach::FirstOnSegment(at, { leg.X, leg.Y }, { disk }) >= 0;
            }
            at = { leg.X, leg.Y };
            atZ = leg.Z;
        }
        if (!met)
        {
            uint32 const left = uint32(onWay.size());
            follow(std::move(onWay));
            row("way_on", left, 0);
            return keep(true, now ? now : 1);
        }
    }

    // The path the walk follows (BotSteer::WalkedPath: the wider search's way when the production path is cut short): the
    // first of its segments that enters a disk on its floor. The member walks the path up to the point before it, then from
    // there round the disk to the first path point past it.
    Movement::PointsArray points;
    if (!BotSteer::WalkedPath(bot, x, y, z, points))
    {
        row("no_path", uint32(points.size()), 0);
        return keep(false);
    }
    auto const pathYd = [&](std::size_t last)
    {
        float yd = 0.0f;
        for (std::size_t i = 1; i <= last && i < points.size(); ++i)
            yd += std::hypot(points[i].x - points[i - 1].x, points[i].y - points[i - 1].y);
        return yd;
    };
    // A member waits for a patrol rather than go far round it; the puller's meeting with one is a pull.
    bool const waitsForWalk = all && bot->GetGUID() != entry->Tank;
    // How near the walked path comes to each disk's rim (negative: inside), for the row.
    for (std::size_t i = 0; i + 1 < points.size(); ++i)
        for (Waiter const& w : waiters)
        {
            float const dx = points[i + 1].x - points[i].x, dy = points[i + 1].y - points[i].y;
            float const len2 = dx * dx + dy * dy;
            float const f = len2 > 0.0f ? std::clamp(((w.Disk.X - points[i].x) * dx + (w.Disk.Y - points[i].y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
            float const rim = std::hypot(points[i].x + f * dx - w.Disk.X, points[i].y + f * dy - w.Disk.Y) - w.Disk.Radius;
            if (!nearestSpawn || rim < nearestYd)
            {
                nearestYd = rim;
                nearestSpawn = uint32(w.Disk.Id);
            }
        }
    if (!walks.empty())
    {
        std::size_t const standing = waiters.size();
        waiters.insert(waiters.end(), walks.begin(), walks.end());
        BotPullApproach::Point const here{ bot->GetPositionX(), bot->GetPositionY() };
        std::vector<BotPullApproach::Threat> disks = onFloor(std::min(bot->GetPositionZ(), z), std::max(bot->GetPositionZ(), z));
        waiters.resize(standing);
        for (BotPullApproach::Threat& disk : disks)
            disk.Radius = std::min(disk.Radius, std::max(0.0f, std::hypot(disk.X - here.first, disk.Y - here.second) - 0.1f));
        bool meets = false;
        for (std::size_t i = 0; i + 1 < points.size() && !meets; ++i)
            meets = BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, disks) >= 0;
        // The last point of the path within the search's range that lies off them all.
        std::size_t last = points.size();
        while (meets && last-- > 1)
            if (std::hypot(points[last].x - here.first, points[last].y - here.second) <= LONE_WALK_FLOOR_YD
                && std::ranges::none_of(disks, [&](BotPullApproach::Threat const& disk) { return std::hypot(points[last].x - disk.X, points[last].y - disk.Y) <= disk.Radius; }))
                break;
        if (meets && last > 0 && last < points.size())
        {
            BotPullApproach::RoundWay const way = BotPullApproachOrders::FloorRound(bot, { points[last].x, points[last].y }, disks);
            if (way.Found && (!waitsForWalk || BotCarryRules::GoesRoundWalk(way.Length, pathYd(last))))
            {
                std::vector<BotCarryRules::Point> legs;
                for (BotPullApproach::WalkPoint const& p : way.Waypoints)
                    legs.push_back({ p.X, p.Y, p.Z });
                legs = BotCarryRules::WayLeft({ here.first, here.second, bot->GetPositionZ() }, std::move(legs), CARRY_ROUND_REACHED_YD);
                if (!legs.empty())
                {
                    follow(std::move(legs));
                    row("off_walk", uint32(way.Waypoints.size()), last);
                    return keep(true, now ? now : 1);
                }
            }
            else if (way.Found)
                row("walk_long", uint32(way.Waypoints.size()), last);
        }
        if (meets)
            row("on_walk", uint32(points.size()), last);
        if (threats.empty())
            return keep(false);
    }
    auto const inside = [&](G3D::Vector3 const& p)
    {
        for (Waiter const& w : waiters)
            if (std::fabs(p.z - w.Z) <= CARRY_ROUND_FLOOR_YD && std::hypot(p.x - w.Disk.X, p.y - w.Disk.Y) <= w.Disk.Radius)
                return true;
        return false;
    };
    std::size_t enter = points.size();
    for (std::size_t i = 0; i + 1 < points.size() && enter == points.size(); ++i)
        if (BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y },
            onFloor(std::min(points[i].z, points[i + 1].z), std::max(points[i].z, points[i + 1].z))) >= 0)
            enter = i;
    if (enter == points.size())
    {
        row("clear", uint32(points.size()), enter);
        return keep(false);
    }
    BotPullApproach::Point const from{ bot->GetPositionX(), bot->GetPositionY() };
    // On its own way: the shortest way over the floor from where it stands, which may lead back out of a pocket first. Asked again on the way
    // it leads on along the same one.
    // To a far goal it is searched to the last point of the path within its range that no creature reaches.
    BotPullApproach::Point to{ x, y };
    bool searches = alone;
    if (alone && std::hypot(x - from.first, y - from.second) > LONE_WALK_FLOOR_YD)
    {
        std::size_t last = points.size();
        while (--last > enter && (inside(points[last]) || std::hypot(points[last].x - from.first, points[last].y - from.second) > LONE_WALK_FLOOR_YD))
            ;
        to = { points[last].x, points[last].y };
        searches = last > enter;
    }
    if (searches)
    {
        std::vector<BotPullApproach::Threat> disks = onFloor(std::min(bot->GetPositionZ(), z), std::max(bot->GetPositionZ(), z));
        for (BotPullApproach::Threat& disk : disks)
            disk.Radius = std::min(disk.Radius, std::max(0.0f, std::hypot(disk.X - from.first, disk.Y - from.second) - 0.1f));
        BotPullApproach::RoundWay const way = BotPullApproachOrders::FloorRound(bot, to, disks);
        // Only a patrol is on the straight way: the member goes there and waits for it.
        auto const standsOn = [&](Waiter const& w)
        {
            for (std::size_t i = 0; !w.Walks && i + 1 < points.size(); ++i)
                if (w.Z >= std::min(points[i].z, points[i + 1].z) - CARRY_ROUND_FLOOR_YD && w.Z <= std::max(points[i].z, points[i + 1].z) + CARRY_ROUND_FLOOR_YD
                    && BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, { w.Disk }) >= 0)
                    return true;
            return false;
        };
        std::size_t end = points.size() - 1;
        while (end > enter && std::hypot(points[end].x - to.first, points[end].y - to.second) > 0.5f)
            --end;
        if (way.Found && waitsForWalk && !BotCarryRules::GoesRoundWalk(way.Length, pathYd(end > enter ? end : points.size() - 1))
            && std::none_of(waiters.begin(), waiters.end(), standsOn))
        {
            row("walk_long", uint32(way.Waypoints.size()), enter);
            return keep(false);
        }
        for (BotPullApproach::WalkPoint const& p : way.Waypoints)
            if (way.Found && std::hypot(p.X - from.first, p.Y - from.second) > CARRY_ROUND_REACHED_YD)
            {
                wx = p.X;
                wy = p.Y;
                wz = p.Z;
                row("floor", uint32(way.Waypoints.size()), enter);
                return keep(true, now ? now : 1);
            }
    }
    // The path up to the first creature would lead back from the way found a moment ago, and the search from there on it again.
    if (found)
    {
        wx = found->Wx;
        wy = found->Wy;
        wz = found->Wz;
        row("floor_on", uint32(points.size()), enter);
        return keep(true, found->FoundMs);
    }
    if (std::hypot(points[enter].x - from.first, points[enter].y - from.second) > CARRY_ROUND_REACHED_YD * 2.0f)
    {
        wx = points[enter].x;
        wy = points[enter].y;
        wz = points[enter].z;
        row("before", uint32(points.size()), enter);
        return keep(true);
    }
    std::size_t exit = enter + 1;
    while (exit + 1 < points.size() && inside(points[exit]))
        ++exit;
    // Disks that overlap are gone round as one (a pack's creatures stand a few yards apart: a rim point of one lies in the
    // next and every side reads blocked): the smallest disk holding both, until none overlap.
    // A member alone reads every creature of the floor: only the disks its path enters are joined, the others stay apart (joined
    // with their neighbours they would cover the dungeon).
    std::vector<BotPullApproach::Threat> merged = threats, apart;
    if (alone)
    {
        auto const entered = [&](BotPullApproach::Threat const& disk)
        {
            for (std::size_t i = 0; i + 1 < points.size(); ++i)
                if (BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, { disk }) >= 0)
                    return true;
            return false;
        };
        merged.clear();
        for (BotPullApproach::Threat const& disk : threats)
            (entered(disk) ? merged : apart).push_back(disk);
    }
    merged = BotPullApproach::Joined(std::move(merged));
    while (exit + 1 < points.size() && std::any_of(merged.begin(), merged.end(), [&](BotPullApproach::Threat const& t)
        { return std::hypot(points[exit].x - t.X, points[exit].y - t.Y) <= t.Radius; }))
        ++exit;
    merged.insert(merged.end(), apart.begin(), apart.end());
    for (BotPullApproach::Plan const& plan : BotPullApproach::Plans(from, { points[exit].x, points[exit].y }, merged))
    {
        if (plan.Blocked || plan.Waypoints.empty())
            continue;
        for (BotPullApproach::Point const& p : plan.Waypoints)
        {
            if (std::hypot(p.first - from.first, p.second - from.second) <= CARRY_ROUND_REACHED_YD)
                continue;
            float const h = bot->GetMap()->GetHeight(bot->GetPhaseShift(), p.first, p.second, bot->GetPositionZ() + 5.0f, true, 20.0f);
            if (!std::isfinite(h) || h <= INVALID_HEIGHT)
                break;
            wx = p.first;
            wy = p.second;
            wz = h;
            row("round", uint32(points.size()), enter);
            return keep(true);
        }
    }
    // A walk whose end lies within a waiting creature's reach goes there (a gate or a stop beside a deferred pack): no way
    // round reaches it.
    if (std::any_of(merged.begin(), merged.end(), [&](BotPullApproach::Threat const& t) { return std::hypot(x - t.X, y - t.Y) <= t.Radius; }))
    {
        row("into", uint32(points.size()), enter);
        return keep(false);
    }
    // The path enters the reach of a creature that waits for its carry boss: only that shuts a walk that may go straight.
    auto const carried = [&](Waiter const& w)
    {
        for (std::size_t i = 0; !w.Guid.IsEmpty() && i + 1 < points.size(); ++i)
            if (w.Z >= std::min(points[i].z, points[i + 1].z) - CARRY_ROUND_FLOOR_YD && w.Z <= std::max(points[i].z, points[i + 1].z) + CARRY_ROUND_FLOOR_YD
                && BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, { w.Disk }) >= 0)
                return true;
        return false;
    };
    if (all && std::none_of(waiters.begin(), waiters.end(), carried))
    {
        row("through", uint32(points.size()), enter);
        return keep(false);
    }
    // No way round on this floor: the member holds where it stands rather than walk into the waiting creatures (its
    // walk's own stall and give-up rules end the walk). The puller's walk also names the creatures its path wakes: the
    // controller ends their carry once the walk stays shut.
    if (bot->GetGUID() == entry->Tank)
    {
        entry->Carry.Shut.Note(now);
        entry->Carry.ShutBy.clear();
        for (Waiter const& w : waiters)
            if (carried(w))
                entry->Carry.ShutBy.insert(w.Guid);
    }
    wx = bot->GetPositionX();
    wy = bot->GetPositionY();
    wz = bot->GetPositionZ();
    row("hold", uint32(points.size()), enter);
    return keep(true);
}

bool BotCarryOrders::OnFoundWay(Player const* member, float x, float y)
{
    std::lock_guard<std::mutex> lock(RoundLock);
    auto const way = WaysFound.find(member->GetGUID());
    return way != WaysFound.end() && getMSTimeDiff(way->second.Ms, getMSTime()) < CARRY_ROUND_WAY_MS
        && std::hypot(way->second.Tx - x, way->second.Ty - y) <= CARRY_ROUND_KEEP_YD;
}

void BotCarryOrders::NoteResume(Run& run, Player* voice)
{
    Run::CarryState& carry = run.Carry;
    for (auto it = carry.Done.begin(); it != carry.Done.end();)
    {
        Creature const* const boss = voice->FindNearestCreature(*it, CARRY_BOSS_SEARCH_YD, true);
        if (boss && !boss->IsInCombat())
            it = carry.Done.erase(it);
        else
            ++it;
    }
    carry.Opening.clear();
    carry.ReadyHeldMs.clear();
    carry.HeldBosses.clear();
    carry.Woken.clear();
    carry.Boss.Clear();
    carry.Carried.clear();
    carry.StillMs.clear();
    carry.PullFailedMs = 0;
    carry.PulledMs = 0;
    carry.Floor = {};
    carry.Shut = {};
    carry.ShutBy.clear();
}
