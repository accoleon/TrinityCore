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
#ifndef TRINITYCORE_BOT_SOAK_STAND_IN_H
#define TRINITYCORE_BOT_SOAK_STAND_IN_H

#include "ObjectGuid.h"
#include <optional>
#include <vector>

/// Who takes a tank soak rule's impact while no tank of the party lives: the member that keeps the most health after it with one of its
/// own defensives running. Nobody takes an impact that kills whoever stands in it.
///
/// Pure arithmetic: `BotTankOrders::Plan` builds the candidates and issues the soak order.
namespace BotSoakStandIn
{
    struct Wall
    {
        uint32 Spell = 0;
        float Share = 0.0f;             // the share of the hit it takes away
        uint32 ReadyInMs = 0;
        uint32 DurationMs = 0;          // 0: not known
    };

    struct Candidate
    {
        ObjectGuid Guid;
        bool Healer = false;
        float HealthPct = 100.0f;
        float HitPct = 0.0f;            // what the impact takes with no defensive, of the member's maximum health; 0: not known
        float WalkSec = 0.0f;           // to where it takes the impact
        std::vector<Wall> Walls;
    };

    struct Choice
    {
        ObjectGuid Guid;
        uint32 Spell = 0;               // the defensive it presses (0: it needs none)
        float AfterPct = 0.0f;
    };

    /// The health left that a hit larger than the learned one still does not take.
    constexpr float KEEPS_PCT = 10.0f;
    /// The walk ends and the defensive stands this long before the impact.
    constexpr uint32 READY_LEAD_MS = 500;

    inline std::optional<Choice> Choose(std::vector<Candidate> const& candidates, uint32 landsInMs)
    {
        std::optional<Choice> best;
        bool bestHealer = false;
        for (Candidate const& candidate : candidates)
        {
            if (candidate.HitPct <= 0.0f || candidate.WalkSec * 1000.0f + float(READY_LEAD_MS) > float(landsInMs))
                continue;
            Choice own{ candidate.Guid, 0, candidate.HealthPct - candidate.HitPct };
            for (Wall const& wall : candidate.Walls)
            {
                if (wall.ReadyInMs + READY_LEAD_MS > landsInMs || (wall.DurationMs && wall.DurationMs < READY_LEAD_MS))
                    continue;
                if (float const after = candidate.HealthPct - candidate.HitPct * (1.0f - wall.Share); after > own.AfterPct)
                    own = { candidate.Guid, wall.Spell, after };
            }
            if (own.AfterPct < KEEPS_PCT)
                continue;
            // The healer only when nobody else survives it.
            if (!best || (bestHealer && !candidate.Healer) || (bestHealer == candidate.Healer && own.AfterPct > best->AfterPct))
            {
                best = own;
                bestHealer = candidate.Healer;
            }
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_SOAK_STAND_IN_H
