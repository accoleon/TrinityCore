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

#ifndef TRINITYCORE_BOT_IDS_H
#define TRINITYCORE_BOT_IDS_H

#include "Define.h"
#include "Player.h"
#include "WorldSession.h"

/// Item and spell ids, and small predicates, that more than one bot file needs.
namespace BotIds
{
    /// The Hearthstone item and the spell it casts.
    constexpr uint32 HEARTHSTONE_ITEM = 6948;
    constexpr uint32 HEARTHSTONE_SPELL = 8690;

    /// The warlock's Healthstone item.
    constexpr uint32 HEALTHSTONE_ITEM = 5512;

    /// The mage's Conjure Refreshment (places a Refreshment Table in a group) and the warlock's Create Soulwell.
    constexpr uint32 CONJURE_REFRESHMENT_SPELL = 190336;
    constexpr uint32 CREATE_SOULWELL_SPELL = 29893;

    /// Whether a player is a real player rather than another bot: bot sessions are flagged at login
    /// (`BotMgr::LoginBot`), so a session that is not flagged is a person's.
    inline bool IsRealPlayer(Player* player)
    {
        return player && player->GetSession() && !player->GetSession()->IsBotSession();
    }
}

#endif // TRINITYCORE_BOT_IDS_H
