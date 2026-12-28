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

#ifndef TRINITYCORE_BOT_REACH_TARGET_H
#define TRINITYCORE_BOT_REACH_TARGET_H

#include <cstddef>
#include <cstdint>
#include <vector>

/// The enemy a melee damage dealer strikes while its own target is out of its reach (a walk out of a damaging area, the way to a
/// new target): a player takes the creature beside it for those strikes. Free of units.
namespace BotReachTarget
{
    struct Enemy
    {
        uint64_t Health = 0;
        bool Free = false;      // fights the party and is held by the tank or by the bot itself, under no crowd control damage breaks
        bool InFront = false;   // a strike needs no turn
        bool Last = false;      // the one struck last
        uint32_t Marks = 0;     // what the bot's own marks on it count (`BotTargetMarks`)
    };

    /// @return the index to strike, or -1: the last one while it is in front, else one in front before one behind, the one with the most of
    ///         the bot's own marks, and the most health, whose strikes are not lost to the party's area damage.
    inline int Pick(std::vector<Enemy> const& enemies)
    {
        int best = -1;
        for (size_t i = 0; i < enemies.size(); ++i)
        {
            Enemy const& enemy = enemies[i];
            if (!enemy.Free || !enemy.Health)
                continue;
            if (enemy.Last && enemy.InFront)
                return int(i);
            if (best < 0 || (enemy.InFront != enemies[best].InFront ? enemy.InFront
                : enemy.Marks != enemies[best].Marks ? enemy.Marks > enemies[best].Marks : enemy.Health > enemies[best].Health))
                best = int(i);
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_REACH_TARGET_H
