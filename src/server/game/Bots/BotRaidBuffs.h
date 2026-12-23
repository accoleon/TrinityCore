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

    /// A raid buff's last cast: its game-time milliseconds, the members in reach that lacked the buff then, and the casts in
    /// a row before it that left the same count without it.
    struct Repeat { uint32 Ms = 0; uint32 Lacking = 0; uint32 Unchanged = 0; };

    /// The wait before a raid buff is cast again while \a lacking members in reach lack it. A cast in the moment a member
    /// comes back to life does not reach it, so the first repeat comes after a few seconds; every repeat that leaves the
    /// same members without the buff waits longer, up to a minute (a member the buff cannot land on).
    constexpr uint32 RepeatWaitMs(Repeat const& last, uint32 lacking)
    {
        if (last.Lacking != lacking || last.Unchanged == 0)
            return 3000;
        return last.Unchanged == 1 ? 10000 : 60000;
    }

    /// The book after a cast at \a nowMs with \a lacking members in reach without the buff, \a sinceMs after the last one.
    constexpr Repeat RepeatNoted(Repeat const& last, uint32 lacking, uint32 sinceMs, uint32 nowMs)
    {
        bool const same = last.Ms && last.Lacking == lacking && sinceMs <= 2 * RepeatWaitMs(last, lacking);
        return { nowMs ? nowMs : 1, lacking, same ? last.Unchanged + 1 : 0 };
    }

    /// How near its caster a member has to stand to be given a raid buff between pulls (the rotation rows' own test).
    constexpr float REACH_YD = 40.0f;
    /// Whether a member that lacks a buff is waited for: its caster stands \a casterYd away (negative: nobody can cast it). A caster farther off
    /// casts nothing, and the hold keeps it where it stands.
    constexpr bool WorthWaiting(float casterYd) { return casterYd >= 0.0f && casterYd <= REACH_YD; }

    /// The raid buffs a bot member of \a group alive on \a map can cast.
    TC_GAME_API Castable CastableBy(Group const* group, Map const* map);
    /// The castable raid buffs \a member lacks, their names appended to \a names.
    TC_GAME_API uint32 Missing(Castable const& castable, Player const* member, std::string& names);
    /// Whether \a member lacks a raid buff that a living bot of \a group within `REACH_YD` of it can cast.
    TC_GAME_API bool MissingInReach(Group const* group, Player const* member);
}

#endif // TRINITYCORE_BOT_RAID_BUFFS_H
