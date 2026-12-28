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

#ifndef TRINITYCORE_BOT_DOT_AURA_H
#define TRINITYCORE_BOT_DOT_AURA_H

#include "Define.h"
#include <vector>

/// The spell whose periodic damage aura a cast leaves on its target, as a free function of the spells' shapes:
/// the cast itself when it applies the periodic aura (Shadow Word: Pain 589); otherwise the first spell its
/// trigger effects reach, breadth first, that does (Flame Shock 470411 -> 188389, Rake 1822 -> 155722); otherwise
/// the same-named periodic aura a script's triggered cast was seen applying with this cast as its original cast (Thrash 106830
/// -> 405233, `BotRotationMgr::NoteTriggeredAura`). BotRotationMgrDslGates.cpp's `dot_still_running` gate calls it;
/// tests/game/BotDotAura.cpp checks it offline.
namespace BotDotAura
{
    /// One spell as the walk reads it: whether it applies a periodic damage aura, and the spells its trigger effects
    /// (TRIGGER_SPELL, TRIGGER_MISSILE and their WITH_VALUE forms) cast.
    struct SpellShape
    {
        bool Exists = false;
        bool Periodic = false;
        std::vector<uint32> Triggers;
    };

    constexpr uint32 MaxDepth = 3;

    /// \a shapeOf(id) returns the SpellShape of spell id; \a learned is the periodic aura a script was seen applying
    /// for this cast (0 when none). Returns 0 when the cast leaves no periodic damage aura.
    template <typename ShapeOf>
    uint32 Resolve(uint32 castSpellId, ShapeOf&& shapeOf, uint32 learned)
    {
        std::vector<uint32> level{ castSpellId };
        std::vector<uint32> seen{ castSpellId };
        for (uint32 depth = 0; depth <= MaxDepth && !level.empty(); ++depth)
        {
            std::vector<uint32> next;
            for (uint32 id : level)
            {
                SpellShape const shape = shapeOf(id);
                if (!shape.Exists)
                    continue;
                if (shape.Periodic)
                    return id;
                for (uint32 triggered : shape.Triggers)
                {
                    bool already = false;
                    for (uint32 s : seen)
                        already = already || s == triggered;
                    if (triggered && !already)
                    {
                        seen.push_back(triggered);
                        next.push_back(triggered);
                    }
                }
            }
            level.swap(next);
        }
        return learned;
    }
}

#endif
