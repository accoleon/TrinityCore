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

#include "BotRaidBuffs.h"
#include "BotIds.h"
#include "Group.h"
#include "Map.h"
#include "Player.h"
#include "StringFormat.h"
#include <algorithm>
#include <iterator>

namespace BotRaidBuffs
{
    Castable CastableBy(Group const* group, Map const* map)
    {
        Castable castable = { };
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != map || !member->IsAlive() || BotIds::IsRealPlayer(const_cast<Player*>(member)))
                continue;
            for (std::size_t i = 0; i < std::size(ALL); ++i)
                if (member->HasSpell(ALL[i].Cast))
                    castable[i] = true;
        }
        return castable;
    }

    uint32 Missing(Castable const& castable, Player const* member, std::string& names)
    {
        uint32 missing = 0;
        for (std::size_t i = 0; i < std::size(ALL); ++i)
            if (castable[i] && !member->HasAura(ALL[i].Aura))
            {
                ++missing;
                names += Trinity::StringFormat("{}{}", names.empty() ? "" : "/", ALL[i].Name);
            }
        return missing;
    }

    bool MissingInReach(Group const* group, Player const* member)
    {
        return std::any_of(std::begin(ALL), std::end(ALL), [&](RaidBuff const& buff)
        {
            if (member->HasAura(buff.Aura))
                return false;
            float nearestYd = -1.0f;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const caster = reference.GetSource();
                if (!caster || !caster->IsInWorld() || caster->GetMap() != member->GetMap() || !caster->IsAlive() || BotIds::IsRealPlayer(caster)
                    || !caster->HasSpell(buff.Cast))
                    continue;
                float const yd = caster->GetExactDist(member);
                nearestYd = nearestYd < 0.0f ? yd : std::min(nearestYd, yd);
            }
            return WorthWaiting(nearestYd);
        });
    }
}
