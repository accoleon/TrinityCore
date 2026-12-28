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

#ifndef TRINITYCORE_BOT_GROUP_MEMBERS_H
#define TRINITYCORE_BOT_GROUP_MEMBERS_H

#include "Group.h"
#include "Player.h"
#include <vector>

namespace BotGroupMembers
{
    /// The members of \a group on \a map (in the world), alive or not.
    inline std::vector<Player*> MembersOn(Group const* group, Map const* map)
    {
        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                members.push_back(member);
        return members;
    }
}

#endif
