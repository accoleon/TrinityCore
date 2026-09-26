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

#include "LFGListPackets.h"
#include "Log.h"
#include "WorldSession.h"

// The read-only half of the group finder's premade list, roadmap item 74. Every handler here answers
// with the "nothing" state: the player has no listing, is locked out of nothing, and the search finds
// no groups. That is enough for the client's window to open and its list panel to finish loading
// instead of waiting on opcodes the core never answered.
//
// Listing creation, applicants, invitations and join-from-list need real state (a table of entries plus
// a search index) and are not here; see the report's gaps.

void WorldSession::HandleLfgListGetStatus(WorldPackets::LFGList::LfgListGetStatus& /*packet*/)
{
    TC_LOG_DEBUG("lfg", "CMSG_LFG_LIST_GET_STATUS {}: answering with the no-listing state", GetPlayerInfo());

    WorldPackets::LFGList::LfgListUpdateStatus status;
    SendPacket(status.Write());
}

void WorldSession::HandleLfgListSearch(WorldPackets::LFGList::LfgListSearch& /*packet*/)
{
    // The query itself is unread (see LfgListSearch); this slice has no entries to filter, so the
    // answer is the empty result set whatever was asked for.
    TC_LOG_DEBUG("lfg", "CMSG_LFG_LIST_SEARCH {}: answering with 0 results", GetPlayerInfo());

    WorldPackets::LFGList::LfgListSearchResults results;
    SendPacket(results.Write());
}

void WorldSession::HandleRequestLfgListBlacklist(WorldPackets::LFGList::RequestLfgListBlacklist& /*packet*/)
{
    TC_LOG_DEBUG("lfg", "CMSG_REQUEST_LFG_LIST_BLACKLIST {}: answering with an empty blacklist", GetPlayerInfo());

    WorldPackets::LFGList::LfgListUpdateBlacklist blacklist;
    SendPacket(blacklist.Write());
}
