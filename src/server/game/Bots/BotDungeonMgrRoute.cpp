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

// The run's pull route (`bot_dungeon_route_pull`, the guide's `route` lines): the route's packs are pulled in route
// order and every other spawn is walked past.

#include "BotDungeonMgrInternal.h"
#include "ChallengeModeRun.h"

namespace
{
    /// A pending route pull is walked to when one of its creatures stands within this of the puller.
    constexpr float BOT_DUNGEON_ROUTE_RANGE_YD = 200.0f;
    /// The pending route pulls one pick looks at, and the ones it asks `PickNextPack` about.
    constexpr std::size_t BOT_DUNGEON_ROUTE_LOOKAHEAD = 4;
    constexpr uint32 BOT_DUNGEON_ROUTE_TRIES = 2;
    /// The margin past the nearest creature of the pull that the head search covers.
    constexpr float BOT_DUNGEON_ROUTE_SEARCH_MARGIN_YD = 8.0f;
}

void BotDungeonMgr::LoadRoutes(bool reload)
{
    std::vector<BotDungeonRoute::Row> rows;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_ROUTE_PULLS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            BotDungeonRoute::Row row;
            row.MapId = fields[0].GetUInt32();
            row.Difficulty = fields[1].GetUInt32();
            row.Pull = fields[2].GetUInt32();
            row.Ordinal = fields[3].GetUInt32();
            row.SpawnId = fields[4].GetUInt64();
            row.BossEntry = fields[5].GetUInt32();
            row.IntoBoss = fields[6].GetUInt32();
            row.KeyMin = fields[7].GetUInt32();
            row.KeyMax = fields[8].GetUInt32();
            rows.push_back(row);
        } while (result->NextRow());
    }

    uint32 const read = uint32(rows.size());
    uint32 dropped = 0;
    BotDungeonRoute::Routes fresh = BotDungeonRoute::Build(std::move(rows), &dropped);
    uint32 const routes = uint32(fresh.size());
    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _routes.swap(fresh);
    }
    BotEvent("Debug", "startup", "route_pulls").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", read).UInt("dropped", dropped).UInt("routes", routes).Emit();
}

BotDungeonRoute::Route const* BotDungeonMgr::RunRoute(Player* bot, Run& run)
{
    Map* const map = bot->GetMap();
    if (!map || map->GetId() != run.MapId)
        return run.PullRoute.Route.get();

    InstanceMap const* const instance = map->ToInstanceMap();
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    run.PullRoute.KeyLevel = challenge ? challenge->GetLevel() : 0;
    uint32 const difficulty = BotDungeonRoute::RunDifficulty(challenge != nullptr, uint32(map->GetDifficultyID()));
    if (difficulty == run.PullRoute.Difficulty)
        return run.PullRoute.Route.get();

    std::shared_ptr<BotDungeonRoute::Route const> route;
    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        auto const it = _routes.find({ run.MapId, difficulty });
        if (it != _routes.end())
            route = it->second;
    }
    run.PullRoute.Difficulty = difficulty;
    run.PullRoute.Route = route;
    run.PullRoute.LastPull = 0;
    run.PullRoute.LastHead = ObjectGuid::Empty;
    run.PullRoute.WalkedPast.clear();
    RunRow("pull", "route", bot, run.Group, run.InstanceId).Str("result", route ? "active" : "none").UInt("difficulty", difficulty)
        .UInt("pulls", route ? route->Pulls.size() : 0).UInt("spawns", route ? route->Spawns.size() : 0).Emit();
    return run.PullRoute.Route.get();
}

bool BotDungeonMgr::RouteWalksPast(Player* bot, Run& run, Creature* creature)
{
    BotDungeonRoute::Route const* const route = RunRoute(bot, run);
    if (!route || !creature)
        return false;

    bool fighting = false;
    if (creature->IsInCombat())
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && creature->IsInCombatWith(member))
                {
                    fighting = true;
                    break;
                }

    // A carried pull (`route ... into BOSS`) waits, walked past, until its boss can be pulled: the carry gather takes it then.
    bool const carryWaits = !fighting && !IsEncounterBoss(creature) && [&]
    {
        uint32 const boss = CarryOf(bot, run, creature);
        return boss && !CarryBossReady(bot, run, boss);
    }();
    if (!carryWaits && !BotDungeonRoute::WalksPast(route, creature->GetSpawnId(), IsEncounterBoss(creature), fighting))
        return false;

    if (run.PullRoute.WalkedPast.insert(creature->GetGUID()).second)
        RunRow("pull", "route_skip", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry()).Str("name", creature->GetName())
            .UInt("spawn_id", creature->GetSpawnId()).Real("yd", bot->GetExactDist(creature))
            .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
    return true;
}

uint32 BotDungeonMgr::CarryOf(Player* bot, Run& run, Creature const* creature)
{
    BotDungeonRoute::Route const* const route = creature ? RunRoute(bot, run) : nullptr;
    BotDungeonRoute::Pull const* const pull = route ? route->PullOfSpawn(creature->GetSpawnId()) : nullptr;
    return pull ? BotDungeonRoute::CarriedInto(*pull, run.PullRoute.KeyLevel) : 0;
}

Creature* BotDungeonMgr::CarryBossReady(Player* bot, Run& run, uint32 entry)
{
    /// A carried pull's boss is looked for this far from the puller (the carried pulls stand within the route range of it).
    constexpr float CARRY_BOSS_SEARCH_YD = 250.0f;
    constexpr uint32 CARRY_BOSS_READ_MS = 1000;
    uint32 const now = getMSTime();
    auto const it = run.PullRoute.CarryReady.find(entry);
    if (it != run.PullRoute.CarryReady.end() && getMSTimeDiff(it->second.first, now) < CARRY_BOSS_READ_MS)
    {
        if (it->second.second.IsEmpty())
            return nullptr;
        Creature* const known = ObjectAccessor::GetCreature(*bot, it->second.second);
        if (known && known->IsAlive() && !known->IsInCombat())
            return known;
    }
    Creature* const boss = bot->FindNearestCreature(entry, CARRY_BOSS_SEARCH_YD, true);
    bool const ready = boss && !boss->IsInCombat() && !boss->IsImmuneToPC() && !boss->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)
        && !boss->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE) && IsFightableHostile(bot, boss);
    bool const wasReady = it != run.PullRoute.CarryReady.end() && !it->second.second.IsEmpty();
    if (it == run.PullRoute.CarryReady.end() || wasReady != ready)
        RunRow("pull", "carry", bot, run.Group, run.InstanceId).Str("result", ready ? "boss_ready" : "boss_waits").UInt("boss", entry)
            .Bool("found", boss != nullptr).Bool("immune", boss && boss->IsImmuneToPC()).Bool("in_combat", boss && boss->IsInCombat())
            .UInt("key_level", run.PullRoute.KeyLevel).Real("yd", boss ? bot->GetExactDist(boss) : -1.0f).Emit();
    run.PullRoute.CarryReady[entry] = { now ? now : 1, ready ? boss->GetGUID() : ObjectGuid::Empty };
    return ready ? boss : nullptr;
}

Creature* BotDungeonMgr::PickRoutePull(Player* bot, Run& run, PullDensity const& density, std::vector<ObjectGuid>& outPack,
    uint32& densityRefused)
{
    BotDungeonRoute::Route const* const route = RunRoute(bot, run);
    if (!route || !run.Guide)
        return nullptr;

    Map* const map = bot->GetMap();
    // A route pull's guide kill is reached when the guide step the run acts on has come to that kill's order; a boss the
    // guide does not name holds nothing back.
    BotGuideStep const* const current = CurrentGuideStep(run);
    uint32 const currentOrder = current ? current->Order : run.Walk.GuideOrder;
    auto const reached = [&run, currentOrder](uint32 boss)
    {
        for (BotGuideStep const& step : run.Guide->Steps)
            if (step.Action == BotGuideAction::Kill && step.NpcId == boss)
                return step.Order <= currentOrder;
        return true;
    };
    // The creatures of a spawn the puller may still pull: alive, hostile, not given up on.
    auto const pullable = [&](uint64 spawn, Creature** out)
    {
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
        {
            Creature* const creature = it->second;
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || !IsFightableHostile(bot, creature)
                || BotAI::HoldsUnreachable(bot, creature->GetGUID()) || run.Pick.PullSkip.count(creature->GetGUID())
                || RouteWalksPast(bot, run, creature))
                continue;
            if (out)
                *out = creature;
            return true;
        }
        return false;
    };

    std::vector<std::size_t> const pending = BotDungeonRoute::Pending(*route, reached,
        [&pullable](uint64 spawn) { return pullable(spawn, nullptr); }, BOT_DUNGEON_ROUTE_LOOKAHEAD);

    uint32 tried = 0;
    for (std::size_t const index : pending)
    {
        BotDungeonRoute::Pull const& pull = route->Pulls[index];
        float nearest = std::numeric_limits<float>::max();
        Creature* nearestCreature = nullptr;
        for (uint64 const spawn : pull.Spawns)
        {
            Creature* creature = nullptr;
            if (pullable(spawn, &creature) && bot->GetExactDist2d(creature) < nearest)
            {
                nearest = bot->GetExactDist2d(creature);
                nearestCreature = creature;
            }
        }
        if (!nearestCreature || nearest > BOT_DUNGEON_ROUTE_RANGE_YD)
            continue;
        if (tried++ >= BOT_DUNGEON_ROUTE_TRIES)
            break;

        Creature* const target = PickNextPack(bot, run, density, outPack, nearest + BOT_DUNGEON_ROUTE_SEARCH_MARGIN_YD,
            /*onTheWay=*/false, &densityRefused, /*engagedOnly=*/false, &pull.Spawns);
        if (target)
        {
            // The pick repeats every tick until the pull commits (the party and patrol holds): one row per head.
            if (run.PullRoute.LastHead != target->GetGUID())
                RunRow("pull", "route_pull", bot, run.Group, run.InstanceId).UInt("route_pull", pull.Number)
                    .UInt("previous", run.PullRoute.LastPull).UInt("boss", pull.BossEntry).UInt("entry", target->GetEntry())
                    .Str("name", target->GetName()).UInt("spawn_id", target->GetSpawnId()).Real("yd", bot->GetExactDist(target))
                    .UInt("pack", outPack.size()).Emit();
            run.PullRoute.LastPull = pull.Number;
            run.PullRoute.LastHead = target->GetGUID();
            return target;
        }
        if (IsCrossing(bot) || densityRefused)
            return nullptr;
    }
    return nullptr;
}
