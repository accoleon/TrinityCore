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
#ifndef TRINITYCORE_BOT_PICK_UP_RULES_H
#define TRINITYCORE_BOT_PICK_UP_RULES_H

#include <algorithm>

/// Which of the creatures on other members the tank takes first (`BotRotationMgr::ResolvePeelTarget`), on plain values.
namespace BotPickUpRules
{
    /// A creature that swings at its victim within this time is taken before one still on its way: a taunt cast now turns it in time.
    constexpr float URGENT_SEC = 1.5f;
    /// A swing that takes this share of the victim's health is answered before any other.
    constexpr float HEAVY_SHARE = 0.4f;

    struct Loose
    {
        bool OnHealer = false;
        float VictimGapYd = 0.0f;       // to its victim, less the reach of its swing
        float SpeedYdSec = 7.0f;
        float SwingShare = 0.0f;        // one swing against the victim's health now
        float TankYd = 0.0f;
    };

    inline float SwingSec(Loose const& loose)
    {
        return std::max(0.0f, loose.VictimGapYd) / std::max(1.0f, loose.SpeedYdSec);
    }

    /// Whether \a a is taken before \a b: the one about to swing, of those the one that hits heavily, then the healer's, then the nearest.
    inline bool Before(Loose const& a, Loose const& b)
    {
        bool const urgentA = SwingSec(a) <= URGENT_SEC, urgentB = SwingSec(b) <= URGENT_SEC;
        if (urgentA != urgentB)
            return urgentA;
        bool const heavyA = urgentA && a.SwingShare >= HEAVY_SHARE, heavyB = urgentB && b.SwingShare >= HEAVY_SHARE;
        if (heavyA != heavyB)
            return heavyA;
        if (a.OnHealer != b.OnHealer)
            return a.OnHealer;
        return a.TankYd < b.TankYd;
    }
}

#endif // TRINITYCORE_BOT_PICK_UP_RULES_H
