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

#include "BotKeystoneEvents.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotIds.h"
#include "BotInstanceLog.h"
#include "Group.h"
#include "Map.h"
#include "Player.h"
#include <map>

namespace
{
    /// Calls \a emit with a `Group.run.<type>` row for every party with a bot on \a map: the row is about the party's
    /// leader when it is a bot there, else another of its bots.
    template <typename Fill>
    void ForEachParty(InstanceMap* map, char const* type, BotKeystoneEvents::Key const& key, Fill&& fill)
    {
        if (!sBotEventLog->Enabled())
            return;

        std::map<ObjectGuid, Player*> parties;
        map->DoOnPlayers([&parties](Player* player)
        {
            if (BotIds::IsRealPlayer(player))
                return;
            Group const* const group = player->GetGroup();
            auto const [itr, added] = parties.try_emplace(group ? group->GetGUID() : ObjectGuid::Empty, player);
            if (!added && group && group->GetLeaderGUID() == player->GetGUID())
                itr->second = player;
        });

        for (auto const& [group, bot] : parties)
        {
            BotEvent ev("Group", "run", type);
            ev.Bot(bot);
            GroupJoinKey(ev, group, map->GetInstanceId());
            ev.UInt("challenge_mode", key.ChallengeMode).UInt("level", key.Level).UInt("map", map->GetId());
            fill(ev);
            ev.Emit();
        }
    }
}

void BotKeystoneEvents::Started(InstanceMap* map, Key const& key, uint32 limitMs)
{
    if (BotInstanceLog* const log = map->GetBotInstanceLog())
        log->KeystoneStarted(key.ChallengeMode, key.Level, limitMs);
}

void BotKeystoneEvents::Abandoned(InstanceMap* map, uint32 elapsedMs)
{
    if (BotInstanceLog* const log = map->GetBotInstanceLog())
        log->KeystoneEnded("abandoned", elapsedMs);
}

void BotKeystoneEvents::Completed(InstanceMap* map, Key const& key, Completion const& completion)
{
    if (BotInstanceLog* const log = map->GetBotInstanceLog())
    {
        log->KeystoneForces(completion.Forces, completion.ForcesNeeded);
        log->KeystoneDeaths(completion.Deaths, completion.PenaltyMs);
        log->KeystoneEnded(completion.InTime ? "in_time" : "over_time", completion.ElapsedMs);
    }
    ForEachParty(map, "keystone_complete", key, [&completion](BotEvent& ev)
    {
        ev.UInt("elapsed_ms", completion.ElapsedMs).UInt("limit_ms", completion.LimitMs).Bool("in_time", completion.InTime)
            .UInt("upgrade_levels", completion.UpgradeLevels).UInt("deaths", completion.Deaths)
            .Real("penalty_s", completion.PenaltyMs / 1000.0).UInt("forces", completion.Forces)
            .UInt("forces_need", completion.ForcesNeeded);
    });
}

void BotKeystoneEvents::Forces(InstanceMap* map, Key const& key, ForcesChange const& change)
{
    if (BotInstanceLog* const log = map->GetBotInstanceLog())
        log->KeystoneForces(change.Total, change.Needed);
    ForEachParty(map, "keystone_forces", key, [&change](BotEvent& ev)
    {
        ev.UInt("forces", change.Total).Int("added", change.Added).UInt("forces_need", change.Needed)
            .UInt("criteria", change.Criteria).UInt("entry", change.Entry).UInt("elapsed_ms", change.ElapsedMs);
    });
}

void BotKeystoneEvents::Penalty(InstanceMap* map, Key const& key, Player const* died, DeathPenalty const& penalty)
{
    if (BotInstanceLog* const log = map->GetBotInstanceLog())
        log->KeystoneDeaths(penalty.Deaths, penalty.TotalMs);
    ForEachParty(map, "keystone_penalty", key, [&penalty, died](BotEvent& ev)
    {
        ev.Str("died", died->GetName()).UInt("died_guid", died->GetGUID().GetCounter())
            .Real("added_s", penalty.AddedMs / 1000.0).Real("penalty_s", penalty.TotalMs / 1000.0).UInt("deaths", penalty.Deaths)
            .Int("affix", penalty.Affix).UInt("elapsed_ms", penalty.ElapsedMs);
    });
}
