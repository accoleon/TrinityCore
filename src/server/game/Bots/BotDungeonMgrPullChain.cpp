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

#include "BotDungeonMgrInternal.h"

namespace
{
    /// A chained pull's gather (`bot_dungeon_pull_chain`): its bound, the bound on one creature that does not join,
    /// the tank's health below which it stops walking to more, and the members' wait radius round the stop point.
    constexpr uint32 BOT_DUNGEON_CHAIN_GATHER_MS = 45000;
    constexpr uint32 BOT_DUNGEON_CHAIN_TARGET_MS = 10000;
    constexpr float BOT_DUNGEON_CHAIN_TANK_HP_PCT = 45.0f;
    constexpr float BOT_DUNGEON_CHAIN_MEMBER_YD = 6.0f;
    // The gather's trail: a point every 3 yd of the tank's walk; the members wait at the newest point at least 12 yd
    // behind the tank, re-chosen every 500 ms, and walk up the trail in steps of 8 yd.
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_STEP_YD = 3.0f;
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_BACK_YD = 12.0f;
    constexpr uint32 BOT_DUNGEON_CHAIN_WAIT_PICK_MS = 500;
    constexpr float BOT_DUNGEON_CHAIN_WALK_STEP_YD = 8.0f;
}


bool BotDungeonMgr::ChainBegin(Player* bot, Run& run, std::vector<ObjectGuid>& pack, uint32 now)
{
    if (run.Chain.ChainGathering)
        return false;

    uint32 chain = 0;
    std::vector<uint64> spawns;
    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        auto const of = _pullChainOf.find(run.MapId);
        if (of == _pullChainOf.end())
            return false;
        for (ObjectGuid const& guid : pack)
            if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                if (auto const it = of->second.find(member->GetSpawnId()); it != of->second.end() && !run.Chain.ChainsDone.count(it->second))
                {
                    chain = it->second;
                    break;
                }
        if (!chain)
            return false;
        spawns = _pullChains[run.MapId][chain];
    }
    run.Chain.ChainsDone.insert(chain);

    uint32 added = 0;
    uint32 living = 0;
    Map* const map = bot->GetMap();
    run.Chain.ChainOrder.clear();
    for (uint64 const spawn : spawns)
    {
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
        {
            Creature* const creature = it->second;
            if (!creature || !creature->IsAlive() || !IsFightableHostile(bot, creature) || BotAI::HoldsUnreachable(bot, creature->GetGUID())
                || RouteWalksPast(bot, run, creature))
                continue;
            ++living;
            run.Chain.ChainOrder.push_back(creature->GetGUID());
            if (std::find(pack.begin(), pack.end(), creature->GetGUID()) != pack.end())
                continue;
            pack.push_back(creature->GetGUID());
            ++added;
        }
    }

    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", added ? "begin" : "nothing_to_gather").UInt("chain", chain)
        .UInt("spawns", spawns.size()).UInt("living", living).UInt("added", added).UInt("pack", pack.size())
        .Real("tank_hp_pct", bot->GetHealthPct()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
    if (!added)
        return false;

    run.Chain.ChainId = chain;
    run.Chain.ChainGathering = true;
    run.Chain.ChainFighting = false;
    run.Chain.ChainStartMs = now ? now : 1;
    run.Chain.ChainStopX = bot->GetPositionX();
    run.Chain.ChainStopY = bot->GetPositionY();
    run.Chain.ChainStopZ = bot->GetPositionZ();
    run.Chain.ChainTarget = ObjectGuid::Empty;
    run.Chain.ChainTargetSinceMs = 0;
    run.Chain.ChainSkipped.clear();
    run.Chain.ChainTrail.clear();
    run.Chain.ChainWait.Relocate(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
    run.Chain.ChainWaitIdx = 0;
    run.Chain.ChainWaitMs = 0;
    return true;
}

bool BotDungeonMgr::ChainPointClear(Player* bot, Run const& run, float x, float y, float z) const
{
    Group* const group = bot->GetGroup();
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || FightsParty(creature, group))
            continue;
        if (creature->GetExactDist2d(x, y) <= AggroRadius(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN)
            return false;
    }
    Creature* nearest = nullptr;
    float margin = 0.0f;
    return ClearOfUnengaged(bot, run, x, y, z, nearest, margin);
}

void BotDungeonMgr::ChainTrailStep(Player* bot, Run& run, uint32 now)
{
    if (run.Chain.ChainTrail.empty())
    {
        run.Chain.ChainTrail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWait = run.Chain.ChainTrail.front();
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
    }
    if (bot->GetExactDist2d(run.Chain.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.Chain.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());

    if (run.Chain.ChainWaitMs && getMSTimeDiff(run.Chain.ChainWaitMs, now) < BOT_DUNGEON_CHAIN_WAIT_PICK_MS)
        return;
    run.Chain.ChainWaitMs = now ? now : 1;
    for (size_t i = run.Chain.ChainTrail.size(); i-- > run.Chain.ChainWaitIdx + 1;)
    {
        Position const& point = run.Chain.ChainTrail[i];
        if (bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD)
            continue;
        if (!ChainPointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()))
            continue;
        run.Chain.ChainWait = point;
        run.Chain.ChainWaitIdx = uint32(i);
        break;
    }
}

void BotDungeonMgr::ChainGatherStep(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (getMSTimeDiff(run.Chain.ChainStartMs, now) >= BOT_DUNGEON_CHAIN_GATHER_MS)
    {
        ChainEnd(bot, run, now, "timeout");
        return;
    }
    ChainTrailStep(bot, run, now);

    Group* const group = bot->GetGroup();
    bool const low = bot->GetHealthPct() < BOT_DUNGEON_CHAIN_TANK_HP_PCT;

    // The chain creature not fighting the party yet that comes first in the chain's order, then the nearest such creature
    // of the committed pack outside the chain; none once the tank's health runs low.
    Creature* next = nullptr;
    auto const waiting = [&](ObjectGuid const& guid) -> Creature*
    {
        if (run.Chain.ChainSkipped.count(guid) || std::find(run.Pack.begin(), run.Pack.end(), guid) == run.Pack.end())
            return nullptr;
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || FightsParty(creature, group) || BotAI::HoldsUnreachable(bot, guid))
            return nullptr;
        return creature;
    };
    if (!low)
    {
        for (ObjectGuid const& guid : run.Chain.ChainOrder)
            if ((next = waiting(guid)))
                break;
        float best = 0.0f;
        if (!next)
            for (ObjectGuid const& guid : run.Pack)
            {
                Creature* const creature = waiting(guid);
                if (!creature)
                    continue;
                float const d = bot->GetExactDist(creature);
                if (!next || d < best)
                {
                    next = creature;
                    best = d;
                }
            }
    }

    MotionMaster* const motion = bot->GetMotionMaster();
    if (next)
    {
        if (run.Chain.ChainTarget != next->GetGUID())
        {
            run.Chain.ChainTarget = next->GetGUID();
            run.Chain.ChainTargetSinceMs = now ? now : 1;
            auto const at = std::find(run.Chain.ChainOrder.begin(), run.Chain.ChainOrder.end(), next->GetGUID());
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "target").UInt("chain", run.Chain.ChainId)
                .UInt("entry", next->GetEntry()).Str("name", next->GetName()).UInt("spawn_id", uint32(next->GetSpawnId()))
                .Int("order", at == run.Chain.ChainOrder.end() ? -1 : int64(at - run.Chain.ChainOrder.begin()))
                .Real("distance", bot->GetExactDist(next)).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        }
        else if (getMSTimeDiff(run.Chain.ChainTargetSinceMs, now) >= BOT_DUNGEON_CHAIN_TARGET_MS)
        {
            run.Chain.ChainSkipped.insert(next->GetGUID());
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "skip").UInt("chain", run.Chain.ChainId)
                .UInt("entry", next->GetEntry()).Str("name", next->GetName()).UInt("spawn_id", uint32(next->GetSpawnId()))
                .Real("distance", bot->GetExactDist(next)).Emit();
            run.Chain.ChainTarget = ObjectGuid::Empty;
            return;
        }

        // The tank walks into it: its auto attack and the rotation's opener on the victim draw it, and its pack with it.
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        if (bot->GetVictim() != next)
            bot->Attack(next, true);
        if (movementOverridden)
            return;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_gather") && BotAI::UsePullWalkAbility(bot, next))
            return;
        bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
        AbstractFollower* const chase = chasing ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) : nullptr;
        if (chase && chase->GetTarget() == next)
            return;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_gather"))
            motion->MoveChase(next);
        return;
    }

    // Everything of the chain is on the tank (or skipped): the gather ends and the party engages, the tank's hold spot
    // rules (`TankHoldsSpotLocked`) taking it from where it stands.
    ChainEnd(bot, run, now, low ? "tank_health" : "gathered");
}

void BotDungeonMgr::ChainEnd(Player* bot, Run& run, uint32 now, char const* reason)
{
    run.Chain.ChainGathering = false;
    run.Chain.ChainFighting = !run.Wipe && !run.Ending && bot->IsAlive();
    Group* const group = bot->GetGroup();

    // The pack is what the party fights now: the chain creatures that never joined leave it (a later pull takes them)
    // and every creature fighting a member joins it.
    std::vector<ObjectGuid> kept;
    uint32 dropped = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (creature && creature->IsAlive() && !FightsParty(creature, group))
        {
            run.PackAlive.erase(guid);
            run.Pull.PackHealth.erase(guid);
            ++dropped;
            continue;
        }
        kept.push_back(guid);
    }
    uint32 joined = 0;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member->GetMap() != bot->GetMap())
                continue;
            for (Unit* attacker : member->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || creature->IsControlledByPlayer() || !creature->IsAlive()
                    || std::find(kept.begin(), kept.end(), creature->GetGUID()) != kept.end())
                    continue;
                kept.push_back(creature->GetGUID());
                run.PackAlive[creature->GetGUID()] = true;
                run.Pull.PackHealth[creature->GetGUID()] = creature->GetHealth();
                ++joined;
            }
        }
    run.Pack = std::move(kept);
    uint32 alive = 0;
    for (auto const& [guid, a] : run.PackAlive)
        alive += a ? 1 : 0;

    // The hold spot's give-up is judged from here, where the gathered pull first fights the whole party.
    run.Spot.HoldOpenedMs = 0;
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", reason).UInt("chain", run.Chain.ChainId).UInt("pull_n", run.Pulls)
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).UInt("pack", run.Pack.size())
        .UInt("alive", alive).UInt("dropped", dropped).UInt("joined", joined).UInt("skipped", run.Chain.ChainSkipped.size())
        .Real("tank_hp_pct", bot->GetHealthPct()).Real("stop_yd", bot->GetExactDist2d(run.Chain.ChainStopX, run.Chain.ChainStopY))
        .Real("wait_yd", run.Chain.ChainTrail.empty() ? -1.0f : bot->GetExactDist2d(run.Chain.ChainWait)).UInt("trail", uint32(run.Chain.ChainTrail.size()))
        .UInt("wait_idx", run.Chain.ChainWaitIdx).Emit();
    run.Chain.ChainTarget = ObjectGuid::Empty;
    run.Chain.ChainSkipped.clear();
    run.Chain.ChainOrder.clear();
    run.Chain.ChainTrail.clear();
    run.Chain.ChainWaitIdx = 0;
    run.Chain.ChainWaitMs = 0;
}

bool BotDungeonMgr::ChainPullFocus(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    return (run.Chain.ChainGathering || run.Chain.ChainFighting) && run.Tank != bot->GetGUID() && !run.Wipe && !run.Ending && !run.Pack.empty();
}

bool BotDungeonMgr::ChainGatherOwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run& run = *entry;
    if (!run.Chain.ChainGathering || run.Tank == bot->GetGUID() || run.Wipe || run.Ending || run.Pack.empty()
        || getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) > BOT_DUNGEON_CHAIN_GATHER_MS + 5000)
        return false;

    MotionMaster* const motion = bot->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    // Until the tank's trail has its first point the wait point is the stop point.
    Position const wait = run.Chain.ChainTrail.empty() ? Position(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ) : run.Chain.ChainWait;
    if (bot->GetExactDist2d(wait) > BOT_DUNGEON_CHAIN_MEMBER_YD)
    {
        // The member walks up the tank's trail, a step at a time from the trail point nearest it, so its walk stays on
        // ground the tank has cleared.
        Position step = wait;
        if (!run.Chain.ChainTrail.empty())
        {
            uint32 const last = std::min<uint32>(run.Chain.ChainWaitIdx, uint32(run.Chain.ChainTrail.size() - 1));
            uint32 nearest = 0;
            float best = std::numeric_limits<float>::max();
            for (uint32 i = 0; i <= last; ++i)
                if (float const d = bot->GetExactDist2d(run.Chain.ChainTrail[i]); d < best)
                {
                    best = d;
                    nearest = i;
                }
            uint32 k = nearest;
            while (k < last && bot->GetExactDist2d(run.Chain.ChainTrail[k]) < BOT_DUNGEON_CHAIN_WALK_STEP_YD)
                ++k;
            step = run.Chain.ChainTrail[k];
        }
        if ((active != POINT_MOTION_TYPE || !bot->isMoving()) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait"))
            motion->MovePoint(0, step.GetPositionX(), step.GetPositionY(), step.GetPositionZ(), true);
    }
    else if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait_idle"))
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
    }
    return true;
}
