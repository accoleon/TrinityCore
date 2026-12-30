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


#include "BotWalkInOrders.h"
#include "BotEventLog.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotRouter.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldSession.h"
#include <map>
#include <mutex>

namespace
{
    /// The walk-in's gather: a member within this many yards (3D) of the entrance's centre holds there for the party.
    constexpr float WALKIN_GATHER_YD = 60.0f;
    /// The longest a member holds at the entrance for a member that does not come.
    constexpr uint32 WALKIN_GATHER_MAX_MS = 180000;
    /// How long a member whose trip to the entrance failed waits before it asks the router again.
    constexpr uint32 WALKIN_RETRY_MS = 30000;

    /// One member's walk-in bookkeeping (`UpdateWalkIn`): when it first held at the entrance for the party, when its
    /// trip last failed (retried after WALKIN_RETRY_MS) and whether the hold was logged.
    struct WalkInState { uint32 GatherSinceMs = 0; uint32 FailMs = 0; bool GatherLogged = false; bool GatherDone = false; bool StartLogged = false; };
    std::mutex _walkInMutex;                    // guards _walkIn
    std::map<ObjectGuid, WalkInState> _walkIn;  // bot-state: teardown BotWalkInOrders::StopBot
}

bool BotWalkInOrders::StartWalkIn(Player* leader, uint32 instanceMap, uint8 difficulty, std::string& reply)
{
    Group* group = leader ? leader->GetGroup() : nullptr;
    MapEntry const* mapEntry = sMapStore.LookupEntry(instanceMap);
    if (!group || !group->IsLeader(leader->GetGUID()))
    {
        reply = "walk-in refused: the leader leads no group";
        return false;
    }
    if (group->isLFGGroup())
    {
        reply = "walk-in refused: the group is a finder group";
        return false;
    }
    WorldLocation src, dst;
    std::string entranceNode;
    if (!mapEntry || !sBotRouter->DungeonEntrance(instanceMap, src, dst, &entranceNode))
    {
        reply = Trinity::StringFormat("walk-in refused: the router knows no entrance into map {}", instanceMap);
        return false;
    }

    // The leader's client asks for the difficulty; the handler sets it on the group (and resets the group's
    // instances of the old difficulty), as for a player.
    Difficulty const before = mapEntry->IsRaid() ? group->GetRaidDifficultyID() : group->GetDungeonDifficultyID();
    if (mapEntry->IsRaid())
    {
        WorldPackets::Misc::SetRaidDifficulty packet{ WorldPacket(CMSG_SET_RAID_DIFFICULTY) };
        packet.DifficultyID = int16(difficulty);
        packet.Legacy = 0;
        leader->GetSession()->HandleSetRaidDifficultyOpcode(packet);
    }
    else
    {
        WorldPackets::Misc::SetDungeonDifficulty packet{ WorldPacket(CMSG_SET_DUNGEON_DIFFICULTY) };
        packet.DifficultyID = int16(difficulty);
        leader->GetSession()->HandleSetDungeonDifficultyOpcode(packet);
    }
    Difficulty const after = mapEntry->IsRaid() ? group->GetRaidDifficultyID() : group->GetDungeonDifficultyID();
    if (uint32(after) != difficulty)
    {
        reply = Trinity::StringFormat("walk-in refused: the difficulty handler left the group on difficulty {} (asked {})", uint32(after), uint32(difficulty));
        return false;
    }

    sBotLfgMgr->RegisterStagedGroup(group->GetGUID(), instanceMap, Trinity::StringFormat("travel {} difficulty {}", instanceMap, uint32(difficulty)), true);
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        for (GroupReference const& ref : group->GetMembers())
            if (Player const* member = ref.GetSource())
                _walkIn.erase(member->GetGUID());
    }
    // The walk-in is a new travel order: a member's earlier stop (a trip that found no route) would leave its travel state
    // halted, and every trip it opens would report failed.
    for (GroupReference const& ref : group->GetMembers())
        if (Player const* member = ref.GetSource())
            if (sBotQuestMgr->IsStepStopped(member->GetGUID()))
                sBotQuestMgr->ResumeStopped(member->GetGUID(), "walk_in");
    TC_LOG_INFO("bots", "Walk-in: group {} led by {} set difficulty {} -> {} through the client handler; members travel to map {}'s entrance "
        "(map {} {:.1f} {:.1f} {:.1f}, lands map {} {:.1f} {:.1f} {:.1f}; {}); the leader may enter: transfer abort {}", group->GetGUID().ToString(), leader->GetName(), uint32(before), uint32(after),
        instanceMap, src.GetMapId(), src.GetPositionX(), src.GetPositionY(), src.GetPositionZ(), dst.GetMapId(), dst.GetPositionX(), dst.GetPositionY(), dst.GetPositionZ(),
        entranceNode, uint32(Map::PlayerCannotEnter(instanceMap, leader).Reason));
    BotEvent("Group", "walkin", "start").Bot(leader).UInt("map", instanceMap).UInt("difficulty", uint32(after)).UInt("difficulty_before", uint32(before))
        .UInt("members", group->GetMembersCount()).UInt("src_map", src.GetMapId()).Real("src_x", src.GetPositionX()).Real("src_y", src.GetPositionY())
        .Real("src_z", src.GetPositionZ()).Emit();
    reply = Trinity::StringFormat("walk-in: difficulty {} set by the leader's handler (was {}); the members travel to map {}'s entrance at map {} ({:.1f} {:.1f} {:.1f})",
        uint32(after), uint32(before), instanceMap, src.GetMapId(), src.GetPositionX(), src.GetPositionY(), src.GetPositionZ());
    return true;
}

bool BotWalkInOrders::UpdateWalkIn(Player* bot)
{
    Group* group = bot ? bot->GetGroup() : nullptr;
    if (!group)
        return false;
    uint32 const instanceMap = sBotLfgMgr->GetStagedTravelMap(group->GetGUID());
    if (!instanceMap || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    uint32 const now = getMSTime();
    if (bot->GetMapId() == instanceMap)
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        if (_walkIn.erase(bot->GetGUID()))
            BotEvent("Group", "walkin", "entered").Bot(bot).UInt("map", instanceMap).UInt("instance", bot->GetInstanceId())
                .UInt("difficulty", uint32(bot->GetMap()->GetDifficultyID())).Emit();
        return false;
    }
    // The fight is the rotation's (it ran before this layer); the trip waits for it to end.
    if (bot->IsInCombat())
        return true;

    WorldLocation src, dst;
    if (!sBotRouter->DungeonEntrance(instanceMap, src, dst))
        return false;

    WalkInState state;
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        state = _walkIn[bot->GetGUID()];
    }
    auto store = [&]()
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        _walkIn[bot->GetGUID()] = state;
    };
    if (!state.StartLogged)
    {
        state.StartLogged = true;
        BotEvent("Group", "walkin", "travel").Bot(bot).UInt("map", instanceMap).UInt("from_map", bot->GetMapId()).Real("x", bot->GetPositionX())
            .Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Real("d_entrance", bot->GetMapId() == src.GetMapId() ? bot->GetExactDist(src) : -1.0f).Emit();
    }
    if (state.FailMs && getMSTimeDiff(state.FailMs, now) < WALKIN_RETRY_MS)
    {
        store();
        return true;
    }

    // The party gathers at the entrance and walks in together.
    if (!state.GatherDone && bot->GetMapId() == src.GetMapId() && bot->GetExactDist(src) <= WALKIN_GATHER_YD)
    {
        std::string missing;
        for (GroupReference const& ref : group->GetMembers())
        {
            Player const* member = ref.GetSource();
            if (!member || member == bot || !member->IsInWorld() || !member->IsAlive() || member->GetMapId() == instanceMap)
                continue;
            if (member->GetMapId() == src.GetMapId() && member->GetExactDist(src) <= WALKIN_GATHER_YD)
                continue;
            missing += (missing.empty() ? "" : ",") + member->GetName();
        }
        if (!missing.empty())
        {
            if (!state.GatherSinceMs)
            {
                state.GatherSinceMs = now ? now : 1;
                bot->GetMotionMaster()->Clear();
                bot->StopMoving();
            }
            if (getMSTimeDiff(state.GatherSinceMs, now) < WALKIN_GATHER_MAX_MS)
            {
                if (!state.GatherLogged)
                {
                    state.GatherLogged = true;
                    BotEvent("Group", "walkin", "gather").Bot(bot).UInt("map", instanceMap).Str("waiting_for", missing)
                        .Real("d_entrance", bot->GetExactDist(src)).Emit();
                }
                store();
                return true;
            }
        }
        if (state.GatherSinceMs)
            BotEvent("Group", "walkin", "gathered").Bot(bot).UInt("map", instanceMap).UInt("held_ms", getMSTimeDiff(state.GatherSinceMs, now))
                .Str("missing", missing).Emit();
        // The gather ends once: a member that left the ring again (a fight, a knock-back) does not hold the party a second time.
        state.GatherDone = true;
    }

    switch (sBotQuestMgr->TravelToMap(bot, dst))
    {
        case BotQuestMgr::CrossMapTravel::Travelling:
            break;
        case BotQuestMgr::CrossMapTravel::Failed:
            state.FailMs = now ? now : 1;
            // The entrance edge is usable only when the instance lets the bot in (BotRouter's kind 10 rule).
            BotEvent("Group", "walkin", "travel_failed").Bot(bot).UInt("map", instanceMap).UInt("from_map", bot->GetMapId())
                .UInt("cannot_enter", uint32(Map::PlayerCannotEnter(instanceMap, bot).Reason))
                .Int("cannot_enter_condition", Map::PlayerCannotEnter(instanceMap, bot).MapDifficultyXConditionId)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("retry_s", WALKIN_RETRY_MS / IN_MILLISECONDS).Emit();
            break;
        case BotQuestMgr::CrossMapTravel::Arrived:
            store();
            return false;
    }
    store();
    return true;
}

void BotWalkInOrders::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_walkInMutex);
    _walkIn.erase(guid);
}

std::size_t BotWalkInOrders::CountBotState(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_walkInMutex);
    return _walkIn.count(guid);
}
