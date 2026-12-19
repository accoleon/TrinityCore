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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_CLIENTLESS_RECEIVER_H
#define TRINITYCORE_CLIENTLESS_RECEIVER_H

#include "Define.h"
#include <atomic>

/**
 * A clientless receiver is a Player whose session drops every packet: a BotMgr session with no realm socket
 * (WorldSession::SendPacket returns before anything is written or handed to a ServerScript). A self-bot's
 * session keeps its client's socket and is never clientless.
 *
 * With `Bot.ClientlessReceivers` on, the core skips the work whose only output is a packet to such a receiver:
 * update blocks, broadcast deliveries, and the client visibility set entries of objects that are not units.
 * The visibility set of units stays exact, because gameplay reads it (a pet out of its owner's visibility is
 * unsummoned; WorldObject::CanSeeOrDetect hides a vehicle accessory whose vehicle is not in the seer's set).
 * A map with no Player that has a client skips building and delivering its broadcasts altogether.
 */
namespace ClientlessReceiver
{
    /// Bot.ClientlessReceivers; BotConfig::Load stores it on every config load.
    TC_GAME_API extern std::atomic<bool> Enabled;

    inline bool IsEnabled() { return Enabled.load(std::memory_order_relaxed); }

    /// Every packet sent to the session is dropped: the condition WorldSession::SendPacket returns on.
    constexpr bool DropsPackets(bool isBotSession, bool hasRealmSocket)
    {
        return isBotSession && !hasRealmSocket;
    }

    /// The receiver's client-only work is skipped.
    constexpr bool Skips(bool enabled, bool isBotSession, bool hasRealmSocket)
    {
        return enabled && DropsPackets(isBotSession, hasRealmSocket);
    }

    /// A broadcast from an object of a map is built and delivered: the key is off, or a Player of the map
    /// has a client. With the key on and no client on the map, every receiver the delivery can reach (the
    /// map's players, their shared-vision viewers and dynamic-object casters, all on the same map) drops it.
    constexpr bool MapNeedsBroadcast(bool enabled, bool mapHasClient)
    {
        return !enabled || mapHasClient;
    }
}

#endif
