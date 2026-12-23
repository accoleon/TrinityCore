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

#ifndef TRINITYCORE_BOT_STRIKE_AREAS_H
#define TRINITYCORE_BOT_STRIKE_AREAS_H

#include "Define.h"
#include <unordered_map>

/// The rows of `bot_spell_strike_area` by the spell that is cast (`BotDungeonMgr::EnemyAreaRadius`).
namespace BotStrikeAreas
{
    struct StrikeArea
    {
        uint32 Strike = 0;
        uint32 NeedsAura = 0;       // the strike is another one, or none, without it
    };
    using Rows = std::unordered_multimap<uint32, StrikeArea>;

    /// The strike of \a spell for a caster whose auras \a hasAura answers: the row whose aura it has before the row without one; 0 with none.
    /// A row of an aura that is its own condition is a proc's, not a cast's (`ProcStrikes`).
    template<typename HasAura>
    uint32 StrikeOf(Rows const& rows, uint32 spell, HasAura&& hasAura)
    {
        uint32 plain = 0;
        for (auto [it, end] = rows.equal_range(spell); it != end; ++it)
        {
            if (!it->second.NeedsAura)
                plain = it->second.Strike;
            else if (hasAura(it->second.NeedsAura))
                return it->second.Strike;
        }
        return plain;
    }

    /// Whether \a area of \a spell is the strike of a worn proc round whatever the wearer strikes: the aura is its own condition.
    inline bool IsProc(uint32 spell, StrikeArea const& area)
    {
        return area.NeedsAura == spell;
    }
}

#endif // TRINITYCORE_BOT_STRIKE_AREAS_H
