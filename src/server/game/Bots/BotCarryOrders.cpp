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
#include "BotDungeonMgrInternal.h"
#include "BotDungeonRoute.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotPullApproach.h"
#include "BotSteer.h"
#include "Creature.h"
#include "Group.h"
#include "Map.h"
#include "PathGenerator.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_map>

namespace
{
    using Run = BotInstanceController::Run;

    /// How often the lane decides; how far from the puller a carry boss is looked for (the carried pulls stand within the
    /// route range of it); how near a carried creature another creature stands to wait with it (a pull of it wakes the
    /// carried pack: their aggro and assist reach); how near its boss a dragged carried creature comes before the damage
    /// dealers hit it (the Mythic+ logs: the carried pack takes no damage on the walk, the first hits land 2-8 s before the
    /// boss pull).
    constexpr uint32 CARRY_PLAN_MS = 500;
    constexpr float CARRY_BOSS_SEARCH_YD = 250.0f;
    constexpr float CARRY_NEIGHBOUR_YD = 10.0f;
    constexpr float CARRY_HOLD_YD = 30.0f;
    /// How long a ready boss is held for its carry gather before the puller may pull it alone.
    constexpr uint32 CARRY_BOSS_HOLD_MS = 60000;
    /// A member's own walk keeps this far past a waiting creature's aggro radius; a rim waypoint this near the member is
    /// passed for the next one.
    constexpr float CARRY_ROUND_MARGIN_YD = 5.0f;
    constexpr float CARRY_ROUND_REACHED_YD = 3.0f;
    /// A waiting creature more than this above or below a stretch of the walk stands on another floor.
    constexpr float CARRY_ROUND_FLOOR_YD = 10.0f;
    /// A member's last round answer is kept this long while it and its walk's target moved no farther than this.
    constexpr uint32 CARRY_ROUND_KEEP_MS = 1000;
    constexpr float CARRY_ROUND_KEEP_YD = 2.0f;

    struct RoundAnswer
    {
        uint32 Ms = 0;
        float Bx = 0.0f, By = 0.0f, Tx = 0.0f, Ty = 0.0f;
        bool Round = false;
        float Wx = 0.0f, Wy = 0.0f, Wz = 0.0f;
    };
    std::mutex RoundLock;
    std::unordered_map<ObjectGuid, RoundAnswer> RoundKept;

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

    void Decide(Run& run, Player* tank, Map* map, BotDungeonRoute::Route const* route)
    {
        Run::CarryState& carry = run.Carry;
        uint32 const key = run.PullRoute.KeyLevel;
        std::set<uint32> bosses;
        if (route)
            for (BotDungeonRoute::Pull const& pull : route->Pulls)
                if (uint32 const into = BotDungeonRoute::CarriedInto(pull, key))
                    bosses.insert(into);
        if (!route || bosses.empty())
        {
            carry.Waiting.clear();
            carry.Deferred.clear();
            return;
        }
        Group* const group = tank->GetGroup();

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
            if (boss && (!boss->IsAlive() || BotDungeonMgr::FightsParty(boss, group)))
            {
                carry.Done.insert(entry);
                carry.Ready[entry] = ObjectGuid::Empty;
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "boss_done").UInt("boss", entry)
                    .Bool("alive", boss->IsAlive()).UInt("key_level", key).Emit();
                continue;
            }
            bool const ready = boss && !boss->IsInCombat() && !boss->IsImmuneToPC() && !boss->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)
                && !boss->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE) && IsFightableHostile(tank, boss);
            auto const it = carry.Ready.find(entry);
            bool const wasReady = it != carry.Ready.end() && !it->second.IsEmpty();
            if (it == carry.Ready.end() || wasReady != ready)
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", ready ? "boss_ready" : "boss_waits").UInt("boss", entry)
                    .Bool("found", boss != nullptr).Bool("immune", boss && boss->IsImmuneToPC()).Bool("in_combat", boss && boss->IsInCombat())
                    .UInt("key_level", key).Real("yd", boss ? tank->GetExactDist(boss) : -1.0f).Emit();
            carry.Ready[entry] = ready ? boss->GetGUID() : ObjectGuid::Empty;
            if (!ready)
                waits.insert(entry);
        }

        // A waiting creature the party fights now was woken before its boss could be pulled.
        for (auto const& [guid, entry] : carry.Waiting)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                && BotDungeonMgr::FightsParty(creature, group) && carry.Woken.insert(guid).second)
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
            if (!BotDungeonMgr::FightsParty(creature, group))
                waiting.emplace(creature->GetGUID(), entry);
        };
        for (BotDungeonRoute::Pull const& pull : route->Pulls)
            if (uint32 const into = BotDungeonRoute::CarriedInto(pull, key); into && waits.count(into))
                ForSpawns(map, pull.Spawns, [&](Creature* creature)
                {
                    wait(creature, into);
                    if (!BotDungeonMgr::FightsParty(creature, group))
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
                    ForSpawns(map, pull.Spawns, [&](Creature* creature) { living = living || !BotDungeonMgr::FightsParty(creature, group); });
            if (!living)
                continue;
            bool const ready = !carry.Ready[entry].IsEmpty();
            if (ready && !carry.ReadyHeldMs.count(entry))
                carry.ReadyHeldMs[entry] = now ? now : 1;
            if (ready && getMSTimeDiff(carry.ReadyHeldMs[entry], now) >= CARRY_BOSS_HOLD_MS)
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

    /// The carried creatures the gather drags that the members do not hit yet: farther than `CARRY_HOLD_YD` from the boss.
    void DecideHolds(Run& run, Player* tank)
    {
        Run::CarryState& carry = run.Carry;
        carry.HeldDamage.clear();
        if (!run.Chain.ChainGathering || run.Pull.WalkCarryBoss.IsEmpty() || run.Wipe || run.Ending)
            return;
        Creature const* const boss = ObjectAccessor::GetCreature(*tank, run.Pull.WalkCarryBoss);
        if (!boss)
            return;
        for (ObjectGuid const& guid : carry.Carried)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                && creature->GetExactDist2d(boss) > CARRY_HOLD_YD)
                carry.HeldDamage.insert(guid);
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
        DecideHolds(run, tank);
        if (run.Carry.PlanMs && getMSTimeDiff(run.Carry.PlanMs, now) < CARRY_PLAN_MS)
            continue;
        run.Carry.PlanMs = now ? now : 1;
        Decide(run, tank, map, sBotDungeonMgr->RunRoute(tank, run));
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

bool BotCarryOrders::HoldsDamage(Player* bot, Unit* creature)
{
    if (!bot || !creature || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId())
        return false;
    return entry->Carry.HeldDamage.count(creature->GetGUID()) && creature->GetVictim() != bot;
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
        if (!BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            run.Carry.Waiting.emplace(creature->GetGUID(), boss);
    });
    RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "defer").UInt("route_pull", pull->Number).UInt("boss", boss)
        .UInt("head_spawn", head->GetSpawnId()).Str("head", head->GetName()).UInt("blocker_spawn", blocker->GetSpawnId())
        .Str("blocker", blocker->GetName()).Real("blocker_yd", tank->GetExactDist(blocker)).UInt("pull_n", run.Pulls).Emit();
    return true;
}

bool BotCarryOrders::WaypointRound(Player* bot, float x, float y, float z, float& wx, float& wy, float& wz, char const* caller)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId() || entry->Carry.Waiting.empty())
        return false;

    // The last answer per member is kept while the member and its target stay put: the callers ask every update while a
    // walk is re-issued, and the walked path of a far target is a wide navmesh search.
    uint32 const now = getMSTime();
    {
        std::lock_guard<std::mutex> lock(RoundLock);
        auto const kept = RoundKept.find(bot->GetGUID());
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
    auto const keep = [&](bool round)
    {
        std::lock_guard<std::mutex> lock(RoundLock);
        RoundKept[bot->GetGUID()] = { now ? now : 1, bot->GetPositionX(), bot->GetPositionY(), x, y, round, wx, wy, wz };
        return round;
    };

    struct Waiter
    {
        BotPullApproach::Threat Disk;
        float Z = 0.0f;
    };
    std::vector<Waiter> waiters;
    for (auto const& [guid, boss] : entry->Carry.Waiting)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive() && !creature->IsInCombat())
            waiters.push_back({ { creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, bot) + CARRY_ROUND_MARGIN_YD,
                creature->GetSpawnId() }, creature->GetPositionZ() });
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
    if (threats.empty())
        return keep(false);

    // The path the walk follows (BotSteer::WalkedPath: the wider search's way when the production path is cut short): the
    // first of its segments that enters a disk on its floor. The member walks the path up to the point before it, then from
    // there round the disk to the first path point past it.
    Movement::PointsArray points;
    if (!BotSteer::WalkedPath(bot, x, y, z, points))
    {
        row("no_path", uint32(points.size()), 0);
        return keep(false);
    }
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
    std::vector<BotPullApproach::Threat> merged = threats;
    for (bool again = true; again;)
    {
        again = false;
        for (std::size_t i = 0; i < merged.size() && !again; ++i)
            for (std::size_t j = i + 1; j < merged.size() && !again; ++j)
            {
                BotPullApproach::Threat const a = merged[i], b = merged[j];
                float const d = std::hypot(b.X - a.X, b.Y - a.Y);
                if (d >= a.Radius + b.Radius)
                    continue;
                BotPullApproach::Threat both = a.Radius >= d + b.Radius ? a : b.Radius >= d + a.Radius ? b : a;
                if (a.Radius < d + b.Radius && b.Radius < d + a.Radius)
                {
                    float const r = (d + a.Radius + b.Radius) / 2.0f;
                    float const f = d > 0.0f ? (r - a.Radius) / d : 0.0f;
                    both.X = a.X + (b.X - a.X) * f;
                    both.Y = a.Y + (b.Y - a.Y) * f;
                    both.Radius = r;
                }
                merged[i] = both;
                merged.erase(merged.begin() + j);
                again = true;
            }
    }
    while (exit + 1 < points.size() && std::any_of(merged.begin(), merged.end(), [&](BotPullApproach::Threat const& t)
        { return std::hypot(points[exit].x - t.X, points[exit].y - t.Y) <= t.Radius; }))
        ++exit;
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
    // No way round on this floor: the member holds where it stands rather than walk into the waiting creatures (its
    // walk's own stall and give-up rules end the walk).
    wx = bot->GetPositionX();
    wy = bot->GetPositionY();
    wz = bot->GetPositionZ();
    row("hold", uint32(points.size()), enter);
    return keep(true);
}
