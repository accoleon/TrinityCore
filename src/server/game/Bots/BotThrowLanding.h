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

#ifndef TRINITYCORE_BOT_THROW_LANDING_H
#define TRINITYCORE_BOT_THROW_LANDING_H

#include "Define.h"
#include "Position.h"
#include <optional>

class Player;

/// Where a boss's throw carries a member, for what the member takes along: an area that goes with it strikes round the landing too.
namespace BotThrowLanding
{
    /// The landing of \a bot from where it stands when the encounter's boss or the bot's target casts a throw round itself within \a withinMs, a cast under
    /// way included; the nearest one in time. None without such a cast.
    std::optional<Position> Ahead(Player* bot, uint32 withinMs);
    /// The radius of the rings \a bot takes along (Halo): they run, or the spell is ready again before a throw that comes soon. 0 for none.
    float RingYd(Player* bot);
    /// How long the rings of a Halo cast now go out from \a bot, in ms.
    uint32 RingsRunMs(Player const* bot);
}

#endif
