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

#ifndef TRINITYCORE_BOT_RAID_BUFFS_H
#define TRINITYCORE_BOT_RAID_BUFFS_H

#include "Define.h"
#include <array>
#include <string>

class Group;
class Map;
class Player;

/// The raid buffs a party gives itself before a pull (Power Word: Fortitude, Arcane Intellect, Battle Shout, Mark of the
/// Wild, Skyfury; Blessing of the Bronze lands a different aura on each class, so it is not read here): the spell a member
/// casts and the aura it leaves. Read by the keystone start (`BotKeystoneOrders`) and the healer hold between pulls.
namespace BotRaidBuffs
{
    struct RaidBuff { uint32 Cast; uint32 Aura; char const* Name; };
    inline constexpr RaidBuff ALL[] = { { 21562, 21562, "Power Word: Fortitude" }, { 1459, 1459, "Arcane Intellect" },
        { 6673, 6673, "Battle Shout" }, { 1126, 1126, "Mark of the Wild" }, { 462854, 462854, "Skyfury" } };
    using Castable = std::array<bool, std::size(ALL)>;

    /// The raid buffs a bot member of \a group alive on \a map can cast.
    TC_GAME_API Castable CastableBy(Group const* group, Map const* map);
    /// The castable raid buffs \a member lacks, their names appended to \a names.
    TC_GAME_API uint32 Missing(Castable const& castable, Player const* member, std::string& names);
}

#endif // TRINITYCORE_BOT_RAID_BUFFS_H
