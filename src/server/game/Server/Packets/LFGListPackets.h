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

#ifndef TRINITYCORE_LFG_LIST_PACKETS_H
#define TRINITYCORE_LFG_LIST_PACKETS_H

#include "LFGPacketsCommon.h"
#include "Optional.h"
#include "Packet.h"

#include <string>
#include <vector>

// The premade-group ("LFG list") half of the group finder, as opposed to the dungeon-finder queue that
// LFGPackets.h carries. Roadmap item 74: the client's list window got no answer at all, so this file
// starts with the three read-only requests the window makes and their empty answers. Listing creation,
// applicants, invitations and joining are deliberately not here.
//
// Wire-format provenance, because it matters for everything in this file: no source with the 12.x
// layouts exists (upstream TrinityCore leaves the whole `LFG_LIST_*` family unimplemented, and the only
// cores that implement it - Legion 7.3.5 and the BfA 8.x forks - document 7.3.5/8.3.7). The field order
// and wire types below are taken from those two (they agree byte for byte on the packets used here);
// the 12.x client's own view of the same data is in its `LfgEntryData`/`LfgSearchResultData` API
// structs, which are a *superset*. See the report for which side each field is on.
namespace WorldPackets
{
    namespace LFGList
    {
        /// One entry of SMSG_LFG_LIST_UPDATE_BLACKLIST: an activity the player is locked out of and why.
        struct LfgListBlacklistEntry
        {
            uint32 ActivityID = 0;
            uint32 Reason = 0;
        };

        /// CMSG_LFG_LIST_GET_STATUS - "send me the state of my own listing". No payload in either
        /// reference core (both declare Read() empty).
        class LfgListGetStatus final : public ClientPacket
        {
        public:
            explicit LfgListGetStatus(WorldPacket&& packet) : ClientPacket(CMSG_LFG_LIST_GET_STATUS, std::move(packet)) { }

            void Read() override { }
        };

        /// CMSG_REQUEST_LFG_LIST_BLACKLIST - "send me the activities I am locked out of". No payload in
        /// either reference core.
        class RequestLfgListBlacklist final : public ClientPacket
        {
        public:
            explicit RequestLfgListBlacklist(WorldPacket&& packet) : ClientPacket(CMSG_REQUEST_LFG_LIST_BLACKLIST, std::move(packet)) { }

            void Read() override { }
        };

        /// CMSG_LFG_LIST_SEARCH - the query behind the list panel (category, filters, advanced filter,
        /// activity ids, language strings; see C_LFGList.Search in the client's API documentation).
        ///
        /// Its payload is deliberately *not* parsed. The 12.x reader is wider than the 8.3.7 one
        /// (advanced filters and activity filters were added since), and this slice answers "no
        /// listings" for every query, so nothing is gained by guessing at it - while an over-read would
        /// raise a ByteBufferException and cost the session. `WorldSession::LogUnprocessedTail` records
        /// how much was left, which is the measurement a later slice needs before implementing Read().
        class LfgListSearch final : public ClientPacket
        {
        public:
            explicit LfgListSearch(WorldPacket&& packet) : ClientPacket(CMSG_LFG_LIST_SEARCH, std::move(packet)) { }

            void Read() override { }
        };

        /// The player's own listing. Wire shape from LFGListPackets.{h,cpp} of both reference cores
        /// (7.3.5 and 8.3.7, identical here). The 12.x client's LfgEntryData adds censored, duration,
        /// requiredDungeonScore, requiredPvpRating, playstyle, generalPlaystyle, isCrossFactionListing
        /// and newPlayerFriendly, and its activity list may be an array where this has a single id.
        struct LfgListRequest
        {
            uint32 ActivityID = 0;
            float ItemLevel = 0.0f;
            uint32 HonorLevel = 0;
            std::string GroupName;
            std::string Comment;
            std::string VoiceChat;
            bool AutoAccept = false;
            bool PrivateGroup = false;
            Optional<int32> QuestID;
        };

        ByteBuffer& operator<<(ByteBuffer& data, LfgListRequest const& request);

        /// SMSG_LFG_LIST_UPDATE_STATUS - the state of the player's own listing. An all-zero value is the
        /// "no listing" state (Status 0 is LFGListStatus::None, Listed false, empty request).
        class LfgListUpdateStatus final : public ServerPacket
        {
        public:
            explicit LfgListUpdateStatus() : ServerPacket(SMSG_LFG_LIST_UPDATE_STATUS) { }

            WorldPacket const* Write() override;

            LFG::RideTicket ApplicationTicket;
            LfgListRequest Request;
            uint32 ExpirationTime = 0;
            uint8 Status = 0;
            bool Listed = false;
        };

        /// SMSG_LFG_LIST_UPDATE_BLACKLIST - an empty list means "nothing is locked for you".
        class LfgListUpdateBlacklist final : public ServerPacket
        {
        public:
            explicit LfgListUpdateBlacklist() : ServerPacket(SMSG_LFG_LIST_UPDATE_BLACKLIST) { }

            WorldPacket const* Write() override;

            std::vector<LfgListBlacklistEntry> Blacklist;
        };

        /// SMSG_LFG_LIST_SEARCH_RESULTS - the answer to CMSG_LFG_LIST_SEARCH. The two counters are
        /// written as 32-bit zeros (7.3.5/8.3.7 used u16 + u32 and left the `SearchResults` vector's
        /// entries to follow); the widening keeps a 12.x reader that expects 32 bits on the same offset
        /// and is ignored as trailing bytes by one that expects 16.
        class LfgListSearchResults final : public ServerPacket
        {
        public:
            explicit LfgListSearchResults() : ServerPacket(SMSG_LFG_LIST_SEARCH_RESULTS) { }

            WorldPacket const* Write() override;

            uint32 ApplicationCount = 0;
            uint32 ResultCount = 0;
        };
    }
}

#endif // TRINITYCORE_LFG_LIST_PACKETS_H
