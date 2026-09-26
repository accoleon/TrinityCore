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
#include "PacketOperators.h"

#include <algorithm>

namespace WorldPackets::LFGList
{
ByteBuffer& operator<<(ByteBuffer& data, LfgListRequest const& request)
{
    data << uint32(request.ActivityID);
    data << request.ItemLevel;
    data << uint32(request.HonorLevel);

    data.WriteBits(uint32(request.GroupName.length()), 8);
    data.WriteBits(uint32(request.Comment.length()), 11);
    data.WriteBits(uint32(request.VoiceChat.length()), 8);
    data.WriteBit(request.AutoAccept);
    data.WriteBit(request.PrivateGroup);
    data.WriteBit(request.QuestID.has_value() && *request.QuestID != 0);
    data.FlushBits();

    data.WriteString(request.GroupName);
    data.WriteString(request.Comment);
    data.WriteString(request.VoiceChat);

    if (request.QuestID.has_value() && *request.QuestID != 0)
        data << int32(*request.QuestID);

    return data;
}

WorldPacket const* LfgListUpdateStatus::Write()
{
    _worldPacket << ApplicationTicket;
    _worldPacket << uint32(ExpirationTime);
    _worldPacket << uint8(Status);
    _worldPacket << Request;
    _worldPacket << Bits<1>(Listed);
    _worldPacket.FlushBits();

    return &_worldPacket;
}

WorldPacket const* LfgListUpdateBlacklist::Write()
{
    std::sort(Blacklist.begin(), Blacklist.end(), [](LfgListBlacklistEntry const& left, LfgListBlacklistEntry const& right)
    {
        return left.ActivityID < right.ActivityID;
    });

    _worldPacket << Size<uint32>(Blacklist);

    for (LfgListBlacklistEntry const& entry : Blacklist)
    {
        _worldPacket << uint32(entry.ActivityID);
        _worldPacket << uint32(entry.Reason);
    }

    return &_worldPacket;
}

WorldPacket const* LfgListSearchResults::Write()
{
    _worldPacket << uint32(ApplicationCount);
    _worldPacket << uint32(ResultCount);

    return &_worldPacket;
}
}
